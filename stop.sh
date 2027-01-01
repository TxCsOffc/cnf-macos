#!/bin/sh
# stop.sh: asks cnf to close, then ends its Wine
cd "$(dirname "$0")" && . ./env.sh || exit 1
"$WINE" taskkill.exe /im cnf.exe >/dev/null 2>&1; sleep 3; "$CNF_ENGINE/engine/bin/wineserver" -k
