#include "config.h"
#include "gui.h"
#include "launch.h"
#include "remapper.h"

#include <cstdio>
#include <filesystem>

namespace {

int runGame(int argc, wchar_t **argv)
{
    const Translator tr;
    if (!argc) {
        MessageBoxW(nullptr, tr(L"Usage: dreamlight-remap.exe run <game>",
                                L"Commande attendue : dreamlight-remap.exe run <jeu>"), L"Dreamlight Remap", MB_ICONERROR);
        return 2;
    }
    auto command = win32::commandLine(argc, argv);
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(argv[0], command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        const DWORD error = GetLastError();
        logLine(tr("Could not launch the game. Windows error ", "Impossible de lancer le jeu. Erreur Windows ")
                + std::to_string(error));
        const auto message = tr(L"Could not launch the game. Windows error ", L"Impossible de lancer le jeu. Erreur Windows ")
                             + std::to_wstring(error);
        MessageBoxW(nullptr, message.c_str(), L"Dreamlight Remap", MB_ICONERROR);
        return 1;
    }
    CloseHandle(process.hThread);

    // Seul le processus du jeu effectivement lancé peut activer les hooks.
    std::wstring image(32768, L'\0');
    DWORD length = image.size();
    const bool game = QueryFullProcessImageNameW(process.hProcess, 0, image.data(), &length)
                      && win32::isGame(std::wstring_view(image.data(), length));
    const auto mappings = loadConfig();
    if (game && !mappings.empty()) {
        Remapper remapper(mappings);
        if (remapper.start(process.dwProcessId)) {
            logLine(tr("Remapping enabled while ddv.exe is in focus", "Remappage actif pour ddv.exe au premier plan"));
            for (;;) {
                DWORD result = MsgWaitForMultipleObjectsEx(1, &process.hProcess, 20, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                if (result == WAIT_OBJECT_0 || result == WAIT_FAILED) break;
                MSG msg;
                while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
                remapper.refreshFocus();
            }
        } else {
            logLine(tr("Could not enable keyboard or mouse remapping", "Impossible d’activer le remappage clavier/souris"));
        }
    } else {
        logLine(game ? tr("No mappings configured", "Aucune touche configurée")
                     : tr("Executable is not ddv.exe, remapping disabled", "Exécutable différent de ddv.exe, remappage désactivé"));
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD result = 1;
    GetExitCodeProcess(process.hProcess, &result);
    CloseHandle(process.hProcess);
    return static_cast<int>(result);
}

} // namespace

int wmain(int argc, wchar_t **argv)
{
    if (argc == 2 && std::wstring_view(argv[1]) == L"--version") {
        std::printf("%s %s\n", APP_NAME, DREAMLIGHT_VERSION);
        return 0;
    }
    if (argc > 1 && std::wstring_view(argv[1]) == L"run") return runGame(argc - 2, argv + 2);

    GuiOptions opt;
    for (int i = 1; i + 1 < argc; ++i) {
        std::wstring_view arg = argv[i];
        if (arg == L"--screenshot") opt.screenshot = argv[++i];
        else if (arg == L"--screen") opt.screen = std::filesystem::path(argv[++i]).string();
    }
    return runGui(opt);
}
