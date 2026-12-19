#pragma once

#include "pressed_keys.h"

#include <windows.h>
#include <set>

// Les hooks bas niveau sont exécutés sur le fil qui les installe. La fenêtre
// de réglage et le lanceur Steam y pompent chacun leurs propres messages.
class Remapper {
public:
    explicit Remapper(const std::vector<Mapping> &mappings);
    ~Remapper();
    Remapper(const Remapper &) = delete;
    Remapper &operator=(const Remapper &) = delete;

    bool start(DWORD targetPid = GetCurrentProcessId());
    void refreshFocus();

private:
    static LRESULT CALLBACK keyboard(int n, WPARAM message, LPARAM data);
    static LRESULT CALLBACK mouse(int n, WPARAM message, LPARAM data);
    bool route(int source, bool up);
    void release();

    static thread_local Remapper *current;
    HHOOK keyboardHook = nullptr, mouseHook = nullptr;
    DWORD pid = 0;
    bool focused = false;
    std::map<int, int> table;
    std::set<int> relevant;
    PressedKeys keys;
};
