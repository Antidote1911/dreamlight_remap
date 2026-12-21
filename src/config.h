#pragma once
#include <string>
#include <vector>

inline constexpr int NOTHING = 0; // code « ne rien envoyer » : la touche est désactivée
inline constexpr const char *APP_NAME = "Dreamlight Remap";
std::string steamOption();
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

enum class Language { English, French };
Language loadLanguage();
bool saveLanguage(Language language);

struct Translator {
    Language language = loadLanguage();

    template<typename Char>
    const Char *operator()(const Char *english, const Char *french) const
    {
        return language == Language::French ? french : english;
    }
};

std::vector<Mapping> loadConfig();
void saveConfig(const std::vector<Mapping> &mappings);
void logLine(const std::string &msg);
