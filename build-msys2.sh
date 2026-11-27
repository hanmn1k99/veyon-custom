#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$SCRIPT_DIR/veyon"
BLD="$SCRIPT_DIR/build"

mkdir -p "$BLD"

cmake -S "$SRC" -B "$BLD" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DWITH_BUNDLED_LIBVNC=ON \
    -DWITH_QT6=ON \
    -DWITH_TRANSLATIONS=OFF \
    -DWITH_PCH=ON \
    -DWITH_UNITY_BUILD=OFF

ninja -C "$BLD"
