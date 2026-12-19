#pragma once

#include <windows.h>
#include <optional>

namespace win32 {

// Le bit étendu distingue notamment les flèches du pavé numérique.
int keyCode(unsigned scan, bool extended, unsigned vk);
unsigned scanCode(int code);
int mouseCode(UINT message, WORD button);
std::optional<INPUT> makeInput(int code, bool up);

} // namespace win32
