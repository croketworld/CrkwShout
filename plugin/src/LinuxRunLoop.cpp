#include "LinuxRunLoop.h"

#include <base/source/fobject.h>

#include <algorithm>

using namespace Steinberg;

namespace crkwshout::plugin {

class LinuxRunLoop::EventLink final : public FObject, public Linux::IEventHandler {
public:
    explicit EventLink(VSTGUI::IEventHandler* target) : target(target) {}
    void PLUGIN_API onFDIsSet(Linux::FileDescriptor) override
    {
        if (target) target->onEvent();
    }

    VSTGUI::IEventHandler* target;

    DELEGATE_REFCOUNT(FObject)
    DEFINE_INTERFACES
    DEF_INTERFACE(Linux::IEventHandler)
    END_DEFINE_INTERFACES(FObject)
};

class LinuxRunLoop::TimerLink final : public FObject, public Linux::ITimerHandler {
public:
    explicit TimerLink(VSTGUI::ITimerHandler* target) : target(target) {}
    void PLUGIN_API onTimer() override
    {
        if (target) target->onTimer();
    }

    VSTGUI::ITimerHandler* target;

    DELEGATE_REFCOUNT(FObject)
    DEFINE_INTERFACES
    DEF_INTERFACE(Linux::ITimerHandler)
    END_DEFINE_INTERFACES(FObject)
};

namespace {

/// Takes a link out of the list. The audio program may still hold it: it must not call the window again.
template <typename Entry, typename Target>
auto takeOut(std::vector<Entry>& entries, const Target* target)
{
    const auto place = std::ranges::find_if(entries, [target](const auto& entry) { return entry.link->target == target; });
    if (place == entries.end()) return decltype(Entry::link){};
    auto link = place->link;
    entries.erase(place);
    link->target = nullptr;
    return link;
}

} // namespace

const VSTGUI::SharedPointer<LinuxRunLoop>& LinuxRunLoop::shared()
{
    static const auto loop = VSTGUI::makeOwned<LinuxRunLoop>();
    return loop;
}

LinuxRunLoop::Host LinuxRunLoop::of(IPlugFrame* frame)
{
    return FUnknownPtr<Linux::IRunLoop>(frame);
}

LinuxRunLoop::LinuxRunLoop() = default;
LinuxRunLoop::~LinuxRunLoop() noexcept = default;

void LinuxRunLoop::enter(const Host& host)
{
    hosts_.push_back(host);
    if (hosts_.size() > 1) return;
    for (const auto& event : events_) host->registerEventHandler(event.link, event.fd);
    for (const auto& timer : timers_) host->registerTimer(timer.link, timer.interval);
}

bool LinuxRunLoop::leave(const Host& host)
{
    const auto place = std::ranges::find(hosts_, host);
    if (place == hosts_.end()) return hosts_.empty();
    const auto wasInUse = place == hosts_.begin();
    hosts_.erase(place);
    if (!wasInUse || (!hosts_.empty() && hosts_.front() == host)) return false;
    for (const auto& event : events_) {
        host->unregisterEventHandler(event.link);
        if (!hosts_.empty()) hosts_.front()->registerEventHandler(event.link, event.fd);
    }
    for (const auto& timer : timers_) {
        host->unregisterTimer(timer.link);
        if (!hosts_.empty()) hosts_.front()->registerTimer(timer.link, timer.interval);
    }
    return hosts_.empty();
}

bool LinuxRunLoop::registerEventHandler(int fd, VSTGUI::IEventHandler* handler)
{
    const auto link = owned(new EventLink(handler));
    if (!hosts_.empty() && hosts_.front()->registerEventHandler(link, fd) != kResultTrue) return false;
    events_.push_back({link, fd});
    return true;
}

bool LinuxRunLoop::unregisterEventHandler(VSTGUI::IEventHandler* handler)
{
    const auto link = takeOut(events_, handler);
    return link && (hosts_.empty() || hosts_.front()->unregisterEventHandler(link) == kResultTrue);
}

bool LinuxRunLoop::registerTimer(uint64_t interval, VSTGUI::ITimerHandler* handler)
{
    const auto link = owned(new TimerLink(handler));
    if (!hosts_.empty() && hosts_.front()->registerTimer(link, interval) != kResultTrue) return false;
    timers_.push_back({link, interval});
    return true;
}

bool LinuxRunLoop::unregisterTimer(VSTGUI::ITimerHandler* handler)
{
    const auto link = takeOut(timers_, handler);
    return link && (hosts_.empty() || hosts_.front()->unregisterTimer(link) == kResultTrue);
}

} // namespace crkwshout::plugin
