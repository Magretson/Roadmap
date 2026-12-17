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
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections Tests/filesystem.c Projects/worlds.c -o build/filesystem
tmp=$(mktemp -d "$PWD/build/tree.XXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
(cd "$tmp" && ../filesystem)
echo "Filesystem, drag and drop, order and reopen checks passed."
gcc -O2 -fshort-wchar Tests/map.c Maps/view.c -pthread -lz -o build/map_test
(cd "$tmp" && ../map_test)
echo "Simulated PNG persistence, replacement and aspect ratio checks passed."
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections Tests/borders.c Maps/view.c -o build/borders_test
(cd "$tmp" && ../borders_test)
echo "Border editing, draft, file persistence, viewport and pixel checks passed."
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections Tests/delete.c Projects/worlds.c Interface/prompt.c -o build/delete_test
(cd "$tmp" && ../delete_test)
echo "Typed name, world deletion and sibling isolation checks passed."
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections Tests/cache.c Maps/view.c -o build/cache_test
build/cache_test
echo "Viewport reuse, terrain isolation and allocation counters passed."
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections Tests/entry.c \
  Interface/workspace.c Interface/atlas.c Projects/tree.c Projects/worlds.c \
  Maps/view.c Maps/borders.c -o build/entry_test
(cd "$tmp" && ../entry_test)
echo "Create, Open, double-click and repeated workspace entry checks passed."
