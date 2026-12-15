/* GPL-3.0, see ../NOTICE. The co-op link's primitives, for LINK PLAY > ONLINE (link_online.c): SHA-1 (the WebSocket
 * handshake only), SHA-256, HMAC-SHA256, X25519 (TweetNaCl's, public domain) and AES-256-GCM, plus the system's random
 * bytes. Plain C, no tables but AES's S-box; checked against the Noise vectors the app's own tests use. */
#ifndef COOP_CRYPTO_H
#define COOP_CRYPTO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void coop_sha1(const void *data, size_t size, uint8_t out[20]);

struct coop_sha256 {
  uint32_t h[8];
  uint64_t bytes;
  uint8_t block[64];
  size_t used;
};
void coop_sha256_init(struct coop_sha256 *s);
void coop_sha256_add(struct coop_sha256 *s, const void *data, size_t size);
void coop_sha256_done(struct coop_sha256 *s, uint8_t out[32]);
void coop_sha256(const void *data, size_t size, uint8_t out[32]);
void coop_hmac_sha256(const uint8_t *key, size_t keySize, const void *data, size_t size, uint8_t out[32]);

/* X25519: the public key of SECRET, and the shared secret (false when it is all zero: a low-order public key). */
void coop_x25519_public(uint8_t out[32], const uint8_t secret[32]);
bool coop_x25519(uint8_t out[32], const uint8_t secret[32], const uint8_t peer[32]);

/* AES-256-GCM with a 12-byte nonce and a 16-byte tag after the ciphertext. Seal writes size + 16 bytes; open writes
 * size - 16 and is false (nothing usable written) when the tag doesn't match. */
void coop_aes_gcm_seal(const uint8_t key[32], const uint8_t nonce[12], const uint8_t *ad, size_t adSize,
                       const uint8_t *in, size_t size, uint8_t *out);
bool coop_aes_gcm_open(const uint8_t key[32], const uint8_t nonce[12], const uint8_t *ad, size_t adSize,
                       const uint8_t *in, size_t size, uint8_t *out);

/* SIZE bytes from the system's generator; false if it failed (nothing that needs them may go on). */
bool coop_random(void *out, size_t size);

/* Zeroes SIZE bytes in a way the compiler keeps. */
void coop_wipe(void *p, size_t size);

#endif
