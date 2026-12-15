// The signature a Sun / Moon / Ultra Sun / Ultra Moon save carries: a SHA-256 of the save's block checksum table, sealed
// with the games' "memecrypto" (AES-128 in a two-pass CBC with a CMAC-like subkey, keyed from the RSA key and the hash,
// then raw RSA-768). The editor checks it on open and writes it again after an edit, as the game does. Follows PKHeX's
// MemeCrypto (GPLv3, credited in docs/CREDITS.md); the key is the games' own save key that PKHeX publishes.
#pragma once

#include <cstddef>
#include <cstdint>

namespace n3ds {

constexpr size_t kSaveSizeSM = 0x6BE00, kSaveSizeUSUM = 0x6CC00;

void sha1(const uint8_t* data, size_t len, uint8_t out[20]);
void sha256(const uint8_t* data, size_t len, uint8_t out[32]);
void aes128_encrypt(const uint8_t key[16], uint8_t block[16]);  // one block (tests: FIPS 197's vector)
void aes128_decrypt(const uint8_t key[16], uint8_t block[16]);

// Where the signature sits in a save of [size] (SM or USUM), and the table it covers. False for any other size.
bool meme_save_regions(size_t size, size_t* sigOffset, size_t* tableOffset, size_t* tableLength);

// True when [save]'s signature opens with the games' public key and holds the hash of its checksum table now.
bool meme_verify_save(const uint8_t* save, size_t size);

// Signs [save] in place over its checksum table (the table must be final). False for a size that isn't SM or USUM.
bool meme_sign_save(uint8_t* save, size_t size);

}  // namespace n3ds
