#!/bin/sh
# builds and runs folders_test (what is one game, what is a folder of games,
# what Delete takes, as on Android) on a PC with AddressSanitizer and UBSan.
# On Windows: wsl sh folders_test.sh
set -e
cd "$(dirname "$0")"
CC=${CC:-gcc}
FLAGS="-std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-missing-field-initializers -DX7_ANDROID -fsanitize=address,undefined -fno-sanitize-recover=all"
out=$(mktemp -d)
trap 'rm -rf "$out" /tmp/x7folders.*' EXIT

$CC $FLAGS -I.. -I../../android -o "$out/folders_test" folders_test.c \
	../storscan.c -lm
"$out/folders_test" ../../../../../../tools/android/systems.txt
