#!/usr/bin/env bash
set -e

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$ROOT/veyon"
BLD="$ROOT/build"
DIST="$ROOT/dist"

rm -rf "$DIST"
mkdir -p "$DIST/plugins" "$DIST/crypto" "$DIST/translations"

cp "$BLD/core/veyon-core.dll" "$DIST/"
cp "$BLD/master/veyon-master.exe" "$DIST/"
cp "$BLD/configurator/veyon-configurator.exe" "$DIST/"
cp "$BLD/cli/veyon-cli.exe" "$BLD/cli/veyon-wcli.exe" "$DIST/"
cp "$BLD/server/veyon-server.exe" "$DIST/"
cp "$BLD/service/veyon-service.exe" "$DIST/"
cp "$BLD/worker/veyon-worker.exe" "$DIST/"

find "$BLD/plugins" -name '*.dll' -exec cp {} "$DIST/plugins/" \;

# Compile Vietnamese translation (.ts -> .qm) for Master, Configurator and all custom plugins
lrelease "$SRC/translations/veyon_vi.ts" -qm "$DIST/translations/veyon_vi.qm"
cp "$DIST/translations/veyon_vi.qm" "$DIST/translations/veyon_vi_VN.qm"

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

if [ -f "$ROOT/HDSD.md" ]; then
    cp "$ROOT/HDSD.md" "$DIST/HDSD.md"
fi

if [ -f "$ROOT/Start-Mobile-Server.bat" ]; then
    cp "$ROOT/Start-Mobile-Server.bat" "$DIST/Start-Mobile-Server.bat"
fi

echo "=== Packaged successfully into $DIST ==="
ls -lh "$DIST/veyon-master.exe" "$DIST/veyon-configurator.exe" "$DIST/translations/veyon_vi.qm" \
    "$DIST/plugins/powercontrol.dll" "$DIST/plugins/desktopservices.dll" \
    "$DIST/plugins/internetcontrol.dll" "$DIST/plugins/softwaremanagement.dll"
