// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64	/* zips over 2 GB on a 32-bit device */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include "scraper_hash.h"

struct md5 { uint32_t h[4]; uint64_t n; unsigned char b[64]; size_t used; };
static uint32_t rol(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
static void md5_block(struct md5 *m, const unsigned char *p)
{
	static const uint32_t k[64] = {
0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391};
	static const int s[64] = {7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21};
	uint32_t a = m->h[0], b = m->h[1], c = m->h[2], d = m->h[3], w[16];
	for (int i = 0; i < 16; i++) w[i] = p[4*i] | p[4*i+1]<<8 | p[4*i+2]<<16 | (uint32_t)p[4*i+3]<<24;
	for (int i = 0; i < 64; i++) {
		uint32_t f; int g;
		if (i < 16) { f = (b & c) | (~b & d); g = i; }
		else if (i < 32) { f = (d & b) | (~d & c); g = (5*i + 1) & 15; }
		else if (i < 48) { f = b ^ c ^ d; g = (3*i + 5) & 15; }
		else { f = c ^ (b | ~d); g = (7*i) & 15; }
		uint32_t t = d; d = c; c = b; b += rol(a + f + k[i] + w[g], s[i]); a = t;
	}
	m->h[0] += a; m->h[1] += b; m->h[2] += c; m->h[3] += d;
}
static void md5_init(struct md5 *m) { memset(m, 0, sizeof(*m)); m->h[0] = 0x67452301; m->h[1] = 0xefcdab89; m->h[2] = 0x98badcfe; m->h[3] = 0x10325476; }
static void md5_add(struct md5 *m, const unsigned char *p, size_t n)
{
	m->n += n;
	while (n) { size_t k = 64 - m->used; if (k > n) k = n; memcpy(m->b + m->used, p, k); m->used += k; p += k; n -= k; if (m->used == 64) { md5_block(m, m->b); m->used = 0; } }
}
static void md5_end(struct md5 *m, char out[33])
{
	uint64_t bits = m->n * 8; unsigned char pad[72] = {0x80}; size_t n = m->used < 56 ? 56 - m->used : 120 - m->used;
	md5_add(m, pad, n); for (int i = 0; i < 8; i++) { pad[i] = (unsigned char)(bits >> (8*i)); } md5_add(m, pad, 8);
	for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) sprintf(out + i*8 + j*2, "%02x", (unsigned)(m->h[i] >> (8*j) & 255));
	out[32] = 0;
}
static uint32_t be32(const unsigned char *p) { return (uint32_t)p[0]<<24 | p[1]<<16 | p[2]<<8 | p[3]; }
static void sha_block(uint32_t h[5], const unsigned char *p)
{
	uint32_t w[80], a,b,c,d,e,f,k,t;
	for (int i = 0; i < 16; i++) w[i] = be32(p + 4*i);
	for (int i = 16; i < 80; i++) w[i] = rol(w[i-3] ^ w[i-8] ^ w[i-14] ^ w[i-16], 1);
	a=h[0];b=h[1];c=h[2];d=h[3];e=h[4];
	for (int i=0;i<80;i++) { if(i<20){f=(b&c)|(~b&d);k=0x5a827999;} else if(i<40){f=b^c^d;k=0x6ed9eba1;} else if(i<60){f=(b&c)|(b&d)|(c&d);k=0x8f1bbcdc;} else {f=b^c^d;k=0xca62c1d6;} t=rol(a,5)+f+e+k+w[i];e=d;d=c;c=rol(b,30);b=a;a=t; }
	h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;
}
static void sha_file(FILE *f, char out[41])
{
	uint32_t h[5] = {0x67452301,0xefcdab89,0x98badcfe,0x10325476,0xc3d2e1f0};
	unsigned char blk[64];
	uint64_t n = 0;
	size_t used = 0, got;
	while ((got = fread(blk + used, 1, 64 - used, f)) > 0) {
		used += got; n += got;
		if (used == 64) { sha_block(h, blk); used = 0; }
	}
	uint64_t bits = n * 8;
	blk[used++] = 0x80;
	if (used > 56) { memset(blk + used, 0, 64 - used); sha_block(h, blk); used = 0; }
	memset(blk + used, 0, 56 - used);
	for (int i = 0; i < 8; i++) blk[56 + i] = (unsigned char)(bits >> (56 - 8 * i));
	sha_block(h, blk);
	for (int i = 0; i < 5; i++) for (int j = 0; j < 4; j++) sprintf(out + i*8 + j*2, "%02x", (unsigned)(h[i] >> (24 - 8*j) & 255));
	out[40] = 0;
}
/* the sums of a whole file */
static void sums(const char *path, struct scrape_rom *r)
{
	static uint32_t table[256];
	unsigned char b[65536];
	struct md5 m;
	uint32_t crc = ~0u;
	size_t n;
	FILE *f = fopen(path, "rb");

	if (!f) return;
	for (uint32_t i = 0; i < 256; i++) {
		uint32_t c = i;
		for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
		table[i] = c;
	}
	md5_init(&m);
	while ((n = fread(b, 1, sizeof(b), f)) > 0) {
		for (size_t i = 0; i < n; i++) crc = (crc >> 8) ^ table[(crc ^ b[i]) & 255];
		md5_add(&m, b, n);
	}
	md5_end(&m, r->md5);
	rewind(f);
	sha_file(f, r->sha1);
	fclose(f);
	snprintf(r->crc, sizeof(r->crc), "%08X", ~crc);
}

static uint32_t le(const unsigned char *p, int n)
{
	uint32_t v = 0;
	while (n--) v = v << 8 | p[n];
	return v;
}

/* The one game file in a zip: its name, size and CRC are in the zip's
 * directory, at the end. 0: several of them, or not to be read */
static int zip_inner(const char *path, struct scrape_rom *r)
{
	unsigned char b[65536 + 22], h[46];
	int at, count, found = 0;
	size_t n;
	off_t size;
	FILE *f = fopen(path, "rb");

	if (!f) return 0;
	if (fseeko(f, 0, SEEK_END) || (size = ftello(f)) < 22) goto done;
	n = size < (off_t)sizeof(b) ? (size_t)size : sizeof(b);
	if (fseeko(f, size - (off_t)n, SEEK_SET) || fread(b, 1, n, f) != n) goto done;
	for (at = (int)n - 22; at >= 0 && memcmp(b + at, "PK\5\6", 4); at--) ;
	if (at < 0) goto done;
	count = (int)le(b + at + 10, 2);
	if (fseeko(f, (off_t)le(b + at + 16, 4), SEEK_SET)) goto done;
	while (count--) {
		char name[1024], *base = name;
		size_t len;
		if (fread(h, 1, sizeof(h), f) != sizeof(h) || memcmp(h, "PK\1\2", 4)) { found = 0; break; }
		len = le(h + 28, 2);
		if (len >= sizeof(name) || fread(name, 1, len, f) != len ||
		    fseeko(f, (off_t)(le(h + 30, 2) + le(h + 32, 2)), SEEK_CUR)) { found = 0; break; }
		name[len] = 0;
		for (char *p = name; *p; p++) if (*p == '/' || *p == '\\') base = p + 1;
		len = strlen(base);
		/* a folder, or a note that came with the game */
		if (!len || *base == '.' || (len > 4 && (!strcasecmp(base + len - 4, ".txt") || !strcasecmp(base + len - 4, ".nfo")))) continue;
		/* (the size of a file of 4 GB or more is not here) */
		if (found++ || le(h + 24, 4) == ~0u) { found = 0; break; }
		snprintf(r->name, sizeof(r->name), "%s", base);
		snprintf(r->crc, sizeof(r->crc), "%08X", le(h + 16, 4));
		r->size = le(h + 24, 4);
	}
done:
	fclose(f);
	return found;
}

/* the first disc an .m3u lists, if it is there */
static int m3u_first(const char *path, char *disc, size_t n)
{
	char line[1024];
	const char *slash = strrchr(path, '/');
	int found = 0;
	FILE *f = fopen(path, "r");

	if (!f) return 0;
	while (!found && fgets(line, sizeof(line), f)) {
		char *p = line;
		line[strcspn(line, "\r\n")] = 0;
		if (!strncmp(p, "\xef\xbb\xbf", 3)) p += 3;
		if (!*p || *p == '#') continue;
		for (char *q = p; *q; q++) if (*q == '\\') *q = '/';
		snprintf(disc, n, "%.*s%s", slash ? (int)(slash - path + 1) : 0, path, p);
		found = !access(disc, F_OK);
	}
	fclose(f);
	return found;
}

void scraper_rom(const char *path, int arcade, long long limit, struct scrape_rom *r)
{
	char disc[1400];
	const char *dot = strrchr(path, '.'), *slash;
	struct stat st;

	memset(r, 0, sizeof(*r));
	if (dot && !arcade && !strcasecmp(dot, ".zip") && zip_inner(path, r)) return;
	if (dot && !strcasecmp(dot, ".m3u") && m3u_first(path, disc, sizeof(disc))) path = disc;
	slash = strrchr(path, '/');
	/* what zip_inner() may have found of a zip with more in it */
	memset(r, 0, sizeof(*r));
	snprintf(r->name, sizeof(r->name), "%s", slash ? slash + 1 : path);
	if (stat(path, &st)) return;
	r->size = st.st_size;
	if (r->size <= limit) sums(path, r);
}
