#!/bin/sh
# start.sh [cnf's arguments]: runs cnf. Its logs: logs/ in the cnf build; Wine's: last-run.txt
cd "$(dirname "$0")" && . ./env.sh || exit 1
export CNF_LOG_DIR='t:\logs' WINEDEBUG="${DBG:--all,err+all}" CNF_SHIM_VRAM_GB="${CNF_SHIM_VRAM_GB:-$(($(sysctl -n hw.memsize) / 1073741824 * 11 / 20))}"
caged "$WINE" 't:\bin\cnf.exe' "g:\\$CNF_GAME_EXE" "$@" > last-run.txt 2>&1
