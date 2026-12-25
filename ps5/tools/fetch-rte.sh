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
#   ps5/tools/fetch-rte.sh              fetch it from github.com/Press5elect/RTE, or from
#                                       RTE_MIRROR (a local clone or another URL) when set; prints
#                                       vendor/rte's path, or nothing when the pin can't be had
#                                       (the build goes on without RTE)
#   ps5/tools/fetch-rte.sh --revision   print the pin
#
# vendor/rte is a git checkout of the pin, so the notices (ps5/tools/stage-notices.py) name its
# revision. Moving the pin: change `revision` below (a commit on GitHub: RTE's main, or a branch kept there).
set -euo pipefail

ps5=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
root=$(dirname "$ps5")
vendor="$root/vendor/rte"
# 065ef4e65f (2026-12-11): FSRCNN (NC_HLE_RTE_ALGO=fsrcnn), 6x, the edge filter's code shared.
# 3b70ded008 (2026-12-11): FSRCNN in half precision (NC_HLE_RTE_FP16=1).
# f7ccdb73ab (2026-12-12): GPU statistics (rte_vk_gpu_stats) for FSRCNN's spread over frames.
# 0eb75f71aa (2026-12-12): Real-ESRGAN (NC_HLE_RTE_ALGO=esr), its layers spread over frames.
# 16538855aa (2026-12-12): xBRZ for pixel art (NC_HLE_RTE_ALGO=xbrz; hakuX's NC_HLE_RTE_PIXELART=1).
# d2eada5023 (2026-12-25, RTE's branch tiles, on 16538855aa): xBRZ on a sheet of tiles, tile by tile.
revision=d2eada502324b77721c4428f4d13989bfc6ebb58
source=${RTE_MIRROR:-https://github.com/Press5elect/RTE}
[[ -d $source ]] && source=$(cd "$source" && pwd)

if [[ ${1:-} == --revision ]]; then
    echo "$revision"
    exit 0
fi
if [[ -f $vendor/src/vk_backend.cpp && $(git -C "$vendor" rev-parse HEAD 2>/dev/null) == "$revision" ]]; then
    echo "$vendor"
    exit 0
fi
tmp="$vendor.tmp.$$"
trap 'rm -rf "$tmp"' EXIT
rm -rf "$tmp"
mkdir -p "$(dirname "$vendor")"
if ! git clone --quiet --no-checkout "$source" "$tmp" 2>/dev/null \
    || ! git -C "$tmp" cat-file -e "$revision^{commit}" 2>/dev/null; then
    echo "fetch-rte.sh: no RTE at ${revision:0:10} in $source (RTE_MIRROR): the title is built without RTE" >&2
    exit 0
fi
git -C "$tmp" -c advice.detachedHead=false checkout --quiet "$revision"
rm -rf "$vendor"
mv "$tmp" "$vendor"
echo "vendor/rte: RTE ${revision:0:10} from $source" >&2
echo "$vendor"
