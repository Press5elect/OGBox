#!/usr/bin/env bash
# OGBox by Press5elect, GPL-3.0-or-later. The PC test of the settings screen's layout
# (tests/settings/settings_test.cpp), with the address and undefined-behaviour sanitizers.
#   tests/settings/run-settings-tests.sh [work folder]
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
root=$(cd "$here/../.." && pwd)
work=${1:-$root/build/settings-tests}
mkdir -p "$work"
"${CXX:-c++}" -std=c++20 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=undefined \
	-fno-omit-frame-pointer -I "$root/ps5/src" -I "$root/ps5/src/platform" "$here/settings_test.cpp" \
	"$root/ps5/src/ogbox_settings.cpp" "$root/ps5/src/ogbox_pad.cpp" -o "$work/settings_test"
"$work/settings_test"
