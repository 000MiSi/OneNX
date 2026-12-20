#!/bin/sh
# Convert the original 1024 px artwork to libultrahand's packed RG BA nibbles.
set -eu
cd "$(dirname "$0")"
mkdir -p packed
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
magick OneNX.png -gravity center -crop 916x916+0+0 +repage -filter Lanczos -resize 50x50 -depth 8 RGBA:"$tmp"
test "$(wc -c < "$tmp")" -eq 10000
cp "$tmp" OneNX.rgba
chmod 644 OneNX.rgba
perl -0777 -ne 'print pack("H*", join("",map { sprintf "%x", $_ >> 4 } unpack("C*", $_)))' "$tmp" > packed/onenx.bin
test "$(wc -c < packed/onenx.bin)" -eq 5000
