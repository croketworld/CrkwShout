#pragma once

#include "crkwshout/IConnection.h"
#include "crkwshout/IHttpClient.h"
#include "crkwshout/PieceCutter.h"
#include "crkwshout/WebTimes.h"

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>

namespace crkwshout {

/// Broadcast through a web radio: the sound goes in pieces of
/// a few seconds, each one in a short request. No port has to be open and the
/// connection is encrypted. A thread of its own waits for the network.
class WebConnection final : public IConnection {
public:
    WebConnection();
    WebConnection(std::unique_ptr<IHttpClient> client, WebTimes times);
    ~WebConnection() override;

    WebConnection(const WebConnection&) = delete;
    WebConnection& operator=(const WebConnection&) = delete;

    void open(const Settings& settings) override;
    ConnectionState poll() override;
    bool send(std::span<const std::uint8_t> data) override;
    std::size_t flush() override;
    bool updateTitle(const std::string& title) override;
    [[nodiscard]] StreamError error() const override;
    void close() override;

private:
    using Limit = std::chrono::steady_clock::time_point;

    void run();
    void broadcast();
    bool deliver(const SoundPiece& piece);
    std::optional<std::string> store(const SoundPiece& piece, Limit limit);
    HttpAnswer ask(const std::string& json);
    HttpAnswer insist(const std::string& json, Limit limit);
    [[nodiscard]] bool isOver(Limit limit) const;
    void rest();
    void fail(StreamError reason);
    void queue(SoundPiece piece);

    std::unique_ptr<IHttpClient> client_;
    WebTimes times_;
    PieceCutter cutter_;
    std::string address_;
    std::string key_;

    mutable std::mutex mutex_;
    std::condition_variable changed_;
    ConnectionState state_ = ConnectionState::Failed;
    StreamError error_ = StreamError::None;
    std::deque<SoundPiece> pieces_;
    std::size_t waiting_ = 0;
    std::optional<std::string> title_;
    bool isClosing_ = false;   ///< No more sound will come: what is left goes out.
    bool isAbandoned_ = false; ///< There is no more time for what is left.
    bool isFinished_ = false;
    std::thread thread_;
};

} // namespace crkwshout
