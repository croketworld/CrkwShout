#include "FakeServer.h"
#include "crkwshout/HttpClientFactory.h"

#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <thread>

using namespace crkwshout;
using namespace crkwshout::test;
using namespace std::chrono_literals;

namespace {

std::string addressOf(const FakeServer& server, const std::string& path)
{
    return "http://127.0.0.1:" + std::to_string(server.port()) + path;
}

double secondsSince(std::chrono::steady_clock::time_point began)
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
}

} // namespace

TEST_CASE("A web request takes its body and its headers and brings the answer")
{
    const FakeServer server(ServerKind::Web);
    const auto client = createHttpClient();
    std::vector<std::uint8_t> body(150000);
    for (std::size_t i = 0; i < body.size(); ++i) body[i] = static_cast<std::uint8_t>('a' + i % 26);

    for (int i = 0; i < 3; ++i) {
        const auto answer = client->send({"PUT", addressOf(server, "/one?a=1%2F2&b=3"), {"Content-Type: audio/mpeg", "Authorization: Bearer clave"}, body});
        CHECK(answer.status == 200);
        CHECK(answer.body == std::string(body.begin(), body.begin() + 10000));
        CHECK(server.audio() == body);
    }
    const auto request = server.login();
    CHECK(request.rfind("PUT /one?a=1%2F2&b=3 HTTP/1.1\r\n", 0) == 0);
    CHECK(request.find("Content-Type: audio/mpeg\r\n") != std::string::npos);
    CHECK(request.find("Authorization: Bearer clave\r\n") != std::string::npos);
    CHECK(request.find("Expect:") == std::string::npos);
}

TEST_CASE("A web request without a body, and one that is sent elsewhere")
{
    const FakeServer server(ServerKind::Web);
    const auto client = createHttpClient();
    CHECK(client->send({"POST", addressOf(server, "/"), {}, {}}).status == 200);
    CHECK(client->send({"POST", addressOf(server, "/other"), {}, {}}).status == 302);
}

TEST_CASE("Without an answer the request ends when its time is over")
{
    const FakeServer server(ServerKind::Silent);
    const auto began = std::chrono::steady_clock::now();
    CHECK(createHttpClient()->send({"POST", addressOf(server, "/"), {}, {}, 500ms}).status == 0);
    CHECK(secondsSince(began) < 3);
}

TEST_CASE("Another thread can cut a request that is waiting")
{
    const FakeServer server(ServerKind::Silent);
    const auto client = createHttpClient();
    std::thread other([&] {
        std::this_thread::sleep_for(300ms);
        client->cancel();
    });
    const auto began = std::chrono::steady_clock::now();
    CHECK(client->send({"POST", addressOf(server, "/"), {}, {}, 20s}).status == 0);
    CHECK(secondsSince(began) < 3);
    CHECK(client->send({"POST", addressOf(server, "/"), {}, {}, 20s}).status == 0);
    other.join();
}

TEST_CASE("An address without a web, or that is not one, does not break anything")
{
    const auto client = createHttpClient();
    int port = 0;
    {
        const FakeServer server(ServerKind::Web);
        port = server.port();
    }
    CHECK(client->send({"POST", "http://127.0.0.1:" + std::to_string(port), {}, {}, 5s}).status == 0);
    CHECK(client->send({"POST", "nothing", {}, {}}).status == 0);
    CHECK(client->send({"POST", "file:///etc/hosts", {}, {}}).status == 0);
}
