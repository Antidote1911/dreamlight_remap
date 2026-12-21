#include "window_focus.h"
#include "config.h"
#include "toplevel-client.h"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <map>
#include <poll.h>
#include <string>
#include <wayland-client.h>
#include <xcb/xcb.h>
#include <xcb/xcbext.h>

bool isGameWindow(std::string_view appId, std::string_view title)
{
    std::string id(appId);
    for (char &c : id)
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    // Proton peut remplacer la classe Wine par l'identifiant Steam.
    if (id == "steam_app_1401590" || id == "ddv.exe" || id == "ddv" || id == "disney dreamlight valley")
        return true;
    // Un onglet de navigateur ou une conversation peut aussi porter le nom du jeu.
    return (id == "wine" || id == "unitywndclass") && title == "Disney Dreamlight Valley";
}

namespace {

bool matches(WindowFocus::Target target, std::string_view appId, std::string_view title)
{
    if (target == WindowFocus::Settings) return appId == "dreamlight-remap";
    return isGameWindow(appId, title);
}

using Manager = zwlr_foreign_toplevel_manager_v1;
using Handle = zwlr_foreign_toplevel_handle_v1;

class WaylandFocus final : public WindowFocus {
    struct Window {
        std::string app, title;
        bool active = false;
    };
    wl_display *display = nullptr;
    Manager *manager = nullptr;
    std::map<Handle *, Window> windows;

    static void toplevel(void *data, Manager *, Handle *handle)
    {
        static const zwlr_foreign_toplevel_handle_v1_listener listener = {
            .title = [](void *p, Handle *h, const char *s) { self(p).windows[h].title = s; },
            .app_id = [](void *p, Handle *h, const char *s) { self(p).windows[h].app = s; },
            .output_enter = [](void *, Handle *, wl_output *) {},
            .output_leave = [](void *, Handle *, wl_output *) {},
            .state = [](void *p, Handle *h, wl_array *states) {
                bool active = false;
                const auto *s = static_cast<const uint32_t *>(states->data);
                for (size_t i = 0; i < states->size / sizeof(*s); ++i)
                    if (s[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED) active = true;
                self(p).windows[h].active = active;
            },
            .done = [](void *, Handle *) {},
            .closed = [](void *p, Handle *h) {
                self(p).windows.erase(h);
                zwlr_foreign_toplevel_handle_v1_destroy(h);
            },
            .parent = [](void *, Handle *, Handle *) {},
        };
        self(data).windows.emplace(handle, Window{});
        zwlr_foreign_toplevel_handle_v1_add_listener(handle, &listener, data);
    }

    static WaylandFocus &self(void *data) { return *static_cast<WaylandFocus *>(data); }

public:
    bool open()
    {
        display = wl_display_connect(nullptr);
        if (!display) return false;
        static const wl_registry_listener registryListener = {
            .global = [](void *p, wl_registry *registry, uint32_t name, const char *iface, uint32_t) {
                const auto &protocol = zwlr_foreign_toplevel_manager_v1_interface;
                if (std::strcmp(iface, protocol.name) || self(p).manager) return;
                self(p).manager = static_cast<Manager *>(wl_registry_bind(registry, name, &protocol, 1));
                static const zwlr_foreign_toplevel_manager_v1_listener listener = {
                    .toplevel = toplevel,
                    .finished = [](void *ptr, Manager *m) {
                        zwlr_foreign_toplevel_manager_v1_destroy(m);
                        self(ptr).manager = nullptr;
                    },
                };
                zwlr_foreign_toplevel_manager_v1_add_listener(self(p).manager, &listener, p);
            },
            .global_remove = [](void *, wl_registry *, uint32_t) {},
        };
        wl_registry *registry = wl_display_get_registry(display);
        wl_registry_add_listener(registry, &registryListener, this);
        const bool ok = wl_display_roundtrip(display) >= 0;
        wl_registry_destroy(registry);
        return ok && manager && wl_display_roundtrip(display) >= 0;
    }

    ~WaylandFocus() override
    {
        for (auto &[h, window] : windows) zwlr_foreign_toplevel_handle_v1_destroy(h);
        if (manager) zwlr_foreign_toplevel_manager_v1_destroy(manager);
        if (display) wl_display_disconnect(display);
    }

    bool focused(Target target) override
    {
        // Ne pas attendre le compositeur pendant la capture du clavier.
        pollfd fd{wl_display_get_fd(display), POLLIN, 0};
        int ready;
        while (manager && (ready = poll(&fd, 1, 0)) > 0) {
            if (fd.revents != POLLIN || wl_display_dispatch(display) < 0) return false;
        }
        if (!manager || ready < 0 || wl_display_get_error(display)) return false;
        wl_display_flush(display);
        bool found = false;
        for (const auto &[h, w] : windows) {
            if (!w.active) continue;
            if (found || !matches(target, w.app, w.title)) return false;
            found = true;
        }
        return found;
    }
};

class XFocus final : public WindowFocus {
    xcb_connection_t *conn = xcb_connect(nullptr, nullptr);
    using Clock = std::chrono::steady_clock;
    Clock::time_point deadline;

    // Un serveur X occupé ne doit pas geler le clavier capturé par EVIOCGRAB.
    template<class T>
    std::unique_ptr<T, decltype(&std::free)> reply(unsigned sequence)
    {
        void *data = nullptr;
        xcb_flush(conn);
        pollfd fd{xcb_get_file_descriptor(conn), POLLIN, 0};
        while (!xcb_poll_for_reply(conn, sequence, &data, nullptr)) {
            auto ms = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now()).count();
            if (ms <= 0 || poll(&fd, 1, ms) <= 0 || fd.revents != POLLIN) {
                xcb_discard_reply(conn, sequence);
                break;
            }
        }
        return {static_cast<T *>(data), &std::free};
    }

    std::string property(xcb_window_t w, xcb_atom_t atom)
    {
        auto cookie = xcb_get_property(conn, false, w, atom, XCB_GET_PROPERTY_TYPE_ANY, 0, 256);
        auto value = reply<xcb_get_property_reply_t>(cookie.sequence);
        if (!value) return {};
        return {static_cast<char *>(xcb_get_property_value(value.get())), size_t(xcb_get_property_value_length(value.get()))};
    }

public:
    ~XFocus() override { xcb_disconnect(conn); }
    bool available() const { return !xcb_connection_has_error(conn); }
    bool focused(Target target) override
    {
        // XWayland peut conserver la dernière fenêtre _NET_ACTIVE_WINDOW alors
        // que le clavier est déjà passé à une application Wayland native.
        deadline = Clock::now() + std::chrono::milliseconds(20);
        auto focus = reply<xcb_get_input_focus_reply_t>(xcb_get_input_focus(conn).sequence);
        if (!focus) return false;
        xcb_window_t w = focus->focus;
        for (int depth = 0; w > XCB_INPUT_FOCUS_POINTER_ROOT && depth < 16; ++depth) {
            const std::string cls = property(w, XCB_ATOM_WM_CLASS);
            if (!cls.empty()) {
                const std::string instance(cls.c_str());
                const std::string name = instance.size() + 1 < cls.size() ? cls.c_str() + instance.size() + 1 : "";
                if (matches(target, name, {}) || matches(target, instance, {})) return true;
                return matches(target, name, property(w, XCB_ATOM_WM_NAME));
            }
            auto tree = reply<xcb_query_tree_reply_t>(xcb_query_tree(conn, w).sequence);
            if (!tree) return false;
            w = tree->parent == tree->root ? XCB_NONE : tree->parent;
        }
        return false;
    }
};

} // namespace

std::unique_ptr<WindowFocus> WindowFocus::create()
{
    const Translator tr;
    if (std::getenv("WAYLAND_DISPLAY")) {
        auto focus = std::make_unique<WaylandFocus>();
        if (focus->open()) {
            logLine(tr("Tracking the game window on Wayland", "Suivi de la fenêtre du jeu sous Wayland"));
            return focus;
        }
    }
    auto focus = std::make_unique<XFocus>();
    if (focus->available()) {
        logLine(tr("Tracking keyboard focus on X11 / XWayland", "Suivi du focus clavier sous X11 / XWayland"));
        return focus;
    }
    logLine(tr("Unknown focus, remapping disabled", "Focus inconnu, remappage désactivé"));
    return nullptr;
}
