#!/usr/bin/env bash
# OGBox - hakuX for PS5
# Copyright (C) 2026 Press5elect
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
#
# RTE (Runtime Texture Enhancement, RTE by Press5elect) at the pinned revision, in vendor/rte, for
# the HLE's texture upscaling (NC_HLE_RTE=1, off unless set: ps5/cmake/hakux.cmake compiles RTE
# into the title when vendor/rte is there, and hakuX's vk/draw.c uses it only when asked).
#
#   ps5/tools/fetch-rte.sh              fetch it from RTE_MIRROR (default ../RTE, the checkout
#                                       beside this one); prints vendor/rte's path, or nothing
#                                       when there is no RTE to fetch (the build goes on without)
#   ps5/tools/fetch-rte.sh --revision   print the pin
#
# RTE has no public repository yet: its source comes from a local clone. vendor/rte is a git
# checkout of the pin, so the notices (ps5/tools/stage-notices.py) name its revision.
set -euo pipefail

ps5=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
root=$(dirname "$ps5")
vendor="$root/vendor/rte"
# 13fefc06f3 (2026-12-06): the core, the shaders, the Vulkan backend, the emulator switches' reading.
revision=13fefc06f3b0a52aff3a1c3f9cd62831d6f80c23
mirror=${RTE_MIRROR:-$root/../RTE}

if [[ ${1:-} == --revision ]]; then
    echo "$revision"
    exit 0
fi
if [[ -f $vendor/src/vk_backend.cpp && $(git -C "$vendor" rev-parse HEAD 2>/dev/null) == "$revision" ]]; then
    echo "$vendor"
    exit 0
fi
if [[ ! -d $mirror/.git ]] || ! git -C "$mirror" cat-file -e "$revision^{commit}" 2>/dev/null; then
    echo "fetch-rte.sh: no RTE at ${revision:0:10} in $mirror (RTE_MIRROR): the title is built without RTE" >&2
    exit 0
fi
rm -rf "$vendor"
mkdir -p "$(dirname "$vendor")"
git clone --quiet --no-checkout "$(cd "$mirror" && pwd)" "$vendor"
git -C "$vendor" -c advice.detachedHead=false checkout --quiet "$revision"
echo "vendor/rte: RTE ${revision:0:10}" >&2
echo "$vendor"
