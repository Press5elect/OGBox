#!/usr/bin/env bash
# OGBox - build the title into dist/<TITLE_ID>/.
#
#   ps5/tools/build.sh             everything: the dependencies, hakuX's source, compile, link, package
#   ps5/tools/build.sh --compile   stop after compiling (no link)
#
# Configures ps5/ with the payload SDK's CMake toolchain (when its settings change), compiles what
# changed, links with RADV and packages the title folder (tools/link-title.sh), then lays the
# assets in (tools/build-assets.py).
#
#   PS5_CLANG        the host clang the SDK's compiler wrappers drive. LLVM 20's
#                    (/usr/lib/llvm-20/bin/clang): with clang 18, RADV's weak imports do not link.
#   PSHAKUX_LTO      1 (default): full LTO, the title's own code at -O3 optimised as one program at
#                    the link (ps5/CMakeLists.txt, tools/link-title.sh); 0: -O2 objects, as before
#   HAKUX_SRC        the hakuX tree to build (default vendor/hakuX: upstream at the pin of
#                    tools/fetch-hakux.sh). HAKUX_SRC=../hakuX-native builds the native CPU
#                    backend's work tree as it is (read, never written: tools/prepare-hakux.sh)
#   NC_CPU           native (default: native/cpu/cpu_native.c when the tree has it) or stub
#   PS5_VULKAN_DIR   the PS5_Vulkan checkout (default ../PS5_Vulkan): the RADV archive, the link
#                    recipe, the native tool and libc.prx
#   RADV_ARCHIVE     the RADV archive to link (default: PS5_Vulkan's .deps/native/radv-crux2,
#                    made by tools/build-radv.sh, when it is there; else its radv-release)
#
# The payload SDK is this title's own pin of my fork (tools/setup-sdk.sh).
#
# Made from PS5 Vulkan Template's ps5/tools/build.sh (Copyright (C) 2026 Mihawk, MIT) and Kelvin's.
# The changes for OGBox: Copyright (C) 2026 Press5elect, GPL-3.0-or-later; keep the attribution
# "OGBox by Press5elect" (NOTICE).

set -euo pipefail

# (The physical path: the repository is reached as ../OGBox and through the PS5_PSHakuX link to it
# alike, and CMake's cache names one source folder.)
ps5=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
root=$(dirname "$ps5")
vulkan=$(cd -- "${PS5_VULKAN_DIR:-$root/../PS5_Vulkan}" && pwd)
sdk=$(bash "$ps5/tools/setup-sdk.sh")
build="$root/build/ps5"
ninja=$(command -v ninja || echo "$HOME/.local/bin/ninja")
# LLVM 20's clang when it is installed (the link's lld is LLVM 20's; full LTO reads the bitcode
# there), else the PATH's
if [[ -z ${PS5_CLANG:-} && -x /usr/lib/llvm-20/bin/clang ]]; then
    PS5_CLANG=/usr/lib/llvm-20/bin/clang
fi
export PS5_CLANG=${PS5_CLANG:-$(command -v clang || true)}
lto=${PSHAKUX_LTO:-1}
case $("$PS5_CLANG" --version 2>/dev/null | sed -n 's/.*clang version \([0-9]*\).*/\1/p' | head -1) in
    1[0-9]) echo "build.sh: $PS5_CLANG is older than LLVM 20: RADV's weak imports will not link (PS5_CLANG=/usr/lib/llvm-20/bin/clang)" >&2 ;;
esac

# The dependencies, then hakuX's source as the build compiles it.
bash "$ps5/tools/build-deps.sh"
hakux_tree=$(cd -- "${HAKUX_SRC:-$root/vendor/hakuX}" 2>/dev/null && pwd || echo "$root/vendor/hakuX")
hakux_dir=$(bash "$ps5/tools/prepare-hakux.sh" "$hakux_tree")
# RTE (tools/fetch-rte.sh, from ../RTE): compiled in when there; NC_HLE_RTE=1 turns it on (off unless set)
rte_dir=$(bash "$ps5/tools/fetch-rte.sh")
cpu=${NC_CPU:-native}
# The guest's kernel area when the title keeps libc.prx at 0x80000000 (the fallback, 0x80120000):
# 0.1.4 takes that range back at start-up and sets no hole at run time (ps5/cmake/hakux.cmake).
hole=${PSHAKUX_WINDOW_HOLE_END:-0x80120000u}

# (Configured again when what it is configured with changes.)
configure="$ps5|$hakux_tree|$cpu|$hole|$vulkan|$sdk|$rte_dir|$PS5_CLANG|lto=$lto"
if [[ -f $build/build.ninja && $(cat "$build/configure-flags.txt" 2>/dev/null) != "$configure" ]]; then
    rm -f "$build/CMakeCache.txt" "$build/build.ninja"
fi
if [[ ! -f $build/build.ninja ]]; then
    mkdir -p "$build"
    printf '%s\n' "$configure" > "$build/configure-flags.txt"
    cmake -S "$ps5" -B "$build" -G Ninja -DCMAKE_MAKE_PROGRAM="$ninja" \
        -DCMAKE_TOOLCHAIN_FILE="$sdk/toolchain/prospero.cmake" \
        -DPS5_VULKAN_DIR="$vulkan" -DHAKUX_DIR="$hakux_dir" -DHAKUX_SOURCE_TREE="$hakux_tree" -DNC_CPU="$cpu" \
        -DPSHAKUX_WINDOW_HOLE_END="$hole" -DPSHAKUX_RTE_DIR="$rte_dir" \
        -DPSHAKUX_LTO="$([[ $lto == 0 ]] && echo OFF || echo ON)" \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_VERBOSE_MAKEFILE=OFF > "$build.configure.log" 2>&1 \
        || { cat "$build.configure.log" >&2; exit 1; }
    grep 'OGBox:' "$build.configure.log" | sed 's/^-- /    /' >&2 || true
fi

# The RADV archive: RADV_ARCHIVE when set; else radv-crux2 when PS5_Vulkan has it (PS5 Mesa at
# PS5_Vulkan's pin with the mesa-27 patches: tools/build-radv.sh); else PS5_Vulkan's own release
# archive. link-title.sh links it; radv-archive.txt names it, so a change of archive relinks.
crux2_radv="$vulkan/.deps/native/radv-crux2/lib/libvulkan_radeon.ps5.a"
if [[ -n ${RADV_ARCHIVE:-} ]]; then
    radv_choice="RADV_ARCHIVE"
elif [[ -f $crux2_radv ]]; then
    export RADV_ARCHIVE="$crux2_radv"
    radv_choice="radv-crux2"
else
    export RADV_ARCHIVE="$vulkan/.deps/native/radv-release/lib/libvulkan_radeon.ps5.a"
    radv_choice="radv-release (no radv-crux2 in PS5_Vulkan's .deps/native: tools/build-radv.sh makes it)"
fi
echo "==> RADV: $radv_choice: $RADV_ARCHIVE"
radv_stamp="$RADV_ARCHIVE $(sha256sum "$RADV_ARCHIVE" 2>/dev/null | cut -d' ' -f1)"
[[ $(cat "$build/radv-archive.txt" 2>/dev/null) == "$radv_stamp" ]] || printf '%s\n' "$radv_stamp" > "$build/radv-archive.txt"

if [[ ${1:-} == --compile ]]; then
    "$ninja" -C "$build" samples pshakux_platform pshakux_core hakux_glib hakux_slirp hakux_core hakux_hle hakux_apu hakux_ps5
    exit 0
fi
"$ninja" -C "$build" title
[[ ${LINK_ONLY:-0} == 1 ]] && exit 0
app="$root/dist/$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["titleId"])' "$ps5/sce_sys/param.json")"
python3 "$ps5/tools/build-assets.py" --install "$app"
# hakuX's mods and cheats (its mods/ folder, one folder a game: 0.1.19) beside eboot.bin, as the work
# tree has them (ps5/src/core/ogbox_mods.c reads them). One is withdrawn, not shipped:
# 5443000D.5/120fps stops the game at its first switch from a real-time scene to play (the
# console's logs of 2026-11-23; docs/dev/open-work.md). A fixed one goes in ps5/mods.
rm -rf "$app/mods"
if [[ -d $hakux_tree/mods ]]; then
    mkdir -p "$app/mods"
    rsync -a --exclude .git --exclude /5443000D.5/120fps/ "$hakux_tree/mods/" "$app/mods/"
fi
# 0.0.2: OGBox's own mods (ps5/mods, Press5elect's, the same layout: mods/<title ID>.<version>/<mod>/)
# over hakuX's: a game's folder gets them beside hakuX's, and one of the same name replaces hakuX's.
if [[ -d $ps5/mods ]]; then
    mkdir -p "$app/mods"
    rsync -a --exclude README.md "$ps5/mods/" "$app/mods/"
fi
# 0.1.45: the game data (ps5/gamedata: the Redump database, the XBE patches and their IPS/BPS files,
# ps5/tools/import-gamedata.py) beside eboot.bin (src/ogbox_library.cpp, src/core/ogbox_patches.c).
if [[ -d $ps5/gamedata ]]; then
    rm -rf "$app/gamedata"
    mkdir -p "$app/gamedata"
    rsync -a "$ps5/gamedata/" "$app/gamedata/"
fi
# The notices beside eboot.bin, once everything else is in: LEGAL.txt, NOTICE.txt and licenses/,
# each part with its revision and the files it is in.
PSHAKUX_BUILD_DIR="$build" python3 "$ps5/tools/stage-notices.py" "$app"
