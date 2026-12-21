#include "check.h"
#include "config.h"
#include "input_codes.h"
#include "ui/window.hpp"
#include "win32/input.h"
#include "win32/launch.h"

#include <algorithm>
#include <filesystem>
#include <shellapi.h>

int testWindows()
{
    using namespace win32;
    CHECK(isGame(L"C:\\Program Files\\Disney Dreamlight Valley\\DDV.exe"));
    CHECK(!isGame(L"myddv.exe"));
    CHECK(!isGame(L"ddv.exe.bak"));
    CHECK(!isGame(L"firefox.exe"));
    CHECK(steamOption().starts_with('"') && steamOption().ends_with("\" run %command%"));

    // Le lanceur Steam doit préserver les arguments, même vides ou terminés par '\'.
    wchar_t game[] = L"C:\\Jeux préférés\\ddv.exe";
    wchar_t dir[] = L"C:\\un dossier\\";
    wchar_t option[] = L"nom=\"démo\"";
    wchar_t empty[] = L"";
    wchar_t *args[] = {game, dir, option, empty};
    int count = 0;
    auto parsed = CommandLineToArgvW(commandLine(4, args).c_str(), &count);
    CHECK(parsed && count == 4);
    for (int i = 0; i < count; ++i) CHECK(std::wstring_view(parsed[i]) == args[i]);
    LocalFree(parsed);

    CHECK(keyCode(0x1c, false, VK_RETURN) == KEY_ENTER);
    CHECK(keyCode(0x1c, true, VK_RETURN) == KEY_KPENTER);
    CHECK(keyCode(0x48, false, VK_NUMPAD8) == KEY_KP8);
    CHECK(keyCode(0x48, true, VK_UP) == KEY_UP);
    CHECK(keyCode(0x1d, true, VK_RCONTROL) == KEY_RIGHTCTRL);
    CHECK(keyCode(0x45, false, VK_PAUSE) == KEY_PAUSE);
    CHECK(keyCode(0x45, true, VK_NUMLOCK) == KEY_NUMLOCK);
    CHECK(keyCode(0x7f, false, 0) == -1);
    CHECK(!makeInput(NOTHING, false) && !makeInput(-1, false));
    for (int code : {KEY_E, KEY_RIGHTCTRL, KEY_LEFT, KEY_KPENTER, KEY_F24, KEY_PAUSE}) {
        auto down = makeInput(code, false), up = makeInput(code, true);
        CHECK(down && up && down->type == INPUT_KEYBOARD);
        CHECK(!(down->ki.dwFlags & KEYEVENTF_KEYUP));
        CHECK(up->ki.dwFlags == (down->ki.dwFlags | KEYEVENTF_KEYUP));
        CHECK(keyCode(down->ki.wScan, down->ki.dwFlags & KEYEVENTF_EXTENDEDKEY, down->ki.wVk) == code);
    }
    CHECK(mouseCode(WM_MOUSEMOVE, 0) == -1);
    CHECK(mouseCode(WM_XBUTTONDOWN, XBUTTON1) == BTN_SIDE);
    CHECK(mouseCode(WM_XBUTTONUP, XBUTTON2) == BTN_EXTRA);
    auto side = makeInput(BTN_SIDE, true);
    CHECK(side && side->type == INPUT_MOUSE && side->mi.dwFlags == MOUSEEVENTF_XUP && side->mi.mouseData == XBUTTON1);
    CHECK(makeInput(BTN_LEFT, false)->mi.dwFlags == MOUSEEVENTF_LEFTDOWN);

    // Profil isolé, avec espaces et caractères hors de la page de codes ANSI.
    namespace fs = std::filesystem;
    const auto temp = fs::temp_directory_path() / (L"Dreamlight été 星 " + std::to_wstring(GetCurrentProcessId()));
    CHECK(fs::create_directory(temp));
    CHECK(_wputenv_s(L"APPDATA", temp.c_str()) == 0);
    CHECK(_wputenv_s(L"DREAMLIGHT_REMAP_CONFIG", L"") == 0);
    CHECK(loadLanguage() == Language::English);
    CHECK(saveLanguage(Language::French) && loadLanguage() == Language::French);
    CHECK(saveLanguage(Language::English) && loadLanguage() == Language::English);
    CHECK(saveTheme(Theme::Cove) && loadTheme() == Theme::Cove);
    CHECK(saveTheme(Theme::Valley) && loadTheme() == Theme::Valley);
    saveConfig({{"Pêcher", BTN_SIDE, "Souris arrière", KEY_E, "E"}});
    auto mappings = loadConfig();
    CHECK(mappings.size() == 1 && mappings[0].from == BTN_SIDE && mappings[0].to == KEY_E && mappings[0].label == "Pêcher");
    saveConfig({});
    CHECK(loadConfig().empty());
    CHECK(fs::exists(temp / "dreamlight-remap" / "config.json"));
    fs::remove_all(temp);
    return 0;
}

// Lancer via « run » et envoyer les messages directement à notre fenêtre de
// test, sans déclencher de frappe ni de clic dans les autres applications.
int testWindow()
{
    Window window;
    CHECK(window.open(320, 180, "Dreamlight Remap window test"));
    HWND hwnd = FindWindowW(L"dreamlight-remap", L"Dreamlight Remap window test");
    CHECK(hwnd && GetWindowThreadProcessId(hwnd, nullptr) == GetCurrentThreadId());
    window.setDragArea(0, 0, 280, 40);
    POINT point{20, 10};
    CHECK(ClientToScreen(hwnd, &point));
    CHECK(SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(point.x, point.y)) == HTCAPTION);
    CHECK(PostMessageW(hwnd, WM_KEYDOWN, VK_RETURN, MAKELPARAM(1, 0x11c)));
    CHECK(PostMessageW(hwnd, WM_XBUTTONDOWN, MAKEWPARAM(0, XBUTTON2), MAKELPARAM(42, 84)));
    CHECK(PostMessageW(hwnd, WM_CLOSE, 0, 0));
    std::vector<WinEvent> events;
    CHECK(window.poll(events));
    CHECK(std::any_of(events.begin(), events.end(), [](const auto &event) {
        return event.type == WinEvent::Key && event.value == KEY_KPENTER;
    }));
    CHECK(std::any_of(events.begin(), events.end(), [](const auto &event) {
        return event.type == WinEvent::MouseDown && event.value == BTN_EXTRA && event.x == 42 && event.y == 84;
    }));
    CHECK(std::any_of(events.begin(), events.end(), [](const auto &event) { return event.type == WinEvent::Close; }));
    return 0;
}
