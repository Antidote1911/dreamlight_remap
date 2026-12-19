# Dreamlight Remap

**Linux only for now** · [Lire en français](README.fr.md)

Remap keyboard keys and mouse buttons for **Disney Dreamlight Valley** on Steam. For example, you can make a side mouse button send **E** to interact. Switch to Firefox or Discord and the button works as usual. Return to the game and your mapping is active again.

| Vallée enchantée | Baie des fées |
|:---:|:---:|
| [![Daytime theme showing five example mappings, including a mouse button mapped to E](docs/vallee.png)](docs/vallee.png) | [![Moonlit pirate theme with a ship, fairies and a compass](docs/baie.png)](docs/baie.png) |

## Install

Choose one installation method. The app needs access to Linux input devices and `/dev/uinput` to forward keys and clicks. **Membership in the `input` group lets programs running as your user read input across the session.** Only grant this access to a trusted account.

### Packarch

With the Packarch repository enabled, install the package and add your account to the input group.

```sh
sudo pacman -Syu dreamlight-remap
sudo usermod -aG input "$USER"
```

Reboot once to apply the group membership and load the virtual input driver.

### Switch from a manual installation to Packarch

If you used `./install.sh`, the old executable in `/usr/local/bin` can take priority over the package in `/usr/bin`. Installing with `yay` leaves the manual copy in place.

1. Close the game and Dreamlight Remap. With the Packarch repository enabled, run `yay -Syu packarch/dreamlight-remap`. Check that `pacman -Q dreamlight-remap` reports the installed version before continuing.
2. In your original source folder, run `./uninstall.sh`. If you no longer have that folder, use the [uninstall script from this repository](https://github.com/Antidote1911/dreamlight_remap/blob/master/uninstall.sh). It removes the manual installation and keeps your mappings, theme and group membership.
3. Keep `dreamlight-remap run %command%` in Steam. Replace the old `remap-jeu "Dreamlight" %command%` option if you used it. In a new terminal, `command -v dreamlight-remap` should print `/usr/bin/dreamlight-remap`.

### From source

Run the installer as your regular user. It uses `sudo` for dependencies, system files and input permissions.

```sh
git clone https://github.com/Antidote1911/dreamlight_remap.git
cd dreamlight_remap
./install.sh
```

If the installer added you to the input group, sign out and back in before continuing.

## Set up the game

The settings window is in French.

1. Open **Dreamlight Remap** and click **Ajouter une touche**. Give the action a name if you like.
2. Click **J’appuie sur** and press the key or mouse button you want to use. Under **Le jeu reçoit**, choose what the game should receive. **Désactiver** suppresses that input in the game.
3. Click **Enregistrer**. Use **Essayer** to test your mappings in the app. The test stops when you switch windows or after one minute.
4. Open **Guide Steam** and click **Copier la commande**. In the Steam library, right-click the game, go to **Properties → General → Launch Options** and paste the following line.

   ```text
   dreamlight-remap run %command%
   ```

Launch the game from Steam. You can close the settings window. Restart the game to pick up any changes made while it was running.

## Themes and settings

Click **Thèmes** or press **F2** on the main screen. Choose **Vallée enchantée** for the castle, cats and butterflies, or **Baie des fées** for the pirate ship, lanterns and fairies. You can use the arrow keys and Enter, or Escape to cancel.

The app saves the mappings in `~/.config/dreamlight-remap/config.json` and the theme separately in `~/.config/dreamlight-remap/theme`. It respects `XDG_CONFIG_HOME`.

## Troubleshooting

- The settings window uses X11 or XWayland. The launcher checks focus through the Wayland foreign toplevel protocol when available, with X11 keyboard focus as a fallback. If it cannot identify the game window, it leaves your keys unchanged.
- If the game starts without your mappings, check the Steam launch option, run `id -nG` to check for `input`, and see `~/.local/state/dreamlight-remap.log` for device and focus diagnostics.
- To stop using the remapper, remove the launch option from Steam. Uninstall with `sudo pacman -R dreamlight-remap` on Packarch or `./uninstall.sh` for a source installation. Remove your account from the input group with `sudo gpasswd -d "$USER" input` only if you no longer need it for any other program.

## License

[MIT or GPLv3](LICENSE), at your choice. The bundled Wayland protocol has its [own license](LICENSES/wlr-protocols.txt). Dreamlight Remap is an independent project by [Antidote1911](https://github.com/Antidote1911).
