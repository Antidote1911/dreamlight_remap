#pragma once
#include <string>
#include <vector>

inline constexpr int NOTHING = 0; // code « ne rien envoyer » : la touche est désactivée
inline constexpr const char *APP_NAME = "Dreamlight Remap";
inline constexpr const char *STEAM_OPTION = "dreamlight-remap run %command%";
inline constexpr const char *UINPUT_PREFIX = "dreamlight-remap";

struct Mapping {
    std::string label;
    int from = -1;
    std::string fromName;
    int to = -1;
    std::string toName;
    bool complete() const { return from >= 0 && to >= 0; }
};

enum class Theme { Valley, Cove };
Theme loadTheme();
bool saveTheme(Theme theme);

std::string configDir();
std::vector<Mapping> loadConfig();
void saveConfig(const std::vector<Mapping> &mappings);
void logLine(const std::string &msg);
