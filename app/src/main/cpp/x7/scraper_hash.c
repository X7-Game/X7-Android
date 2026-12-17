// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include "scraper.h"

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
	for (int i = 0; i < 16; i++) w[i] = p[4*i] | p[4*i+1]<<8 | p[4*i+2]<<16 | p[4*i+3]<<24;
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
static uint32_t be32(const unsigned char *p) { return (uint32_t)(p[0]<<24 | p[1]<<16 | p[2]<<8 | p[3]); }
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
struct hashes { char crc[16], md5[33], sha1[41]; };
static int hashes_of(const char *path, struct hashes *h)
{
	struct stat st; FILE *f = fopen(path, "rb"); unsigned char b[65536]; size_t n; uint32_t crc = ~0u; struct md5 m;
	if (!f) return -1;
	if (fstat(fileno(f), &st) || st.st_size > 256LL*1024*1024) { fclose(f); return -1; }
	md5_init(&m);
	while ((n = fread(b, 1, sizeof(b), f)) > 0) { for (size_t i = 0; i < n; i++) { crc ^= b[i]; for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1))); } md5_add(&m, b, n); }
	md5_end(&m, h->md5); rewind(f); sha_file(f, h->sha1); fclose(f); crc = ~crc;
	snprintf(h->crc, sizeof(h->crc), "%08x", crc); return 0;
}
void scraper_hashes(const char *path, char *crc, size_t cn, char *md5, size_t mn, char *sha1, size_t sn)
{
	struct hashes h;
	if (hashes_of(path, &h)) { *crc = *md5 = *sha1 = 0; return; }
	snprintf(crc, cn, "%s", h.crc); snprintf(md5, mn, "%s", h.md5); snprintf(sha1, sn, "%s", h.sha1);
}
