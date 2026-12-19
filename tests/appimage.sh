#!/usr/bin/env bash
# Sous Xvfb, sans périphérique à capturer ni profil personnel.
set -euo pipefail
tmp=$(mktemp -d)
trap 'if [[ -n ${pid:-} ]]; then kill "$pid" 2>/dev/null || true; fi; rm -rf "$tmp"' EXIT
export XDG_CONFIG_HOME=$tmp XDG_STATE_HOME=$tmp DREAMLIGHT_REMAP_CONFIG=$tmp/mappings.json DREAMLIGHT_SCALE=1
image="$tmp/Jeux préférés/Dreamlight Remap.AppImage"
install -Dm755 "$1" "$image"
cd "$tmp"

"$image" --appimage-extract 'usr/share/dreamlight-remap/*'
test -s squashfs-root/usr/share/dreamlight-remap/70-dreamlight-remap.rules
test -s squashfs-root/usr/share/dreamlight-remap/dreamlight-remap.conf

# L'option Steam doit rester utilisable après démontage de l'AppImage.
"$image" --appimage-extract-and-run &
pid=$!
window=$(xdotool search --sync --onlyvisible --class '^dreamlight-remap$' | head -1)
xdotool windowfocus "$window"
xdotool mousemove --window "$window" 615 193 click 1
xdotool mousemove --window "$window" 315 473 click 1
for attempt in {1..50}; do
    if option=$(xclip -selection clipboard -o 2>/dev/null); then break; fi
    sleep 0.05
done
[[ $option == "\"$image\" run %command%" ]]
xdotool mousemove --window "$window" 734 26 click 1
wait "$pid"
pid=

status=0
"$image" --appimage-extract-and-run run /bin/sh -c '
    test "$1" = "argument with spaces" || exit 1
    test -z "${APPDIR-}${APPIMAGE-}${DREAMLIGHT_REMAP_APPIMAGE-}" || exit 2
    exit 23
' game 'argument with spaces' || status=$?
[[ $status == 23 ]]
