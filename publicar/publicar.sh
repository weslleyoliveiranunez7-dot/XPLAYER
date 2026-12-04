#!/bin/sh
# Depois de compilar: monta XPlayer-1.0-Xbox360.zip na home. Leva walls/ se houver uma em xplayer/walls.
set -e
cd "$(dirname "$0")/.."
[ -f xplayer/build/xplayer.xex ] || { echo "Compile primeiro: não achei xplayer/build/xplayer.xex"; exit 1; }
rm -rf /tmp/rel && mkdir -p /tmp/rel/XPlayer
cp xplayer/build/xplayer.xex publicar/LEIA-ME.txt /tmp/rel/XPlayer/
if [ -d xplayer/walls ]; then cp -r xplayer/walls /tmp/rel/XPlayer/; else echo "Aviso: sem wallpapers no pacote."; fi
rm -f "$HOME/XPlayer-1.0-Xbox360.zip"
(cd /tmp/rel && zip -qr "$HOME/XPlayer-1.0-Xbox360.zip" XPlayer)
echo "Pronto: $HOME/XPlayer-1.0-Xbox360.zip"
