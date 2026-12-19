# Dreamlight Remap

**Linux uniquement pour le moment** · [Read in English](README.md)

Personnalise les touches du clavier et les boutons de la souris dans **Disney Dreamlight Valley** sur Steam. Par exemple, tu peux utiliser un bouton latéral de la souris à la place de **E** pour interagir. Quand tu passes sur Firefox ou Discord, ce bouton reprend sa fonction habituelle. Le remappage reprend dès ton retour dans le jeu.

| Vallée enchantée | Baie des fées |
|:---:|:---:|
| [![Le château et cinq exemples de réglages, dont un bouton de souris associé à E](docs/vallee.png)](docs/vallee.png) | [![La baie au clair de lune avec son galion, ses fées et sa boussole](docs/baie.png)](docs/baie.png) |

## Installation

Choisis une seule méthode. L’application utilise les périphériques d’entrée de Linux et `/dev/uinput` pour transmettre les touches et les clics. **Le groupe `input` permet aux programmes lancés sous ton compte de lire les saisies de toute la session.** Réserve cet accès à un compte de confiance.

### Sur Packarch

Si le dépôt Packarch est activé, installe le paquet puis ajoute ton compte au groupe `input`.

```sh
sudo pacman -Syu dreamlight-remap
sudo usermod -aG input "$USER"
```

Redémarre une fois pour prendre en compte le changement de groupe et charger le pilote des périphériques virtuels.

### Passer d’une installation manuelle au paquet Packarch

Si tu as utilisé `./install.sh`, l’ancien programme dans `/usr/local/bin` peut rester prioritaire sur celui du paquet dans `/usr/bin`. L’installation avec `yay` laisse la copie manuelle en place.

1. Ferme le jeu et Dreamlight Remap. Avec le dépôt Packarch activé, lance `yay -Syu packarch/dreamlight-remap`. Vérifie que `pacman -Q dreamlight-remap` affiche la version installée avant de continuer.
2. Dans le dossier des sources de l’ancienne installation, lance `./uninstall.sh`. Si tu n’as plus ce dossier, utilise le [script de désinstallation du dépôt](https://github.com/Antidote1911/dreamlight_remap/blob/master/uninstall.sh). Il retire la copie manuelle et conserve tes touches, ton thème et ton appartenance au groupe `input`.
3. Garde `dreamlight-remap run %command%` dans Steam. Si tu utilisais encore `remap-jeu "Dreamlight" %command%`, remplace cette ancienne option. Dans un nouveau terminal, `command -v dreamlight-remap` doit afficher `/usr/bin/dreamlight-remap`.

### Depuis les sources

Lance le script avec ton compte habituel. Il utilise `sudo` pour installer les dépendances, copier les fichiers système et configurer les droits d’accès.

```sh
git clone https://github.com/Antidote1911/dreamlight_remap.git
cd dreamlight_remap
./install.sh
```

Si le script vient de t’ajouter au groupe `input`, déconnecte-toi puis reconnecte-toi avant de continuer.

## Configurer le jeu

1. Ouvre **Dreamlight Remap** et clique sur **Ajouter une touche**. Tu peux donner un nom à l’action.
2. Clique sur **J’appuie sur** et appuie sur la touche ou le bouton de souris que tu veux utiliser. Dans **Le jeu reçoit**, choisis la touche à envoyer. **Désactiver** permet de bloquer cette touche dans le jeu.
3. Clique sur **Enregistrer**, puis sur **Essayer** pour vérifier tes réglages dans la fenêtre. L’essai s’arrête quand tu changes de fenêtre ou au bout d’une minute.
4. Ouvre **Guide Steam** et clique sur **Copier la commande**. Dans la bibliothèque Steam, fais un clic droit sur le jeu, ouvre **Propriétés → Général → Options de lancement** et colle la ligne suivante.

   ```text
   dreamlight-remap run %command%
   ```

Lance le jeu depuis Steam. Tu peux fermer la fenêtre de réglage. Si tu modifies les touches pendant une partie, relance le jeu pour appliquer les changements.

## Thèmes et réglages

Clique sur **Thèmes** ou appuie sur **F2** dans l’écran principal. **Vallée enchantée** te ramène au château avec les chats et les papillons. **Baie des fées** t’emmène à bord d’un galion au clair de lune. Tu peux aussi choisir avec les flèches, valider avec Entrée ou annuler avec Échap.

Les touches sont enregistrées dans `~/.config/dreamlight-remap/config.json` et le thème dans `~/.config/dreamlight-remap/theme`. L’application respecte `XDG_CONFIG_HOME`.

## Dépannage

- La fenêtre de réglage utilise X11 ou XWayland. Pour identifier la fenêtre active, le lanceur utilise le protocole Wayland de gestion des fenêtres quand il est disponible, puis le focus clavier X11 à défaut. Si le jeu n’est pas reconnu, les touches restent inchangées.
- Si le jeu démarre sans remappage, vérifie l’option de lancement Steam et la présence du groupe `input` dans le résultat de `id -nG`. Le journal `~/.local/state/dreamlight-remap.log` indique comment la fenêtre et les périphériques ont été détectés.
- Pour arrêter le remappage, retire l’option de lancement Steam. Désinstalle le paquet avec `sudo pacman -R dreamlight-remap` sur Packarch ou lance `./uninstall.sh` pour une installation depuis les sources. Si aucun autre logiciel n’a besoin du groupe `input`, tu peux le quitter avec `sudo gpasswd -d "$USER" input`.

## Licence

[MIT ou GPLv3](LICENSE), au choix. Le protocole Wayland fourni conserve sa [propre licence](LICENSES/wlr-protocols.txt). Dreamlight Remap est un projet indépendant d’[Antidote1911](https://github.com/Antidote1911).
