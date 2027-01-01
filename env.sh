# env.sh: the surroundings cnf runs in. Sourced by the other scripts, which are in this folder already.
[ -f config.sh ] || { echo "copy config.example.sh to config.sh and set the folders in it" >&2; exit 1; }
HERE="$PWD"; . ./config.sh; WINE="$CNF_ENGINE/engine/bin/wine"
[ -x "$WINE" ] || { echo "no Wine in $CNF_ENGINE" >&2; exit 1; }
# nothing left over from other Wine programs
for v in $(env | grep -E '^(WINE|CX_|D3DM_|MTL_|HB_|FEX_|DYLD_|DXMT_|DXVK_|VKD3D_)' | grep -vE '^(WINE|WINEDEBUG|MTL_HUD_ENABLED)=' | cut -d= -f1); do unset "$v"; done
while read -r v; do case $v in ''|\#*) ;; *) export "${v?}" ;; esac; done < fex.env
export WINEPREFIX="${CNF_PREFIX:-$HERE/prefix}" WINEMSYNC=1 WINE_4K_PAGES=1 WINEDEBUG="${WINEDEBUG:--all}"
export WINEDLLPATH_PREPEND="$CNF_ENGINE/renderers/vkd3d/wine" DYLD_FALLBACK_LIBRARY_PATH="$CNF_ENGINE/frameworks" DYLD_FALLBACK_FRAMEWORK_PATH="$CNF_ENGINE/frameworks"
export WINEDLLOVERRIDES="dxgi,d3d11,d3d10core,d3d12,d3d12core=n,b;mscoree,mshtml=;winemenubuilder.exe=d;winedbg.exe=d" MTL_HUD_ENABLED="${MTL_HUD_ENABLED:-0}"
export D3DM_MTL4=1 D3DM_ENABLE_METALFX=1 D3DM_SUPPORT_DXR=1
# The card cnf sees. amd: FSR. nv: DLSS, which Apple's bridge passes on to MetalFX (leave Ray Reconstruction off).
if [ "${CNF_CARD:-amd}" = nv ]; then export D3DM_VENDOR_ID=0x10de D3DM_DEVICE_ID=0x2b85 D3DM_DEVICE_DESCRIPTION="NVIDIA GeForce RTX 5090"
else export D3DM_VENDOR_ID=0x1002 D3DM_DEVICE_ID=0x744c D3DM_DEVICE_DESCRIPTION="AMD Radeon RX 7900 XTX"; fi
# cnf and Wine write only here and in the system's caches, have no network and cannot read private folders
caged() { sandbox-exec -D HOME="$HOME" -D HERE="$HERE" -D PREFIX="$WINEPREFIX" -D BUILD="$CNF_BUILD" -f cage.sb "$@"; }
