#include "LinuxClipboard.h"

#include <poll.h>

#include <chrono>
#include <cstdlib>
#include <string_view>
#include <utility>

namespace crkwshout::plugin {

namespace {

/// The window does not move while it waits for the other program.
constexpr std::chrono::milliseconds longestWait{500};
constexpr uint32_t longestText = 64 * 1024; ///< In units of 4 bytes.
constexpr uint8_t eventType = 0x7F;

/// The fields of the window have one line, and a copied password often brings a line break.
std::string firstLine(std::string_view text)
{
    return std::string(text.substr(0, text.find_first_of("\r\n")));
}

} // namespace

void LinuxClipboard::Free::operator()(void* memory) const noexcept
{
    std::free(memory);
}

LinuxClipboard& LinuxClipboard::shared()
{
    static LinuxClipboard clipboard;
    return clipboard;
}

LinuxClipboard::~LinuxClipboard() noexcept
{
    close();
}

bool LinuxClipboard::open()
{
    if (connection_) return true;
    connection_ = xcb_connect(nullptr, nullptr);
    if (xcb_connection_has_error(connection_)) {
        close();
        return false;
    }
    constexpr std::array<std::string_view, atomCount> names{"CLIPBOARD", "UTF8_STRING", "TARGETS", "CRKWSHOUT_TEXT"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto cookie = xcb_intern_atom(connection_, 0, static_cast<uint16_t>(names[i].size()), names[i].data());
        const Reply<xcb_intern_atom_reply_t> reply(xcb_intern_atom_reply(connection_, cookie, nullptr));
        if (reply) atoms_[i] = reply->atom;
    }
    window_ = xcb_generate_id(connection_);
    const auto* screen = xcb_setup_roots_iterator(xcb_get_setup(connection_)).data;
    xcb_create_window(connection_, XCB_COPY_FROM_PARENT, window_, screen->root, 0, 0, 1, 1, 0,
        XCB_WINDOW_CLASS_INPUT_ONLY, XCB_COPY_FROM_PARENT, 0, nullptr);
    return true;
}

void LinuxClipboard::close() noexcept
{
    if (loop_) loop_->unregisterEventHandler(this);
    loop_ = nullptr;
    if (connection_) xcb_disconnect(connection_);
    connection_ = nullptr;
    own_.reset();
}

std::optional<std::string> LinuxClipboard::read()
{
    if (!open()) return std::nullopt;
    onEvent();
    if (own_) return firstLine(*own_);

    xcb_convert_selection(connection_, window_, atoms_[Clipboard], atoms_[Utf8], atoms_[Delivery], XCB_CURRENT_TIME);
    xcb_flush(connection_);
    const auto end = std::chrono::steady_clock::now() + longestWait;
    while (!xcb_connection_has_error(connection_)) {
        while (const Reply<xcb_generic_event_t> event{xcb_poll_for_event(connection_)}) {
            if ((event->response_type & eventType) != XCB_SELECTION_NOTIFY) {
                handle(*event);
                continue;
            }
            const auto property = reinterpret_cast<const xcb_selection_notify_event_t&>(*event).property;
            return property == XCB_ATOM_NONE ? std::nullopt : receive();
        }
        const auto left = std::chrono::ceil<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());
        if (left.count() <= 0) break;
        pollfd arrival{xcb_get_file_descriptor(connection_), POLLIN, 0};
        poll(&arrival, 1, static_cast<int>(left.count()));
    }
    return std::nullopt;
}

std::optional<std::string> LinuxClipboard::receive()
{
    const auto cookie = xcb_get_property(connection_, 1, window_, atoms_[Delivery], XCB_ATOM_ANY, 0, longestText);
    const Reply<xcb_get_property_reply_t> reply(xcb_get_property_reply(connection_, cookie, nullptr));
    // A very long text comes in parts, with another type. It is no use in these fields.
    if (!reply || reply->type != atoms_[Utf8]) return std::nullopt;
    const auto* text = static_cast<const char*>(xcb_get_property_value(reply.get()));
    return firstLine({text, static_cast<std::size_t>(xcb_get_property_value_length(reply.get()))});
}

bool LinuxClipboard::write(std::string text, const VSTGUI::SharedPointer<VSTGUI::IRunLoop>& loop)
{
    if (!loop || !open()) return false;
    if (!loop_) {
        if (!loop->registerEventHandler(xcb_get_file_descriptor(connection_), this)) return false;
        loop_ = loop;
    }
    onEvent();
    own_ = std::move(text);
    xcb_set_selection_owner(connection_, window_, atoms_[Clipboard], XCB_CURRENT_TIME);
    xcb_flush(connection_);
    return true;
}

void LinuxClipboard::onEvent()
{
    while (const Reply<xcb_generic_event_t> event{xcb_poll_for_event(connection_)}) handle(*event);
}

void LinuxClipboard::handle(const xcb_generic_event_t& event)
{
    const auto type = event.response_type & eventType;
    if (type == XCB_SELECTION_CLEAR) own_.reset();
    if (type == XCB_SELECTION_REQUEST) answer(reinterpret_cast<const xcb_selection_request_event_t&>(event));
}

void LinuxClipboard::answer(const xcb_selection_request_event_t& request)
{
    xcb_selection_notify_event_t notice{};
    notice.response_type = XCB_SELECTION_NOTIFY;
    notice.time = request.time;
    notice.requestor = request.requestor;
    notice.selection = request.selection;
    notice.target = request.target;
    notice.property = request.property == XCB_ATOM_NONE ? request.target : request.property;
    if (request.target == atoms_[Targets]) {
        const std::array offered{atoms_[Targets], atoms_[Utf8]};
        xcb_change_property(connection_, XCB_PROP_MODE_REPLACE, request.requestor, notice.property, XCB_ATOM_ATOM, 32,
            static_cast<uint32_t>(offered.size()), offered.data());
    } else if (own_ && request.target == atoms_[Utf8]) {
        xcb_change_property(connection_, XCB_PROP_MODE_REPLACE, request.requestor, notice.property, atoms_[Utf8], 8,
            static_cast<uint32_t>(own_->size()), own_->data());
    } else {
        notice.property = XCB_ATOM_NONE;
    }
    xcb_send_event(connection_, 0, request.requestor, 0, reinterpret_cast<const char*>(&notice));
    xcb_flush(connection_);
}

} // namespace crkwshout::plugin
