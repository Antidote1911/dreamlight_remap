# Dreamlight Remap

[![CI](https://github.com/Antidote1911/dreamlight_remap/actions/workflows/ci.yml/badge.svg)](https://github.com/Antidote1911/dreamlight_remap/actions/workflows/ci.yml)
[![Latest version](https://img.shields.io/github/v/release/Antidote1911/dreamlight_remap?label=version&color=7953b7&labelColor=41475f)](https://github.com/Antidote1911/dreamlight_remap/releases/latest)
[![Release downloads](https://img.shields.io/github/downloads/Antidote1911/dreamlight_remap/total?label=downloads&color=087f80&labelColor=41475f)](https://github.com/Antidote1911/dreamlight_remap/releases)
[![License](https://img.shields.io/badge/license-MIT%20OR%20GPLv3-7953b7)](LICENSE)

**Windows x64 and Linux** · [Download and quick guide](https://antidote1911.github.io/dreamlight_remap/) · [Lire en français](README.fr.md)

Remap keyboard keys and mouse buttons for **Disney Dreamlight Valley** on Steam. For example, you can make a side mouse button send **E** to interact. Switch to Firefox or Discord and the button works as usual. Return to the game and your mapping is active again.

| Enchanted Valley | Fairy Cove |
|:---:|:---:|
| [![Five example mappings in Enchanted Valley, including a side mouse button mapped to E](docs/images/en/mappings.webp)](docs/images/en/mappings.webp) | [![The same mappings in Fairy Cove, with a moonlit pirate ship](docs/images/en/mappings-night.webp)](docs/images/en/mappings-night.webp) |

## Download Dreamlight Remap

| System | [Latest release](https://github.com/Antidote1911/dreamlight_remap/releases/latest) |
|---|---|
| Windows x64 | [setup.exe](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/setup.exe) · [Portable ZIP](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/dreamlight-remap-windows-x64.zip) |
| Linux x86-64 | [AppImage](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/dreamlight-remap-x86_64.AppImage) · [tar.gz](https://github.com/Antidote1911/dreamlight_remap/releases/latest/download/dreamlight-remap-linux-x64.tar.gz) |

### Windows x64

Run `setup.exe`, then open **Dreamlight Remap** from the Start menu. The NSIS installer installs the app for your account without administrator privileges. For a portable copy, extract the entire `dreamlight-remap-windows-x64` archive to a permanent folder and open `dreamlight-remap.exe`. Keep the DLLs next to the executable.

### Linux x86-64 (AppImage)

Save `dreamlight-remap-x86_64.AppImage` in a permanent folder. From that folder, make the file executable and run it as your usual user.

```sh
chmod +x dreamlight-remap-x86_64.AppImage
./dreamlight-remap-x86_64.AppImage
```

The settings window needs no special permissions. To remap keys, your account needs to read input devices and write to `/dev/uinput`. **Membership in the `input` group lets programs running as your user read input across the session.** Only grant this access to a trusted account.

If you lack these permissions and your system uses systemd and udev, run these commands once from the AppImage folder.

```sh
./dreamlight-remap-x86_64.AppImage --appimage-extract 'usr/share/dreamlight-remap/*'
rules=squashfs-root/usr/share/dreamlight-remap
sudo install -Dm644 "$rules/70-dreamlight-remap.rules" /etc/udev/rules.d/70-dreamlight-remap.rules
sudo install -Dm644 "$rules/dreamlight-remap.conf" /etc/modules-load.d/dreamlight-remap.conf
sudo usermod -aG input "$USER"
```

Reboot to load the module and apply the permissions. You can then remove the `squashfs-root` folder created by the extraction command.

## Set up the game

Dreamlight Remap opens in **English** by default. Click **Français** at the bottom of the window to switch to French. Click **English** to switch back. You can also press **F3** on the main screen. The app remembers your choice and keeps your mappings and action names.

1. Click **Add mapping**. Optionally, name the action, for example **Interact**.
2. Click **Choose a key** next to **I press**, then press a key or click a mouse button inside the box. Next to **Game receives**, select the key you want to send, such as **E**. Choose **Disable** to block the input in the game.
3. Click **Save**, then **Test** to try your mappings in the app. The test stops when you switch windows or after one minute.
4. Open **Steam guide** and click **Copy command**. In your Steam library, right-click the game, go to **Properties → General → Launch Options** and paste the copied command.

   | System | Launch option |
   |---|---|
   | Windows | `"C:\Users\Alice\AppData\Local\Programs\Dreamlight Remap\dreamlight-remap.exe" run %command%` |
   | Linux (AppImage) | `"/home/alice/Applications/dreamlight-remap-x86_64.AppImage" run %command%` |
   | Linux (PATH) | `dreamlight-remap run %command%` |

   The paths above are examples. On Windows and with the AppImage, the button copies the full path, including quotes. Copy the command again if you move the app.

Launch the game from Steam. You can close the settings window. Restart the game to pick up any changes made while it was running.

## Themes and settings

Click **Themes** or press **F2** on the main screen. Choose **Enchanted Valley** for the castle, cats and butterflies, or **Fairy Cove** for the pirate ship, lanterns and fairies. You can use the arrow keys and Enter, or Escape to cancel.

The app saves mappings in `config.json`, the theme in `theme` and the language in `language` (`en` or `fr`). Look in `%APPDATA%\dreamlight-remap` on Windows or `~/.config/dreamlight-remap` on Linux (or `$XDG_CONFIG_HOME/dreamlight-remap`).

## Troubleshooting

Remove the Steam launch option to stop using the remapper.

### Windows

- The launcher only remaps input while the `ddv.exe` process launched through Steam is in the foreground. Run Steam and the game without administrator privileges. Check `%APPDATA%\dreamlight-remap\dreamlight-remap.log` for diagnostics.
- Close the game and the app before updating or uninstalling. In Windows Settings, select **Apps → Installed apps → Dreamlight Remap → Uninstall**. Your settings are preserved.

### Linux

- If FUSE is unavailable, run `./dreamlight-remap-x86_64.AppImage --appimage-extract-and-run` and also insert `--appimage-extract-and-run` before `run` in Steam.
- The settings window uses X11 or XWayland. The launcher checks focus through the Wayland foreign toplevel protocol when available, with X11 keyboard focus as a fallback. If it cannot identify the game window, it leaves your keys unchanged.
- If the game starts without your mappings, check the Steam launch option, run `id -nG` to check for `input`, and see `~/.local/state/dreamlight-remap.log` for device and focus diagnostics.
- To uninstall, delete the AppImage. If you installed the two system configuration files above, you can also remove them. Remove your account from the input group with `sudo gpasswd -d "$USER" input` only if you no longer need it for any other program.

## Build and test

[GitHub Actions](.github/workflows/ci.yml) builds and tests both versions on pushes and pull requests. It produces `setup.exe`, the portable Windows archive, the AppImage and `dreamlight-remap-linux-x64.tar.gz`. The downloads badge counts files downloaded from GitHub Releases. CI artifacts are excluded.

On Windows, install the dependencies in the [MSYS2](https://www.msys2.org/) **UCRT64** shell.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,cairo,nsis}
```

On Ubuntu, install the libraries and X11 test tools.

```sh
sudo apt install build-essential cmake ninja-build pkg-config libcairo2-dev libwayland-dev libwayland-bin libxcb1-dev xvfb xauth xdotool xclip fonts-liberation desktop-file-utils file ca-certificates
```

Run these commands from the repository root on either system.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows, `cmake --build build --target setup` creates the installer at `build/setup.exe` and the portable version in `build/portable/`.

On Linux x86-64, `cmake --build build --target appimage` produces `build/dreamlight-remap-x86_64.AppImage`. The first build of this target downloads and verifies linuxdeploy and the AppImage runtime. CI also tests the Steam guide and launching without FUSE.

To refresh the README and website screenshots, run `tools/screenshots.sh build/dreamlight-remap` on Linux with ImageMagick 7. It renders both languages and themes using a temporary profile.

## License

[MIT or GPLv3](LICENSE), at your choice. The bundled Wayland protocol has its [own license](LICENSES/wlr-protocols.txt). Dreamlight Remap is an independent project by [Antidote1911](https://github.com/Antidote1911).
