#!/usr/bin/env bash
# OGBox by Press5elect, GPL-3.0-or-later. The PC test of the settings screen's layout
# (tests/settings/settings_test.cpp), with the address and undefined-behaviour sanitizers.
#   tests/settings/run-settings-tests.sh [work folder]
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
root=$(cd "$here/../.." && pwd)
work=${1:-$root/build/settings-tests}
mkdir -p "$work"
# its files in the work folder (the console's /data/ogbox), for the settings of older versions
rm -rf "$work/data" && mkdir -p "$work/data/games"
sed "s#\"/data/ogbox#\"$work/data#g" "$root/ps5/src/ogbox_settings.cpp" > "$work/ogbox_settings.cpp"
"${CXX:-c++}" -std=c++20 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=undefined \
	-fno-omit-frame-pointer -I "$root/ps5/src" -I "$root/ps5/src/platform" "$here/settings_test.cpp" \
	"$work/ogbox_settings.cpp" "$root/ps5/src/ogbox_pad.cpp" -o "$work/settings_test"
"$work/settings_test" "$work/data"
