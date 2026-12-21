#!/usr/bin/env bash
# Rendu déterministe, sans fenêtre ni périphériques. Les noms enregistrés par
# une autre version ne doivent pas imposer leur langue à l'interface.
set -euo pipefail
app=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export XDG_CONFIG_HOME=$tmp DREAMLIGHT_REMAP_CONFIG=$tmp/mappings.json
mkdir -p "$tmp/dreamlight-remap"
language=$tmp/dreamlight-remap/language

profile() {
    printf '{"mappings":[{"label":"Pêcher","from":275,"from_name":"%s","to":57,"to_name":"%s"}]}\n' \
        "$1" "$2" > "$DREAMLIGHT_REMAP_CONFIG"
}

profile 'Souris arrière' Espace
"$app" --screenshot "$tmp/default.ppm"
for lang in en fr unknown; do
    echo "$lang" > "$language"
    "$app" --screenshot "$tmp/$lang.ppm"
done
cmp "$tmp/default.ppm" "$tmp/en.ppm"
cmp "$tmp/unknown.ppm" "$tmp/en.ppm"
if cmp -s "$tmp/en.ppm" "$tmp/fr.ppm"; then exit 1; fi

profile 'Mouse back' Space
for lang in en fr; do
    echo "$lang" > "$language"
    "$app" --screenshot "$tmp/translated.ppm"
    cmp "$tmp/$lang.ppm" "$tmp/translated.ppm"
done
