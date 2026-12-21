// Dreamlight Remap - remappage de touches pour Disney Dreamlight Valley (Steam, Linux).
//
//   dreamlight-remap              ouvre la fenêtre de réglage
//   dreamlight-remap run CMD...   remappe uniquement quand le jeu a le focus
//                                 (option de lancement Steam : dreamlight-remap run %command%)

#include "config.h"
#include "window_focus.h"
#include "gui.h"
#include "remapper.h"

#include <csignal>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

static volatile pid_t g_child = -1;

static void forwardSignal(int sig)
{
    if (g_child > 0)
        kill(g_child, sig);
}

static int runGame(int argc, char **argv)
{
    const Translator tr;
    if (argc < 1) {
        std::fputs(tr("Usage: dreamlight-remap run <game command>\n",
                      "Usage : dreamlight-remap run <commande du jeu>\n"), stderr);
        return 2;
    }
    const std::vector<Mapping> mappings = loadConfig();

    logLine(tr("Launching game, mappings configured: ", "Lancement du jeu, touches configurées : ")
            + std::to_string(mappings.size()));

    pid_t pid = fork();
    if (pid < 0) {
        std::perror("fork");
        return 1;
    }
    if (pid == 0) {
        execvp(argv[0], argv);
        std::fprintf(stderr, tr("dreamlight-remap: could not launch %s: %s\n",
                                "dreamlight-remap : impossible de lancer %s : %s\n"), argv[0], std::strerror(errno));
        _exit(127);
    }
    g_child = pid;
    struct sigaction sa{};
    sa.sa_handler = forwardSignal;
    for (int sig : {SIGTERM, SIGINT, SIGHUP})
        sigaction(sig, &sa, nullptr);

    int status = 0;
    bool exited = false;
    auto childRunning = [&] {
        if (exited)
            return false;
        pid_t r = waitpid(pid, &status, WNOHANG);
        exited = (r == pid) || (r < 0 && errno != EINTR);
        return !exited;
    };
    if (!mappings.empty()) {
        auto focus = WindowFocus::create();
        Remapper remapper(mappings);
        if (focus && remapper.start())
            remapper.loop(childRunning, [&] { return focus->focused(); });
    }
    while (!exited) {
        if (waitpid(pid, &status, 0) == pid || errno != EINTR)
            exited = true;
    }
    logLine(tr("Game closed, keyboard and mouse restored", "Jeu fermé, clavier et souris rendus à la normale"));

    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--version") == 0) {
        std::printf("%s %s\n", APP_NAME, DREAMLIGHT_VERSION);
        return 0;
    }

    // Ancienne option Steam, uniquement via le lien de compatibilité.
    const char *name = std::strrchr(argv[0], '/');
    if (std::strcmp(name ? name + 1 : argv[0], "remap-jeu") == 0) {
        if (argc < 2 || std::strcmp(argv[1], "Dreamlight") != 0) {
            const Translator tr;
            std::fputs(tr("Usage: remap-jeu \"Dreamlight\" <game command>\n",
                          "Usage : remap-jeu \"Dreamlight\" <commande du jeu>\n"), stderr);
            return 2;
        }
        return runGame(argc - 2, argv + 2);
    }
    if (argc > 1 && std::strcmp(argv[1], "run") == 0)
        return runGame(argc - 2, argv + 2);

    GuiOptions opt;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--screenshot" && i + 1 < argc) opt.screenshot = argv[++i];
        else if (a == "--screen" && i + 1 < argc) opt.screen = argv[++i];
    }
    return runGui(opt);
}
