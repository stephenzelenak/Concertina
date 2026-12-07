#!/bin/bash
cp -ri Concertina.component ~/Library/Audio/Plug-Ins/Components/
xattr -cr ~/Library/Audio/Plug-Ins/Components/Concertina.component
echo "Done! Restart Logic Pro and scan for new plugins."
