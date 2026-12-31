#pragma once

#include <vstgui/lib/platform/platform_x11.h>
#include <xcb/xcb.h>

#include <array>
#include <memory>
#include <optional>
#include <string>

namespace crkwshout::plugin {

/// Text of the clipboard on Linux, where VSTGUI has none.
class LinuxClipboard final : public VSTGUI::IEventHandler {
public:
    /// The one of the plug-in. Uses the event loop to give the text to the programs that ask for it.
    static LinuxClipboard& shared();

    ~LinuxClipboard() noexcept;

    /// First line of the text copied in any program. Nothing if there is none or its program does not answer.
    std::optional<std::string> read();

    bool write(std::string text, const VSTGUI::SharedPointer<VSTGUI::IRunLoop>& loop);

    /// Nobody will answer for the text copied here once the window closes.
    void close() noexcept;

private:
    enum AtomId { Clipboard, Utf8, Targets, Delivery, atomCount };
    struct Free {
        void operator()(void* memory) const noexcept;
    };
    template <typename T>
    using Reply = std::unique_ptr<T, Free>;

    bool open();
    void onEvent() override;
    void handle(const xcb_generic_event_t& event);
    void answer(const xcb_selection_request_event_t& request);
    std::optional<std::string> receive();

    xcb_connection_t* connection_ = nullptr;
    xcb_window_t window_ = XCB_WINDOW_NONE;
    std::array<xcb_atom_t, atomCount> atoms_{};
    std::optional<std::string> own_; ///< Text copied here, while it is still the one of the clipboard.
    VSTGUI::SharedPointer<VSTGUI::IRunLoop> loop_;
};

} // namespace crkwshout::plugin
