#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
gcc -O2 -ffunction-sections -fdata-sections -fshort-wchar -Wl,--gc-sections tests.c -o build/tests
build/tests
echo "Path and placement checks passed."
