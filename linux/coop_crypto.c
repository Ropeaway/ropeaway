/* GPL-3.0, see ../NOTICE. The co-op link's primitives (coop_crypto.h). X25519 is TweetNaCl's crypto_scalarmult
 * (Bernstein, van Gastel, Janssen, Lange, Schwabe, Smetsers; public domain), as it is but for the names. */
#include "coop_crypto.h"
#include <pthread.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/random.h>
#include <unistd.h>
#endif

void coop_wipe(void *p, size_t size) {
  volatile uint8_t *b = p;
  while (size--)
    *b++ = 0;
}

bool coop_random(void *out, size_t size) {
#ifdef _WIN32
  return BCryptGenRandom(NULL, out, (ULONG)size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
  uint8_t *p = out;
  while (size) {
    ssize_t got = getrandom(p, size, 0);
    if (got < 0 && errno == EINTR)
      continue;
    if (got <= 0) {
      int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
      if (fd < 0)
        return false;
      while (size) {
        ssize_t r = read(fd, p, size);
        if (r < 0 && errno == EINTR)
          continue;
        if (r <= 0) {
          close(fd);
          return false;
        }
        p += r, size -= (size_t)r;
      }
      close(fd);
      return true;
    }
    p += got, size -= (size_t)got;
  }
  return true;
#endif
}

/* ---- SHA-1 (only the WebSocket handshake's Sec-WebSocket-Accept) ---- */

#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

void coop_sha1(const void *data, size_t size, uint8_t out[20]) {
  uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
  const uint8_t *in = data;
  uint64_t bits = (uint64_t)size * 8;
  uint8_t block[64];
  size_t left = size;
  bool lenDone = false, padDone = false;
  while (!lenDone) {
    size_t take = left < 64 ? left : 64;
    memset(block, 0, 64);
    memcpy(block, in, take);
    in += take, left -= take;
    if (take < 64) {
      if (!padDone)
        block[take] = 0x80, padDone = true;
      if (take < 56) {
        for (int i = 0; i < 8; i++)
          block[63 - i] = (uint8_t)(bits >> (8 * i));
        lenDone = true;
      }
    }
    uint32_t w[80];
    for (int i = 0; i < 16; i++)
      w[i] = (uint32_t)block[4 * i] << 24 | (uint32_t)block[4 * i + 1] << 16 | (uint32_t)block[4 * i + 2] << 8 |
             block[4 * i + 3];
    for (int i = 16; i < 80; i++)
      w[i] = ROL(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    for (int i = 0; i < 80; i++) {
      uint32_t f, k;
      if (i < 20)
        f = (b & c) | (~b & d), k = 0x5A827999;
      else if (i < 40)
        f = b ^ c ^ d, k = 0x6ED9EBA1;
      else if (i < 60)
        f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDC;
      else
        f = b ^ c ^ d, k = 0xCA62C1D6;
      uint32_t t = ROL(a, 5) + f + e + k + w[i];
      e = d, d = c, c = ROL(b, 30), b = a, a = t;
    }
    h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
  }
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 4; j++)
      out[4 * i + j] = (uint8_t)(h[i] >> (24 - 8 * j));
}

/* ---- SHA-256 and HMAC ---- */

static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void sha256_block(uint32_t h[8], const uint8_t *p) {
  uint32_t w[64];
  for (int i = 0; i < 16; i++)
    w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
  for (int i = 16; i < 64; i++) {
    uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
  for (int i = 0; i < 64; i++) {
    uint32_t t1 = hh + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K256[i] + w[i];
    uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
    hh = g, g = f, f = e, e = d + t1, d = c, c = b, b = a, a = t1 + t2;
  }
  h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e, h[5] += f, h[6] += g, h[7] += hh;
}

void coop_sha256_init(struct coop_sha256 *s) {
  static const uint32_t iv[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  memcpy(s->h, iv, sizeof iv);
  s->bytes = 0;
  s->used = 0;
}

void coop_sha256_add(struct coop_sha256 *s, const void *data, size_t size) {
  const uint8_t *p = data;
  s->bytes += size;
  while (size) {
    size_t take = 64 - s->used < size ? 64 - s->used : size;
    memcpy(s->block + s->used, p, take);
    s->used += take, p += take, size -= take;
    if (s->used == 64) {
      sha256_block(s->h, s->block);
      s->used = 0;
    }
  }
}

void coop_sha256_done(struct coop_sha256 *s, uint8_t out[32]) {
  uint64_t bits = s->bytes * 8;
  uint8_t pad = 0x80, zero = 0, len[8];
  coop_sha256_add(s, &pad, 1);
  while (s->used != 56)
    coop_sha256_add(s, &zero, 1);
  for (int i = 0; i < 8; i++)
    len[i] = (uint8_t)(bits >> (56 - 8 * i));
  coop_sha256_add(s, len, 8);
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 4; j++)
      out[4 * i + j] = (uint8_t)(s->h[i] >> (24 - 8 * j));
  coop_wipe(s, sizeof *s);
}

void coop_sha256(const void *data, size_t size, uint8_t out[32]) {
  struct coop_sha256 s;
  coop_sha256_init(&s);
  coop_sha256_add(&s, data, size);
  coop_sha256_done(&s, out);
}

void coop_hmac_sha256(const uint8_t *key, size_t keySize, const void *data, size_t size, uint8_t out[32]) {
  uint8_t k[64] = {0}, pad[64], inner[32];
  if (keySize > 64)
    coop_sha256(key, keySize, k);
  else
    memcpy(k, key, keySize);
  struct coop_sha256 s;
  for (int i = 0; i < 64; i++)
    pad[i] = k[i] ^ 0x36;
  coop_sha256_init(&s);
  coop_sha256_add(&s, pad, 64);
  coop_sha256_add(&s, data, size);
  coop_sha256_done(&s, inner);
  for (int i = 0; i < 64; i++)
    pad[i] = k[i] ^ 0x5c;
  coop_sha256_init(&s);
  coop_sha256_add(&s, pad, 64);
  coop_sha256_add(&s, inner, 32);
  coop_sha256_done(&s, out);
  coop_wipe(k, sizeof k);
  coop_wipe(pad, sizeof pad);
  coop_wipe(inner, sizeof inner);
}

/* ---- X25519 (TweetNaCl) ---- */

typedef int64_t gf[16];
static const gf gf121665 = {0xDB41, 1};

static void car25519(gf o) {
  for (int i = 0; i < 16; i++) {
    o[i] += (int64_t)1 << 16;
    int64_t c = o[i] >> 16;
    o[(i + 1) * (i < 15)] += c - 1 + 37 * (c - 1) * (i == 15);
    o[i] -= c * ((int64_t)1 << 16);
  }
}

static void sel25519(gf p, gf q, int b) {
  int64_t c = ~(int64_t)(b - 1);
  for (int i = 0; i < 16; i++) {
    int64_t t = c & (p[i] ^ q[i]);
    p[i] ^= t;
    q[i] ^= t;
  }
}

static void pack25519(uint8_t *o, const gf n) {
  gf m, t;
  for (int i = 0; i < 16; i++)
    t[i] = n[i];
  car25519(t);
  car25519(t);
  car25519(t);
  for (int j = 0; j < 2; j++) {
    m[0] = t[0] - 0xffed;
    for (int i = 1; i < 15; i++) {
      m[i] = t[i] - 0xffff - ((m[i - 1] >> 16) & 1);
      m[i - 1] &= 0xffff;
    }
    m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1);
    int b = (int)((m[15] >> 16) & 1);
    m[14] &= 0xffff;
    sel25519(t, m, 1 - b);
  }
  for (int i = 0; i < 16; i++) {
    o[2 * i] = (uint8_t)(t[i] & 0xff);
    o[2 * i + 1] = (uint8_t)(t[i] >> 8);
  }
}

static void unpack25519(gf o, const uint8_t *n) {
  for (int i = 0; i < 16; i++)
    o[i] = n[2 * i] + ((int64_t)n[2 * i + 1] << 8);
  o[15] &= 0x7fff;
}

static void gf_add(gf o, const gf a, const gf b) {
  for (int i = 0; i < 16; i++)
    o[i] = a[i] + b[i];
}

static void gf_sub(gf o, const gf a, const gf b) {
  for (int i = 0; i < 16; i++)
    o[i] = a[i] - b[i];
}

static void gf_mul(gf o, const gf a, const gf b) {
  int64_t t[31];
  for (int i = 0; i < 31; i++)
    t[i] = 0;
  for (int i = 0; i < 16; i++)
    for (int j = 0; j < 16; j++)
      t[i + j] += a[i] * b[j];
  for (int i = 0; i < 15; i++)
    t[i] += 38 * t[i + 16];
  for (int i = 0; i < 16; i++)
    o[i] = t[i];
  car25519(o);
  car25519(o);
}

static void gf_inv(gf o, const gf in) {
  gf c;
  for (int a = 0; a < 16; a++)
    c[a] = in[a];
  for (int a = 253; a >= 0; a--) {
    gf_mul(c, c, c);
    if (a != 2 && a != 4)
      gf_mul(c, c, in);
  }
  for (int a = 0; a < 16; a++)
    o[a] = c[a];
}

static void scalarmult(uint8_t *q, const uint8_t *n, const uint8_t *p) {
  uint8_t z[32];
  int64_t x[80];
  gf a, b, c, d, e, f;
  for (int i = 0; i < 31; i++)
    z[i] = n[i];
  z[31] = (n[31] & 127) | 64;
  z[0] &= 248;
  unpack25519(x, p);
  for (int i = 0; i < 16; i++) {
    b[i] = x[i];
    d[i] = a[i] = c[i] = 0;
  }
  a[0] = d[0] = 1;
  for (int i = 254; i >= 0; --i) {
    int r = (z[i >> 3] >> (i & 7)) & 1;
    sel25519(a, b, r);
    sel25519(c, d, r);
    gf_add(e, a, c);
    gf_sub(a, a, c);
    gf_add(c, b, d);
    gf_sub(b, b, d);
    gf_mul(d, e, e);
    gf_mul(f, a, a);
    gf_mul(a, c, a);
    gf_mul(c, b, e);
    gf_add(e, a, c);
    gf_sub(a, a, c);
    gf_mul(b, a, a);
    gf_sub(c, d, f);
    gf_mul(a, c, gf121665);
    gf_add(a, a, d);
    gf_mul(c, c, a);
    gf_mul(a, d, f);
    gf_mul(d, b, x);
    gf_mul(b, e, e);
    sel25519(a, b, r);
    sel25519(c, d, r);
  }
  for (int i = 0; i < 16; i++) {
    x[i + 16] = a[i];
    x[i + 32] = c[i];
    x[i + 48] = b[i];
    x[i + 64] = d[i];
  }
  gf_inv(x + 32, x + 32);
  gf_mul(x + 16, x + 16, x + 32);
  pack25519(q, x + 16);
  coop_wipe(z, sizeof z);
}

void coop_x25519_public(uint8_t out[32], const uint8_t secret[32]) {
  static const uint8_t base[32] = {9};
  scalarmult(out, secret, base);
}

bool coop_x25519(uint8_t out[32], const uint8_t secret[32], const uint8_t peer[32]) {
  scalarmult(out, secret, peer);
  uint8_t any = 0;
  for (int i = 0; i < 32; i++)
    any |= out[i];
  return any != 0;
}

/* ---- AES-256 (encryption only, which is all GCM needs) ---- */

static uint8_t sbox[256];
static pthread_once_t sboxOnce = PTHREAD_ONCE_INIT;

static uint8_t gmul(uint8_t a, uint8_t b) {
  uint8_t p = 0;
  for (int i = 0; i < 8; i++) {
    p ^= (uint8_t)(-(b & 1) & a);
    a = (uint8_t)((a << 1) ^ (-(a >> 7) & 0x1b));
    b >>= 1;
  }
  return p;
}

/* The S-box worked out rather than typed in: the inverse in GF(2^8), then the affine map. */
static void sbox_make(void) {
  for (int x = 0; x < 256; x++) {
    uint8_t inv = 0;
    if (x) {
      uint8_t r = 1, base = (uint8_t)x;
      for (int e = 254; e; e >>= 1) { // x^254 = x^-1
        if (e & 1)
          r = gmul(r, base);
        base = gmul(base, base);
      }
      inv = r;
    }
    uint8_t s = inv;
    for (int k = 1; k <= 4; k++)
      s ^= (uint8_t)((inv << k) | (inv >> (8 - k)));
    sbox[x] = s ^ 0x63;
  }
}

struct aes256 {
  uint8_t rk[240];
};

static void aes_key(struct aes256 *a, const uint8_t key[32]) {
  pthread_once(&sboxOnce, sbox_make);
  memcpy(a->rk, key, 32);
  uint8_t rcon = 1;
  for (int i = 8; i < 60; i++) {
    uint8_t t[4];
    memcpy(t, a->rk + 4 * (i - 1), 4);
    if (i % 8 == 0) {
      uint8_t u = t[0];
      t[0] = sbox[t[1]] ^ rcon;
      t[1] = sbox[t[2]];
      t[2] = sbox[t[3]];
      t[3] = sbox[u];
      rcon = (uint8_t)((rcon << 1) ^ (-(rcon >> 7) & 0x1b));
    } else if (i % 8 == 4) {
      for (int k = 0; k < 4; k++)
        t[k] = sbox[t[k]];
    }
    for (int k = 0; k < 4; k++)
      a->rk[4 * i + k] = a->rk[4 * (i - 8) + k] ^ t[k];
  }
}

static uint8_t xt(uint8_t v) { return (uint8_t)((v << 1) ^ (-(v >> 7) & 0x1b)); }

static void aes_block(const struct aes256 *a, const uint8_t in[16], uint8_t out[16]) {
  uint8_t s[16];
  for (int i = 0; i < 16; i++)
    s[i] = in[i] ^ a->rk[i];
  for (int round = 1; round <= 14; round++) {
    uint8_t t[16];
    // SubBytes and ShiftRows (column-major state: byte r + 4c).
    for (int c = 0; c < 4; c++)
      for (int r = 0; r < 4; r++)
        t[r + 4 * c] = sbox[s[r + 4 * ((c + r) & 3)]];
    if (round != 14) {
      for (int c = 0; c < 4; c++) {
        uint8_t *col = t + 4 * c, a0 = col[0], a1 = col[1], a2 = col[2], a3 = col[3], all = a0 ^ a1 ^ a2 ^ a3;
        col[0] = a0 ^ all ^ xt(a0 ^ a1);
        col[1] = a1 ^ all ^ xt(a1 ^ a2);
        col[2] = a2 ^ all ^ xt(a2 ^ a3);
        col[3] = a3 ^ all ^ xt(a3 ^ a0);
      }
    }
    for (int i = 0; i < 16; i++)
      s[i] = t[i] ^ a->rk[16 * round + i];
  }
  memcpy(out, s, 16);
}

/* ---- GCM ---- */

/* X = X * H in GF(2^128), bit by bit (no tables). */
static void ghash_mul(uint8_t x[16], const uint8_t h[16]) {
  uint8_t z[16] = {0}, v[16];
  memcpy(v, h, 16);
  for (int i = 0; i < 128; i++) {
    uint8_t m = (uint8_t)-((x[i >> 3] >> (7 - (i & 7))) & 1);
    for (int k = 0; k < 16; k++)
      z[k] ^= v[k] & m;
    uint8_t lsb = (uint8_t)-(v[15] & 1);
    for (int k = 15; k > 0; k--)
      v[k] = (uint8_t)((v[k] >> 1) | (v[k - 1] << 7));
    v[0] = (uint8_t)((v[0] >> 1) ^ (0xE1 & lsb));
  }
  memcpy(x, z, 16);
}

static void ghash_add(uint8_t x[16], const uint8_t h[16], const uint8_t *data, size_t size) {
  while (size) {
    size_t take = size < 16 ? size : 16;
    for (size_t i = 0; i < take; i++)
      x[i] ^= data[i];
    ghash_mul(x, h);
    data += take, size -= take;
  }
}

static void gcm_tag(const struct aes256 *a, const uint8_t h[16], const uint8_t j0[16], const uint8_t *ad,
                    size_t adSize, const uint8_t *c, size_t size, uint8_t tag[16]) {
  uint8_t x[16] = {0}, len[16], ek[16];
  ghash_add(x, h, ad, adSize);
  ghash_add(x, h, c, size);
  uint64_t abits = (uint64_t)adSize * 8, cbits = (uint64_t)size * 8;
  for (int i = 0; i < 8; i++) {
    len[i] = (uint8_t)(abits >> (56 - 8 * i));
    len[8 + i] = (uint8_t)(cbits >> (56 - 8 * i));
  }
  ghash_add(x, h, len, 16);
  aes_block(a, j0, ek);
  for (int i = 0; i < 16; i++)
    tag[i] = x[i] ^ ek[i];
}

static void gcm_ctr(const struct aes256 *a, const uint8_t j0[16], const uint8_t *in, size_t size, uint8_t *out) {
  uint8_t ctr[16], ks[16];
  memcpy(ctr, j0, 16);
  while (size) {
    for (int i = 15; i >= 12; i--)
      if (++ctr[i])
        break;
    aes_block(a, ctr, ks);
    size_t take = size < 16 ? size : 16;
    for (size_t i = 0; i < take; i++)
      out[i] = in[i] ^ ks[i];
    in += take, out += take, size -= take;
  }
}

static void gcm_setup(struct aes256 *a, const uint8_t key[32], const uint8_t nonce[12], uint8_t h[16],
                      uint8_t j0[16]) {
  static const uint8_t zero[16];
  aes_key(a, key);
  aes_block(a, zero, h);
  memcpy(j0, nonce, 12);
  j0[12] = j0[13] = j0[14] = 0;
  j0[15] = 1;
}

void coop_aes_gcm_seal(const uint8_t key[32], const uint8_t nonce[12], const uint8_t *ad, size_t adSize,
                       const uint8_t *in, size_t size, uint8_t *out) {
  struct aes256 a;
  uint8_t h[16], j0[16];
  gcm_setup(&a, key, nonce, h, j0);
  gcm_ctr(&a, j0, in, size, out);
  gcm_tag(&a, h, j0, ad, adSize, out, size, out + size);
  coop_wipe(&a, sizeof a);
  coop_wipe(h, sizeof h);
}

bool coop_aes_gcm_open(const uint8_t key[32], const uint8_t nonce[12], const uint8_t *ad, size_t adSize,
                       const uint8_t *in, size_t size, uint8_t *out) {
  if (size < 16)
    return false;
  struct aes256 a;
  uint8_t h[16], j0[16], tag[16];
  gcm_setup(&a, key, nonce, h, j0);
  gcm_tag(&a, h, j0, ad, adSize, in, size - 16, tag);
  uint8_t diff = 0;
  for (int i = 0; i < 16; i++)
    diff |= tag[i] ^ in[size - 16 + i];
  if (!diff)
    gcm_ctr(&a, j0, in, size - 16, out);
  coop_wipe(&a, sizeof a);
  coop_wipe(h, sizeof h);
  return !diff;
}
