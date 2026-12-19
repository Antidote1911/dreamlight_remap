// Fenêtre minimale à tampon d'image logiciel (pixels 0x00RRGGBB), sans aucune bibliothèque :
// le protocole X11 est parlé directement sur le socket (fonctionne sous Wayland via XWayland).
// Reprise du trainer de DollyDbg, avec en plus : disposition du clavier, tous les boutons de la
// souris et presse-papiers.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct WinEvent {
    enum Type { Close, MouseDown, MouseMove, MouseLeave, Wheel, Key, FocusOut } type;
    int x = 0, y = 0;
    int value = 0;      // Wheel : +1 haut / -1 bas ; Key : code evdev ; MouseDown : bouton X11 (1, 2, 3, 8, 9)
    unsigned state = 0; // Key : état X11 (1 = Maj, 2 = Verr. Maj, 4 = Ctrl, 8 = Alt, 0x80 = Alt Gr)
};

class Window {
public:
    Window();
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Fenêtre sans bordure, de taille fixe.
    bool open(int width, int height, const std::string& title);
    // Zone servant de barre de titre : un clic gauche y déplace la fenêtre.
    void setDragArea(int x0, int y0, int x1, int y1);
    void minimize();
    void close();
    // false si la connexion au serveur d'affichage est perdue.
    bool poll(std::vector<WinEvent>& events);
    void present(const uint32_t* pixels);

    // Caractère Unicode produit par une touche selon la disposition du clavier (0 si aucun).
    uint32_t keyChar(int evdevCode, unsigned state) const;
    // Keysym X11 de la touche, sans modificateur (0 si inconnu).
    uint32_t keysym(int evdevCode) const;
    // Met un texte dans le presse-papiers (servi tant que la fenêtre est ouverte).
    void setClipboard(const std::string& text);

private:
    struct Impl;
    Impl* d_ = nullptr;
};
