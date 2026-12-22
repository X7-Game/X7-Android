#!/bin/sh
# builds and runs fit_test (scraper_fit's tests) on a PC: plain, then with
# AddressSanitizer and UBSan. On Windows: wsl sh fit_test.sh
set -e
cd "$(dirname "$0")"
CC=${CC:-gcc}
# the console's flags (../Makefile, CMakeLists.txt)
FLAGS="-std=gnu11 -O2 -ffast-math -fno-finite-math-only -Wall -Wextra"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

$CC $FLAGS -o "$out/fit_test" fit_test.c -lm
"$out/fit_test"
echo "--- with -fsanitize=address,undefined"
$CC $FLAGS -g -fsanitize=address,undefined -fno-sanitize-recover=all \
	-o "$out/fit_test_san" fit_test.c -lm
"$out/fit_test_san"
