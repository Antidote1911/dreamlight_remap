#include "check.h"
#include "input_codes.h"
#include "pressed_keys.h"

#ifdef _WIN32
int testWindows();
int testWindow();
#else
#include "window_focus.h"
#include <xcb/xcb.h>

// Uniquement sous Xvfb. Simuler des fenêtres portant toutes le même titre,
// sans ouvrir le jeu ni accéder au clavier de la session.
static int testX11()
{
    auto *c = xcb_connect(nullptr, nullptr);
    CHECK(!xcb_connection_has_error(c));
    auto *screen = xcb_setup_roots_iterator(xcb_get_setup(c)).data;
    auto window = [&](const std::string &name) {
        auto id = xcb_generate_id(c);
        xcb_create_window(c, XCB_COPY_FROM_PARENT, id, screen->root, 0, 0, 180, 90, 0,
                          XCB_WINDOW_CLASS_INPUT_OUTPUT, screen->root_visual, 0, nullptr);
        const auto cls = name + '\0' + name + '\0';
        const std::string title = "Disney Dreamlight Valley";
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, id, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 8, cls.size(), cls.data());
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, id, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, title.size(), title.data());
        xcb_map_window(c, id);
        return id;
    };
    auto focus = WindowFocus::create();
    CHECK(focus);
    auto select = [&](xcb_window_t id) {
        auto request = xcb_set_input_focus_checked(c, XCB_INPUT_FOCUS_PARENT, id, XCB_CURRENT_TIME);
        return xcb_request_check(c, request) == nullptr;
    };
    const auto game = window("steam_app_1401590");
    CHECK(select(game) && focus->focused());
    CHECK(select(window("firefox")) && !focus->focused());
    CHECK(select(game) && focus->focused());
    CHECK(select(window("discord")) && !focus->focused());
    CHECK(select(window("dreamlight-remap")) && !focus->focused() && focus->focused(WindowFocus::Settings));
    CHECK(select(XCB_NONE) && !focus->focused() && !focus->focused(WindowFocus::Settings));
    xcb_disconnect(c);
    return 0;
}

#endif

int main(int argc, char **argv)
{
#ifdef _WIN32
    if (argc > 1 && std::string(argv[1]) == "--window") return testWindow();
    CHECK(testWindows() == 0);
#else
    if (argc > 1 && std::string(argv[1]) == "--x11") return testX11();
    if (argc > 1 && std::string(argv[1]) == "--probe") {
        auto focus = WindowFocus::create();
        if (!focus) return 2;
        std::puts(focus->focused() ? "jeu" : "bureau");
        return 0;
    }

    CHECK(isGameWindow("steam_app_1401590", ""));
    CHECK(isGameWindow("DDV.exe", ""));
    CHECK(isGameWindow("Wine", "Disney Dreamlight Valley"));
    CHECK(!isGameWindow("firefox", "Disney Dreamlight Valley"));
    CHECK(!isGameWindow("discord", "Disney Dreamlight Valley"));
    CHECK(!isGameWindow("dreamlight-remap", "DREAMLIGHT REMAP"));
    CHECK(!isGameWindow("steam_app_14015901", ""));
    CHECK(!isGameWindow("", ""));
#endif

    PressedKeys keys;
    CHECK(keys.route(KEY_Q, 1, KEY_A) == KEY_A);
    CHECK(keys.pressed(KEY_Q));
    CHECK(keys.route(KEY_Q, 2, KEY_A) == KEY_A);
    CHECK(keys.cancelMappings() == std::vector<int>{KEY_A});
    CHECK(keys.route(KEY_Q, 2, KEY_Q) == NOTHING);
    CHECK(keys.route(KEY_Q, 1, KEY_Q) == NOTHING);
    CHECK(keys.route(KEY_Q, 0, KEY_Q) == NOTHING);
    CHECK(!keys.pressed(KEY_Q));
    CHECK(keys.route(KEY_Q, 1, KEY_Q) == KEY_Q);
    CHECK(keys.route(KEY_Q, 0, KEY_A) == KEY_Q);
    CHECK(keys.route(KEY_Q, 1, NOTHING) == NOTHING);
    CHECK(keys.cancelMappings().empty());
    CHECK(keys.route(KEY_Q, 0, KEY_Q) == NOTHING);
    CHECK(keys.route(BTN_SIDE, 1, KEY_A) == KEY_A);
    CHECK(keys.route(KEY_A, 1, KEY_A) == NOTHING);
    CHECK(keys.cancelMappings().empty());
    CHECK(keys.route(BTN_SIDE, 0, BTN_SIDE) == NOTHING);
    CHECK(keys.route(KEY_A, 0, KEY_A) == KEY_A);
    return 0;
}
