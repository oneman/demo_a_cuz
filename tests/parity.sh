#!/bin/sh
# The page and the XCB program must answer every console command the same way.
set -e
cd "$(dirname "$0")/.."
node tests/console.js < tests/script.txt > build/web.txt
./build/console < tests/script.txt > build/xcb.txt
if diff -u build/web.txt build/xcb.txt > build/parity.diff; then
    echo "parity: $(grep -c . tests/script.txt) commands, $(wc -l < build/web.txt | tr -d ' ') lines, identical"
else
    head -40 build/parity.diff; echo "parity: FAILED"; exit 1
fi
