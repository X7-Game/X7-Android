// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_SCRAPER_HASH_H
#define X7_SCRAPER_HASH_H
/* what a database knows a game file by; a sum is "" when it was not made */
struct scrape_rom { char name[256]; long long size; char crc[9], md5[33], sha1[41]; };
/* A zip holding one game file is that file: the sums the databases have are
 * of the unpacked game, and the zip says its CRC. An arcade set is the zip
 * itself, known by its name; an .m3u its first disc. The sums of a file over
 * <limit> bytes are not made. */
void scraper_rom(const char *path, int arcade, long long limit, struct scrape_rom *r);
#endif
