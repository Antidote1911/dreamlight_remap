#pragma once

#include <string>
#include <string_view>

namespace win32 {

// CreateProcessW attend une seule ligne. Devant un guillemet (y compris
// celui de fin), doubler les barres obliques inverses de l'argument.
inline std::wstring commandLine(int argc, wchar_t **argv)
{
    std::wstring line;
    for (int i = 0; i < argc; ++i) {
        if (i) line += L' ';
        line += L'"';
        size_t slashes = 0;
        for (wchar_t c : std::wstring_view(argv[i])) {
            if (c == L'\\') {
                ++slashes;
                continue;
            }
            line.append(c == L'"' ? 2 * slashes + 1 : slashes, L'\\');
            slashes = 0;
            line += c;
        }
        line.append(2 * slashes, L'\\');
        line += L'"';
    }
    return line;
}

inline bool isGame(std::wstring_view path)
{
    const auto name = path.substr(path.find_last_of(L"\\/") + 1);
    return name.size() == 7 && _wcsnicmp(name.data(), L"ddv.exe", name.size()) == 0;
}

} // namespace win32
