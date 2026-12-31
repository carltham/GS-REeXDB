#!/bin/bash
# Tests REeXDB, and builds examples/shelf and runs it.
# Needs SQLite's library with its header (libsqlite3-dev), and GS-REeX and GS-REeXPlus beside GS-REeXDB.
# SPDX-License-Identifier: GPL-2.0-or-later
cd "$(dirname "$0")" || exit 1
plus=../../GS-REeXPlus/REeXPlus
dir=$(mktemp -d); trap 'rm -r "$dir"' EXIT
$plus/reextest tests/models.test.rx || exit 1
$plus/reexbuild examples/shelf/main.rx "$dir/shelf" || exit 1
[ "$("$dir/shelf" "$dir/shelf.db")" = $'Autumn, 120 pages\nWinter, 300 pages' ] || { echo "FAIL  the example"; exit 1; }
echo "ok    the example"
