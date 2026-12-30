#include "crkwshout/PieceCutter.h"
#include "crkwshout/SettingsValidator.h"
#include "crkwshout/WebAddress.h"
#include "crkwshout/WebConnection.h"

#include <doctest/doctest.h>

#include <chrono>
#include <functional>
#include <mutex>
#include <thread>

using namespace crkwshout;
using namespace std::chrono_literals;

namespace {

/// What the simulated web has received and what it answers.
struct FakeWeb {
    std::mutex mutex;
    std::vector<std::string> asked;
    std::vector<std::uint8_t> sound;
    std::vector<std::string> headersOfTheSound;
    int failures = 0;         ///< How many of the next pieces it does not take.
    int status = 200;         ///< What it answers to everything else.
    bool isStuck = false;     ///< Whether it never answers.
    std::string authorization;

    std::vector<std::string> requests()
    {
        const std::scoped_lock lock(mutex);
        return asked;
    }
};

class FakeClient final : public IHttpClient {
public:
    explicit FakeClient(FakeWeb& web)
        : web_(web)
    {
    }

    HttpAnswer send(const HttpRequest& request) override
    {
        while (web_.isStuck && !isCancelled_.load()) std::this_thread::sleep_for(1ms);
        if (isCancelled_.load()) return {};
        const std::scoped_lock lock(web_.mutex);
        if (request.method == "PUT") {
            web_.headersOfTheSound = request.headers;
            if (web_.failures-- > 0) return {503, ""};
            web_.sound.insert(web_.sound.end(), request.body.begin(), request.body.end());
            return {200, ""};
        }
        const std::string json(request.body.begin(), request.body.end());
        web_.asked.push_back(json);
        web_.authorization = request.headers.back();
        if (web_.status != 200) return {web_.status, ""};
        if (json.find("\"type\"") == std::string::npos) return {204, ""};
        // This is how the web writes an ampersand.
        return {200, R"({"piece":"directo/1.mp3","url":"https://almacen/directo/1.mp3?a=1\u0026b=2"})"};
    }

    void cancel() noexcept override { isCancelled_.store(true); }

private:
    FakeWeb& web_;
    std::atomic<bool> isCancelled_{false};
};

Settings webSettings()
{
    Settings settings;
    settings.protocol = Protocol::Web;
    settings.host = "https://radio.example/radio";
    settings.password = "clave";
    return settings;
}

WebTimes shortTimes() { return {100ms, 1000ms, 300ms, 5ms, 300ms}; }

bool eventually(const std::function<bool()>& happens)
{
    for (int i = 0; i < 1000; ++i) {
        if (happens()) return true;
        std::this_thread::sleep_for(2ms);
    }
    return false;
}

// Silent MP3 frames of 32 kbit/s and 44100 Hz, 26 ms each.
std::vector<std::uint8_t> frames(int count)
{
    std::vector<std::uint8_t> all;
    for (int i = 0; i < count; ++i) {
        all.insert(all.end(), {0xFF, 0xFB, 0x10, 0x00});
        all.insert(all.end(), 100, 0);
    }
    return all;
}

} // namespace

TEST_CASE("The sound is cut between frames, whatever the size of what comes")
{
    PieceCutter cutter(100ms);
    const auto sound = frames(10);
    std::vector<std::uint8_t> joined;
    std::vector<std::size_t> sizes;
    for (const auto byte : sound) {
        cutter.add({&byte, 1});
        while (const auto piece = cutter.next()) {
            sizes.push_back(piece->bytes.size());
            joined.insert(joined.end(), piece->bytes.begin(), piece->bytes.end());
            CHECK(piece->duration.count() == 4 * 26122);
        }
    }
    const auto last = cutter.last();
    REQUIRE(last);
    joined.insert(joined.end(), last->bytes.begin(), last->bytes.end());
    CHECK(sizes == std::vector<std::size_t>{416, 416});
    CHECK(joined == sound);
    CHECK_FALSE(cutter.last());
}

TEST_CASE("What is not MP3 does not get into the pieces")
{
    PieceCutter cutter(20ms);
    cutter.add(std::vector<std::uint8_t>{1, 2, 0xFF, 3});
    cutter.add(frames(1));
    const auto piece = cutter.next();
    REQUIRE(piece);
    CHECK(piece->bytes == frames(1));
}

TEST_CASE("The address of the web is understood")
{
    CHECK(webAddress(" radio.example/radio/ ") == "https://radio.example/radio/api/directo");
    CHECK(webAddress("http://localhost:5080/radio") == "http://localhost:5080/radio/api/directo");
    for (const auto* wrong : {"", "https://", "ftp://radio.example", "https://radio.example/?a", "https://a@b/radio", "una radio"}) {
        CAPTURE(wrong);
        CHECK(webAddress(wrong).empty());
    }
}

TEST_CASE("The web needs an address, a password and an accepted quality")
{
    auto settings = webSettings();
    settings.port = -1;
    settings.mount.clear();
    CHECK(validate(settings) == StreamError::None);
    settings.bitrate = 320;
    CHECK(validate(settings) == StreamError::QualityTooHigh);
    settings.bitrate = 192;
    settings.sampleRate = 48000;
    CHECK(validate(settings) == StreamError::QualityTooHigh);
    settings.sampleRate = 44100;
    settings.format = AudioFormat::OggVorbis;
    CHECK(validate(settings) == StreamError::FormatNotAccepted);
    settings.format = AudioFormat::Mp3;
    settings.password.clear();
    CHECK(validate(settings) == StreamError::PasswordMissing);
    settings.host = "una radio";
    CHECK(validate(settings) == StreamError::AddressInvalid);
}

TEST_CASE("The whole broadcast reaches the web in order")
{
    FakeWeb web;
    WebConnection connection(std::make_unique<FakeClient>(web), shortTimes());
    auto settings = webSettings();
    settings.artist = "Dúo";
    settings.title = "Una \"canción\"";
    connection.open(settings);
    REQUIRE(eventually([&] { return connection.poll() == ConnectionState::Connected; }));
    CHECK(connection.send(frames(10)));
    REQUIRE(eventually([&] { return connection.flush() == 0; }));
    CHECK(connection.updateTitle("Otra"));
    REQUIRE(eventually([&] { return web.requests().back() == R"({"title":"Otra"})"; }));
    connection.close();

    CHECK(web.sound == frames(10));
    CHECK(web.authorization == "Authorization: Bearer clave");
    CHECK(web.headersOfTheSound == std::vector<std::string>{"Content-Type: audio/mpeg"});
    const std::string wanted = R"({"type":"audio/mpeg","bytes":416})";
    const std::string done = R"({"done":"directo/1.mp3","milliseconds":104})";
    CHECK(web.asked == std::vector<std::string>{"{}", R"({"title":"Dúo - Una \"canción\""})", wanted, done, wanted, done, R"({"title":"Otra"})",
        R"({"type":"audio/mpeg","bytes":208})", R"({"done":"directo/1.mp3","milliseconds":52})", R"({"end":true})"});
}

TEST_CASE("A piece that fails goes again")
{
    FakeWeb web;
    web.failures = 2;
    WebConnection connection(std::make_unique<FakeClient>(web), shortTimes());
    connection.open(webSettings());
    REQUIRE(eventually([&] { return connection.poll() == ConnectionState::Connected; }));
    connection.send(frames(4));
    connection.close();
    CHECK(web.sound == frames(4));
}

TEST_CASE("If the pieces do not get through, the broadcast is cut")
{
    FakeWeb web;
    web.failures = 100000;
    WebConnection connection(std::make_unique<FakeClient>(web), shortTimes());
    connection.open(webSettings());
    REQUIRE(eventually([&] { return connection.poll() == ConnectionState::Connected; }));
    connection.send(frames(4));
    REQUIRE(eventually([&] { return connection.poll() == ConnectionState::Failed; }));
    CHECK(connection.error() == StreamError::ConnectionLost);
    CHECK_FALSE(connection.send(frames(4)));
}

TEST_CASE("The web says why it does not let in")
{
    for (const auto& [status, reason] : {std::pair{401, StreamError::LoginRejected}, std::pair{404, StreamError::CannotConnect}, std::pair{0, StreamError::CannotConnect}}) {
        CAPTURE(status);
        FakeWeb web;
        web.status = status;
        WebConnection connection(std::make_unique<FakeClient>(web), shortTimes());
        connection.open(webSettings());
        REQUIRE(eventually([&] { return connection.poll() == ConnectionState::Failed; }));
        CHECK(connection.error() == reason);
    }
}

TEST_CASE("A web that does not answer does not hold the audio program")
{
    FakeWeb web;
    web.isStuck = true;
    WebConnection connection(std::make_unique<FakeClient>(web), shortTimes());
    connection.open(webSettings());
    const auto began = std::chrono::steady_clock::now();
    connection.close();
    CHECK(std::chrono::steady_clock::now() - began < 1s);
}
