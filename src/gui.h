#pragma once
#include <filesystem>
#include <string>

struct GuiOptions {
    // Tests : rend l'écran demandé sans fenêtre, l'enregistre en PPM puis quitte.
    std::filesystem::path screenshot;
    std::string screen; // list, new, edit, capture, test, info, copy, themes
};

// Fenêtre de réglage de Dreamlight Remap.
int runGui(const GuiOptions &opt);
