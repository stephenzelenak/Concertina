#!/bin/bash
set -e
cd "$(dirname "$0")"

DEST="$HOME/Library/Audio/Plug-Ins/Components"
PLUGIN="Concertina.component"

if [ ! -d "$PLUGIN" ]; then
    echo "ERROR: Concertina.component not found."
    exit 1
fi

mkdir -p "$DEST"
rm -rf "$DEST/$PLUGIN"
cp -R "$PLUGIN" "$DEST/"
xattr -cr "$DEST/$PLUGIN"

echo "Done! Restart Logic Pro and scan for new plugins."
