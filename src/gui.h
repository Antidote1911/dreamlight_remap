#pragma once
#include <string>

struct GuiOptions {
    // Tests : rend l'écran demandé sans fenêtre, l'enregistre en PPM puis quitte.
    std::string screenshot;
    std::string screen; // list, edit, capture, test, info, copy, themes
};

// Fenêtre de réglage de Dreamlight Remap.
int runGui(const GuiOptions &opt);
