// The Gen 7 save signature (memecrypto.h). SHA-1, SHA-256, AES-128 and the 768-bit modular power are written out here
// so the editor needs no crypto library; each is checked against its published test vectors in test_save_edit_3ds.cpp,
// and the whole against real saves (a re-signed, unchanged save keeps its signature byte for byte).
#include "memecrypto.h"

#include <array>
#include <cstring>
#include <vector>

namespace n3ds {
namespace {

// ---- SHA-1 and SHA-256 (FIPS 180-4) ----

uint32_t rol(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

// Pads [data] the SHA way and hands each 64-byte block to [block].
template <typename F>
void sha_blocks(const uint8_t* data, size_t len, F block) {
  size_t full = len / 64;
  for (size_t i = 0; i < full; i++) block(data + i * 64);
  uint8_t tail[128] = {};
  size_t rest = len - full * 64;
  std::memcpy(tail, data + full * 64, rest);
  tail[rest] = 0x80;
  size_t tailLen = rest + 9 <= 64 ? 64 : 128;
  uint64_t bits = (uint64_t)len * 8;
  for (int i = 0; i < 8; i++) tail[tailLen - 1 - i] = (uint8_t)(bits >> (8 * i));
  block(tail);
  if (tailLen == 128) block(tail + 64);
}

uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

}  // namespace

void sha1(const uint8_t* data, size_t len, uint8_t out[20]) {
  uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
  sha_blocks(data, len, [&](const uint8_t* b) {
    uint32_t w[80];
    for (int i = 0; i < 16; i++) w[i] = be32(b + 4 * i);
    for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = h[0], bb = h[1], c = h[2], d = h[3], e = h[4];
    for (int i = 0; i < 80; i++) {
      uint32_t f, k;
      if (i < 20) f = (bb & c) | (~bb & d), k = 0x5A827999;
      else if (i < 40) f = bb ^ c ^ d, k = 0x6ED9EBA1;
      else if (i < 60) f = (bb & c) | (bb & d) | (c & d), k = 0x8F1BBCDC;
      else f = bb ^ c ^ d, k = 0xCA62C1D6;
      uint32_t t = rol(a, 5) + f + e + k + w[i];
      e = d, d = c, c = rol(bb, 30), bb = a, a = t;
    }
    h[0] += a, h[1] += bb, h[2] += c, h[3] += d, h[4] += e;
  });
  for (int i = 0; i < 20; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
}

void sha256(const uint8_t* data, size_t len, uint8_t out[32]) {
  static const uint32_t K[64] = {
      0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
      0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
      0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
      0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
      0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
      0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
      0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
      0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  sha_blocks(data, len, [&](const uint8_t* b) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) w[i] = be32(b + 4 * i);
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t v[8];
    std::memcpy(v, h, sizeof v);
    for (int i = 0; i < 64; i++) {
      uint32_t s1 = ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25);
      uint32_t ch = (v[4] & v[5]) ^ (~v[4] & v[6]);
      uint32_t t1 = v[7] + s1 + ch + K[i] + w[i];
      uint32_t s0 = ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22);
      uint32_t maj = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
      std::memmove(v + 1, v, 7 * sizeof(uint32_t));
      v[4] += t1;
      v[0] = t1 + s0 + maj;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
  });
  for (int i = 0; i < 32; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
}

namespace {

// ---- AES-128 (FIPS 197), one block at a time ----

struct Aes {
  uint8_t rk[176];
  static const std::array<uint8_t, 256>& sbox() {
    static const std::array<uint8_t, 256> s = [] {
      std::array<uint8_t, 256> t{};
      uint8_t p = 1, q = 1;
      do {  // p walks the field by 3, q by 1/3; the S-box is q's affine image
        p = (uint8_t)(p ^ (p << 1) ^ (p & 0x80 ? 0x1B : 0));
        q ^= (uint8_t)(q << 1);
        q ^= (uint8_t)(q << 2);
        q ^= (uint8_t)(q << 4);
        if (q & 0x80) q ^= 0x09;
        auto r = [&](int n) { return (uint8_t)((q << n) | (q >> (8 - n))); };
        t[p] = (uint8_t)(q ^ r(1) ^ r(2) ^ r(3) ^ r(4) ^ 0x63);
      } while (p != 1);
      t[0] = 0x63;
      return t;
    }();
    return s;
  }
  static const std::array<uint8_t, 256>& inv() {
    static const std::array<uint8_t, 256> s = [] {
      std::array<uint8_t, 256> t{};
      for (int i = 0; i < 256; i++) t[sbox()[i]] = (uint8_t)i;
      return t;
    }();
    return s;
  }
  static uint8_t xt(uint8_t x) { return (uint8_t)((x << 1) ^ (x & 0x80 ? 0x1B : 0)); }
  static uint8_t mul(uint8_t x, uint8_t y) {
    uint8_t r = 0;
    for (; y; y >>= 1, x = xt(x))
      if (y & 1) r ^= x;
    return r;
  }
  explicit Aes(const uint8_t key[16]) {
    std::memcpy(rk, key, 16);
    uint8_t rcon = 1;
    for (int i = 16; i < 176; i += 4) {
      uint8_t t[4] = {rk[i - 4], rk[i - 3], rk[i - 2], rk[i - 1]};
      if (i % 16 == 0) {
        uint8_t first = t[0];
        t[0] = (uint8_t)(sbox()[t[1]] ^ rcon), t[1] = sbox()[t[2]], t[2] = sbox()[t[3]], t[3] = sbox()[first];
        rcon = xt(rcon);
      }
      for (int j = 0; j < 4; j++) rk[i + j] = (uint8_t)(rk[i - 16 + j] ^ t[j]);
    }
  }
  void encrypt(uint8_t b[16]) const {
    for (int i = 0; i < 16; i++) b[i] ^= rk[i];
    for (int round = 1; round <= 10; round++) {
      uint8_t s[16];
      for (int i = 0; i < 16; i++) s[i] = sbox()[b[(i + 4 * (i % 4)) % 16]];  // SubBytes + ShiftRows
      if (round < 10)
        for (int c = 0; c < 4; c++) {
          uint8_t* col = s + 4 * c;
          uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
          col[0] = (uint8_t)(xt(a0) ^ xt(a1) ^ a1 ^ a2 ^ a3);
          col[1] = (uint8_t)(a0 ^ xt(a1) ^ xt(a2) ^ a2 ^ a3);
          col[2] = (uint8_t)(a0 ^ a1 ^ xt(a2) ^ xt(a3) ^ a3);
          col[3] = (uint8_t)(xt(a0) ^ a0 ^ a1 ^ a2 ^ xt(a3));
        }
      for (int i = 0; i < 16; i++) b[i] = (uint8_t)(s[i] ^ rk[16 * round + i]);
    }
  }
  void decrypt(uint8_t b[16]) const {
    for (int i = 0; i < 16; i++) b[i] ^= rk[160 + i];
    for (int round = 9; round >= 0; round--) {
      uint8_t s[16];
      for (int i = 0; i < 16; i++) s[(i + 4 * (i % 4)) % 16] = inv()[b[i]];  // InvShiftRows + InvSubBytes
      for (int i = 0; i < 16; i++) s[i] ^= rk[16 * round + i];
      if (round > 0)
        for (int c = 0; c < 4; c++) {
          uint8_t* col = s + 4 * c;
          uint8_t a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3];
          col[0] = (uint8_t)(mul(a0, 14) ^ mul(a1, 11) ^ mul(a2, 13) ^ mul(a3, 9));
          col[1] = (uint8_t)(mul(a0, 9) ^ mul(a1, 14) ^ mul(a2, 11) ^ mul(a3, 13));
          col[2] = (uint8_t)(mul(a0, 13) ^ mul(a1, 9) ^ mul(a2, 14) ^ mul(a3, 11));
          col[3] = (uint8_t)(mul(a0, 11) ^ mul(a1, 13) ^ mul(a2, 9) ^ mul(a3, 14));
        }
      std::memcpy(b, s, 16);
    }
  }
};

// ---- 768-bit modular power ----

constexpr int kLimbs = 25;  // 800 bits: room for the 0x61-byte numbers
using Big = std::array<uint32_t, kLimbs>;

Big from_be(const uint8_t* p, size_t n) {
  Big r{};
  for (size_t i = 0; i < n; i++) {
    size_t bit = (n - 1 - i) * 8;
    r[bit / 32] |= (uint32_t)p[i] << (bit % 32);
  }
  return r;
}

// a < m on [kLimbs + 1] limbs.
bool less(const uint32_t* a, const uint32_t* m, int n) {
  for (int i = n - 1; i >= 0; i--)
    if (a[i] != m[i]) return a[i] < m[i];
  return false;
}

Big mulmod(const Big& a, const Big& b, const Big& m) {
  uint32_t prod[2 * kLimbs] = {};
  for (int i = 0; i < kLimbs; i++) {
    uint64_t carry = 0;
    for (int j = 0; j < kLimbs; j++) {
      uint64_t t = (uint64_t)a[i] * b[j] + prod[i + j] + carry;
      prod[i + j] = (uint32_t)t;
      carry = t >> 32;
    }
    prod[i + kLimbs] = (uint32_t)carry;
  }
  // Shift the product in from the top a bit at a time, keeping r < m.
  uint32_t r[kLimbs + 1] = {}, mm[kLimbs + 1] = {};
  std::memcpy(mm, m.data(), sizeof(uint32_t) * kLimbs);
  for (int bit = 2 * kLimbs * 32 - 1; bit >= 0; bit--) {
    for (int i = kLimbs; i > 0; i--) r[i] = (r[i] << 1) | (r[i - 1] >> 31);
    r[0] = (r[0] << 1) | ((prod[bit / 32] >> (bit % 32)) & 1);
    if (!less(r, mm, kLimbs + 1)) {
      uint64_t borrow = 0;
      for (int i = 0; i <= kLimbs; i++) {
        uint64_t t = (uint64_t)r[i] - mm[i] - borrow;
        r[i] = (uint32_t)t;
        borrow = (t >> 32) & 1;
      }
    }
  }
  Big out;
  std::memcpy(out.data(), r, sizeof(uint32_t) * kLimbs);
  return out;
}

// [in] (0x60 bytes, big-endian) to the power [exp] modulo [mod], written back right-aligned into [out].
void rsa(const uint8_t* in, const uint8_t* exp, size_t expLen, const Big& mod, uint8_t* out) {
  Big base = from_be(in, 0x60), r{};
  r[0] = 1;
  for (size_t i = 0; i < expLen; i++)
    for (int bit = 7; bit >= 0; bit--) {
      r = mulmod(r, r, mod);
      if ((exp[i] >> bit) & 1) r = mulmod(r, base, mod);
    }
  for (int i = 0; i < 0x60; i++) out[0x5F - i] = (uint8_t)(r[i / 4] >> (8 * (i % 4)));
}

// ---- The save key (PKHeX's MemeKeyIndex.PokedexAndSaveFile: its DER public key and private exponent) ----

const uint8_t kDer[] = {
    0x30, 0x7C, 0x30, 0x0D, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x01, 0x05, 0x00, 0x03,
    0x6B, 0x00, 0x30, 0x68, 0x02, 0x61, 0x00, 0xB6, 0x1E, 0x19, 0x20, 0x91, 0xF9, 0x0A, 0x8F, 0x76, 0xA6, 0xEA,
    0xAA, 0x9A, 0x3C, 0xE5, 0x8C, 0x86, 0x3F, 0x39, 0xAE, 0x25, 0x3F, 0x03, 0x78, 0x16, 0xF5, 0x97, 0x58, 0x54,
    0xE0, 0x7A, 0x9A, 0x45, 0x66, 0x01, 0xE7, 0xC9, 0x4C, 0x29, 0x75, 0x9F, 0xE1, 0x55, 0xC0, 0x64, 0xED, 0xDF,
    0xA1, 0x11, 0x44, 0x3F, 0x81, 0xEF, 0x1A, 0x42, 0x8C, 0xF6, 0xCD, 0x32, 0xF9, 0xDA, 0xC9, 0xD4, 0x8E, 0x94,
    0xCF, 0xB3, 0xF6, 0x90, 0x12, 0x0E, 0x8E, 0x6B, 0x91, 0x11, 0xAD, 0xDA, 0xF1, 0x1E, 0x7C, 0x96, 0x20, 0x8C,
    0x37, 0xC0, 0x14, 0x3F, 0xF2, 0xBF, 0x3D, 0x7E, 0x83, 0x11, 0x41, 0xA9, 0x73, 0x02, 0x03, 0x01, 0x00, 0x01};
const uint8_t kPrivate[] = {
    0x00, 0x77, 0x54, 0x55, 0x66, 0x8F, 0xFF, 0x3C, 0xBA, 0x30, 0x26, 0xC2, 0xD0, 0xB2, 0x6B, 0x80, 0x85, 0x89,
    0x59, 0x58, 0x34, 0x11, 0x57, 0xAE, 0xB0, 0x3B, 0x6B, 0x04, 0x95, 0xEE, 0x57, 0x80, 0x3E, 0x21, 0x86, 0xEB,
    0x6C, 0xB2, 0xEB, 0x62, 0xA7, 0x1D, 0xF1, 0x8A, 0x3C, 0x9C, 0x65, 0x79, 0x07, 0x76, 0x70, 0x96, 0x1B, 0x3A,
    0x61, 0x02, 0xDA, 0xBE, 0x5A, 0x19, 0x4A, 0xB5, 0x8C, 0x32, 0x50, 0xAE, 0xD5, 0x97, 0xFC, 0x78, 0x97, 0x8A,
    0x32, 0x6D, 0xB1, 0xD7, 0xB2, 0x8D, 0xCC, 0xCB, 0x2A, 0x3E, 0x01, 0x4E, 0xDB, 0xD3, 0x97, 0xAD, 0x33, 0xB8,
    0xF2, 0x8C, 0xD5, 0x25, 0x05, 0x42, 0x51};
static_assert(sizeof kDer == 0x7E && sizeof kPrivate == 0x61);

const Big& modulus() {
  static const Big n = from_be(kDer + 0x18, 0x61);
  return n;
}
const uint8_t* kPublic = kDer + 0x7B;  // 3 bytes: 65537

constexpr size_t kSig = 0x60, kChunk = 16;

Aes key_for(const uint8_t* payload, size_t len) {
  std::vector<uint8_t> buf(kDer, kDer + sizeof kDer);
  buf.insert(buf.end(), payload, payload + len);
  uint8_t h[20];
  sha1(buf.data(), buf.size(), h);
  return Aes(h);
}

void xor16(uint8_t* a, const uint8_t* b) {
  for (size_t i = 0; i < kChunk; i++) a[i] ^= b[i];
}

void subkey(const uint8_t t[16], uint8_t out[16]) {  // the games' doubling, carried byte pair by byte pair
  for (int i = 0; i < 16; i += 2) {
    uint8_t b1 = t[i], b2 = t[i + 1];
    out[i] = (uint8_t)(2 * b1 + (b2 >> 7));
    out[i + 1] = (uint8_t)(2 * b2);
    if (i + 2 < 16) out[i + 1] = (uint8_t)(out[i + 1] + (t[i + 2] >> 7));
  }
  if (t[0] & 0x80) out[15] ^= 0x87;
}

void aes_encrypt(uint8_t* data, size_t len) {
  uint8_t* sig = data + len - kSig;
  Aes aes = key_for(data, len - kSig);
  uint8_t temp[16] = {}, next[16];
  for (size_t i = 0; i < kSig; i += kChunk) {
    xor16(sig + i, temp);
    aes.encrypt(sig + i);
    std::memcpy(temp, sig + i, kChunk);
  }
  xor16(temp, sig);
  subkey(temp, next);
  for (size_t i = 0; i < kSig; i += kChunk) xor16(sig + i, next);
  std::memset(temp, 0, sizeof temp);
  for (size_t i = kSig; i > 0; i -= kChunk) {
    uint8_t* s = sig + i - kChunk;
    std::memcpy(next, s, kChunk);
    aes.encrypt(s);
    xor16(s, temp);
    std::memcpy(temp, next, kChunk);
  }
}

void aes_decrypt(uint8_t* data, size_t len) {
  uint8_t* sig = data + len - kSig;
  Aes aes = key_for(data, len - kSig);
  uint8_t temp[16] = {}, next[16];
  for (size_t i = kSig; i > 0; i -= kChunk) {
    uint8_t* s = sig + i - kChunk;
    xor16(temp, s);
    aes.decrypt(temp);
    std::memcpy(s, temp, kChunk);
  }
  xor16(temp, sig + kSig - kChunk);
  subkey(temp, next);
  for (size_t i = 0; i < kSig; i += kChunk) xor16(sig + i, next);
  std::memset(next, 0, sizeof next);
  for (size_t i = 0; i < kSig; i += kChunk) {
    std::memcpy(temp, sig + i, kChunk);
    aes.decrypt(sig + i);
    xor16(sig + i, next);
    std::memcpy(next, temp, kChunk);
  }
}

bool decrypt_compare(std::vector<uint8_t>& out, const uint8_t* sigBuf) {
  std::memcpy(out.data() + out.size() - kSig, sigBuf, kSig);
  aes_decrypt(out.data(), out.size());
  uint8_t h[20];
  sha1(out.data(), out.size() - 8, h);
  return std::memcmp(h, out.data() + out.size() - 8, 8) == 0;
}

// Opens a signed message [in] of [len] bytes into [out]; false when the signature doesn't hold.
bool verify_meme(const uint8_t* in, size_t len, std::vector<uint8_t>& out) {
  uint8_t sigBuf[kSig];
  rsa(in + len - kSig, kPublic, 3, modulus(), sigBuf);
  out.assign(in, in + len);
  if (decrypt_compare(out, sigBuf)) return true;
  sigBuf[0] |= 0x80;
  out.assign(in, in + len);
  return decrypt_compare(out, sigBuf);
}

void sign_meme(uint8_t* data, size_t len) {
  uint8_t h[20];
  sha1(data, len - 8, h);
  std::memcpy(data + len - 8, h, 8);
  aes_encrypt(data, len);
  uint8_t* sig = data + len - kSig;
  sig[0] &= 0x7F;
  rsa(sig, kPrivate, sizeof kPrivate, modulus(), sig);
}

constexpr size_t kSaveSigLen = 0x80;

}  // namespace

void aes128_encrypt(const uint8_t key[16], uint8_t block[16]) { Aes(key).encrypt(block); }
void aes128_decrypt(const uint8_t key[16], uint8_t block[16]) { Aes(key).decrypt(block); }

bool meme_save_regions(size_t size, size_t* sigOffset, size_t* tableOffset, size_t* tableLength) {
  if (size != kSaveSizeSM && size != kSaveSizeUSUM) return false;
  bool usum = size == kSaveSizeUSUM;
  *sigOffset = (usum ? 0x6C000 : 0x6BA00) + 0x100;
  *tableOffset = size - 0x200;
  *tableLength = usum ? 0x150 : 0x140;
  return true;
}

bool meme_verify_save(const uint8_t* save, size_t size) {
  size_t sigOff, tabOff, tabLen;
  if (!meme_save_regions(size, &sigOff, &tabOff, &tabLen)) return false;
  std::vector<uint8_t> out;
  if (!verify_meme(save + sigOff, kSaveSigLen, out)) return false;
  uint8_t h[32];
  sha256(save + tabOff, tabLen, h);
  return std::memcmp(out.data(), h, 32) == 0;
}

bool meme_sign_save(uint8_t* save, size_t size) {
  size_t sigOff, tabOff, tabLen;
  if (!meme_save_regions(size, &sigOff, &tabOff, &tabLen)) return false;
  uint8_t* sig = save + sigOff;
  std::memset(sig, 0, kSaveSigLen);  // the game signs a cleared region: the hash, then zeros
  sha256(save + tabOff, tabLen, sig);
  sign_meme(sig, kSaveSigLen);
  return true;
}

}  // namespace n3ds
