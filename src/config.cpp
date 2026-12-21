#include "config.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

#ifdef _WIN32
static fs::path configDir()
{
    const wchar_t *base = _wgetenv(L"APPDATA");
    return fs::path(base && *base ? base : L".") / L"dreamlight-remap";
}

static fs::path configPath()
{
    const wchar_t *path = _wgetenv(L"DREAMLIGHT_REMAP_CONFIG");
    return path && *path ? fs::path(path) : configDir() / "config.json";
}

static fs::path logPath() { return configDir() / "dreamlight-remap.log"; }

std::string steamOption()
{
    std::wstring path(32768, L'\0');
    DWORD length = GetModuleFileNameW(nullptr, path.data(), path.size());
    if (!length || length >= path.size()) return {};
    path.resize(length);
    const auto utf8 = fs::path(path).u8string();
    return "\"" + std::string(utf8.begin(), utf8.end()) + "\" run %command%";
}
#else

static std::string envOr(const char *name, const std::string &fallback)
{
    const char *v = std::getenv(name);
    return v && *v ? v : fallback;
}

static std::string home() { return envOr("HOME", "."); }

static fs::path configDir() { return envOr("XDG_CONFIG_HOME", home() + "/.config") + "/dreamlight-remap"; }

static fs::path configPath() { return envOr("DREAMLIGHT_REMAP_CONFIG", (configDir() / "config.json").string()); }

static std::string logPath() { return envOr("XDG_STATE_HOME", home() + "/.local/state") + "/dreamlight-remap.log"; }

std::string steamOption()
{
    const auto image = envOr("DREAMLIGHT_REMAP_APPIMAGE", "");
    if (image.empty()) return "dreamlight-remap run %command%";

    // Steam interprète l'option de lancement avec le shell.
    std::string command = "\"";
    for (char c : image) {
        if (c == '"' || c == '\\' || c == '$' || c == '`') command += '\\';
        command += c;
    }
    return command + "\" run %command%";
}
#endif

// --------------------------------------------------------------------------- mini JSON
// Juste ce qu'il faut pour {"mappings": [{"label": "...", "from": 42, ...}, ...]}.

namespace {

struct Reader {
    const std::string &s;
    size_t i = 0;
    bool ok = true;

    void ws()
    {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i;
    }
    bool eat(char c)
    {
        ws();
        if (i < s.size() && s[i] == c) {
            ++i;
            return true;
        }
        return false;
    }
    static void utf8(std::string &out, unsigned cp)
    {
        if (cp < 0x80) out += char(cp);
        else if (cp < 0x800) out += {char(0xC0 | cp >> 6), char(0x80 | (cp & 0x3F))};
        else if (cp < 0x10000) out += {char(0xE0 | cp >> 12), char(0x80 | ((cp >> 6) & 0x3F)), char(0x80 | (cp & 0x3F))};
        else out += {char(0xF0 | cp >> 18), char(0x80 | ((cp >> 12) & 0x3F)), char(0x80 | ((cp >> 6) & 0x3F)), char(0x80 | (cp & 0x3F))};
    }
    std::string str()
    {
        std::string out;
        if (!eat('"')) {
            ok = false;
            return out;
        }
        while (i < s.size() && s[i] != '"') {
            char c = s[i++];
            if (c != '\\') {
                out += c;
                continue;
            }
            if (i >= s.size()) break;
            char e = s[i++];
            switch (e) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'u': {
                unsigned cp = std::strtoul(s.substr(i, 4).c_str(), nullptr, 16);
                i += 4;
                if (cp >= 0xD800 && cp < 0xDC00 && s.compare(i, 2, "\\u") == 0) {
                    unsigned lo = std::strtoul(s.substr(i + 2, 4).c_str(), nullptr, 16);
                    i += 6;
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                }
                utf8(out, cp);
                break;
            }
            default: out += e;
            }
        }
        if (i < s.size()) ++i;
        else ok = false;
        return out;
    }
    // Saute une valeur quelconque ; renvoie le texte d'un nombre / littéral.
    std::string skip()
    {
        ws();
        if (i >= s.size()) {
            ok = false;
            return {};
        }
        if (s[i] == '"') return str();
        if (s[i] == '{' || s[i] == '[') {
            char open = s[i], close = open == '{' ? '}' : ']';
            ++i;
            if (eat(close)) return {};
            do {
                if (open == '{') {
                    str();
                    if (!eat(':')) ok = false;
                }
                skip();
            } while (ok && eat(','));
            if (!eat(close)) ok = false;
            return {};
        }
        size_t start = i;
        while (i < s.size() && std::string(",}] \n\r\t").find(s[i]) == std::string::npos) ++i;
        return s.substr(start, i - start);
    }
};

std::string quote(const std::string &v)
{
    std::string out = "\"";
    for (unsigned char c : v) {
        if (c == '"' || c == '\\') out += '\\', out += char(c);
        else if (c == '\n') out += "\\n";
        else if (c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        } else out += char(c);
    }
    return out + "\"";
}

} // namespace

std::vector<Mapping> loadConfig()
{
    std::vector<Mapping> out;
    std::ifstream f(configPath());
    if (!f) return out;
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string text = ss.str();
    Reader r{text};
    if (!r.eat('{')) return out;
    if (r.eat('}')) return out;
    do {
        const std::string key = r.str();
        if (!r.eat(':')) return out;
        if (key != "mappings") {
            r.skip();
            continue;
        }
        if (!r.eat('[')) return out;
        if (r.eat(']')) continue;
        do {
            if (!r.eat('{')) return out;
            Mapping m;
            bool hasFrom = false, hasTo = false;
            if (!r.eat('}')) {
                do {
                    const std::string k = r.str();
                    if (!r.eat(':')) return out;
                    const std::string v = r.skip();
                    if (k == "label") m.label = v;
                    else if (k == "from_name") m.fromName = v;
                    else if (k == "to_name") m.toName = v;
                    else if (k == "from") m.from = std::atoi(v.c_str()), hasFrom = true;
                    else if (k == "to") m.to = std::atoi(v.c_str()), hasTo = true;
                } while (r.ok && r.eat(','));
                if (!r.eat('}')) return out;
            }
            if (hasFrom && hasTo) out.push_back(m);
        } while (r.ok && r.eat(','));
        if (!r.eat(']')) return out;
    } while (r.ok && r.eat(','));
    return out;
}

// Écriture atomique : un fichier à moitié écrit ne doit jamais remplacer les réglages.
static bool writeSettings(const fs::path &path, const std::string &contents)
{
    std::error_code ec;
    if (path.has_parent_path()) fs::create_directories(path.parent_path(), ec);
    if (ec) return false;
    fs::path tmp = path;
    tmp += ".tmp";
    std::ofstream f(tmp, std::ios::trunc);
    f << contents;
    f.close();
    if (!f) return false;
    fs::rename(tmp, path, ec);
    return !ec;
}

// Le thème appartient à l'interface, indépendamment du profil de touches.
Theme loadTheme()
{
    std::ifstream file(configDir() / "theme");
    std::string value;
    file >> value;
    return value == "baie" ? Theme::Cove : Theme::Valley;
}

bool saveTheme(Theme theme)
{
    return writeSettings(configDir() / "theme", theme == Theme::Cove ? "baie\n" : "vallee\n");
}

Language loadLanguage()
{
    std::ifstream file(configDir() / "language");
    std::string value;
    file >> value;
    return value == "fr" ? Language::French : Language::English;
}

bool saveLanguage(Language language)
{
    return writeSettings(configDir() / "language", language == Language::French ? "fr\n" : "en\n");
}

void saveConfig(const std::vector<Mapping> &mappings)
{
    std::string json = "{\n  \"mappings\": [";
    for (size_t i = 0; i < mappings.size(); ++i) {
        const Mapping &m = mappings[i];
        json += i ? ",\n    {\n" : "\n    {\n";
        json += "      \"label\": " + quote(m.label) + ",\n";
        json += "      \"from\": " + std::to_string(m.from) + ",\n";
        json += "      \"from_name\": " + quote(m.fromName) + ",\n";
        json += "      \"to\": " + std::to_string(m.to) + ",\n";
        json += "      \"to_name\": " + quote(m.toName) + "\n    }";
    }
    json += mappings.empty() ? "]\n}\n" : "\n  ]\n}\n";
    writeSettings(configPath(), json);
}

void logLine(const std::string &msg)
{
    const fs::path path = logPath();
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    std::ofstream f(path, std::ios::app);
    if (!f) return;
    char stamp[32];
    std::time_t t = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    f << stamp << "  " << msg << "\n";
}
