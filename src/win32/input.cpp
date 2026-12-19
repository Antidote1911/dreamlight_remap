#include "input.h"
#include "input_codes.h"

namespace win32 {
namespace {

struct Scan {
    unsigned scan;
    int code;
};
constexpr Scan extendedKeys[] = {
    {0x1c, KEY_KPENTER}, {0x1d, KEY_RIGHTCTRL}, {0x20, KEY_MUTE},
    {0x2e, KEY_VOLUMEDOWN}, {0x30, KEY_VOLUMEUP}, {0x35, KEY_KPSLASH},
    {0x37, KEY_SYSRQ}, {0x38, KEY_RIGHTALT}, {0x47, KEY_HOME}, {0x48, KEY_UP},
    {0x49, KEY_PAGEUP}, {0x4b, KEY_LEFT}, {0x4d, KEY_RIGHT}, {0x4f, KEY_END},
    {0x50, KEY_DOWN}, {0x51, KEY_PAGEDOWN}, {0x52, KEY_INSERT}, {0x53, KEY_DELETE},
    {0x5b, KEY_LEFTMETA}, {0x5c, KEY_RIGHTMETA}, {0x5d, KEY_COMPOSE}
};

// Le début du jeu de codes AT (set 1) coïncide avec evdev.
bool standard(unsigned scan)
{
    return (scan >= KEY_ESC && scan <= KEY_KPDOT) || (scan >= KEY_102ND && scan <= KEY_F12);
}

} // namespace

int keyCode(unsigned scan, bool extended, unsigned vk)
{
    if (vk == VK_PAUSE) return KEY_PAUSE;
    if (vk == VK_NUMLOCK) return KEY_NUMLOCK;
    if (vk == VK_SNAPSHOT) return KEY_SYSRQ;
    if (vk >= VK_F13 && vk <= VK_F24) return KEY_F13 + vk - VK_F13;
    if (!extended) return standard(scan) ? int(scan) : -1;
    for (auto key : extendedKeys)
        if (key.scan == scan) return key.code;
    return -1;
}

unsigned scanCode(int code)
{
    if (standard(code)) return code;
    for (auto key : extendedKeys)
        if (key.code == code) return 0xe000 | key.scan;
    return 0;
}

int mouseCode(UINT message, WORD button)
{
    switch (message) {
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: return BTN_LEFT;
    case WM_RBUTTONDOWN: case WM_RBUTTONUP: return BTN_RIGHT;
    case WM_MBUTTONDOWN: case WM_MBUTTONUP: return BTN_MIDDLE;
    case WM_XBUTTONDOWN: case WM_XBUTTONUP:
        if (button == XBUTTON1) return BTN_SIDE;
        if (button == XBUTTON2) return BTN_EXTRA;
    }
    return -1;
}

std::optional<INPUT> makeInput(int code, bool up)
{
    INPUT event{};
    if (code >= BTN_LEFT && code <= BTN_EXTRA) {
        event.type = INPUT_MOUSE;
        switch (code) {
        case BTN_LEFT: event.mi.dwFlags = up ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN; break;
        case BTN_RIGHT: event.mi.dwFlags = up ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN; break;
        case BTN_MIDDLE: event.mi.dwFlags = up ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_MIDDLEDOWN; break;
        default:
            event.mi.dwFlags = up ? MOUSEEVENTF_XUP : MOUSEEVENTF_XDOWN;
            event.mi.mouseData = code == BTN_SIDE ? XBUTTON1 : XBUTTON2;
        }
    } else {
        event.type = INPUT_KEYBOARD;
        event.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
        if (code == KEY_PAUSE) event.ki.wVk = VK_PAUSE;
        else if (code >= KEY_F13 && code <= KEY_F24) event.ki.wVk = VK_F13 + code - KEY_F13;
        else {
            const unsigned scan = scanCode(code);
            if (!scan) return std::nullopt;
            event.ki.wScan = scan & 0xff;
            event.ki.dwFlags |= KEYEVENTF_SCANCODE;
            if (scan > 0xff || code == KEY_NUMLOCK) event.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
        }
    }
    return event;
}

} // namespace win32
