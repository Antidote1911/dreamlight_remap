#include "gui.h"

#include "config.h"
#include "input_codes.h"
#ifdef _WIN32
#include "win32/remapper.h"
#else
#include "remapper.h"
#include "window_focus.h"
#endif
#include "ui/canvas.hpp"
#include "ui/garden.hpp"
#include "ui/cove.hpp"
#include "ui/window.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <thread>

extern "C" const uint8_t valley_png[], valley_png_end[], cove_png[], cove_png_end[];

namespace {

constexpr int kW = 760, kH = 616;
constexpr int kPanelX = 44, kPanelY = 164, kPanelW = kW - 2 * kPanelX, kPanelH = 382;
constexpr int kRowH = 36, kRows = 5, kListTop = 254, kListH = kRows * kRowH;
constexpr int kBtn = 28, kButtonY = 450, kTestSeconds = 60;
constexpr uint32_t kWhite = 0xFFFFFF;
constexpr int kThemesX = 470, kThemesW = 120, kLanguageX = 170, kLanguageW = 120;
constexpr int kMenuW = 286, kMenuX = kThemesX + kThemesW - kMenuW, kMenuY = 414, kItemH = 62;

struct Palette {
    uint32_t ink, muted, line, gold, danger, accent, link;
};
constexpr Palette valleyColors{0x2F2959, 0x575576, 0xCBC7E1, 0xB6742D, 0xA5325D, 0x6B45AC, 0x116A78};
constexpr Palette coveColors{0xFFF0CA, 0xB3D6DF, 0x477080, 0xEDBC69, 0xFF9D93, 0xFFCF74, 0x73E7DA};

// --------------------------------------------------------------------------- noms des touches

std::string friendlyName(int code, Translator tr)
{
    switch (code) {
    case KEY_LEFTSHIFT: return tr("Left Shift", "Maj gauche");
    case KEY_RIGHTSHIFT: return tr("Right Shift", "Maj droite");
    case KEY_LEFTCTRL: return tr("Left Ctrl", "Ctrl gauche");
    case KEY_RIGHTCTRL: return tr("Right Ctrl", "Ctrl droite");
    case KEY_LEFTALT: return "Alt";
    case KEY_RIGHTALT: return tr("Right Alt", "Alt Gr");
    case KEY_LEFTMETA: return "Windows";
    case KEY_RIGHTMETA: return tr("Right Windows", "Windows droite");
    case KEY_SPACE: return tr("Space", "Espace");
    case KEY_ENTER: return tr("Enter", "Entrée");
    case KEY_KPENTER: return tr("Numpad Enter", "Entrée (pavé num.)");
    case KEY_TAB: return "Tab";
    case KEY_ESC: return tr("Esc", "Échap");
    case KEY_BACKSPACE: return tr("Backspace", "Retour arrière");
    case KEY_DELETE: return tr("Delete", "Suppr");
    case KEY_INSERT: return tr("Insert", "Inser");
    case KEY_HOME: return tr("Home", "Début");
    case KEY_END: return tr("End", "Fin");
    case KEY_PAGEUP: return tr("Page Up", "Page préc.");
    case KEY_PAGEDOWN: return tr("Page Down", "Page suiv.");
    case KEY_UP: return tr("Up Arrow", "Flèche haut");
    case KEY_DOWN: return tr("Down Arrow", "Flèche bas");
    case KEY_LEFT: return tr("Left Arrow", "Flèche gauche");
    case KEY_RIGHT: return tr("Right Arrow", "Flèche droite");
    case KEY_CAPSLOCK: return tr("Caps Lock", "Verr. Maj");
    case KEY_NUMLOCK: return tr("Num Lock", "Verr. Num");
    case KEY_SCROLLLOCK: return tr("Scroll Lock", "Arrêt défil.");
    case KEY_SYSRQ: return tr("Print Screen", "Impr. écran");
    case KEY_PAUSE: return "Pause";
    case KEY_COMPOSE: return "Menu";
    case KEY_KP0: return tr("Numpad 0", "0 (pavé num.)");
    case KEY_KP1: return tr("Numpad 1", "1 (pavé num.)");
    case KEY_KP2: return tr("Numpad 2", "2 (pavé num.)");
    case KEY_KP3: return tr("Numpad 3", "3 (pavé num.)");
    case KEY_KP4: return tr("Numpad 4", "4 (pavé num.)");
    case KEY_KP5: return tr("Numpad 5", "5 (pavé num.)");
    case KEY_KP6: return tr("Numpad 6", "6 (pavé num.)");
    case KEY_KP7: return tr("Numpad 7", "7 (pavé num.)");
    case KEY_KP8: return tr("Numpad 8", "8 (pavé num.)");
    case KEY_KP9: return tr("Numpad 9", "9 (pavé num.)");
    case KEY_KPDOT: return tr("Numpad .", ". (pavé num.)");
    case KEY_KPPLUS: return tr("Numpad +", "+ (pavé num.)");
    case KEY_KPMINUS: return tr("Numpad -", "- (pavé num.)");
    case KEY_KPASTERISK: return tr("Numpad *", "* (pavé num.)");
    case KEY_KPSLASH: return tr("Numpad /", "/ (pavé num.)");
    case BTN_LEFT: return tr("Left click", "Clic gauche");
    case BTN_RIGHT: return tr("Right click", "Clic droit");
    case BTN_MIDDLE: return tr("Middle click", "Clic molette");
    case BTN_SIDE: return tr("Mouse back", "Souris arrière");
    case BTN_EXTRA: return tr("Mouse forward", "Souris avant");
    default: break;
    }
    if (code >= KEY_F1 && code <= KEY_F10) return "F" + std::to_string(code - KEY_F1 + 1);
    if (code == KEY_F11 || code == KEY_F12) return "F" + std::to_string(code - KEY_F11 + 11);
    if (code >= KEY_F13 && code <= KEY_F24) return "F" + std::to_string(code - KEY_F13 + 13);
    return {};
}

// --------------------------------------------------------------------------- application

struct Button {
    int x, y, w, h;
    std::string label;
    int id;
    enum Style { Normal, Primary, Danger, Link } style = Normal;
};

enum class Screen { List, Edit, Capture, Test, Info };

enum ButtonId { BAdd = 1, BTest, BCopy, BCancel, BDelete, BSave, BCaptureCancel, BStopTest, BFrom, BTo, BDisable, BLabel, BInfo, BCloseInfo };

class App {
public:
    explicit App(const GuiOptions &opt) : opt_(opt), mappings_(loadConfig()) {}

    ~App() { stopTest(); }

    int run()
    {
        cv_.init(kW, kH);
        applyTheme(loadTheme());
        const bool headless = !opt_.screenshot.empty();
        if (!headless) {
            if (!win_.open(cv_.w, cv_.h, std::string(APP_NAME) + " " DREAMLIGHT_VERSION)) {
                std::fputs(tr("dreamlight-remap: could not open the window\n",
                              "dreamlight-remap : impossible d'ouvrir la fenêtre\n"), stderr);
                return 1;
            }
            win_.setDragArea(0, 0, kW - 2 * kBtn - 20, kPanelY); // l'en-tête sert de barre de titre
        }
        t0_ = Clock::now();

        if (headless) return screenshot();

        while (!closed_) {
            step();
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
        stopTest();
        win_.close();
        return 0;
    }

private:
    using Clock = std::chrono::steady_clock;

    GuiOptions opt_;
    Translator tr;
    const std::string steamOption_ = steamOption();
    std::vector<Mapping> mappings_;
    Window win_;
    Canvas cv_;
    Canvas::Background valley_, cove_;
    Theme theme_ = Theme::Valley;
    Palette palette_ = valleyColors;
    bool choosingTheme_ = false;
    Theme highlighted_ = Theme::Valley;
    Clock::time_point t0_{};
    double lastFrame_ = -1;
    int mouseX_ = -1, mouseY_ = -1;
    bool closed_ = false;
    std::vector<Button> buttons_;

    Screen screen_ = Screen::List;
    int first_ = 0;           // première ligne visible
    int pendingDelete_ = -1;  // ligne dont le × a été cliqué une fois
    double pendingTime_ = -10;
    std::string message_;
    double msgTime_ = -10;
    bool msgError_ = false;

    // Écran de modification.
    Mapping draft_;
    int editIndex_ = -1;
    bool captureFrom_ = true;
    double editStart_ = 0;

    // Essai.
    std::unique_ptr<Remapper> remapper_;
#ifndef _WIN32
    std::thread worker_;
#endif
    double testStart_ = 0;
    std::vector<int> received_;

    double now() const { return std::chrono::duration<double>(Clock::now() - t0_).count(); }

    void say(const std::string &m, bool error = false)
    {
        message_ = m;
        msgTime_ = now();
        msgError_ = error;
    }

    bool atSea() const { return theme_ == Theme::Cove; }

    const Canvas::Background &background(Theme theme)
    {
        if (theme == Theme::Cove) {
            // Le cadrage laisse voir le trésor et le fanal sous le panneau.
            if (!cove_) cove_ = cv_.loadBackground(cove_png, cove_png_end, 54);
            return cove_;
        }
        if (!valley_) valley_ = cv_.loadBackground(valley_png, valley_png_end);
        return valley_;
    }

    void applyTheme(Theme theme)
    {
        theme_ = theme;
        palette_ = atSea() ? coveColors : valleyColors;
        if (const char *a = std::getenv("DREAMLIGHT_ACCENT"))
            palette_.accent = static_cast<uint32_t>(std::strtoul(a, nullptr, 16)) & 0xFFFFFF;
    }

    void chooseTheme(Theme theme)
    {
        choosingTheme_ = false;
        applyTheme(theme);
        if (!saveTheme(theme)) say(tr("Could not save your theme.", "Le thème n’a pas pu être enregistré."), true);
    }

    void openThemes()
    {
        choosingTheme_ = true;
        highlighted_ = theme_;
    }

    void switchLanguage()
    {
        tr.language = tr.language == Language::English ? Language::French : Language::English;
        message_.clear();
        pendingDelete_ = -1;
        if (!saveLanguage(tr.language))
            say(tr("Could not save your language preference.", "La langue n’a pas pu être enregistrée."), true);
    }

    void commandCopied()
    {
        say(tr("Command copied. Paste it into Launch Options in Steam.",
               "Commande copiée. Colle-la dans les options de lancement Steam."));
    }

    // ----------------------------------------------------------------- noms

    std::string keyName(int code, const std::string &saved = {}) const
    {
        // Les anciens profils contiennent des noms français. Traduire les touches
        // spéciales par code, mais garder le caractère de la disposition d’origine.
        std::string n = friendlyName(code, tr);
        if (!n.empty()) return n;
        if (!saved.empty() && !saved.starts_with("Touche n°") && !saved.starts_with("Key #")) return saved;
        if (uint32_t cp = win_.keyChar(code, 0); cp > ' ') {
            if ((cp >= 'a' && cp <= 'z') || (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7)) cp -= 0x20;
            appendUtf8(n, cp);
            return n;
        }
        return tr("Key #", "Touche n°") + std::to_string(code);
    }

    // ----------------------------------------------------------------- écrans

    void openEdit(int index)
    {
        if (remapper_) stopTest();
        editIndex_ = index;
        draft_ = index >= 0 ? mappings_[static_cast<size_t>(index)] : Mapping{};
        editStart_ = now();
        screen_ = Screen::Edit;
        message_.clear();
    }

    void save()
    {
        if (!draft_.complete()) {
            say(tr("Choose an input and what the game should receive.",
                   "Choisis une touche de départ et celle que le jeu doit recevoir."), true);
            return;
        }
        for (size_t i = 0; i < mappings_.size(); ++i)
            if (static_cast<int>(i) != editIndex_ && mappings_[i].from == draft_.from) {
                say(tr("“", "« ") + keyName(draft_.from, draft_.fromName)
                    + tr("” is already mapped.", " » est déjà utilisée sur une autre ligne."), true);
                return;
            }
        while (!draft_.label.empty() && draft_.label.back() == ' ') draft_.label.pop_back();
        if (editIndex_ < 0) {
            mappings_.push_back(draft_);
            first_ = std::max(0, static_cast<int>(mappings_.size()) - kRows);
        } else {
            mappings_[static_cast<size_t>(editIndex_)] = draft_;
        }
        saveConfig(mappings_);
        screen_ = Screen::List;
        const auto target = draft_.to == NOTHING ? tr("Disabled", "Désactivée") : keyName(draft_.to, draft_.toName);
        say(keyName(draft_.from, draft_.fromName) + " → " + target + tr(" saved", " enregistré"));
    }

    void removeRow(int i)
    {
        if (i < 0 || i >= static_cast<int>(mappings_.size())) return;
        const Mapping m = mappings_[static_cast<size_t>(i)];
        mappings_.erase(mappings_.begin() + i);
        saveConfig(mappings_);
        scrollBy(0);
        pendingDelete_ = -1;
        say(tr("Removed the mapping for “", "Touche « ") + keyName(m.from, m.fromName) + tr("”.", " » supprimée."));
    }

    void startTest()
    {
        if (mappings_.empty()) {
            say(tr("Add at least one mapping first.", "Ajoute d'abord au moins une touche."), true);
            return;
        }
#ifndef _WIN32
        auto focus = WindowFocus::create();
        if (!focus) {
            say(tr("Could not identify the active window. Test canceled.",
                   "Impossible de vérifier la fenêtre active. Essai annulé."), true);
            return;
        }
#endif
        auto r = std::make_unique<Remapper>(mappings_);
        if (!r->start()) {
            say(tr("Could not enable keyboard or mouse remapping.",
                   "Impossible d’activer le remappage du clavier ou de la souris."), true);
            return;
        }
        remapper_ = std::move(r);
#ifndef _WIN32
        worker_ = std::thread([r = remapper_.get(), focus = std::move(focus)] {
            r->loop([] { return true; }, [&] { return focus->focused(WindowFocus::Settings); });
        });
#endif
        testStart_ = now();
        received_.clear();
        screen_ = Screen::Test;
        message_.clear();
    }

    void stopTest()
    {
        if (!remapper_) return;
#ifndef _WIN32
        remapper_->stop();
        if (worker_.joinable()) worker_.join();
#endif
        remapper_.reset();
        if (screen_ == Screen::Test) screen_ = Screen::List;
    }

    void scrollBy(int d)
    {
        int maxFirst = std::max(0, static_cast<int>(mappings_.size()) - kRows);
        first_ = std::clamp(first_ + d, 0, maxFirst);
    }

    // ----------------------------------------------------------------- géométrie

    bool inPanel(int x, int y) const { return x >= 70 && x < kW - 70 && y >= 225 && y < 440; }
    bool overFooterButton(int x, int y, int left, int width) const
    {
        return x >= left && x < left + width && y >= 564 && y < 596;
    }
    int themeAt(int x, int y) const
    {
        const int offset = y - kMenuY - 8;
        if (x < kMenuX + 8 || x >= kMenuX + kMenuW - 8 || offset < 0 || offset >= 2 * kItemH) return -1;
        return offset / kItemH;
    }
    int overWinButton(int x, int y) const
    {
        if (y < 12 || y >= 12 + kBtn) return 0;
        if (x >= kW - 12 - kBtn && x < kW - 12) return 2;
        if (x >= kW - 18 - 2 * kBtn && x < kW - 18 - kBtn) return 1;
        return 0;
    }
    int rowAt(int x, int y) const
    {
        if (screen_ != Screen::List || x < 70 || x >= kW - 70 || y < kListTop || y >= kListTop + kListH) return -1;
        int i = first_ + (y - kListTop) / kRowH;
        return i < static_cast<int>(mappings_.size()) ? i : -1;
    }
    bool overDelete(int x, int y, int row) const
    {
        return row >= 0 && x >= 650 && x < 680 && std::abs(y - (kListTop + (row - first_) * kRowH + 18)) <= 14;
    }
    const Button *buttonAt(int x, int y) const
    {
        for (auto &b : buttons_)
            if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return &b;
        return nullptr;
    }

    // Boutons de l'écran courant (recalculés à chaque image).
    void layoutButtons()
    {
        buttons_.clear();
        auto row = [&](std::vector<Button> items) {
            int width = -14;
            for (const auto &b : items) width += b.w + 14;
            int x = (kW - width) / 2;
            for (auto &b : items) {
                b.x = x;
                b.y = kButtonY;
                x += b.w + 14;
                buttons_.push_back(b);
            }
        };
        auto make = [](const std::string &label, int id, int w, Button::Style st = Button::Normal) {
            return Button{0, 0, w, 44, label, id, st};
        };
        switch (screen_) {
        case Screen::List:
            row({make(tr("Add mapping", "Ajouter une touche"), BAdd, 216, Button::Primary),
                 make(tr("Test", "Essayer"), BTest, 140)});
            buttons_.push_back({550, 178, 136, 34, tr("Steam guide", "Guide Steam"), BInfo, Button::Link});
            break;
        case Screen::Info:
            row({make(tr("Copy command", "Copier la commande"), BCopy, 232, Button::Primary),
                 make(tr("Back", "Retour"), BCloseInfo, 116)});
            break;
        case Screen::Edit: {
            std::vector<Button> actions{make(tr("Cancel", "Annuler"), BCancel, 120)};
            if (editIndex_ >= 0) actions.push_back(make(tr("Delete", "Supprimer"), BDelete, 134, Button::Danger));
            actions.push_back(make(tr("Save", "Enregistrer"), BSave, 164, Button::Primary));
            row(actions);
            buttons_.push_back({268, 246, 400, 42, "", BLabel});
            buttons_.push_back({268, 311, 400, 42, "", BFrom});
            buttons_.push_back({268, 376, 269, 42, "", BTo});
            buttons_.push_back({548, 376, 120, 42, tr("Disable", "Désactiver"), BDisable, Button::Danger});
            break;
        }
        case Screen::Capture: row({make(tr("Cancel", "Annuler"), BCaptureCancel, 128)}); break;
        case Screen::Test: row({make(tr("Stop test", "Arrêter l’essai"), BStopTest, 174, Button::Primary)}); break;
        }
    }

    // ----------------------------------------------------------------- événements

    void click(int x, int y, int button)
    {
        const double t = now();
        if (button == BTN_LEFT) {
            if (overWinButton(x, y) == 2) {
                closed_ = true;
                return;
            }
            if (overWinButton(x, y) == 1) {
                win_.minimize();
                return;
            }
        }
        if (choosingTheme_) {
            choosingTheme_ = false;
            const int item = themeAt(x, y);
            if (button == BTN_LEFT && item >= 0) chooseTheme(item == 0 ? Theme::Valley : Theme::Cove);
            return;
        }
        if (button == BTN_LEFT && overFooterButton(x, y, kThemesX, kThemesW)) {
            openThemes();
            return;
        }
        if (button == BTN_LEFT && overFooterButton(x, y, kLanguageX, kLanguageW)) {
            switchLanguage();
            return;
        }
        // Capture : n'importe quel bouton de la souris, dans le panneau.
        if (screen_ == Screen::Capture && inPanel(x, y)) {
            captured(button);
            return;
        }
        if (screen_ == Screen::Test && inPanel(x, y)) {
            received(button);
            return;
        }
        if (button != BTN_LEFT) return;

        if (const Button *b = buttonAt(x, y)) {
            switch (b->id) {
            case BAdd: openEdit(-1); break;
            case BInfo:
                screen_ = Screen::Info;
                message_.clear();
                break;
            case BCloseInfo:
                screen_ = Screen::List;
                message_.clear();
                break;
            case BTest: startTest(); break;
            case BCopy:
                if (!steamOption_.empty() && win_.setClipboard(steamOption_))
                    commandCopied();
                else
                    say(tr("Could not copy the command. Try again.", "Impossible de copier la commande. Réessaie."), true);
                break;
            case BCancel:
                screen_ = Screen::List;
                message_.clear();
                break;
            case BDelete:
                removeRow(editIndex_);
                screen_ = Screen::List;
                break;
            case BSave: save(); break;
            case BFrom:
            case BTo:
                captureFrom_ = b->id == BFrom;
                screen_ = Screen::Capture;
                message_.clear();
                break;
            case BDisable:
                draft_.to = NOTHING;
                draft_.toName.clear();
                break;
            case BCaptureCancel: screen_ = Screen::Edit; break;
            case BStopTest: stopTest(); break;
            default: break;
            }
            return;
        }
        if (screen_ == Screen::List) {
            const int r = rowAt(x, y);
            if (r < 0) return;
            if (overDelete(x, y, r)) {
                if (pendingDelete_ == r && t - pendingTime_ < 3.0) {
                    removeRow(r);
                } else {
                    pendingDelete_ = r;
                    pendingTime_ = t;
                    say(tr("Click the trash icon again to delete this mapping.",
                           "Clique encore sur la corbeille pour supprimer cette touche."));
                }
                return;
            }
            openEdit(r);
        }
    }

    void captured(int code)
    {
        const auto name = keyName(code);
        if (captureFrom_) {
            draft_.from = code;
            draft_.fromName = name;
        } else {
            draft_.to = code;
            draft_.toName = name;
        }
        screen_ = Screen::Edit;
    }

    void received(int code)
    {
        received_.insert(received_.begin(), code);
        if (received_.size() > 6) received_.pop_back();
    }

    void key(int code, unsigned state)
    {
        if (choosingTheme_) {
            if (code == KEY_ESC) choosingTheme_ = false;
            if (code == KEY_UP || code == KEY_DOWN || code == KEY_TAB)
                highlighted_ = highlighted_ == Theme::Valley ? Theme::Cove : Theme::Valley;
            if (code == KEY_ENTER || code == KEY_KPENTER || code == KEY_SPACE) chooseTheme(highlighted_);
            return;
        }
        switch (screen_) {
        case Screen::Capture:
            captured(code);
            break;
        case Screen::Test:
            received(code);
            break;
        case Screen::Edit:
            if (code == KEY_ESC) {
                screen_ = Screen::List;
                message_.clear();
            } else if (code == KEY_ENTER || code == KEY_KPENTER) {
                save();
            } else if (code == KEY_BACKSPACE) {
                popCodepoint(draft_.label);
            } else if (!(state & 4) || (state & 0x80)) { // Alt Gr peut aussi activer Ctrl
                const uint32_t cp = win_.keyChar(code, state);
                if (cp >= ' ' && cp != 0x7F && cp <= 0x10FFFF && !(cp >= 0xD800 && cp <= 0xDFFF) && codepointCount(draft_.label) < 40) appendUtf8(draft_.label, cp);
            }
            break;
        case Screen::Info:
            if (code == KEY_ESC || code == KEY_ENTER || code == KEY_KPENTER) {
                screen_ = Screen::List;
                message_.clear();
            }
            break;
        case Screen::List:
            if (code == KEY_F2) openThemes();
            if (code == KEY_F3) switchLanguage();
            if (code == KEY_UP) scrollBy(-1);
            if (code == KEY_DOWN) scrollBy(1);
            break;
        }
    }

    void step()
    {
        std::vector<WinEvent> events;
        if (!win_.poll(events)) closed_ = true;
        layoutButtons();
        for (auto &e : events) {
            switch (e.type) {
            case WinEvent::Close: closed_ = true; break;
            case WinEvent::MouseMove:
                mouseX_ = e.x;
                mouseY_ = e.y;
                if (choosingTheme_) {
                    int item = themeAt(e.x, e.y);
                    if (item >= 0) highlighted_ = item == 0 ? Theme::Valley : Theme::Cove;
                }
                break;
            case WinEvent::MouseLeave: mouseX_ = mouseY_ = -1; break;
            case WinEvent::Wheel:
                if (!choosingTheme_ && screen_ == Screen::List) scrollBy(-e.value);
                break;
            case WinEvent::MouseDown:
                mouseX_ = e.x;
                mouseY_ = e.y;
                click(e.x, e.y, e.value);
                layoutButtons();
                break;
            case WinEvent::Key:
                key(e.value, e.state);
                layoutButtons();
                break;
            case WinEvent::FocusOut:
                choosingTheme_ = false;
                if (screen_ == Screen::Test) {
                    stopTest();
                    say(tr("Test stopped because you switched windows.", "Essai arrêté au changement de fenêtre."));
                    layoutButtons();
                }
                break;
            }
        }
        const double t = now();
        if (remapper_ && t - testStart_ >= kTestSeconds) {
            stopTest();
            say(tr("Test finished after one minute.", "Essai terminé (une minute maximum)."));
        }
        if (t - lastFrame_ >= 1.0 / 40.0) {
            lastFrame_ = t;
            draw(t);
            win_.present(cv_.px.data());
        }
    }

    // ----------------------------------------------------------------- capture d'écran (tests)

    int screenshot()
    {
        if (opt_.screen == "new") {
            openEdit(-1);
            if (!mappings_.empty()) draft_ = mappings_.front();
        } else if (opt_.screen == "edit" || opt_.screen == "capture") {
            openEdit(mappings_.empty() ? -1 : 0);
            if (opt_.screen == "capture") screen_ = Screen::Capture;
        } else if (opt_.screen == "info") {
            screen_ = Screen::Info;
        } else if (opt_.screen == "test") {
            screen_ = Screen::Test;
            testStart_ = -18;
            received_ = {KEY_SPACE, BTN_RIGHT, KEY_F1};
        } else if (opt_.screen == "themes") {
            openThemes();
        } else if (opt_.screen == "copy") {
            screen_ = Screen::Info;
            commandCopied();
        }
        const double t0 = std::getenv("DREAMLIGHT_T") ? std::atof(std::getenv("DREAMLIGHT_T")) : 1.5;
        layoutButtons();
        draw(t0);
        std::ofstream f(opt_.screenshot, std::ios::binary);
        if (!f) return 1;
        f << "P6\n" << cv_.w << ' ' << cv_.h << "\n255\n";
        for (uint32_t p : cv_.px) {
            unsigned char c[3] = {static_cast<unsigned char>(p >> 16), static_cast<unsigned char>(p >> 8), static_cast<unsigned char>(p)};
            f.write(reinterpret_cast<const char *>(c), 3);
        }
        f.close();
        return f ? 0 : 1;
    }

    // ----------------------------------------------------------------- rendu

    void drawButton(const Button &b)
    {
        const bool hover = !choosingTheme_ && buttonAt(mouseX_, mouseY_) == &b;
        const int x = b.x, y = b.y, w = b.w, h = b.h, cy = y + h / 2;
        uint32_t ink = palette_.link;
        const bool primary = b.style == Button::Primary;
        if (atSea() && primary) {
            cv_.box(x, y + 3, w, h, 11, 0x020917, 0.6);
            cv_.gradient(x, y, w, h, 11, hover ? 0xFFF9DA : 0xFFE9A7, hover ? 0xFDCF71 : 0xE2A04A);
            cv_.outline(x, y, w, h, 11, 0xFFEBA4);
            cv_.outline(x + 3, y + 3, w - 6, h - 6, 8, 0x925429, 0.65);
            ink = 0x392215;
        } else if (primary) {
            cv_.box(x, y + 3, w, h, h / 2, 0x4B306C, 0.22);
            cv_.gradient(x, y, w, h, h / 2, mix(palette_.accent, 0xBE8BFC, hover ? 0.55f : 0.35f),
                         mix(palette_.accent, 0x441A90, hover ? 0.f : 0.16f));
            cv_.outline(x + 1.5, y + 1.5, w - 3, h - 3, h / 2, 0xFFE59B, 0.65);
            ink = kWhite;
        } else if (b.style == Button::Link) {
            if (hover) cv_.box(x, y, w, h, h / 2, palette_.accent, 0.08);
        } else {
            if (b.style == Button::Danger) ink = palette_.danger;
            const bool off = b.id == BDisable && draft_.to == NOTHING;
            const int r = atSea() || b.id == BDisable ? 11 : h / 2;
            if (atSea()) {
                cv_.box(x, y, w, h, r, b.style == Button::Danger ? 0x742D3B : 0x12626B, hover || off ? 0.95 : 0.42);
            } else {
                cv_.box(x, y, w, h, r, hover || off ? (b.style == Button::Danger ? 0xFFDDE7 : 0xDCF5F4) : 0xF9FEFF);
            }
            cv_.outline(x + 0.5, y + 0.5, w - 1, h - 1, r, ink, hover ? 1 : 0.48);
        }

        const bool icon = b.id == BAdd || b.id == BTest || b.id == BCopy || b.id == BInfo;
        const int size = b.id == BInfo || b.id == BDisable ? 13 : 15;
        const double tw = cv_.text(x + w / 2 + (icon ? 12 : 0), cy, b.label, size, ink, Bold, Center, w - (icon ? 48 : 22));
        const int ix = x + w / 2 - int(tw / 2) - 7;
        if (b.id == BAdd) {
            cv_.line(ix - 6, cy, ix + 6, cy, ink, 2);
            cv_.line(ix, cy - 6, ix, cy + 6, ink, 2);
        } else if (b.id == BTest) {
            cairo_move_to(cv_.cr, ix - 4, cy - 7);
            cairo_line_to(cv_.cr, ix + 7, cy);
            cairo_line_to(cv_.cr, ix - 4, cy + 7);
            cairo_close_path(cv_.cr);
            cv_.color(ink);
            cairo_fill(cv_.cr);
        } else if (b.id == BCopy) {
            cv_.outline(ix - 6, cy - 7, 10, 12, 2, ink, 1, 1.5);
            cv_.line(ix - 2, cy + 8, ix + 7, cy + 8, ink, 1.5);
            cv_.line(ix + 7, cy + 8, ix + 7, cy - 3, ink, 1.5);
        } else if (b.id == BInfo) {
            cv_.outline(ix - 8, cy - 8, 16, 16, 8, ink, 1, 1.5);
            cv_.text(ix, cy, "?", 12, ink, Bold, Center);
        }
    }

    void keyBox(int x, int y, int w, int h, const std::string &name, bool disabled, bool hover)
    {
        const uint32_t color = disabled ? palette_.danger : palette_.accent;
        cv_.box(x, y + 2, w, h, 9, color, 0.16);
        if (atSea()) cv_.gradient(x, y, w, h, 9, hover ? 0x1C636C : 0x194358, 0x0B2131);
        else cv_.gradient(x, y, w, h, 9, kWhite, hover ? 0xDBF7F9 : 0xECEAFE);
        cv_.outline(x + 0.5, y + 0.5, w - 1, h - 1, 9, color, hover ? 0.85 : 0.32);
        cv_.text(x + w / 2, y + h / 2, name, 14, disabled ? palette_.danger : palette_.ink, Bold, Center, w - 14);
    }

    void drawMagicKey(int x, int y, double t)
    {
        if (atSea()) {
            drawCompass(cv_, x, y, t);
            return;
        }
        cairo_save(cv_.cr);
        cairo_translate(cv_.cr, x, y + std::sin(t * 1.7) * 2);
        cairo_rotate(cv_.cr, -0.15);
        cv_.box(-29, -26, 58, 60, 14, 0x453A6D, 0.12);
        cv_.gradient(-29, -27, 58, 58, 14, 0xBFA6F7, 0x9670C7);
        cv_.outline(-29, -27, 58, 58, 14, 0x6952AC, 0.8, 1.5);
        cv_.gradient(-27, -29, 54, 51, 12, kWhite, 0xCEEFFF);
        cv_.outline(-27, -29, 54, 51, 12, 0x7E68BD, 1, 1.4);
        cv_.outline(-23, -25, 46, 43, 9, kWhite, 0.93, 1.5);
        cv_.star(-2, -2, 16, 0x8554B9);
        cv_.star(10, -13, 5, palette_.gold);
        cairo_restore(cv_.cr);
        for (int d : {-1, 1}) {
            cv_.star(x + 49 * d, y - 14 * d, 10 + 2 * std::sin(t * 3 + d), 0xD38B43);
            cv_.star(x + 65 * d, y + 4 * d, 4, 0x52C3C4);
            cv_.star(x + 41 * d, y + 24 * d, 5, 0xD95893);
        }
    }

    void drawList(double t)
    {
        const int total = static_cast<int>(mappings_.size());
        if (!total) {
            drawMagicKey(kW / 2, 290, t);
            cv_.text(kW / 2, 359, tr("No mappings yet", "Aucune touche configurée"), 24, palette_.ink, Serif, Center);
            cv_.text(kW / 2, 392, tr("Add a key or mouse button to get started.",
                                     "Ajoute une touche ou un bouton de souris pour commencer."),
                     15, palette_.muted, Regular, Center);
            return;
        }
        const int hover = choosingTheme_ ? -1 : rowAt(mouseX_, mouseY_);
        cv_.text(158, 238, tr("My input", "Ma touche"), 13, palette_.muted, Bold, Center);
        cv_.text(360, 238, tr("In game", "Dans le jeu"), 13, palette_.muted, Bold, Center);
        cv_.text(470, 238, "Action", 13, palette_.muted, Bold);
        for (int r = 0; r < kRows && first_ + r < total; ++r) {
            const int i = first_ + r;
            const Mapping &m = mappings_[i];
            const int y = kListTop + r * kRowH, cy = y + kRowH / 2;
            if (i == hover) cv_.box(69, y, kW - 138, kRowH, 10, palette_.accent, 0.07);
            keyBox(78, y + 3, 160, 28, keyName(m.from, m.fromName), false, i == hover);
            cv_.line(250, cy, 267, cy, palette_.accent, 1.6);
            cv_.line(262, cy - 5, 267, cy, palette_.accent, 1.6);
            cv_.line(262, cy + 5, 267, cy, palette_.accent, 1.6);
            const bool off = m.to == NOTHING;
            keyBox(280, y + 3, 160, 28, off ? tr("Disabled", "Désactivée") : keyName(m.to, m.toName), off, i == hover);
            cv_.text(470, cy, m.label.empty() ? "—" : m.label, 14, palette_.ink, Regular, Left, 172);
            const bool armed = pendingDelete_ == i && t - pendingTime_ < 3.0;
            const int x = 665;
            if (armed || overDelete(mouseX_, mouseY_, i))
                cv_.box(x - 14, cy - 14, 28, 28, 8, palette_.danger, armed ? 1 : 0.12);
            const uint32_t ink = armed ? (atSea() ? 0x49151F : kWhite) : i == hover ? palette_.danger
                                 : atSea() ? palette_.muted : 0x8679A7;
            cv_.outline(x - 5, cy - 4, 10, 11, 2, ink, 1, 1.4);
            cv_.line(x - 7, cy - 4, x + 7, cy - 4, ink, 1.4);
            cv_.line(x - 2, cy - 7, x + 2, cy - 7, ink, 1.5);
            for (int dx : {-2, 2}) cv_.line(x + dx, cy - 1, x + dx, cy + 4, ink, 1.1);
        }
        if (total > kRows) {
            const int thumbH = std::max(16, kListH * kRows / total);
            const int thumbY = kListTop + (kListH - thumbH) * first_ / (total - kRows);
            cv_.box(694, kListTop, 4, kListH, 2, palette_.line, 0.6);
            cv_.box(694, thumbY, 4, thumbH, 2, palette_.accent, 0.7);
        }
    }

    void drawEdit(double t)
    {
        for (auto &b : buttons_) {
            if (b.id != BLabel && b.id != BFrom && b.id != BTo) continue;
            const bool hover = !choosingTheme_ && buttonAt(mouseX_, mouseY_) == &b;
            const int cy = b.y + b.h / 2;
            if (b.id == BLabel) {
                cv_.text(92, cy - 7, "Action", 15, palette_.ink, Bold);
                cv_.text(92, cy + 12, tr("Optional", "Facultatif"), 13, palette_.muted);
                cv_.box(b.x, b.y, b.w, b.h, 10, atSea() ? 0x091C2E : kWhite);
                cv_.outline(b.x, b.y, b.w, b.h, 10, palette_.accent, 0.48);
                const bool empty = draft_.label.empty();
                const double tw = cv_.text(b.x + 14, cy, empty ? tr("e.g. Run, Interact…", "Ex. Courir, interagir…") : draft_.label,
                                           15, empty ? palette_.muted : palette_.ink, Regular, Left, b.w - 30);
                if (std::fmod(t - editStart_, 1.) < 0.55) {
                    const double x = b.x + 13 + (empty ? 0 : tw + 3);
                    cv_.line(x, cy - 9, x, cy + 9, palette_.accent, 1.5);
                }
            } else {
                const bool from = b.id == BFrom, off = !from && draft_.to == NOTHING;
                const int code = from ? draft_.from : draft_.to;
                const auto prompt = from ? tr("I press", "J’appuie sur") : tr("Game receives", "Le jeu reçoit");
                cv_.text(92, cy, prompt, 15, palette_.ink, Bold);
                const std::string name = code < 0 ? tr("Choose a key", "Choisir une touche")
                                       : off ? tr("No input", "Aucune touche")
                                             : keyName(code, from ? draft_.fromName : draft_.toName);
                keyBox(b.x, b.y, b.w, b.h, name, off, hover);
            }
        }
    }

    void drawCapture(double t)
    {
        const double dash[] = {5, 6};
        cairo_set_dash(cv_.cr, dash, 2, -t * 15);
        cv_.outline(76, 238, kW - 152, 189, 16, palette_.accent, 0.52, 1.5);
        cairo_set_dash(cv_.cr, nullptr, 0, 0);
        drawMagicKey(kW / 2, 292, t);
        cv_.text(kW / 2, 359, tr("Press a key", "Appuie sur une touche"), 26, palette_.ink, Serif, Center);
        cv_.text(kW / 2, 391, tr("or press a mouse button inside this box.",
                                 "ou clique dans ce cadre avec un bouton de la souris."),
                 15, palette_.muted, Regular, Center);
    }

    void drawTest(double t)
    {
        const double left = std::max(0., kTestSeconds - (t - testStart_));
        cv_.text(86, 245, tr("Press a key or click inside this box.",
                             "Appuie sur une touche ou clique dans ce cadre."), 15, palette_.muted);
        cv_.text(674, 245, std::to_string(int(std::ceil(left))) + " s", 15, palette_.accent, Bold, Right);
        cv_.box(86, 263, 588, 4, 2, palette_.line, 0.6);
        cv_.box(86, 263, 588 * left / kTestSeconds, 4, 2, palette_.accent);
        if (received_.empty()) {
            cv_.text(kW / 2, 344, tr("The game will receive…", "Le jeu recevra…"), 24, palette_.muted, Italic, Center);
            return;
        }
        cv_.text(kW / 2, 296, tr("Game receives", "Le jeu reçoit"), 16, palette_.ink, Bold, Center);
        keyBox(264, 315, 232, 46, keyName(received_.front()), false, true);
        if (received_.size() > 1) {
            std::string history;
            for (size_t i = 1; i < received_.size(); ++i) {
                if (i != 1) history += "   ·   ";
                history += keyName(received_[i]);
            }
            cv_.text(kW / 2, 399, tr("Previous inputs   ", "Précédemment   ") + history,
                     14, palette_.muted, Regular, Center, 570);
        }
    }

    void drawInfo()
    {
        auto step = [&](int n, int y, const std::string &s) {
            cv_.box(88, y - 13, 26, 26, 13, atSea() ? 0x144D58 : 0xE3DEFA);
            cv_.text(101, y, std::to_string(n), 13, palette_.accent, Bold, Center);
            cv_.text(130, y, s, 15, palette_.ink);
        };
        step(1, 255, tr("In your Steam library, right-click Disney Dreamlight Valley.",
                        "Dans Steam, fais un clic droit sur Disney Dreamlight Valley."));
        step(2, 298, tr("Open Properties, then General.", "Ouvre Propriétés puis Général."));
        step(3, 341, tr("Paste this command into Launch Options.", "Colle cette commande dans les options de lancement."));
        cv_.box(124, 376, 512, 46, 11, atSea() ? 0x081C2C : 0xEFE8FF);
        cv_.outline(124, 376, 512, 46, 11, palette_.line);
        cv_.font(16, Bold);
        std::string preview = steamOption_;
        const auto slash = preview.find_last_of("/\\");
        if (slash != std::string::npos && cv_.measure(preview) > 492)
            preview = "\"…" + preview.substr(slash);
        cv_.text(kW / 2, 399, preview, 16, palette_.ink, Bold, Center, 492);
    }
    void drawValley(double t)
    {
        drawGarden(cv_, t);
        for (int i = 0; i < 32; ++i) {
            const double b = 0.5 + 0.5 * std::sin(i * 11. + t * (1.3 + i % 4 * 0.3));
            const int x = (113 * i + 39) % kW;
            const int y = i < 18 ? (i * 43 + 15) % 156 : kH - 12 - (i * 23) % 55;
            cv_.star(x, y, 2 + b * (i % 3 + 3), 0xFFF9CF, b);
        }
        // Titre dans la clairière entre la branche de cerisier et le château.
        cv_.text(244, 78, "Dreamlight Remap", 44, 0xFFFCE6, Title, Center);
        cv_.text(244, 76, "Dreamlight Remap", 44, 0x432566, Title, Center);
        cv_.text(244, 120, "Disney Dreamlight Valley", 15, 0x34446B, Bold, Center);
        for (int d : {-1, 1}) {
            cv_.star(244 + d * 119, 120, 6, palette_.gold);
            cv_.line(244 + d * 129, 120, 244 + d * 161, 120, palette_.gold, 1, 0.78);
        }
    }

    void drawScene(double t)
    {
        cv_.begin(background(theme_));
        if (atSea()) drawCove(cv_, t);
        else drawValley(t);

        cv_.text(atSea() ? 258 : 244, 32, "Version " DREAMLIGHT_VERSION, 13, palette_.ink, Bold, Center);

        const int over = overWinButton(mouseX_, mouseY_);
        for (int id : {1, 2}) {
            const int cx = kW - 12 - kBtn / 2 - (id == 1 ? kBtn + 6 : 0), cy = 12 + kBtn / 2;
            const bool hot = over == id;
            cv_.box(cx - 14, cy - 14, 28, 28, 14, hot ? palette_.accent : atSea() ? 0x082538 : 0xFFFBF4, hot ? 1 : 0.9);
            cv_.outline(cx - 14, cy - 14, 28, 28, 14, palette_.ink, atSea() ? 0.8 : 0.2);
            const uint32_t ink = hot ? (atSea() ? 0x112A3F : kWhite) : palette_.ink;
            if (id == 1) cv_.line(cx - 5, cy + 2, cx + 5, cy + 2, ink, 1.8);
            else for (int d : {-1, 1}) cv_.line(cx - 4.5, cy - d * 4.5, cx + 4.5, cy + d * 4.5, ink, 1.8);
        }
    }

    void drawPanel()
    {
        const int x = kPanelX, y = kPanelY, w = kPanelW, h = kPanelH;
        for (int k = 1; k <= 10; ++k)
            cv_.box(x - k, y + 5 - k, w + 2 * k, h + 2 * k, 24 + k, 0x1C2853, 0.024);
        if (atSea()) {
            drawChart(cv_, x + 5, y, w - 10, h - 6);
        } else {
            cv_.gradient(x, y, w, h, 24, 0xFFFCF1, 0xF1EFFF, 0.968);
            cv_.outline(x, y, w, h, 24, 0xFFF8DE, 1, 2);
            cv_.outline(x + 5, y + 5, w - 10, h - 10, 20, 0xD2A963, 0.7);
        }
        const int cy = 195;
        std::string heading;
        switch (screen_) {
        case Screen::List: heading = tr("My mappings", "Mes touches"); break;
        case Screen::Edit:
            heading = editIndex_ < 0 ? tr("New mapping", "Nouvelle touche") : tr("Edit mapping", "Modifier la touche");
            break;
        case Screen::Capture:
            heading = captureFrom_ ? tr("My input", "Ma touche") : tr("In-game input", "Touche reçue par le jeu");
            break;
        case Screen::Test: heading = tr("Testing mappings", "Essai en cours"); break;
        case Screen::Info: heading = tr("Set up Steam", "Configurer Steam"); break;
        }
        if (atSea()) {
            cv_.text(112, cy, heading, 25, palette_.ink, Serif);
            return;
        }
        cv_.star(86, cy, 12, palette_.accent);
        cv_.star(96, cy - 8, 5, palette_.gold);
        cv_.star(76, cy + 6, 4, 0x16888A);
        cv_.text(109, cy, heading, 25, palette_.ink, Serif);
        cv_.line(74, 221.5, 367, 221.5, palette_.line);
        cv_.star(380, 221.5, 7, 0xD69843);
        cv_.line(393, 221.5, 686, 221.5, palette_.line);
    }

    void drawFooter(double t)
    {
        std::string hint;
        switch (screen_) {
        case Screen::List:
            hint = tr("Your mappings only apply while the game is in focus.",
                      "Les touches changent uniquement quand le jeu est au premier plan.");
            break;
        case Screen::Edit:
            hint = tr("Enter to save     ·     Esc to cancel",
                      "Entrée pour enregistrer     ·     Échap pour annuler");
            break;
        case Screen::Capture:
            hint = tr("Left, right, middle or side mouse buttons",
                      "Clic gauche, droit, central ou boutons latéraux");
            break;
        case Screen::Test:
            hint = tr("The test stops when you switch windows.",
                      "L’essai s’arrête si tu changes de fenêtre.");
            break;
        case Screen::Info:
            hint = tr("Your mappings will take effect the next time you launch the game.",
                      "Au prochain lancement, le remappage suivra la fenêtre du jeu.");
            break;
        }
        const bool message = !message_.empty() && t - msgTime_ < 5.;
        cv_.text(kW / 2, 517, message ? message_ : hint, 13, message ? (msgError_ ? palette_.danger : palette_.accent) : palette_.muted,
                 message ? Bold : Regular, Center, kPanelW - 52);

        auto credit = [&](int y, const char *line) {
            cv_.text(kW / 2, y + 1, line, 15, 0x102549, Italic, Center);
            cv_.text(kW / 2, y, line, 15, 0xFFF3DC, Italic, Center);
        };
        credit(572, "Antidote1911 [MORE]");
        credit(590, tr("for Cancrelette", "pour Cancrelette"));
        const auto rim = atSea() ? palette_.gold : 0xBDEFF3;
        auto pill = [&](int x, int w, bool active) {
            const bool hover = active || (!choosingTheme_ && overFooterButton(mouseX_, mouseY_, x, w));
            cv_.box(x, 564, w, 32, 16, atSea() ? 0x062735 : 0x142053, hover ? 0.96 : 0.80);
            cv_.outline(x, 564, w, 32, 16, rim, hover ? 1 : 0.7);
        };
        pill(kThemesX, kThemesW, choosingTheme_);
        cv_.star(kThemesX + 17, 581, 8, 0xFFDF85);
        cv_.star(kThemesX + 24, 575, 4, rim);
        cv_.text(kThemesX + 61, 580, tr("Themes", "Thèmes"), 13, kWhite, Bold, Center);
        const int d = choosingTheme_ ? -1 : 1;
        cv_.line(kThemesX + 96, 580 + 2 * d, kThemesX + 101, 580 - 2 * d, rim, 1.7);
        cv_.line(kThemesX + 101, 580 - 2 * d, kThemesX + 106, 580 + 2 * d, rim, 1.7);

        pill(kLanguageX, kLanguageW, false);
        cv_.outline(kLanguageX + 18, 572, 16, 16, 8, rim, 1, 1.3);
        cv_.outline(kLanguageX + 23, 572, 6, 16, 3, rim, 1, 1.2);
        cv_.line(kLanguageX + 18, 580, kLanguageX + 34, 580, rim, 1.2);
        cv_.text(kLanguageX + 71, 580, tr("Français", "English"), 13, kWhite, Bold, Center);
    }

    void drawThemeMenu()
    {
        const int x = kMenuX, y = kMenuY, w = kMenuW, h = 2 * kItemH + 16;
        for (int i = 1; i <= 8; ++i) cv_.box(x - i, y + 3 - i, w + 2 * i, h + 2 * i, 17 + i, 0x050E29, 0.045);
        cv_.gradient(x, y, w, h, 17, 0x193650, 0x0B1834);
        cv_.outline(x, y, w, h, 17, 0xFBD696, 0.9, 1.5);
        for (int i = 0; i < 2; ++i) {
            const Theme option = i == 0 ? Theme::Valley : Theme::Cove;
            const bool hot = highlighted_ == option;
            const int top = y + 8 + i * kItemH, cy = top + kItemH / 2;
            if (hot) cv_.box(x + 8, top, w - 16, kItemH, 11, 0xA5F3FF, 0.15);
            cairo_save(cv_.cr);
            cv_.path(x + 16, cy - 22, 76, 44, 8);
            cairo_clip(cv_.cr);
            cairo_translate(cv_.cr, x + 16, cy - 22);
            cairo_scale(cv_.cr, 0.28, 0.28);
            cairo_set_source_surface(cv_.cr, background(option).get(), -460, 0);
            cairo_paint(cv_.cr);
            cairo_restore(cv_.cr);
            cv_.outline(x + 16, cy - 22, 76, 44, 8, 0xFFEECE, 0.7);
            cv_.text(x + 104, cy, i == 0 ? tr("Enchanted Valley", "Vallée enchantée") : tr("Fairy Cove", "Baie des fées"), 15,
                     hot ? 0xFFF1B6 : kWhite, Bold, Left, w - 146);
            if (theme_ == option) {
                cv_.line(x + w - 34, cy, x + w - 29, cy + 5, 0x79F6D0, 2.4);
                cv_.line(x + w - 29, cy + 5, x + w - 20, cy - 6, 0x79F6D0, 2.4);
            }
        }
    }

    void draw(double t)
    {
        drawScene(t);
        drawPanel();
        switch (screen_) {
        case Screen::List: drawList(t); break;
        case Screen::Edit: drawEdit(t); break;
        case Screen::Capture: drawCapture(t); break;
        case Screen::Test: drawTest(t); break;
        case Screen::Info: drawInfo(); break;
        }
        for (const Button &b : buttons_)
            if (b.id != BLabel && b.id != BFrom && b.id != BTo) drawButton(b);
        drawFooter(t);
        if (choosingTheme_) drawThemeMenu();
        cairo_surface_flush(cairo_get_target(cv_.cr));
    }
};

} // namespace

int runGui(const GuiOptions &opt)
{
    App app(opt);
    return app.run();
}
