# cnf-macos

Runs a Windows build of cnf on an Apple silicon Mac: a small `d3d12.dll` that stands between cnf and Apple's D3DMetal, and scripts that start it all in a cage of its own.

**No game files, no part of cnf and nothing of Apple's is included, linked or downloaded.** You need your own copies. Not affiliated with the authors of cnf, Apple, or the game's developer or publisher.

## What works

Tested on one Mac (M5 Max, 48 GB, macOS 27.3) with the cnf build of 1 January 2027: story mode loads and plays, with ray tracing, mesh shaders, sound and a DualSense. With `settings/fsr3-native.ini` (1920x1240, FSR 3.1.6 only for anti-aliasing) driving by day gives 31 to 40 FPS.

## What you need

- An Apple silicon Mac with hardware ray tracing (M3 or newer) and macOS 27
- A cnf build for Windows and your own copy of the game
- Wine 11.23 for arm64 from the branch [`wine-11.23`](https://github.com/TxCsOffc/highball-engine/tree/wine-11.23) of our fork of Highball's engine: Highball's patches, moved from Wine 11.18 to 11.23. There is no ready download, it has to be built
- Our FEX, [`macos-2612.1-5`](https://github.com/TxCsOffc/FEX/releases/tag/macos-2612.1-5) or newer: `xtajit64.dll` goes into the engine's `lib/wine/aarch64-windows`. CrossArchitecture doesn't do: cnf needs the ADX instructions, which it lacks
- D3DMetal from Apple's Game Porting Toolkit 4.0 beta 4, from Apple
- `brew install mingw-w64` to build the DLL

## Start

```sh
cp config.example.sh config.sh   # then set the folders in it
./build.sh                       # makes d3d12.dll
./setup.sh                       # makes the Wine prefix and installs the DLL
./start.sh
./stop.sh                        # if it hangs
```

`setup.sh` adds three files to the cnf build's `bin` folder: `d3d12.dll`, `no-discard.txt` and `mouse-keyboard.ini`. `cnf.exe` and the game's files are not changed. To undo, delete those three files and the `prefix` folder here; your cnf saves and settings are in `prefix`.

`cage.sb` keeps cnf and Wine off the network and out of your documents, and lets them write only to this folder, the build's `logs` and the system's caches.

## What the DLL corrects

| Problem | What it does |
| --- | --- |
| D3DMetal reads and writes textures through other formats correctly but reports that it can't, and cnf then doesn't start | reports that it can |
| `GetResourceAllocationInfo3` with a list of formats forgets the room for compression, so a texture doesn't fit its place | asks without the list |
| D3DMetal crashes on ray tracing structures built in reserved (tiled) buffers | gives that buffer its memory at once |
| Apple's Metal refuses mesh shaders with more than 32 KiB of output, counted by the order the outputs are declared in | rewrites the finished DXIL with a better order, and without outputs the pixel shader doesn't read (`src/meshfit.h`) |
| Apple's shader compiler ends with "Failed to encode." on four pixel shaders | leaves out their one discard (the fade between levels of detail). This is a workaround |
| The Mac's one memory is counted twice, as video and as system memory | reports a smaller video memory, 55 % of the Mac's, or `CNF_SHIM_VRAM_GB` |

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

GPL-3.0. The engine it runs on is built on the work of [Highball](https://github.com/gauthierpiarrette/highball), WineHQ and FEX.

From VODKA (GPL-3.0): the rule by which Apple counts a mesh shader's outputs, and what the mouse and keyboard need to know of the title, which VODKA has from Darner, `CNF-Mouse-Keyboard`, `Night6767/NativeKeyboardandMouse` and `larpcity/larp`.
