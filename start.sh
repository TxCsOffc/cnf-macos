#!/bin/sh
# start.sh [cnf's arguments]: runs cnf. Its logs: logs/ in the cnf build; Wine's: last-run.txt
cd "$(dirname "$0")" && . ./env.sh || exit 1
# the video memory cnf is told of: 55 % of the Mac's, and less where the game's other 7 GB and macOS would not fit beside it
M=$(($(sysctl -n hw.memsize) / 1073741824)); V=$((M * 11 / 20)); [ $V -gt $((M - 12)) ] && V=$((M - 12)); [ $V -lt 4 ] && V=4
export CNF_LOG_DIR='t:\logs' WINEDEBUG="${DBG:--all,err+all}" CNF_SHIM_VRAM_GB="${CNF_SHIM_VRAM_GB:-$V}"
caged "$WINE" 't:\bin\cnf.exe' "g:\\$CNF_GAME_EXE" "$@" > last-run.txt 2>&1
