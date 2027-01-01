#!/bin/sh
# setup.sh: makes the Wine prefix, puts d3d12.dll into the cnf build and the picture settings in place. Run it again after build.sh.
cd "$(dirname "$0")" && . ./env.sh || exit 1
[ -f "$CNF_BUILD/bin/cnf.exe" ] || { echo "no bin/cnf.exe in $CNF_BUILD" >&2; exit 1; }
[ -f "$CNF_GAME/$CNF_GAME_EXE" ] || { echo "no $CNF_GAME_EXE in $CNF_GAME" >&2; exit 1; }
[ -f d3d12.dll ] || ./build.sh || exit 1
mkdir -p "$CNF_BUILD/logs"; [ -d "$WINEPREFIX/drive_c" ] || { mkdir -p "$WINEPREFIX"; caged "$WINE" wineboot -i >/dev/null 2>&1; }
ln -sfn "$CNF_BUILD" "$WINEPREFIX/dosdevices/t:"; ln -sfn "$CNF_GAME" "$WINEPREFIX/dosdevices/g:"
# one picture dot to a dot of the display; without it Wine's window has half of them
caged "$WINE" reg add 'HKCU\Software\Wine\Mac Driver' /v RetinaMode /d y /f >/dev/null 2>&1; "$CNF_ENGINE/engine/bin/wineserver" -w
# moved into place, so that a cnf that runs keeps the file it has
cp d3d12.dll "$CNF_BUILD/bin/d3d12.new" && mv -f "$CNF_BUILD/bin/d3d12.new" "$CNF_BUILD/bin/d3d12.dll"; cp no-discard.txt "$CNF_BUILD/bin/"; [ -f "$CNF_BUILD/bin/mouse-keyboard.ini" ] || cp mouse-keyboard.ini "$CNF_BUILD/bin/"
D="$WINEPREFIX/drive_c/users/$(id -un)/AppData/Local/cnf"; mkdir -p "$D"; [ -f "$D/settings.ini" ] || cp settings/fsr3-native.ini "$D/settings.ini"
echo "ready: ./start.sh"
