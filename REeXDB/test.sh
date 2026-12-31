#!/bin/bash
# Builds examples/shelf and runs it with a database of its own.
# Needs SQLite's library with its header (libsqlite3-dev), and GS-REeX and GS-REeXPlus beside GS-REeXDB.
# SPDX-License-Identifier: GPL-2.0-or-later
cd "$(dirname "$0")" || exit 1
dir=$(mktemp -d); trap 'rm -r "$dir"' EXIT
../../GS-REeXPlus/REeXPlus/reexbuild examples/shelf/main.rx "$dir/shelf" || exit 1
"$dir/shelf" "$dir/shelf.db" 2> "$dir/errors" | tee "$dir/result"
[ "${PIPESTATUS[0]}" = 0 ] || { echo "FAIL  the program stopped"; cat "$dir/errors"; exit 1; }
echo "this is not a database, and it is longer than a hundred bytes, which is what the header of one takes; so there." > "$dir/other"
"$dir/shelf" "$dir/other" 2>/dev/null | grep -q "FAIL  tables are made" && echo "ok    another file is refused" || { echo "FAIL  another file is refused"; exit 1; }
! grep -q FAIL "$dir/result"
