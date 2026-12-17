/* Project AVA ... in-house SHA-256 (FIPS 180-4). No external dependencies. */
#ifndef AVA_SHA256_H
#define AVA_SHA256_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t h[8];
    uint64_t len;
    uint8_t buf[64];
    size_t buflen;
} ava_sha256;

void ava_sha256_init(ava_sha256 *s);
void ava_sha256_update(ava_sha256 *s, const void *data, size_t len);
void ava_sha256_final(ava_sha256 *s, uint8_t out[32]);
/* Convenience: hex digest (65 bytes incl. NUL) of a NUL-terminated string. */
void ava_sha256_hex_str(const char *text, char out[65]);

#endif
