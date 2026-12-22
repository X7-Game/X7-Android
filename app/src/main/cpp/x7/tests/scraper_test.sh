#!/bin/sh
# builds and runs scraper_test (a game's whole search, with a pretend
# network) on a PC with AddressSanitizer and UBSan. On Windows:
# wsl sh scraper_test.sh
set -e
cd "$(dirname "$0")"
CC=${CC:-gcc}
FLAGS="-std=gnu11 -O2 -g -Wall -Wextra -Wno-format-truncation -Wno-missing-field-initializers -fsanitize=address,undefined -fno-sanitize-recover=all"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

# in the place of the ScreenScraper key
cat > "$out/scraper_credentials.h" <<END
#define SS_DEV_ID "the-dev-id"
#define SS_DEV_PASSWORD "the-dev-password"
#define SS_KEY_PRESENT 1
END
$CC $FLAGS -I"$out" -I.. -I../../android -o "$out/scraper_test" scraper_test.c \
	../scraper_db.c ../scraper_tgdb.c ../scraper_stream.c ../scraper_match.c ../scraper_hash.c ../scraper_json.c -lpthread
"$out/scraper_test"
