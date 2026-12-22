// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef X7_HTTP_ANDROID_H
#define X7_HTTP_ANDROID_H
#include <stddef.h>
/* Worker-thread HTTPS through the framework. out is malloc'd, *n its size.
 * headers may be NULL. Returns HTTP status, or -1 on a Java/network error. */
int http_android_get(const char *url, const char *const *headers,
                     unsigned char **out, size_t *n, int timeout_ms);
/* into the file dest. 0, else less: -404 when that was the HTTP status, -1
 * on any other failure */
int http_android_download(const char *url, const char *dest,
                          const char *const *headers,
                          volatile int *cancel, int timeout_ms);
/* One named entry of a ZIP, uncompressed into dest (used for Metadata.xml). */
int http_android_zip_entry(const unsigned char *zip, size_t n,
                           const char *entry, const char *dest);
/* Stream a ZIP from an HTTPS URL and write one named entry into dest
 * (no whole-file buffer: Metadata.zip is large). 0 ok, -1 failed. */
int http_android_zip_url_entry(const char *url, const char *entry,
                               const char *dest, volatile int *cancel,
                               int timeout_ms);
#endif
