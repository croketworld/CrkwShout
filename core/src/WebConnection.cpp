#include "crkwshout/WebConnection.h"

#include "Json.h"
#include "crkwshout/HttpClientFactory.h"
#include "crkwshout/SettingsValidator.h"
#include "crkwshout/WebAddress.h"

#include <exception>
#include <utility>

namespace crkwshout {
namespace {

using Clock = std::chrono::steady_clock;

constexpr const char* soundType = "audio/mpeg";
constexpr int unauthorized = 401;

bool isGood(const HttpAnswer& answer) { return answer.status >= 200 && answer.status < 300; }

/// Whether the same request may work in a moment.
bool isPassing(const HttpAnswer& answer)
{
    return answer.status == 0 || answer.status == 408 || answer.status == 429 || answer.status >= 500;
}

std::string firstTitle(const Settings& settings)
{
    const auto artist = singleLine(settings.artist);
    const auto title = singleLine(settings.title);
    return artist.empty() || title.empty() ? artist + title : artist + " - " + title;
}

} // namespace

WebConnection::WebConnection()
    : WebConnection(createHttpClient(), WebTimes{})
{
}

WebConnection::WebConnection(std::unique_ptr<IHttpClient> client, WebTimes times)
    : client_(std::move(client))
    , times_(times)
    , cutter_(times.piece)
{
}

WebConnection::~WebConnection()
{
    close();
}

void WebConnection::open(const Settings& settings)
{
    address_ = webAddress(settings.host);
    key_ = singleLine(settings.password);
    if (const auto title = firstTitle(settings); !title.empty()) title_ = title;
    state_ = ConnectionState::Connecting;
    thread_ = std::thread(&WebConnection::run, this);
}

ConnectionState WebConnection::poll()
{
    const std::scoped_lock lock(mutex_);
    return state_;
}

StreamError WebConnection::error() const
{
    const std::scoped_lock lock(mutex_);
    return error_;
}

bool WebConnection::send(std::span<const std::uint8_t> data)
{
    cutter_.add(data);
    while (auto piece = cutter_.next()) queue(std::move(*piece));
    return poll() == ConnectionState::Connected;
}

void WebConnection::queue(SoundPiece piece)
{
    const std::scoped_lock lock(mutex_);
    waiting_ += piece.bytes.size();
    pieces_.push_back(std::move(piece));
    changed_.notify_all();
}

std::size_t WebConnection::flush()
{
    const std::scoped_lock lock(mutex_);
    return waiting_;
}

bool WebConnection::updateTitle(const std::string& title)
{
    const std::scoped_lock lock(mutex_);
    if (state_ != ConnectionState::Connected) return false;
    title_ = singleLine(title);
    changed_.notify_all();
    return true;
}

void WebConnection::close()
{
    if (!thread_.joinable()) return;
    if (auto piece = cutter_.last()) queue(std::move(*piece));
    {
        std::unique_lock lock(mutex_);
        isClosing_ = true;
        changed_.notify_all();
        changed_.wait_for(lock, times_.close, [this] { return isFinished_; });
        isAbandoned_ = true;
        changed_.notify_all();
    }
    client_->cancel();
    thread_.join();
}

void WebConnection::fail(StreamError reason)
{
    const std::scoped_lock lock(mutex_);
    state_ = ConnectionState::Failed;
    error_ = reason;
}

void WebConnection::run()
{
    try {
        broadcast();
    } catch (const std::exception&) {
        // Out of memory, most likely: the audio program must go on.
        fail(StreamError::ConnectionLost);
    }
    const std::scoped_lock lock(mutex_);
    isFinished_ = true;
    changed_.notify_all();
}

void WebConnection::broadcast()
{
    // An empty request only checks the key.
    const auto welcome = ask("{}");
    if (!isGood(welcome)) return fail(welcome.status == unauthorized ? StreamError::LoginRejected : StreamError::CannotConnect);

    std::unique_lock lock(mutex_);
    state_ = ConnectionState::Connected;
    while (true) {
        changed_.wait(lock, [this] { return isClosing_ || title_ || !pieces_.empty(); });
        if (const auto title = std::exchange(title_, std::nullopt)) {
            lock.unlock();
            insist("{\"title\":" + jsonText(*title) + "}", Clock::now() + times_.request);
            lock.lock();
        } else if (!pieces_.empty()) {
            const auto piece = std::move(pieces_.front());
            pieces_.pop_front();
            lock.unlock();
            if (!deliver(piece)) return;
            lock.lock();
            waiting_ -= piece.bytes.size();
        } else {
            lock.unlock();
            ask("{\"end\":true}");
            return;
        }
    }
}

/// Gets one piece on air. False if the broadcast cannot go on.
bool WebConnection::deliver(const SoundPiece& piece)
{
    const auto limit = Clock::now() + times_.patience;
    const auto name = store(piece, limit);
    if (!name) return false;

    const auto length = std::chrono::duration_cast<std::chrono::milliseconds>(piece.duration).count();
    const auto answer = insist("{\"done\":" + jsonText(*name) + ",\"milliseconds\":" + std::to_string(length) + "}", limit);
    if (!isGood(answer)) fail(answer.status == unauthorized ? StreamError::LoginRejected : StreamError::ConnectionLost);
    return isGood(answer);
}

/// Leaves the piece where the web says. Returns its name there.
std::optional<std::string> WebConnection::store(const SoundPiece& piece, Limit limit)
{
    const auto wanted = std::string{"{\"type\":\""} + soundType + "\",\"bytes\":" + std::to_string(piece.bytes.size()) + "}";
    while (true) {
        const auto place = insist(wanted, limit);
        const auto name = readJsonText(place.body, "piece");
        const auto url = readJsonText(place.body, "url");
        if (!isGood(place) || !name || !url) {
            fail(place.status == unauthorized ? StreamError::LoginRejected : StreamError::ConnectionLost);
            return std::nullopt;
        }
        // The key is not for whoever keeps the pieces: that address already has its own permission.
        const auto stored = client_->send({"PUT", *url, {std::string{"Content-Type: "} + soundType}, piece.bytes, times_.request});
        if (isGood(stored)) return name;
        if (isOver(limit)) {
            fail(StreamError::ConnectionLost);
            return std::nullopt;
        }
        rest();
    }
}

HttpAnswer WebConnection::ask(const std::string& json)
{
    const std::span body(reinterpret_cast<const std::uint8_t*>(json.data()), json.size());
    return client_->send({"POST", address_, {"Content-Type: application/json", "Authorization: Bearer " + key_}, body, times_.request});
}

/// Asks again while the failure may be a passing one.
HttpAnswer WebConnection::insist(const std::string& json, Limit limit)
{
    while (true) {
        auto answer = ask(json);
        if (!isPassing(answer) || isOver(limit)) return answer;
        rest();
    }
}

bool WebConnection::isOver(Limit limit) const
{
    const std::scoped_lock lock(mutex_);
    return isAbandoned_ || Clock::now() >= limit;
}

void WebConnection::rest()
{
    std::unique_lock lock(mutex_);
    changed_.wait_for(lock, times_.retry, [this] { return isAbandoned_; });
}

} // namespace crkwshout
