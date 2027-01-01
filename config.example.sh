# Copy to config.sh and set the three folders. config.sh is not kept in git.
CNF_BUILD="$HOME/Games/cnf"                 # the folder of a cnf build: launch.cmd and bin/cnf.exe are in it
CNF_GAME="$HOME/Games/game"                 # the folder of your own copy of the game
CNF_GAME_EXE="game_scarlett_master.exe"     # its executable
# The engine: arm64 Wine 11.23 (github.com/TxCsOffc/highball-engine, branch wine-11.23), our FEX and Apple's D3DMetal; see README
CNF_ENGINE="$HOME/Library/Application Support/Highball/engines/arm64-kk-wine11.23-crossarch-gptk4b4"
