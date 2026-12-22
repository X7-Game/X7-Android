#!/bin/sh
# builds and runs index_test (the scraper's lists) on a PC with
# AddressSanitizer and UBSan. On Windows: wsl sh index_test.sh
# With a file: TheGamesDB's real database-latest.json is read instead
set -e
real=${1:+$(realpath "$1")}
cd "$(dirname "$0")"
CC=${CC:-gcc}
FLAGS="-std=gnu11 -O2 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

$CC $FLAGS -I.. -I../../android -Wl,--wrap=statvfs -o "$out/index_test" index_test.c \
	../scraper_db.c ../scraper_tgdb.c ../scraper_stream.c ../scraper_match.c
"$out/index_test" ${real:+"$real"}
