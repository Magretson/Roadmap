#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
gcc -O2 -ffunction-sections -fdata-sections -fshort-wchar -Wl,--gc-sections tests.c -o build/tests
build/tests
echo "Path and placement checks passed."
gcc -O2 -fshort-wchar Tests/projects.c -o build/projects_test
build/projects_test
echo "World folder and listing checks passed."
gcc -O2 -ffunction-sections -fdata-sections -fshort-wchar -Wl,--gc-sections Tests/menu.c -o build/menu_test
build/menu_test
echo "Menu navigation checks passed."
