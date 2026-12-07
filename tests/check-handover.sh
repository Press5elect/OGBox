#!/usr/bin/env bash
# OGBox by Press5elect, GPL-3.0-or-later. docs/dev/handover.md is never deleted or emptied: it is the
# state of the work in flight, rewritten in place (docs/dev/workflow.md). Fails when it is missing, short, or
# lacks the sections a rewrite keeps.
set -euo pipefail
f=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/docs/dev/handover.md
[[ -f $f ]] || { echo "handover: docs/dev/handover.md is missing: it is never deleted (restore it from git)"; exit 1; }
for heading in '# Handover' '## Rules that bite' '## Trees' '## Test builds waiting on the owner'; do
	grep -qx -- "$heading" "$f" || { echo "handover: its section \"$heading\" is gone"; exit 1; }
done
(($(wc -l < "$f") >= 30)) || { echo "handover: only $(wc -l < "$f") lines: rewrite it, don't empty it"; exit 1; }
echo "handover: present"
