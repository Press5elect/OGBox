#!/usr/bin/env bash
# OGBox - hakuX for PS5
# Copyright (C) 2026 Press5elect
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
#
# The open Xbox dashboard OGBox carries: Ryzee119's xemu-dashboard (MIT), built from source with
# nxdk (the open Xbox SDK) at pinned revisions. The title folder has it as dashboard/xboxdash.xbe,
# and the front end puts it on the hard disk's C: drive when that has no dashboard
# (ps5/src/ogbox_main.cpp installDashboard), never over one that is there.
#
#   ps5/tools/build-dashboard.sh             build it (once a pin set: kept in build/dashboard);
#                                            prints the XBE's path, or nothing when a source can't
#                                            be had (the build goes on without the dashboard)
#   ps5/tools/build-dashboard.sh --revision  print the pins
#
# The sources are git checkouts in vendor/dashboard/, so the notices (ps5/tools/stage-notices.py)
# name their revisions and take their licence texts from them. Clang 20 or newer (the
# dashboard's #embed): PS5_CLANG's, else clang-20's. Moving a pin: change it below.
set -euo pipefail

ps5=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
root=$(dirname "$ps5")
vendor="$root/vendor/dashboard"
out="$root/build/dashboard"

# 8cb5e525a8 (2026-05-14): xemu-dashboard's master.
dash_url=https://github.com/Ryzee119/xemu-dashboard
dash_rev=8cb5e525a8d2c980a4daa6b2c2106b53661b5b20
# 848bc0e9b4 (2026-11-20): nxdk's master, with its submodules (SDL2, lwIP, ...).
nxdk_url=https://github.com/XboxDev/nxdk
nxdk_rev=848bc0e9b4cfbc07905b95acd63d7a08f82f89dc
# The two the dashboard's CMakeLists fetches by tag, here as checkouts of those tags.
llhttp_url=https://github.com/nodejs/llhttp
llhttp_rev=86b83a59786caebd581f38d613c64c9e8c52c79e     # release/v9.3.0
mbedtls_url=https://github.com/Mbed-TLS/mbedtls
mbedtls_rev=v3.6.4

if [[ ${1:-} == --revision ]]; then
    printf '%s %s\n' xemu-dashboard "$dash_rev" nxdk "$nxdk_rev" llhttp "$llhttp_rev" mbedtls "$mbedtls_rev"
    exit 0
fi

stamp="$dash_rev $nxdk_rev $llhttp_rev $mbedtls_rev"
if [[ -f $out/default.xbe && $(cat "$out/pins.txt" 2>/dev/null) == "$stamp" ]]; then
    echo "$out/default.xbe"
    exit 0
fi

log="$root/build/dashboard-build.log"
mkdir -p "$root/build" "$vendor"
: > "$log"
fail() {
    echo "build-dashboard: $1 (log: $log); the build goes on without the dashboard" >&2
    exit 0
}

# checkout <dir> <url> <revision> [--recursive]: a git checkout of the revision, made once
checkout() {
    local dir="$vendor/$1" url=$2 rev=$3 rec=${4:-}
    if [[ -d $dir/.git ]] && [[ $(git -C "$dir" rev-parse HEAD 2>/dev/null) == $(git -C "$dir" rev-parse "$rev^{commit}" 2>/dev/null) ]]; then
        return 0
    fi
    rm -rf "$dir"
    git clone -q ${rec:+--recurse-submodules} "$url" "$dir" >> "$log" 2>&1 || return 1
    git -C "$dir" checkout -q "$rev" >> "$log" 2>&1 || return 1
    if [[ -n $rec ]]; then
        git -C "$dir" submodule update -q --init --recursive >> "$log" 2>&1 || return 1
    fi
}
checkout xemu-dashboard "$dash_url" "$dash_rev" || fail "xemu-dashboard not fetched"
checkout nxdk "$nxdk_url" "$nxdk_rev" --recursive || fail "nxdk not fetched"
checkout llhttp "$llhttp_url" "$llhttp_rev" || fail "llhttp not fetched"
checkout mbedtls "$mbedtls_url" "$mbedtls_rev" --recursive || fail "Mbed TLS not fetched"

# nxdk's wrappers call clang, lld-link and the LLVM tools by name: the same LLVM as the title's
llvm=$(dirname "${PS5_CLANG:-$(command -v clang-20 || true)}")
[[ -x $llvm/clang ]] || fail "no clang 20 (PS5_CLANG or clang-20)"
tools="$out/tools"
mkdir -p "$tools"
for t in clang clang++ ld.lld lld-link llvm-ar llvm-lib llvm-ranlib llvm-rc; do
    [[ -x $llvm/$t ]] && ln -sfn "$llvm/$t" "$tools/$t"
done
export NXDK_DIR="$vendor/nxdk"
jobs=$(nproc 2>/dev/null || echo 4)
# nxdk's host tools (cxbe, the shader compilers) first, with the host's toolchain: with nxdk's
# bin/ on the path they were linked as Xbox programs and failed
PATH="$tools:$PATH" make -C "$NXDK_DIR" tools -j"$jobs" >> "$log" 2>&1 || fail "nxdk's tools did not build"
export PATH="$NXDK_DIR/bin:$tools:$PATH"
make -C "$NXDK_DIR" NXDK_ONLY=y -j"$jobs" >> "$log" 2>&1 || fail "nxdk's libraries did not build"

rm -rf "$out/cmake"
cmake -S "$vendor/xemu-dashboard" -B "$out/cmake" -DCMAKE_TOOLCHAIN_FILE="$NXDK_DIR/share/toolchain-nxdk.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_FULLY_DISCONNECTED=ON \
    -DFETCHCONTENT_SOURCE_DIR_LLHTTP="$vendor/llhttp" -DFETCHCONTENT_SOURCE_DIR_MBEDTLS="$vendor/mbedtls" \
    >> "$log" 2>&1 || fail "the dashboard's configure failed"
cmake --build "$out/cmake" -j"$jobs" >> "$log" 2>&1 || fail "the dashboard did not build"
[[ -f $out/cmake/default.xbe ]] || fail "no default.xbe"
cp "$out/cmake/default.xbe" "$out/default.xbe"
echo "$stamp" > "$out/pins.txt"
echo "$out/default.xbe"
