# cnf-macos

Runs a Windows build of cnf on an Apple silicon Mac: a small `d3d12.dll` that stands between cnf and Apple's D3DMetal, and scripts that start it all in a cage of its own.

**No game files, no part of cnf and nothing of Apple's is included, linked or downloaded.** You need your own copies. Not affiliated with the authors of cnf, Apple, or the game's developer or publisher.

## What works

Tested on one Mac (M5 Max, 48 GB, macOS 27.3) with one build of cnf: story mode loads and plays, with ray tracing, mesh shaders, sound and a DualSense. With `settings/fsr3-native.ini` (1920x1240, FSR 3.1.6 only for anti-aliasing) driving by day gives 31 to 40 FPS.

## What you need

- An Apple silicon Mac with hardware ray tracing (M3 or newer) and macOS 27
- A cnf build for Windows and your own copy of the game
- A [Highball](https://github.com/gauthierpiarrette/highball) engine: arm64 Wine 11.23 with D3DMetal (Game Porting Toolkit 4.0 beta 4) and FEX. CrossArchitecture doesn't do: cnf needs the ADX instructions, which it lacks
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

| | On foot | In a car |
| --- | --- | --- |
| W A S D | move | accelerate, brake, steer |
| Mouse | look | look |
| Left, right button | shoot, aim | shoot, nothing |
| Shift | run | lean forward |
| Space | jump | handbrake |
| Ctrl | crouch | lean back |
| F | get in | get out |
| R, Q, E, Tab | reload, cover, D-pad right, weapon wheel | the same buttons |
| N | | horn |
| V, Esc | camera, pause | the same |

In menus: the arrows or W A S D, Enter or the left button to choose, Backspace or the right button to go back, the wheel for up and down. Change the keys and the sensitivity in `mouse-keyboard.ini`, beside `cnf.exe`.

Not there yet: the pointer doesn't select things in the title's menus and map, the buttons shown on the screen are a pad's, and headlights have no key. The camera part needs title build 1.0.2.1; with another one the keys work and the mouse doesn't.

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

GPL-3.0. From VODKA (GPL-3.0): the rule by which Apple counts a mesh shader's outputs, and what the mouse and keyboard need to know of the title, which VODKA has from Darner, `CNF-Mouse-Keyboard`, `Night6767/NativeKeyboardandMouse` and `larpcity/larp`.
