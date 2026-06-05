#ifndef CC_SHA256_H
#define CC_SHA256_H
#include <stddef.h>

/* Raw 32-byte digest of `len` bytes at `data`. */
void sha256(const unsigned char *data, size_t len, unsigned char out[32]);

/* Lowercase hex digest (64 chars + NUL) of `len` bytes at `data`. */
void sha256_hex(const char *data, size_t len, char out[65]);

#endif
