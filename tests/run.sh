#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cc -DCJSON_NESTING_LIMIT=32 -c lib/libultrahand/common/cJSON.c -o "$work/json.o"
version=$(awk '$1 == "APP_VERSION" {print $3; exit}' Makefile)
g++ -DAPP_VERSION=\"$version\" -std=c++20 -Wall -Wextra -Wno-deprecated-declarations -g \
    -Isource -Ilib/libultrahand/common tests/check.cpp source/core.cpp source/install.cpp source/network.cpp source/sd.cpp source/language.cpp source/delete.cpp source/restart.cpp boot/alerts.cpp \
    "$work/json.o" -Wl,--wrap=rename -lcurl ${MINIZIP:--lminizip} -lz -lcrypto -o "$work/test"
if [ "${1:-live}" = games-only ] || [ "${1:-live}" = live ] || [ "$1" = hos-only ]; then
    profiles=4
else
    profiles="4 6 8 10"
fi
for mb in $profiles; do
    mkdir "$work/sd-$mb"
    "$work/test" "${1:-live}" "$work/sd-$mb" "$mb"
done
