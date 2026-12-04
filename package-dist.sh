#!/usr/bin/env bash
set -e

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$ROOT/veyon"
BLD="$ROOT/build"
DIST="$ROOT/dist"

rm -rf "$DIST"
mkdir -p "$DIST/plugins" "$DIST/crypto" "$DIST/translations" "$DIST/interception" "$DIST/nsis"

cp "$BLD/core/veyon-core.dll" "$DIST/"
cp "$BLD/master/veyon-master.exe" "$DIST/"
cp "$BLD/configurator/veyon-configurator.exe" "$DIST/"
cp "$BLD/cli/veyon-cli.exe" "$BLD/cli/veyon-wcli.exe" "$DIST/"
cp "$BLD/server/veyon-server.exe" "$DIST/"
cp "$BLD/service/veyon-service.exe" "$DIST/"
cp "$BLD/worker/veyon-worker.exe" "$DIST/"

find "$BLD/plugins" -name '*.dll' -exec cp {} "$DIST/plugins/" \;

# Compile English (veyon.qm) and Vietnamese (veyon_vi.qm) translations
lrelease "$SRC/translations/veyon.ts" -qm "$DIST/translations/veyon.qm"
lrelease "$SRC/translations/veyon_vi.ts" -qm "$DIST/translations/veyon_vi.qm"

windeployqt6 --no-translations --no-opengl-sw --dir "$DIST" \
    "$DIST/veyon-master.exe" "$DIST/veyon-core.dll" "$DIST/plugins/"*.dll

# Copy all UCRT64 DLL dependencies required by binaries and plugins
ldd "$DIST/"*.exe "$DIST/"*.dll "$DIST/plugins/"*.dll 2>/dev/null \
    | awk '/\/ucrt64\/bin\// {print $3}' | sort -u \
    | while read -r dep; do
        if [ -f "$dep" ]; then
            cp -n "$dep" "$DIST/"
        fi
    done

if [ -d "/ucrt64/share/qt6/plugins/crypto" ]; then
    cp /ucrt64/share/qt6/plugins/crypto/*.dll "$DIST/crypto/"
fi

# Files required for official Veyon NSIS installer
cp "$SRC/COPYING" "$DIST/COPYING"
cp "$SRC/COPYING" "$DIST/LICENSE.TXT"
cp "$SRC/README.md" "$DIST/README.TXT"
cp "$SRC/3rdparty/interception/"* "$DIST/interception/"
cp "$SRC/nsis/"*.bmp "$SRC/nsis/"*.ico "$DIST/nsis/"
cp "$SRC/master/data/veyon-master.ico" "$DIST/nsis/veyon-master.ico"
cp "$BLD/nsis/veyon.nsi" "$DIST/veyon.nsi"

if [ -f "$ROOT/HDSD.md" ]; then
    cp "$ROOT/HDSD.md" "$DIST/HDSD.md"
fi

# Convert forward slashes in File directives to backslashes for Windows makensis.exe
sed -i 's|nsis/|nsis\\|g; s|plugins/|plugins\\|g; s|translations/|translations\\|g; s|crypto/|crypto\\|g; s|imageformats/|imageformats\\|g; s|platforms/|platforms\\|g; s|styles/|styles\\|g; s|tls/|tls\\|g; s|interception/|interception\\|g' "$DIST/veyon.nsi"

# Build official-style NSIS Windows Setup installer (.exe)
echo "=== Building NSIS Setup Installer (.exe) ==="
(cd "$DIST" && makensis veyon.nsi)
mv "$DIST/"veyon-custom-*.exe "$ROOT/"

# Clean NSIS temporary assets from portable dist/
rm -rf "$DIST/nsis" "$DIST/veyon.nsi" "$DIST/COPYING"

echo "=== Packaged successfully ==="
ls -lh "$ROOT/"veyon-custom-*.exe "$DIST/veyon-master.exe" "$DIST/plugins/webapi.dll"
