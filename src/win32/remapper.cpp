#include "remapper.h"
#include "input.h"
#include "input_codes.h"

thread_local Remapper *Remapper::current = nullptr;

namespace {

bool send(int code, bool up)
{
    auto event = win32::makeInput(code, up);
    return event && SendInput(1, &*event, sizeof(INPUT)) == 1;
}

} // namespace

Remapper::Remapper(const std::vector<Mapping> &mappings)
{
    for (const Mapping &m : mappings) {
        if (!win32::makeInput(m.from, false) || (m.to != NOTHING && !win32::makeInput(m.to, false))) continue;
        table[m.from] = m.to;
        relevant.insert(m.from);
        if (m.to != NOTHING) relevant.insert(m.to);
    }
}

bool Remapper::start(DWORD targetPid)
{
    if (current || table.empty() || !targetPid) return false;
    pid = targetPid;
    current = this;
    HMODULE module = GetModuleHandleW(nullptr);
    keyboardHook = SetWindowsHookExW(WH_KEYBOARD_LL, keyboard, module, 0);
    mouseHook = SetWindowsHookExW(WH_MOUSE_LL, mouse, module, 0);
    if (!keyboardHook || !mouseHook) {
        if (keyboardHook) UnhookWindowsHookEx(keyboardHook);
        if (mouseHook) UnhookWindowsHookEx(mouseHook);
        current = nullptr;
        return false;
    }
    refreshFocus();
    return true;
}

Remapper::~Remapper()
{
    if (current != this) return;
    UnhookWindowsHookEx(keyboardHook);
    UnhookWindowsHookEx(mouseHook);
    current = nullptr;
    release();
}

void Remapper::release()
{
    for (int code : keys.cancelMappings()) send(code, true);
}

void Remapper::refreshFocus()
{
    DWORD foreground = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foreground);
    const bool active = foreground == pid;
    if (focused && !active) release();
    focused = active;
}

bool Remapper::route(int source, bool up)
{
    if (!relevant.contains(source)) return false;
    refreshFocus();
    const auto it = table.find(source);
    const int target = focused && it != table.end() ? it->second : source;
    const bool repeat = !up && keys.pressed(source);
    const int code = keys.route(source, up ? 0 : repeat ? 2 : 1, target);
    if (code == source) return false;
    if (code == NOTHING || (repeat && code >= BTN_LEFT)) return true;
    if (send(code, up) || up || repeat) return true;

    // Si Windows refuse l'envoi, laisser passer l'appui et son relâchement.
    keys.route(source, 0, source);
    keys.route(source, 1, source);
    return false;
}

LRESULT CALLBACK Remapper::keyboard(int n, WPARAM message, LPARAM data)
{
    if (n == HC_ACTION && current) {
        const auto &key = *reinterpret_cast<const KBDLLHOOKSTRUCT *>(data);
        if (!(key.flags & LLKHF_INJECTED) &&
            current->route(win32::keyCode(key.scanCode, key.flags & LLKHF_EXTENDED, key.vkCode), key.flags & LLKHF_UP))
            return 1;
    }
    return CallNextHookEx(nullptr, n, message, data);
}

LRESULT CALLBACK Remapper::mouse(int n, WPARAM message, LPARAM data)
{
    if (n == HC_ACTION && current) {
        const auto &event = *reinterpret_cast<const MSLLHOOKSTRUCT *>(data);
        const bool up = message == WM_LBUTTONUP || message == WM_RBUTTONUP ||
                        message == WM_MBUTTONUP || message == WM_XBUTTONUP;
        if (!(event.flags & LLMHF_INJECTED) && current->route(win32::mouseCode(message, HIWORD(event.mouseData)), up))
            return 1;
    }
    return CallNextHookEx(nullptr, n, message, data);
}
