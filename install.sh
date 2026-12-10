#!/bin/bash
set -e
cd "$(dirname "$0")"

rm -rf ~/Library/Audio/Plug-Ins/Components/Concertina.component
cp -ri Concertina.component ~/Library/Audio/Plug-Ins/Components/
xattr -cr ~/Library/Audio/Plug-Ins/Components/Concertina.component
echo "Done! Restart Logic Pro and scan for new plugins."
