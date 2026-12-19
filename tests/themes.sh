#!/usr/bin/env bash
# À lancer sous Xvfb. Le test utilise un profil temporaire et ne lance pas la capture evdev.
set -euo pipefail
app=$1
tmp=$(mktemp -d)
export XDG_CONFIG_HOME=$tmp DREAMLIGHT_REMAP_CONFIG=$tmp/mappings.json DREAMLIGHT_SCALE=1
theme=$tmp/dreamlight-remap/theme
trap 'if [[ -n ${pid:-} ]]; then kill "$pid" 2>/dev/null || true; fi; rm -rf "$tmp"' EXIT

start_app() {
    "$app" &
    pid=$!
    window=$(xdotool search --sync --onlyvisible --class '^dreamlight-remap$' | head -1)
    xdotool windowfocus "$window"
}
click_at() {
    xdotool mousemove --window "$window" "$1" "$2" click 1
}
close_app() {
    click_at 734 26
    wait "$pid"
    pid=
}
wait_for_theme() {
    for attempt in {1..100}; do
        if [[ -f $theme ]] && grep -qx "$1" "$theme"; then return 0; fi
        sleep 0.02
    done
    echo "Thème attendu : $1" >&2
    return 1
}

start_app
click_at 278 470
xdotool type 'Interagir'
click_at 505 580
click_at 412 515
wait_for_theme baie
[[ ! -e $DREAMLIGHT_REMAP_CONFIG ]]
click_at 360 332
xdotool key z
click_at 360 397
xdotool key e
click_at 452 471
grep -q '"label": "Interagir"' "$DREAMLIGHT_REMAP_CONFIG"
cp "$DREAMLIGHT_REMAP_CONFIG" "$tmp/before"
close_app

# La sélection restaurée doit être la baie. La flèche passe donc à la vallée.
start_app
xdotool key F2 Up Return
wait_for_theme vallee
click_at 505 580
xdotool key Down Escape
close_app
grep -qx vallee "$theme"
cmp "$DREAMLIGHT_REMAP_CONFIG" "$tmp/before"
