#pragma once

#include <pluginterfaces/gui/iplugview.h>
#include <vstgui/lib/platform/platform_x11.h>

#include <cstdint>
#include <vector>

namespace crkwshout::plugin {

/// Event loop for all the windows of the plug-in. On Linux, VSTGUI has none of its own and shares
/// one among its windows, while the audio program may give one to each window and end it with it.
/// This one lasts as long as the plug-in and moves to another window when the one in use closes.
class LinuxRunLoop final : public VSTGUI::IRunLoop, public VSTGUI::AtomicReferenceCounted {
public:
    using Host = Steinberg::IPtr<Steinberg::Linux::IRunLoop>;

    /// The one that VSTGUI has to use.
    static const VSTGUI::SharedPointer<LinuxRunLoop>& shared();

    /// Event loop that the audio program gives to a window, or nothing.
    static Host of(Steinberg::IPlugFrame* frame);

    LinuxRunLoop();
    ~LinuxRunLoop() noexcept override;

    /// A window opens with the event loop of its audio program.
    void enter(const Host& host);

    /// That window has closed. Says whether it was the last one.
    bool leave(const Host& host);

    bool registerEventHandler(int fd, VSTGUI::IEventHandler* handler) override;
    bool unregisterEventHandler(VSTGUI::IEventHandler* handler) override;
    bool registerTimer(uint64_t interval, VSTGUI::ITimerHandler* handler) override;
    bool unregisterTimer(VSTGUI::ITimerHandler* handler) override;

private:
    class EventLink;
    class TimerLink;

    struct Event {
        Steinberg::IPtr<EventLink> link;
        int fd;
    };
    struct Timer {
        Steinberg::IPtr<TimerLink> link;
        uint64_t interval;
    };

    /// The windows that are open. The first one is in use.
    std::vector<Host> hosts_;
    std::vector<Event> events_;
    std::vector<Timer> timers_;
};

} // namespace crkwshout::plugin
