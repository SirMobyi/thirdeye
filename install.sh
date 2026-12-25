#!/bin/bash
# Installs ThirdEye for the current user. No admin password, no login, nothing sent anywhere.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
[ -d "$HERE/ThirdEye.vst3" ] || [ ! -d "$HERE/build/ThirdEye.vst3" ] || HERE="$HERE/build"
DEST="$HOME/Library/Audio/Plug-Ins/VST3"
[ -d "$HERE/ThirdEye.vst3" ] || { echo "ThirdEye.vst3 is not next to this script. Unzip the whole folder first."; exit 1; }
mkdir -p "$DEST"
rm -rf "$DEST/ThirdEye.vst3"
cp -R "$HERE/ThirdEye.vst3" "$DEST/"
chmod +x "$DEST/ThirdEye.vst3/Contents/MacOS/ThirdEye"
xattr -cr "$DEST/ThirdEye.vst3"                          # clears the "downloaded from the internet" flag on this plugin only
codesign --force --sign - "$DEST/ThirdEye.vst3"          # signs it locally on this Mac
codesign --verify "$DEST/ThirdEye.vst3" && echo "Installed. In Live: Settings > Plug-Ins > turn on VST3 System Folders, then Rescan."
