# cnf-macos

Play cnf on an Apple silicon Mac. One script sets up everything.

**No game files and no part of cnf are included.** You need your own copies.

## Install

1. Download the [Game Porting Toolkit 4.0 beta 4](https://developer.apple.com/games/game-porting-toolkit/) from Apple (a free account is enough) and leave it in Downloads. Leave your cnf build there too.
2. In Terminal:

```sh
cd ~ && curl -L https://github.com/TxCsOffc/cnf-macos/releases/latest/download/cnf-macos.tar.gz | tar xz && cd cnf-macos && ./install.sh
```

3. Play: `./start.sh`

The script finds your game and cnf by itself. If it doesn't: `./install.sh <cnf folder or .7z> <game folder>`. It downloads [our Wine 11.23 with FEX](https://github.com/TxCsOffc/wine-fex-macos) and installs Highball.app if it isn't there: macOS starts Windows programs only through a loader Apple has signed for, and we use that one file of it.

You need macOS 27 and an M3 or newer (ray tracing). Memory: 24 GB or more is comfortable. With 16 GB the game starts, but it takes about 13 GB even at the lowest settings, so close everything else; `./setup.sh 16gb` puts settings for it in place.

## What works

Tested on one Mac (M5 Max, 48 GB, macOS 27.3) with the cnf build of 1 January 2027: story mode loads and plays, with ray tracing, mesh shaders, sound, a DualSense, and mouse and keyboard. At 1920x1240 with FSR 3.1.6 for anti-aliasing only, driving by day gives 31 to 40 FPS.

F11 or RB + Up opens cnf's settings, F10 its frame counter. If cnf hangs: `./stop.sh`.

`cnf.exe` and the game's files are not changed: the script puts `d3d12.dll`, `no-discard.txt` and `mouse-keyboard.ini` into cnf's `bin`. cnf has no network here, can't read your documents, and keeps its saves in this folder's `prefix`. To remove everything, delete those three files and this folder.

## Mouse and keyboard

The DLL makes the keys a fourth XInput pad and adds the mouse to the title's own camera, 1:1 and without the stick's curve. It comes in with the first key you press, so a pad alone works as before; cnf follows whichever you used last.

The keys are those of GTA V for PC. A key stands for one of the title's own actions ("sprint", "horn"), and the DLL asks the title which button of a pad that action is on, so they hold for each of its controller schemes.

| | On foot | In a car |
| --- | --- | --- |
| W A S D | move | accelerate, brake, steer |
| Mouse | look | look; the camera goes back behind the car 2.5 s after the mouse stops |
| Left button | shoot | shoot |
| Right button | aim | |
| Shift, Ctrl | sprint, crouch | lean forward, back |
| Space | jump | handbrake |
| F | get in | get out |
| E | interact | horn |
| Q | cover | radio and vehicle menu |
| R | reload | cinematic camera, while held |
| H, X | X: other shoulder | headlights, duck |
| G | throw, detonate | |
| Tab | weapon wheel, the mouse points | the same |
| C, V | look behind, next camera | the same |
| M, Esc | map, pause | the same |
| Arrows | the D-pad (up: phone) | the same |

In menus: the arrows or W A S D, Enter or the left button to choose, Backspace or the right button to go back, Q and E for the tabs, the wheel for up and down. Change the keys, the speed of the mouse and the camera's wait in `mouse-keyboard.ini`, beside `cnf.exe`; it is read again while you play.

Not there yet: the pointer doesn't select things in the title's menus and map, the buttons shown on the screen are a pad's, the wheel doesn't change weapons, and the right button doesn't aim from a car (on a pad that is the button of the weapon wheel). The camera part needs title build 1.0.2.1; with another one the keys work and the mouse doesn't.

## What the DLL corrects

| Problem | What it does |
| --- | --- |
| D3DMetal reads and writes textures through other formats correctly but reports that it can't, and cnf then doesn't start | reports that it can |
| `GetResourceAllocationInfo3` with a list of formats forgets the room for compression, so a texture doesn't fit its place | asks without the list |
| D3DMetal crashes on ray tracing structures built in reserved (tiled) buffers | gives that buffer its memory at once |
| Apple's Metal refuses mesh shaders with more than 32 KiB of output, counted by the order the outputs are declared in | rewrites the finished DXIL with a better order, and without outputs the pixel shader doesn't read (`src/meshfit.h`) |
| Apple's shader compiler ends with "Failed to encode." on four pixel shaders | leaves out their one discard (the fade between levels of detail). This is a workaround |
| cnf sets aside up to 2 GB for ray tracing structures and uses about 250 MB; D3DMetal then holds all of it | sets aside 512 MB, or 1 GB with more memory, `CNF_SHIM_RAY_MB` |
| The Mac's one memory is counted twice, as video and as system memory | reports a smaller video memory, at most 55 % of the Mac's, or `CNF_SHIM_VRAM_GB` |

## Switches

| Variable | Effect |
| --- | --- |
| `CNF_CARD=nv` | shows cnf an NVIDIA card: DLSS, which Apple's bridge passes on to MetalFX. Ray Reconstruction doesn't work with these files |
| `CNF_SHIM_LOG='t:\logs\shim.log'` | writes what the DLL did |
| `CNF_SHIM_VRAM_GB=20` | video memory cnf may use |
| `CNF_SHIM_MNK=0` | no mouse and keyboard; `2` writes every change of the pad to the log |
| `CNF_SHIM_SWAP=0` | ignores the shaders in `bin\swap` |
| `MTL_HUD_ENABLED=1` | Apple's performance display |

A compute shader in the build's `bin\swap`, named by the first 16 digits of the container's hash (`0123456789abcdef.dxbc`), is used in place of the one cnf has.

## Known faults

- A dark outline can follow the player while the camera turns
- Frame generation has not been tried
- The speaker of a DualSense stays silent

## Licence

GPL-3.0. Who made what: [NOTICE.md](NOTICE.md).
