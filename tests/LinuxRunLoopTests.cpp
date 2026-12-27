#include "LinuxRunLoop.h"

#include <doctest/doctest.h>
#include <pluginterfaces/base/funknownimpl.h>

#include <algorithm>
#include <vector>

using namespace crkwshout::plugin;
using namespace Steinberg;

namespace {

/// Event loop of an audio program that gives one to each window.
class FakeHost final : public U::Implements<U::Directly<Linux::IRunLoop>> {
public:
    tresult PLUGIN_API registerEventHandler(Linux::IEventHandler* handler, Linux::FileDescriptor) override
    {
        events.push_back(handler);
        return kResultTrue;
    }
    tresult PLUGIN_API unregisterEventHandler(Linux::IEventHandler* handler) override
    {
        return std::erase(events, handler) > 0 ? kResultTrue : kResultFalse;
    }
    tresult PLUGIN_API registerTimer(Linux::ITimerHandler* handler, Linux::TimerInterval) override
    {
        timers.push_back(handler);
        return kResultTrue;
    }
    tresult PLUGIN_API unregisterTimer(Linux::ITimerHandler* handler) override
    {
        return std::erase(timers, handler) > 0 ? kResultTrue : kResultFalse;
    }

    std::vector<Linux::IEventHandler*> events;
    std::vector<Linux::ITimerHandler*> timers;
};

struct Window final : VSTGUI::IEventHandler, VSTGUI::ITimerHandler {
    void onEvent() override { ++events; }
    void onTimer() override { ++ticks; }

    int events = 0;
    int ticks = 0;
};

} // namespace

TEST_CASE("The windows keep working when the one that lent its event loop closes")
{
    const auto first = owned(new FakeHost);
    const auto second = owned(new FakeHost);
    LinuxRunLoop loop;
    Window window;

    REQUIRE(loop.registerEventHandler(3, &window));
    loop.enter(LinuxRunLoop::Host(first));
    REQUIRE(loop.registerTimer(50, &window));
    REQUIRE(first->events.size() == 1);
    REQUIRE(first->timers.size() == 1);

    loop.enter(LinuxRunLoop::Host(second));
    CHECK(second->events.empty());
    CHECK_FALSE(loop.leave(LinuxRunLoop::Host(first)));
    CHECK(first->events.empty());
    CHECK(first->timers.empty());
    REQUIRE(second->events.size() == 1);
    REQUIRE(second->timers.size() == 1);

    second->events.front()->onFDIsSet(3);
    second->timers.front()->onTimer();
    CHECK(window.events == 1);
    CHECK(window.ticks == 1);

    CHECK(loop.unregisterTimer(&window));
    CHECK(second->timers.empty());
    CHECK(loop.leave(LinuxRunLoop::Host(second)));
    CHECK(second->events.empty());
    CHECK(loop.unregisterEventHandler(&window));
}

TEST_CASE("Two windows that share one event loop do not lose it when one closes")
{
    const auto host = owned(new FakeHost);
    LinuxRunLoop loop;
    Window window;
    loop.enter(LinuxRunLoop::Host(host));
    loop.enter(LinuxRunLoop::Host(host));
    REQUIRE(loop.registerEventHandler(3, &window));
    CHECK_FALSE(loop.leave(LinuxRunLoop::Host(host)));
    CHECK(host->events.size() == 1);
    CHECK(loop.leave(LinuxRunLoop::Host(host)));
    CHECK(host->events.empty());
}
