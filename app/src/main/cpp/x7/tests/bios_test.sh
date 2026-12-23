#!/bin/sh
# builds and runs bios_test (the BIOS Checklist as on Android, and its
# table) on a PC with AddressSanitizer and UBSan. On Windows:
# wsl sh bios_test.sh
set -e
cd "$(dirname "$0")"
CC=${CC:-gcc}
FLAGS="-std=gnu11 -O2 -g -Wall -Wextra -DX7_ANDROID -fsanitize=address,undefined -fno-sanitize-recover=all"
out=$(mktemp -d)
trap 'rm -rf "$out" /tmp/x7bios.*' EXIT

$CC $FLAGS -I.. -I../../android -o "$out/bios_test" bios_test.c \
	../bioscheck.c ../biosmd5.c
"$out/bios_test" ../../../../../../tools/android/systems.txt \
	../../../../../../tools/android/bios.tsv
