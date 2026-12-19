#!/usr/bin/env bash
# Installe Dreamlight Remap. À lancer depuis ce dossier :  ./install.sh
set -euo pipefail
cd "$(dirname "$0")"

if [ "$(id -u)" -eq 0 ]; then
    echo "Lance ce script en utilisateur normal (il demandera le mot de passe lui-même)."
    exit 1
fi
USER_NAME="$(id -un)"

echo "==> Installation des outils de compilation (CMake, compilateur C/C++)"
if command -v pacman >/dev/null; then
    sudo pacman -S --needed --noconfirm base-devel cmake ninja libxcb wayland cairo ttf-liberation
elif command -v apt-get >/dev/null; then
    sudo apt-get install -y build-essential cmake ninja-build pkg-config libxcb1-dev libwayland-dev libwayland-bin libcairo2-dev fonts-liberation
elif command -v dnf >/dev/null; then
    sudo dnf install -y gcc gcc-c++ cmake ninja-build pkgconf-pkg-config libxcb-devel wayland-devel wayland-scanner cairo-devel liberation-serif-fonts
else
    echo "Gestionnaire de paquets inconnu : installe CMake, Ninja et un compilateur C/C++ à la main."
fi

echo "==> Compilation"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build

echo "==> Copie du programme"
sudo cmake --install build

# Garder l'ancienne option de lancement si elle est encore utilisée.
if ! command -v remap-jeu >/dev/null && \
    grep -Fqs 'remap-jeu \"Dreamlight\" %command%' "$HOME"/.local/share/Steam/userdata/*/config/localconfig.vdf; then
    sudo ln -s dreamlight-remap /usr/local/bin/remap-jeu
fi

echo "==> Droits d'accès au clavier et à la souris"
sudo install -Dm644 data/70-dreamlight-remap.rules /etc/udev/rules.d/70-dreamlight-remap.rules
sudo install -Dm644 data/dreamlight-remap.conf /etc/modules-load.d/dreamlight-remap.conf
sudo modprobe uinput
sudo udevadm control --reload-rules
sudo udevadm trigger --name-match=uinput || true

NEED_RELOGIN=0
if ! id -nG "$USER_NAME" | tr ' ' '\n' | grep -qx input; then
    sudo usermod -aG input "$USER_NAME"
    NEED_RELOGIN=1
fi

echo
echo "✅ Installé !"
echo "   1. Ouvre « Dreamlight Remap » depuis le menu des applications pour choisir tes touches."
echo "   2. Dans Steam : clic droit sur Disney Dreamlight Valley → Propriétés → Options de lancement :"
echo "         dreamlight-remap run %command%"
if [ "$NEED_RELOGIN" -eq 1 ]; then
    echo
    echo "⚠️  Déconnecte-toi puis reconnecte-toi (ou redémarre) avant d'utiliser l'outil."
fi
