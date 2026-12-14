/* QR codes for SECOND SCREEN's address (qr.h). GPL-3.0, see ../NOTICE. */
#include "qr.h"

#include <stdlib.h>
#include <string.h>

/* Level M's error correction for versions 1 to 9: the codewords each block carries, and how many blocks. */
static const int ECC_PER_BLOCK[QR_MAX_VERSION + 1] = {0, 10, 16, 26, 18, 24, 16, 18, 22, 22};
static const int BLOCKS[QR_MAX_VERSION + 1] = {0, 1, 1, 1, 2, 2, 4, 4, 4, 5};

/* The modules left for data and error correction once the fixed patterns are placed. */
static int raw_modules(int v) {
  int r = (16 * v + 128) * v + 64;
  if (v >= 2) {
    int align = v / 7 + 2;
    r -= (25 * align - 10) * align - 55;
    if (v >= 7)
      r -= 36;
  }
  return r;
}
static int data_codewords(int v) { return raw_modules(v) / 8 - ECC_PER_BLOCK[v] * BLOCKS[v]; }

/* GF(256) with the polynomial 0x11D. */
static uint8_t gf_mul(uint8_t x, uint8_t y) {
  int z = 0;
  for (int i = 7; i >= 0; i--) {
    z = (z << 1) ^ ((z >> 7) * 0x11D);
    z ^= ((y >> i) & 1) * x;
  }
  return (uint8_t)z;
}
static void rs_divisor(int degree, uint8_t *out) {
  memset(out, 0, (size_t)degree);
  out[degree - 1] = 1;
  uint8_t root = 1;
  for (int i = 0; i < degree; i++) {
    for (int j = 0; j < degree; j++) {
      out[j] = gf_mul(out[j], root);
      if (j + 1 < degree)
        out[j] ^= out[j + 1];
    }
    root = gf_mul(root, 0x02);
  }
}
static void rs_remainder(const uint8_t *data, int len, const uint8_t *divisor, int degree, uint8_t *out) {
  memset(out, 0, (size_t)degree);
  for (int i = 0; i < len; i++) {
    uint8_t factor = data[i] ^ out[0];
    memmove(out, out + 1, (size_t)degree - 1);
    out[degree - 1] = 0;
    for (int j = 0; j < degree; j++)
      out[j] ^= gf_mul(divisor[j], factor);
  }
}

struct grid {
  int size;
  uint8_t dark[QR_MAX_SIZE][QR_MAX_SIZE], fixed[QR_MAX_SIZE][QR_MAX_SIZE];
};
static void put(struct grid *g, int x, int y, bool dark) {
  if (x < 0 || y < 0 || x >= g->size || y >= g->size)
    return;
  g->dark[y][x] = dark;
  g->fixed[y][x] = 1;
}

static void finder(struct grid *g, int cx, int cy) {
  for (int dy = -4; dy <= 4; dy++)
    for (int dx = -4; dx <= 4; dx++) {
      int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
      put(g, cx + dx, cy + dy, d != 2 && d != 4);
    }
}

static void format_bits(struct grid *g, int mask) {
  int data = 0 << 3 | mask; // level M's bits are 00
  int rem = data;
  for (int i = 0; i < 10; i++)
    rem = (rem << 1) ^ ((rem >> 9) * 0x537);
  int bits = (data << 10 | rem) ^ 0x5412, n = g->size;
#define BIT(i) ((bits >> (i)) & 1)
  for (int i = 0; i <= 5; i++)
    put(g, 8, i, BIT(i));
  put(g, 8, 7, BIT(6));
  put(g, 8, 8, BIT(7));
  put(g, 7, 8, BIT(8));
  for (int i = 9; i < 15; i++)
    put(g, 14 - i, 8, BIT(i));
  for (int i = 0; i < 8; i++)
    put(g, n - 1 - i, 8, BIT(i));
  for (int i = 8; i < 15; i++)
    put(g, 8, n - 15 + i, BIT(i));
#undef BIT
  put(g, 8, n - 8, true); // the dark module
}

static void fixed_patterns(struct grid *g, int v) {
  int n = g->size;
  for (int i = 0; i < n; i++) {
    put(g, 6, i, i % 2 == 0);
    put(g, i, 6, i % 2 == 0);
  }
  finder(g, 3, 3);
  finder(g, n - 4, 3);
  finder(g, 3, n - 4);
  if (v >= 2) {
    int count = v / 7 + 2, step = (v * 4 + count * 2 + 1) / (count * 2 - 2) * 2, at[7];
    at[0] = 6;
    for (int i = count - 1, p = n - 7; i >= 1; i--, p -= step)
      at[i] = p;
    for (int i = 0; i < count; i++)
      for (int j = 0; j < count; j++) {
        if ((i == 0 && j == 0) || (i == 0 && j == count - 1) || (i == count - 1 && j == 0))
          continue; // the finders' corners
        for (int dy = -2; dy <= 2; dy++)
          for (int dx = -2; dx <= 2; dx++)
            put(g, at[i] + dx, at[j] + dy, (abs(dx) > abs(dy) ? abs(dx) : abs(dy)) != 1);
      }
  }
  format_bits(g, 0); // reserves the format areas; drawn again with the mask picked
  if (v >= 7) {
    int rem = v;
    for (int i = 0; i < 12; i++)
      rem = (rem << 1) ^ ((rem >> 11) * 0x1F25);
    long bits = (long)v << 12 | rem;
    for (int i = 0; i < 18; i++) {
      bool b = (bits >> i) & 1;
      int a = n - 11 + i % 3, c = i / 3;
      put(g, a, c, b);
      put(g, c, a, b);
    }
  }
}

static bool masked(int mask, int x, int y) {
  switch (mask) {
  case 0: return (x + y) % 2 == 0;
  case 1: return y % 2 == 0;
  case 2: return x % 3 == 0;
  case 3: return (x + y) % 3 == 0;
  case 4: return (x / 3 + y / 2) % 2 == 0;
  case 5: return x * y % 2 + x * y % 3 == 0;
  case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
  default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
  }
}
static void apply_mask(struct grid *g, int mask) {
  for (int y = 0; y < g->size; y++)
    for (int x = 0; x < g->size; x++)
      if (!g->fixed[y][x] && masked(mask, x, y))
        g->dark[y][x] ^= 1;
}

/* The standard's penalty: runs of five or more, 2x2 blocks, finder-like runs, and the dark share away from half. */
static bool at(const struct grid *g, bool row, int line, int i) {
  if (i < 0 || i >= g->size)
    return false; // outside counts as light
  return row ? g->dark[line][i] : g->dark[i][line];
}
static long penalty(const struct grid *g) {
  long p = 0;
  int n = g->size, darkCount = 0;
  static const bool FINDER[7] = {1, 0, 1, 1, 1, 0, 1};
  for (int dir = 0; dir < 2; dir++)
    for (int line = 0; line < n; line++) {
      int run = 1;
      for (int i = 1; i <= n; i++) {
        if (i < n && at(g, dir == 0, line, i) == at(g, dir == 0, line, i - 1)) {
          run++;
          continue;
        }
        if (run >= 5)
          p += 3 + (run - 5);
        run = 1;
      }
      for (int i = -4; i < n; i++) {
        bool hit = true;
        for (int k = 0; k < 7 && hit; k++)
          hit = at(g, dir == 0, line, i + k) == FINDER[k];
        if (!hit)
          continue;
        bool before = true, after = true;
        for (int k = 1; k <= 4; k++) {
          before = before && !at(g, dir == 0, line, i - k);
          after = after && !at(g, dir == 0, line, i + 6 + k);
        }
        p += 40 * (before + after);
      }
    }
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      darkCount += g->dark[y][x];
      if (x + 1 < n && y + 1 < n && g->dark[y][x] == g->dark[y][x + 1] && g->dark[y][x] == g->dark[y + 1][x] &&
          g->dark[y][x] == g->dark[y + 1][x + 1])
        p += 3;
    }
  int total = n * n, k = (abs(darkCount * 20 - total * 10) + total - 1) / total - 1;
  return p + (k > 0 ? k : 0) * 10;
}

bool qr_encode(const char *text, struct qr_code *out) {
  size_t len = strlen(text);
  int v = 1;
  while (v <= QR_MAX_VERSION && (size_t)data_codewords(v) * 8 < 4 + 8 + len * 8)
    v++;
  if (v > QR_MAX_VERSION)
    return false;
  int dataLen = data_codewords(v), total = raw_modules(v) / 8;
  uint8_t data[400] = {0};
  int bit = 0;
#define PUT(value, count)                                                                                              \
  for (int b_ = (count)-1; b_ >= 0; b_--, bit++)                                                                       \
    if (((value) >> b_) & 1)                                                                                           \
      data[bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));
  PUT(4, 4) // byte mode
  PUT((int)len, 8)
  for (size_t i = 0; i < len; i++) {
    PUT((unsigned char)text[i], 8)
  }
  int capacity = dataLen * 8, term = capacity - bit < 4 ? capacity - bit : 4;
  bit += term;
  bit = (bit + 7) / 8 * 8;
  for (uint8_t pad = 0xEC; bit < capacity; pad ^= 0xEC ^ 0x11) {
    PUT(pad, 8)
  }
#undef PUT
  // Split into blocks, each with its error correction, and interleave them.
  int blocks = BLOCKS[v], ecc = ECC_PER_BLOCK[v], shortBlocks = blocks - total % blocks, shortLen = total / blocks;
  uint8_t divisor[32], all[400];
  rs_divisor(ecc, divisor);
  uint8_t block[8][160];
  for (int b = 0, k = 0; b < blocks; b++) {
    int n = shortLen - ecc + (b < shortBlocks ? 0 : 1);
    memset(block[b], 0, sizeof block[b]);
    memcpy(block[b], data + k, (size_t)n);
    k += n;
    // A short block's data ends a codeword early: its error correction goes at the same place as a long block's.
    rs_remainder(block[b], n, divisor, ecc, block[b] + shortLen + 1 - ecc);
  }
  int m = 0;
  for (int i = 0; i <= shortLen; i++)
    for (int b = 0; b < blocks; b++)
      if (i != shortLen - ecc || b >= shortBlocks)
        all[m++] = block[b][i];
  // The modules: the fixed patterns, then the codewords zigzagging up and down two columns at a time.
  static struct grid g;
  memset(&g, 0, sizeof g);
  g.size = v * 4 + 17;
  fixed_patterns(&g, v);
  int i = 0;
  for (int right = g.size - 1; right >= 1; right -= 2) {
    if (right == 6)
      right = 5;
    for (int vert = 0; vert < g.size; vert++)
      for (int j = 0; j < 2; j++) {
        int x = right - j, y = ((right + 1) & 2) == 0 ? g.size - 1 - vert : vert;
        if (!g.fixed[y][x] && i < m * 8) {
          g.dark[y][x] = (all[i >> 3] >> (7 - (i & 7))) & 1;
          i++;
        }
      }
  }
  int best = 0;
  long bestPenalty = -1;
  for (int mask = 0; mask < 8; mask++) {
    apply_mask(&g, mask);
    format_bits(&g, mask);
    long p = penalty(&g);
    if (bestPenalty < 0 || p < bestPenalty) {
      bestPenalty = p;
      best = mask;
    }
    apply_mask(&g, mask); // undone (XOR)
  }
  apply_mask(&g, best);
  format_bits(&g, best);
  memset(out, 0, sizeof *out);
  out->version = v;
  out->size = g.size;
  out->mask = best;
  memcpy(out->dark, g.dark, sizeof g.dark);
  return true;
}
