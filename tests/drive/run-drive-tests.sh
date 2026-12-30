#!/usr/bin/env bash
# OGBox - the PC test of original Xbox discs in a disc drive (ps5/src/platform/ps5_drive.cpp), with
# drives made by the test; under the address, undefined-behaviour and thread sanitizers.
#
#   tests/drive/run-drive-tests.sh [WORK_DIR]   (default: build/drive-tests)
#
# SPDX-FileCopyrightText: 2026 Press5elect
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
root=$(cd "$here/../.." && pwd)
work=${1:-$root/build/drive-tests}
mkdir -p "$work"
for san in address,undefined thread; do
	"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -g -O1 -fsanitize="$san" -fno-omit-frame-pointer \
		-I "$root/ps5/src/platform" "$here/drive_test.cpp" "$root/ps5/src/platform/ps5_drive.cpp" -lpthread \
		-o "$work/drive_test_${san%%,*}" &
done
wait
"$work/drive_test_address" "$work/dev-address" > "$work/address.log" 2>&1 & a=$!
"$work/drive_test_thread" "$work/dev-thread" > "$work/thread.log" 2>&1 & t=$!
failed=0
wait $a || failed=1
wait $t || failed=1
if [ $failed = 0 ] && ! grep -q "WARNING: ThreadSanitizer\|runtime error" "$work/address.log" "$work/thread.log"; then
	tail -n 1 "$work/address.log" "$work/thread.log"
else
	cat "$work/address.log" "$work/thread.log"
	exit 1
fi
