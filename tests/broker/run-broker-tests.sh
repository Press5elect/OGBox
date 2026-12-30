#!/usr/bin/env bash
# OGBox - the PC test of the write broker (ps5/broker: the payload's request handler; the title's
# client and storage write test, ps5/src/platform/ps5_broker.cpp), with the address and
# undefined-behaviour sanitizers; then the payload itself built for the console with the pinned SDK's
# prospero-clang++ (ps5/tools/build-broker.sh), when the SDK is there.
# SPDX-FileCopyrightText: 2026 Press5elect
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
#
#   tests/broker/run-broker-tests.sh <work folder>
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
root=$(cd "$here/../.." && pwd)
work=${1:?usage: run-broker-tests.sh <work folder>}
mkdir -p "$work"
work=$(cd "$work" && pwd)
san=(-fsanitize=address,undefined -fno-sanitize-recover=undefined)
echo 'int main(){}' | "${CXX:-clang++}" -x c++ "${san[@]}" - -o "$work/san-probe" 2> /dev/null || san=()
"${CXX:-clang++}" -std=c++20 -g -O1 -Wall -Wextra -Werror "${san[@]}" -fno-omit-frame-pointer -pthread \
	-I "$root/ps5/src" -I "$root/ps5/src/platform" \
	"$here/broker_test.cpp" "$root/ps5/broker/server.cpp" "$root/ps5/src/platform/ps5_broker.cpp" -o "$work/broker_test"
rm -rf "$work/run"
"$work/broker_test" "$work/run" 2> "$work/broker_test.log" || { cat "$work/broker_test.log"; exit 1; }
tail -n 1 "$work/broker_test.log"
rm -rf "$work/run"
# 1.0.4: Fast writes on the console's storage: the core's write-back (wback.c) through the real
# broker and client (wbremote_test.cpp), when the core tree (HAKUX_NATIVE: a hakux-native work tree;
# else build/hakux-src) has the helper's calls
core=${HAKUX_NATIVE:-$root/build/hakux-src}
if grep -qs nc_wb_set_remote "$core/native/kernel/wback.h"; then
	"${CC:-clang}" -std=gnu11 -g -O1 -Wall -Wextra -Werror "${san[@]}" -fno-omit-frame-pointer -pthread -I "$core" \
		-c "$core/native/kernel/wback.c" -o "$work/wback.o"
	"${CXX:-clang++}" -std=c++20 -g -O1 -Wall -Wextra -Werror -Wno-unused-result "${san[@]}" -fno-omit-frame-pointer -pthread \
		-I "$root/ps5/src" -I "$root/ps5/src/platform" -I "$core" \
		"$here/wbremote_test.cpp" "$root/ps5/src/platform/ps5_wbremote.cpp" "$root/ps5/broker/server.cpp" \
		"$root/ps5/src/platform/ps5_broker.cpp" "$work/wback.o" -o "$work/wbremote_test"
	"$work/wbremote_test" "$work/run" "${WBREMOTE_SEEDS:-30}" 2> "$work/wbremote_test.log" || { cat "$work/wbremote_test.log"; exit 1; }
	tail -n 1 "$work/wbremote_test.log"
	rm -rf "$work/run"
	# 1.1.9: the shader caches' files (cachewrite.c) through them too
	if [[ -f $core/hw/xbox/hle/vk/cachewrite.c ]]; then
		inc=(-I "$core" -I "$core/native/compat/glib" -D_GNU_SOURCE)
		for f in hw/xbox/hle/vk/cachewrite.c native/compat/glib/glib.c; do
			"${CC:-clang}" -std=gnu11 -g -O1 "${san[@]}" -pthread "${inc[@]}" -c "$core/$f" -o "$work/$(basename "$f" .c).o"
		done
		"${CXX:-clang++}" -std=c++20 -g -O1 -Wall -Wextra -Werror "${san[@]}" -fno-omit-frame-pointer -pthread \
			-I "$root/ps5/src" -I "$root/ps5/src/platform" -I "$core" \
			"$here/shadercache_test.cpp" "$root/ps5/src/platform/ps5_wbremote.cpp" "$root/ps5/broker/server.cpp" \
			"$root/ps5/src/platform/ps5_broker.cpp" "$work/wback.o" "$work/cachewrite.o" "$work/glib.o" -lm -o "$work/shadercache_test"
		"$work/shadercache_test" "$work/run" 2> "$work/shadercache_test.log" || { cat "$work/shadercache_test.log"; exit 1; }
		tail -n 1 "$work/shadercache_test.log"
		rm -rf "$work/run"
	fi
else
	echo "broker: the core at $core has no nc_wb_set_remote (HAKUX_NATIVE=<hakux-native work tree>): wbremote not run"
fi
# the payload, for the console (skipped where the SDK isn't set up: CI without .deps)
if [[ -x $root/.deps/native/ps5-payload-sdk/bin/prospero-clang++ ]]; then
	bash "$root/ps5/tools/build-broker.sh" "$work/write-broker.elf" > /dev/null
	echo "broker: write-broker.elf built for the console ($(stat -c %s "$work/write-broker.elf") bytes)"
else
	echo "broker: the payload SDK is not set up (.deps/native/ps5-payload-sdk): write-broker.elf not built"
fi
