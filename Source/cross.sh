#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
shopt -s nullglob
objects=()
for src in window.c {Core,Interface,Projects,Maps,Editor}/*.c; do
  obj="${src//\//_}.obj"
  opt=-Os
  if [[ $src == Maps/tiles.c || $src == Maps/overlay.c ]]; then opt=-O2; fi
  gcc -Wall -Wno-missing-field-initializers -mabi=ms -mno-red-zone -ffreestanding -fno-asynchronous-unwind-tables -fno-stack-protector -fshort-wchar -fno-jump-tables "$opt" -S "$src" -o build/app.s
  python3 assemble.py build/app.s "build/$obj"
  objects+=("$obj")
done
cd build
for lib in KERNEL32 USER32 GDI32 SHELL32 COMDLG32 CABINET GDIPLUS; do
  awk -v lib="$lib" '/^\/\//{active=($2==lib)} active && /;$/ {sub(/\(.*/,"");print $NF}' ../platform.h | tr -d '*' > "$lib.names"
  if [[ $lib == GDIPLUS ]]; then grep "^int Gdip\|^void Gdip" ../Maps/map.c | cut -d"(" -f1 | cut -d" " -f2 > "$lib.names"; fi
  { echo "LIBRARY $lib.dll";echo EXPORTS;cat "$lib.names"; } > "$lib.def"
  awk '{print ".globl "$1"\n"$1": ret"}' "$lib.names" > symbols.s
  python3 ../assemble.py symbols.s symbols.obj
  ld -mi386pep --dll -e 0 "$lib.def" symbols.obj --out-implib "$lib.a" -o stub.dll
done
ld -mi386pep --no-insert-timestamp --subsystem windows -e start --nxcompat --dynamicbase "${objects[@]}" KERNEL32.a USER32.a GDI32.a SHELL32.a COMDLG32.a CABINET.a GDIPLUS.a -o candidate.exe
python3 ../Tests/check_pe.py candidate.exe
app=$(awk '$1=="#define" && $2=="APP_ID" {print $3}' ../application.h)
[[ "$app" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]]
mkdir -p ../../Test
mv -f candidate.exe "../../Test/$app.exe"
echo "Test build ready in Test/$app.exe"
