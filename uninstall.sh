#!/usr/bin/env bash
# Désinstalle Dreamlight Remap (garde les réglages dans ~/.config/dreamlight-remap).
set -euo pipefail
if [[ "$(readlink /usr/local/bin/remap-jeu || true)" == "dreamlight-remap" ]]; then
    sudo rm /usr/local/bin/remap-jeu
fi
sudo rm -f /usr/local/bin/dreamlight-remap \
           /usr/local/share/applications/dreamlight-remap.desktop \
           /etc/udev/rules.d/70-dreamlight-remap.rules \
           /etc/modules-load.d/dreamlight-remap.conf
sudo udevadm control --reload-rules
echo "Désinstallé. Pense à retirer l'option de lancement dans Steam."
echo "(Ton utilisateur reste dans le groupe « input » : sudo gpasswd -d $(id -un) input pour l'en retirer.)"
