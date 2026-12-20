#!/bin/sh
# card.sh IMAGE [--no-chess] [FILE...]
#
# Makes IMAGE a fresh FAT32 card of 64 MB, as the MEGA65's SD card is
# for niceemu --sd0, with the folder NICE, and in it CHESS, the folder
# of nice_chess's files, unless --no-chess, and the FILEs copied into
# it. Needs mkfs.fat and mtools.
set -eu
img=$1
shift
chess=1
if [ "${1:-}" = --no-chess ]; then
    chess=
    shift
fi
rm -f "$img"
mkfs.fat -C -F 32 "$img" 65536 > /dev/null
mmd -i "$img" ::NICE
if [ -n "$chess" ]; then
    mmd -i "$img" ::NICE/CHESS
    for f in "$@"; do
        mcopy -i "$img" "$f" "::NICE/CHESS/$(basename "$f")"
    done
fi
