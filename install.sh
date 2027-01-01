#!/bin/zsh
# install.sh: everything cnf needs on a Mac, in one go. Run it again after an update; it only does what is missing.
#   ./install.sh [the cnf build's folder or .7z] [the folder of your game]
set -e; cd "${0:A:h}"; ENGINE="$PWD/engine"; REL=${CNF_ENGINE_URL:-https://github.com/TxCsOffc/wine-fex-macos/releases/latest/download}
say() { print -P "%F{green}==>%f $1"; }; stop() { print -P "%F{red}!!%f $1" >&2; exit 1; }
find_dir() { mdfind "kMDItemFSName == '$1'" 2>/dev/null | grep -v '/\.Trash/' | head -1; }   # by name, wherever it is
[[ $(uname -m) == arm64 ]] || stop "an Apple silicon Mac is needed"
[[ ${$(sw_vers -productVersion)%%.*} -ge 27 ]] || stop "macOS 27 is needed"

# 1. the loader
if [[ ! -x /Applications/Highball.app/Contents/Helpers/WineLoader.app/Contents/MacOS/wine ]]; then
  command -v brew >/dev/null || stop "Install Highball.app first (github.com/gauthierpiarrette/highball), or Homebrew. macOS runs Windows programs only through a loader Apple signed for, and it has one."
  say "Installing Highball.app, for its loader"; brew install --cask highball; fi

# 2. Wine and FEX
if [[ ! -x engine/bin/wineserver ]]; then say "Downloading Wine and FEX"; rm -f engine.tar.xz SHA256SUMS
  curl -fL --progress-bar -o wine-fex-macos-arm64.tar.xz $REL/wine-fex-macos-arm64.tar.xz; curl -fsSL -o SHA256SUMS $REL/SHA256SUMS
  shasum -a 256 -c SHA256SUMS >/dev/null || stop "the download is damaged, run this again"; tar -xJf wine-fex-macos-arm64.tar.xz; rm -f wine-fex-macos-arm64.tar.xz SHA256SUMS; fi

# 3. Apple's Direct3D. The disk image is opened the usual way, so that you see Apple's licence and accept it yourself
if [[ ! -d engine/lib/external/D3DMetal.framework ]]; then R=; had=(/Volumes/*(N))
  look() { local d; for d in /Volumes/*/redist/lib(N) /Volumes/*/lib(N); do [[ -f $d/wine/aarch64-windows/d3d12.dll && -d $d/external/D3DMetal.framework ]] && R=$d && return 0; done; return 1; }
  wait_for() { local n; for n in {1..${1}}; do look && return 0; for j in /Volumes/*ame*orting*/*.dmg(N); do [[ -n ${opened[(r)$j]} ]] || { opened+=("$j"); open "$j"; }; done; sleep 1; done; return 1; }
  opened=(); DL=${CNF_DOWNLOADS:-~/Downloads}
  if ! look; then for i in $DL/*[Gg]ame*[Pp]orting*.dmg(Nom) $DL/*[Ee]valuation*.dmg(Nom); do say "Opening ${i:t}. If Apple's licence comes up, it is yours to accept"; opened+=("$i"); open "$i"; wait_for 120 && break; done; fi
  [[ -n $R ]] || { open "https://developer.apple.com/games/game-porting-toolkit/"; stop "Download the Game Porting Toolkit 4.0 beta 4 from the page that opened (a free Apple account is enough), leave it in Downloads and run this again."; }
  say "Copying Apple's D3DMetal"; ditto "$R" engine/lib; cp engine/lib/wine/aarch64-windows/nvngx-on-metalfx.dll engine/lib/wine/aarch64-windows/nvngx.dll; cp -R engine/lib/wine/aarch64-unix/nvngx-on-metalfx.so engine/lib/wine/aarch64-unix/nvngx.so
  for m in /Volumes/*(NOc); do [[ -n ${had[(r)$m]} ]] || hdiutil detach -quiet "$m" || true; done; fi

# 4. cnf and the game
[[ -f config.sh ]] && . ./config.sh; B=${1:-$CNF_BUILD}; G=${2:-$CNF_GAME}
if [[ -z $B ]]; then f=$(find_dir cnf.exe); [[ -n $f ]] && B=${f:h:h}; fi
if [[ -z $B ]]; then B=$(ls -t ~/Downloads/cnf-*.7z(N) 2>/dev/null | head -1); fi
if [[ $B == *.7z ]]; then say "Unpacking ${B:t}"; mkdir -p cnf; tar -xf "$B" -C cnf; f=$(find "$PWD/cnf" -name cnf.exe | head -1); B=${f:h:h}; fi
[[ -n $B && -f $B/bin/cnf.exe ]] || stop "No cnf build found. Run: ./install.sh <its folder or .7z>"
E=${CNF_GAME_EXE:-game_scarlett_master.exe}; if [[ -z $G ]]; then f=$(find_dir $E); [[ -n $f ]] && G=${f:h}; fi
[[ -n $G && -f $G/$E ]] || stop "No $E found. Run: ./install.sh \"$B\" <the folder of your game>"
print -r -- "CNF_BUILD=${(qq)B}
CNF_GAME=${(qq)G}
CNF_GAME_EXE=${(qq)E}
CNF_ENGINE=${(qq)CNF_ENGINE:-$ENGINE}" > config.sh
say "cnf:  $B"; say "game: $G"; ./setup.sh
