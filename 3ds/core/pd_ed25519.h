// Ed25519 signature checks (RFC 8032) and SHA-512 (FIPS 180-4), for DATA PACKS (pd_pack.h): the apps take a pack only
// when its signature checks out against the public key they were built with. Verify only: nothing here signs.
#ifndef PD_ED25519_H
#define PD_ED25519_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void pd_sha512(const uint8_t* msg, size_t len, uint8_t out[64]);

// Whether sig (64 bytes: R, then S little-endian) is pk's (32 bytes) signature of msg. A non-canonical S (S >= L) or a
// key or R that isn't a point fails, as RFC 8032 asks.
bool pd_ed25519_verify(const uint8_t sig[64], const uint8_t* msg, size_t len, const uint8_t pk[32]);

#endif
