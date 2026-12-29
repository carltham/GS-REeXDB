#!/bin/bash
# Builds examples/shelf.reex and runs it with a database of its own.
# Needs SQLite's library with its header (libsqlite3-dev), and GS-REeX and GS-REeXPlus beside GS-REeXDB.
# SPDX-License-Identifier: GPL-2.0-or-later
cd "$(dirname "$0")" || exit 1
reex=../../GS-REeX/REeX/src; plus=../../GS-REeXPlus/REeXPlus/src
dir=$(mktemp -d); trap 'rm -r "$dir"' EXIT
python3 $reex/reexc.py $plus/text.reex $plus/file.reex src/database.reex src/entity.reex examples/shelf.reex \
    -o "$dir/shelf" -c || exit 1
gcc -std=gnu11 -O2 -Wall -Wno-unused-function -I $reex/runtime -include src/database.h \
    "$dir/shelf.c" src/database.c -lsqlite3 -o "$dir/shelf" $CFLAGS || exit 1
"$dir/shelf" "$dir/shelf.db" 2> "$dir/errors" | tee "$dir/result"
[ "${PIPESTATUS[0]}" = 0 ] || { echo "FAIL  the program stopped"; cat "$dir/errors"; exit 1; }
echo "this is not a database, and it is longer than a hundred bytes, which is what the header of one takes; so there." > "$dir/other"
"$dir/shelf" "$dir/other" 2>/dev/null | grep -q "FAIL  tables are made" && echo "ok    another file is refused" || { echo "FAIL  another file is refused"; exit 1; }
! grep -q FAIL "$dir/result"
