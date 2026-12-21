#!/usr/bin/env bash
# Génère les captures des README et du site avec le binaire Linux et ImageMagick 7.
set -euo pipefail
app=${1:-build/dreamlight-remap}
images=$(dirname "$0")/../docs/images
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export XDG_CONFIG_HOME=$tmp DREAMLIGHT_REMAP_CONFIG=$tmp/mappings.json DREAMLIGHT_T=1.75
unset DREAMLIGHT_ACCENT DREAMLIGHT_REMAP_APPIMAGE
settings=$tmp/dreamlight-remap
mkdir -p "$settings"

render() {
    "$app" --screen "$1" --screenshot "$tmp/screen.ppm"
    magick "$tmp/screen.ppm" -strip -quality 96 "$images/$lang/$2$suffix.webp"
}

for lang in en fr; do
    mkdir -p "$images/$lang"
    echo "$lang" > "$settings/language"
    if [[ $lang == en ]]; then
        labels=(Interact "Move forward" "Move left" Run "Caps Lock")
        forward=W left=A
    else
        labels=(Interagir Avancer "Aller à gauche" Courir Verrouillage)
        forward=Z left=Q
    fi
    # Les caractères dépendent du clavier (QWERTY ou AZERTY), les codes physiques sont communs.
    cat > "$tmp/mappings.json" <<JSON
{"mappings":[
    {"label":"${labels[0]}","from":275,"to":18,"to_name":"E"},
    {"label":"${labels[1]}","from":17,"from_name":"$forward","to":103},
    {"label":"${labels[2]}","from":30,"from_name":"$left","to":105},
    {"label":"${labels[3]}","from":57,"to":42},
    {"label":"${labels[4]}","from":58,"to":0}
]}
JSON
    for theme in vallee baie; do
        echo "$theme" > "$settings/theme"
        suffix=
        if [[ $theme == baie ]]; then suffix=-night; fi
        DREAMLIGHT_REMAP_CONFIG=$tmp/empty.json render list welcome
        render list mappings
        render new example
        render info steam
    done
done
