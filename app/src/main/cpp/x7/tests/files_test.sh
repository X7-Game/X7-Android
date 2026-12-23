#!/bin/sh
# builds and runs files_test (the File Manager's moves while another program
# writes) on a PC with AddressSanitizer and UBSan, as on Android and as on the
# console. On Windows: wsl sh files_test.sh
set -e
cd "$(dirname "$0")"
CC=${CC:-gcc}
FLAGS="-std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

rc=0
for v in "-DX7_ANDROID" ""; do
	mkdir "$out/room"
	$CC $FLAGS $v -I.. -I../../android -o "$out/files_test" files_test.c \
		../fileops.c -lpthread
	echo "== ${v:-the console}"
	"$out/files_test" "$out/room" || rc=1
	rm -rf "$out/room"
done
exit $rc