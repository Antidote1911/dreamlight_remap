# Dreamlight Remap

[![CI](https://github.com/Antidote1911/dreamlight_remap/actions/workflows/ci.yml/badge.svg)](https://github.com/Antidote1911/dreamlight_remap/actions/workflows/ci.yml)
[![Dernière version](https://img.shields.io/github/v/release/Antidote1911/dreamlight_remap?label=version&color=7953b7&labelColor=41475f)](https://github.com/Antidote1911/dreamlight_remap/releases/latest)
[![Téléchargements des versions publiées](https://img.shields.io/github/downloads/Antidote1911/dreamlight_remap/total?label=t%C3%A9l%C3%A9chargements&color=087f80&labelColor=41475f)](https://github.com/Antidote1911/dreamlight_remap/releases)
[![Licence](https://img.shields.io/badge/licence-MIT%20OR%20GPLv3-7953b7)](LICENSE)

**Windows 64 bits et Linux** · [Téléchargement et mode d’emploi](https://antidote1911.github.io/dreamlight_remap/fr.html) · [Read in English](README.md)

Personnalise les touches du clavier et les boutons de la souris dans **Disney Dreamlight Valley** sur Steam. Par exemple, tu peux utiliser un bouton latéral de la souris à la place de **E** pour interagir. Quand tu passes sur Firefox ou Discord, ce bouton reprend sa fonction habituelle. Le remappage reprend dès ton retour dans le jeu.

| Vallée enchantée | Baie des fées |
|:---:|:---:|
| [![Le château et cinq exemples de réglages, dont un bouton de souris associé à E](docs/vallee.png)](docs/vallee.png) | [![La baie au clair de lune avec son galion, ses fées et sa boussole](docs/baie.png)](docs/baie.png) |

## Télécharger Dreamlight Remap

| Système | [Dernière version](https://github.com/Antidote1911/dreamlight_remap/releases/latest) |
|---|---|
| Windows x64 | [setup.exe](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/setup.exe) · [ZIP portable](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/dreamlight-remap-windows-x64.zip) |
| Linux x86-64 | [AppImage](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/dreamlight-remap-x86_64.AppImage) · [tar.gz](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/dreamlight-remap-linux-x64.tar.gz) |

### Windows 64 bits

Lance `setup.exe`, puis ouvre **Dreamlight Remap** depuis le menu Démarrer. L’installeur NSIS utilise ton compte, sans droits administrateur. Pour la version portable, extrais toute l’archive `dreamlight-remap-windows-x64` dans un dossier permanent et ouvre `dreamlight-remap.exe`. Garde les DLL à côté de l’exécutable.

### Linux x86-64 (AppImage)

Place `dreamlight-remap-x86_64.AppImage` dans un dossier permanent. Dans ce dossier, rends le fichier exécutable et lance-le avec ton compte habituel.

```sh
chmod +x dreamlight-remap-x86_64.AppImage
./dreamlight-remap-x86_64.AppImage
```

L’interface peut s’ouvrir sans droits particuliers. Pour remapper les touches, ton compte doit pouvoir lire les périphériques de saisie et écrire dans `/dev/uinput`. **Le groupe `input` permet aux programmes lancés sous ton compte de lire toutes les saisies de la session.** Réserve cet accès à un compte de confiance.

Si ces droits manquent, sur un système utilisant systemd et udev, exécute une fois ces commandes depuis le dossier de l’AppImage.

```sh
./dreamlight-remap-x86_64.AppImage --appimage-extract 'usr/share/dreamlight-remap/*'
rules=squashfs-root/usr/share/dreamlight-remap
sudo install -Dm644 "$rules/70-dreamlight-remap.rules" /etc/udev/rules.d/70-dreamlight-remap.rules
sudo install -Dm644 "$rules/dreamlight-remap.conf" /etc/modules-load.d/dreamlight-remap.conf
sudo usermod -aG input "$USER"
```

Redémarre pour charger le module et appliquer les droits. Tu peux ensuite supprimer le dossier d’extraction `squashfs-root` créé par la commande.

## Configurer le jeu

1. Ouvre **Dreamlight Remap** et clique sur **Ajouter une touche**. Tu peux donner un nom à l’action.
2. Clique sur **J’appuie sur** et appuie sur la touche ou le bouton de souris que tu veux utiliser. Dans **Le jeu reçoit**, choisis la touche à envoyer. **Désactiver** permet de bloquer cette touche dans le jeu.
3. Clique sur **Enregistrer**, puis sur **Essayer** pour vérifier tes réglages dans la fenêtre. L’essai s’arrête quand tu changes de fenêtre ou au bout d’une minute.
4. Ouvre **Guide Steam** et clique sur **Copier la commande**. Dans la bibliothèque Steam, fais un clic droit sur le jeu, ouvre **Propriétés → Général → Options de lancement** et colle la commande copiée.

   | Système | Option de lancement |
   |---|---|
   | Windows | `"C:\Users\Alice\AppData\Local\Programs\Dreamlight Remap\dreamlight-remap.exe" run %command%` |
   | Linux (AppImage) | `"/home/alice/Applications/dreamlight-remap-x86_64.AppImage" run %command%` |
   | Linux (PATH) | `dreamlight-remap run %command%` |

   Les chemins du tableau sont des exemples. Sous Windows et avec l’AppImage, le bouton copie le chemin complet, guillemets compris. Si tu déplaces le programme, recopie la commande.

Lance le jeu depuis Steam. Tu peux fermer la fenêtre de réglage. Si tu modifies les touches pendant une partie, relance le jeu pour appliquer les changements.

## Thèmes et réglages

Clique sur **Thèmes** ou appuie sur **F2** dans l’écran principal. **Vallée enchantée** te ramène au château avec les chats et les papillons. **Baie des fées** t’emmène à bord d’un galion au clair de lune. Tu peux aussi choisir avec les flèches, valider avec Entrée ou annuler avec Échap.

Les touches sont enregistrées dans `config.json` et le thème dans `theme`. Ces fichiers se trouvent dans `%APPDATA%\dreamlight-remap` sous Windows et dans `~/.config/dreamlight-remap` sous Linux (ou `$XDG_CONFIG_HOME/dreamlight-remap`).

## Dépannage

Pour arrêter le remappage, retire l’option de lancement Steam.

### Windows

- Le lanceur ne remappe les entrées que si le processus `ddv.exe` lancé par Steam est au premier plan. Lance Steam et le jeu sans élévation de privilèges. Le journal se trouve dans `%APPDATA%\dreamlight-remap\dreamlight-remap.log`.
- Ferme le jeu et l’application avant une mise à jour ou une désinstallation. Dans les paramètres Windows, sélectionne **Applications → Applications installées → Dreamlight Remap → Désinstaller**. Les réglages sont conservés.

### Linux

- Si FUSE est indisponible, lance `./dreamlight-remap-x86_64.AppImage --appimage-extract-and-run` et ajoute aussi `--appimage-extract-and-run` avant `run` dans Steam.
- La fenêtre de réglage utilise X11 ou XWayland. Pour identifier la fenêtre active, le lanceur utilise le protocole Wayland de gestion des fenêtres quand il est disponible, puis le focus clavier X11 à défaut. Si le jeu n’est pas reconnu, les touches restent inchangées.
- Si le jeu démarre sans remappage, vérifie l’option de lancement Steam et la présence du groupe `input` dans le résultat de `id -nG`. Le journal `~/.local/state/dreamlight-remap.log` indique comment la fenêtre et les périphériques ont été détectés.
- Pour désinstaller l’application, supprime l’AppImage. Si tu as installé les deux fichiers de configuration système ci-dessus, tu peux aussi les retirer. Si aucun autre logiciel n’a besoin du groupe `input`, tu peux le quitter avec `sudo gpasswd -d "$USER" input`.

## Compilation et tests

La [CI GitHub Actions](.github/workflows/ci.yml) compile et teste les deux versions à chaque push ou pull request. Elle produit `setup.exe`, l’archive portable Windows, l’AppImage et `dreamlight-remap-linux-x64.tar.gz`. Le badge de téléchargements compte les fichiers téléchargés depuis les Releases GitHub. Les artefacts de CI sont exclus.

Sous Windows, ouvre le terminal **UCRT64** de [MSYS2](https://www.msys2.org/) et installe les dépendances.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,cairo,nsis}
```

Sous Ubuntu, installe les bibliothèques et les outils de test X11.

```sh
sudo apt install build-essential cmake ninja-build pkg-config libcairo2-dev libwayland-dev libwayland-bin libxcb1-dev xvfb xauth xdotool xclip fonts-liberation desktop-file-utils file ca-certificates
```

Depuis la racine du dépôt, sur les deux systèmes, exécute les commandes suivantes.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Sous Windows, `cmake --build build --target setup` crée l’installeur `build/setup.exe` et la version portable dans `build/portable/`.

Sous Linux x86-64, `cmake --build build --target appimage` produit `build/dreamlight-remap-x86_64.AppImage`. La première compilation de cette cible télécharge et vérifie linuxdeploy et le runtime AppImage. La CI teste aussi le guide Steam et le lancement sans FUSE.

## Licence

[MIT ou GPLv3](LICENSE), au choix. Le protocole Wayland fourni conserve sa [propre licence](LICENSES/wlr-protocols.txt). Dreamlight Remap est un projet indépendant d’[Antidote1911](https://github.com/Antidote1911).
