/* PATCH A ROM's xdelta (VCDIFF) reader: a patch built by hand from the default code table, with every instruction
 * kind (ADD, RUN, COPY from the base and from the result, overlapping), every address mode kind (SELF, HERE, NEAR,
 * SAME), three windows (from the base with a checksum, from the result, from nothing without one) and xdelta3's
 * application header. The same bytes and result CRC are in the Android app's VcdiffPatchTest, so both apps patch
 * alike. Then xdelta3's own patches of two generated files (scripts/gen_vcdiff_fixtures.py), plain and packed by its
 * LZMA and DJW secondary compressors, shared with VcdiffPatchTest too. Run with XDELTA3_CHECK=<xdelta3> to also
 * compare against patches xdelta3 itself makes. */
#include "rom_patch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t PATCH[] = {
    0xD6, 0xC3, 0xC4, 0x00, 0x04, 0x12, 0x6F, 0x75, 0x74, 0x2E, 0x6E, 0x64, 0x73, 0x2F, 0x2F, 0x62, 0x61, 0x73,
    0x65, 0x2E, 0x6E, 0x64, 0x73, 0x2F, 0x05, 0x20, 0x08, 0x1A, 0x2D, 0x00, 0x06, 0x07, 0x04, 0x7B, 0x2F, 0x10,
    0x3C, 0x48, 0x45, 0x4C, 0x4C, 0x4F, 0x5A, 0x06, 0x1A, 0x00, 0x06, 0x28, 0x4C, 0x74, 0x04, 0x15, 0x12, 0x04,
    0x06, 0x14, 0x00, 0x10, 0x17, 0x00, 0x03, 0x03, 0x01, 0x66, 0xFD, 0x08, 0xAF, 0x45, 0x4E, 0x44, 0x13, 0x14,
    0x04, 0x00, 0x00, 0x0A, 0x06, 0x00, 0x02, 0x03, 0x00, 0x00, 0x21, 0x00, 0x05, 0x02
};
/* A secondary compressor in the header (byte 5: 2 is LZMA), though no section is packed: RUN 5 zeros, ADD "!". */
static const uint8_t COMPRESSED[] = {
    0xD6, 0xC3, 0xC4, 0x00, 0x01, 0x02, 0x00, 0x0A, 0x06, 0x00, 0x02, 0x03, 0x00, 0x00, 0x21, 0x00, 0x05, 0x02
};
#define RESULT_LEN 74
#define RESULT_CRC 0xBA13F807u

static uint8_t source[64];

static int calls;
static bool stop_at_first(void *ctx, uint64_t done, uint64_t total) {
  (void)ctx, (void)done, (void)total;
  return ++calls > 1;
}
static bool src_read(void *ctx, uint64_t at, uint8_t *buf, size_t len) {
  (void)ctx;
  if (at + len > sizeof source)
    return false;
  memcpy(buf, source + at, len);
  return true;
}
static uint8_t outBuf[RESULT_LEN];
static size_t outLen;
static bool out_read(void *ctx, uint64_t at, uint8_t *buf, size_t len) {
  (void)ctx;
  if (at + len > outLen)
    return false;
  memcpy(buf, outBuf + at, len);
  return true;
}
static bool out_write(void *ctx, const uint8_t *buf, size_t len) {
  (void)ctx;
  memcpy(outBuf + outLen, buf, len);
  outLen += len;
  return true;
}

/* scripts/gen_vcdiff_fixtures.py's base and target, made the same way: a 32-bit LCG's bits 16 to 23. */
static void lcg(uint32_t seed, uint8_t *out, size_t n) {
  for (size_t i = 0; i < n; i++) {
    seed = seed * 1103515245u + 12345u;
    out[i] = (uint8_t)(seed >> 16);
  }
}
static void letters(uint32_t seed, uint8_t *out, size_t n) {
  lcg(seed, out, n);
  for (size_t i = 0; i < n; i++)
    out[i] = (uint8_t)"PATCHDSY"[out[i] & 7];
}
#define FIX_BASE 40000
#define FIX_TARGET (5000 + 600 + 10000 + 3000 + 20000 + 1500 + 1900)
static uint8_t fixBase[FIX_BASE], fixTarget[FIX_TARGET];
static void fixture_files(void) {
  lcg(1, fixBase, FIX_BASE);
  uint8_t *t = fixTarget;
  memcpy(t, fixBase, 5000), t += 5000;
  letters(2, t, 600), t += 600;
  memcpy(t, fixBase + 5000, 10000);
  for (size_t i = 0; i < 10000; i += 97)
    t[i] ^= 0x5A;
  t += 10000;
  memset(t, 0, 3000), t += 3000;
  memcpy(t, fixBase + 20000, 20000), t += 20000;
  letters(3, t, 1500), t += 1500;
  memcpy(t, fixBase + 100, 1900), t += 1900;
  assert(t == fixTarget + FIX_TARGET);
}
static uint8_t *read_fixture(const char *name, size_t *len) {
  char path[512];
  snprintf(path, sizeof path, "%s/%s", VCDIFF_FIXTURES, name);
  FILE *f = fopen(path, "rb");
  assert(f);
  static uint8_t buf[4][16384];
  static int next;
  uint8_t *b = buf[next++ % 4];
  *len = fread(b, 1, sizeof buf[0], f);
  assert(*len > 0 && *len < sizeof buf[0]);
  fclose(f);
  return b;
}

/* xdelta3's patches of the fixture files, plain and packed by each secondary compressor (DJW twice: djw9 codes a
 * section with more than one table): byte for byte the target. */
static void secondary_fixtures(void) {
  fixture_files();
  static const char *const names[] = {"none.xdelta", "lzma.xdelta", "djw.xdelta", "djw9.xdelta"};
  static const uint8_t ids[] = {0, VCDIFF_LZMA, VCDIFF_DJW, VCDIFF_DJW};
  for (int i = 0; i < 4; i++) {
    size_t n;
    uint8_t *bytes = read_fixture(names[i], &n), *out;
    struct rom_patch p;
    size_t len;
    assert(rom_patch_parse(&p, bytes, n) == BPS_OK && p.format == ROM_PATCH_VCDIFF);
    assert(p.vcdiff.secondary == ids[i] && p.vcdiff.windows == 3 && p.vcdiff.checksums);
    assert(!strcmp(p.vcdiff.sourceName, "base.bin") && !strcmp(p.vcdiff.targetName, "target.bin"));
    assert(p.vcdiff.targetSize == FIX_TARGET);
    // Every kind of section packed somewhere (the LZMA streams run on through all three windows).
    for (int k = 0; k < 3; k++)
      assert(!ids[i] || p.vcdiff.unpacked[k] > 0);
    assert(rom_patch_apply(&p, fixBase, FIX_BASE, &out, &len) == BPS_OK);
    assert(len == FIX_TARGET && !memcmp(out, fixTarget, len));
    free(out);

    // Another version of the game: the checksum stops it. Too short a base: refused.
    fixBase[7000] ^= 1;
    assert(rom_patch_apply(&p, fixBase, FIX_BASE, &out, &len) == BPS_CHECK_FAILED);
    fixBase[7000] ^= 1;
    assert(rom_patch_apply(&p, fixBase, 1000, &out, &len) == BPS_WRONG_SOURCE);

    // Damaged: any byte of the last window changed is caught, by its checksum or by the unpacking.
    uint8_t *bad = malloc(n);
    for (size_t at = n - 300; at < n; at += 7) {
      memcpy(bad, bytes, n);
      bad[at] ^= 0x24;
      if (rom_patch_parse(&p, bad, n) != BPS_OK)
        continue;
      enum bps_result r = rom_patch_apply(&p, fixBase, FIX_BASE, &out, &len);
      assert(r == BPS_DAMAGED || r == BPS_CHECK_FAILED || r == BPS_WRONG_SOURCE);
    }
    // Cut off: refused, or (cut between two windows) fewer windows.
    for (size_t cut = 5; cut < n; cut += 3)
      assert(rom_patch_parse(&p, bytes, cut) != BPS_OK || p.vcdiff.windows < 3);
    free(bad);
  }
}

/* XDELTA3_CHECK: two random files, xdelta3 with each secondary compressor and in two window sizes, each applied here
 * and compared. */
static void xdelta3_check(const char *xdelta3) {
  srand(7);
  static uint8_t a[3 << 20], b[(3 << 20) + 70000];
  for (size_t i = 0; i < sizeof a; i++)
    a[i] = (uint8_t)rand();
  memcpy(b, a, sizeof a);
  for (int i = 0; i < 2000; i++)
    b[(size_t)rand() % sizeof a] ^= (uint8_t)(1 + rand() % 255);
  memset(b + sizeof a, 'A', sizeof b - sizeof a);
  FILE *f = fopen("vcdiff-a.bin", "wb");
  fwrite(a, 1, sizeof a, f);
  fclose(f);
  f = fopen("vcdiff-b.bin", "wb");
  fwrite(b, 1, sizeof b, f);
  fclose(f);
  static const char *const opts[] = {"-S none", "-S none -B 524288 -W 65536", "-S none -n", "-S lzma",
                                     "-S lzma -9 -B 524288 -W 65536", "-S djw", "-S djw -B 524288 -W 65536"};
  for (size_t o = 0; o < sizeof opts / sizeof *opts; o++) {
    char cmd[512];
    snprintf(cmd, sizeof cmd, "%s -e -f %s -s vcdiff-a.bin vcdiff-b.bin vcdiff-p.xdelta", xdelta3, opts[o]);
    assert(system(cmd) == 0);
    f = fopen("vcdiff-p.xdelta", "rb");
    static uint8_t p[8 << 20];
    size_t n = fread(p, 1, sizeof p, f);
    fclose(f);
    struct rom_patch rp;
    assert(rom_patch_parse(&rp, p, n) == BPS_OK && rp.format == ROM_PATCH_VCDIFF);
    assert(!strcmp(rp.vcdiff.sourceName, "vcdiff-a.bin") && !strcmp(rp.vcdiff.targetName, "vcdiff-b.bin"));
    uint8_t *out;
    size_t len;
    assert(rom_patch_apply(&rp, a, sizeof a, &out, &len) == BPS_OK);
    assert(len == sizeof b && !memcmp(out, b, len));
    free(out);
  }
  remove("vcdiff-a.bin"), remove("vcdiff-b.bin"), remove("vcdiff-p.xdelta");
  printf("xdelta3 check ok\n");
}

int main(void) {
  for (int i = 0; i < 64; i++)
    source[i] = (uint8_t)(i * 7 + 3);
  assert(bps_crc32(0, source, sizeof source) == 0xCBD9ECF0u);

  struct rom_patch p;
  assert(rom_patch_parse(&p, PATCH, sizeof PATCH) == BPS_OK);
  assert(p.format == ROM_PATCH_VCDIFF && !strcmp(rom_patch_format_name(&p), "XDELTA"));
  assert(!strcmp(p.vcdiff.sourceName, "base.nds") && !strcmp(p.vcdiff.targetName, "out.nds"));
  assert(p.vcdiff.windows == 3 && p.vcdiff.targetSize == RESULT_LEN && p.vcdiff.sourceReach == 40);
  assert(!p.vcdiff.checksums); // the last window has none
  uint64_t size;
  uint32_t crc;
  assert(!rom_patch_names_base(&p, &size, &crc));
  assert(rom_patch_fits(&p, 40) && rom_patch_fits(&p, 64) && !rom_patch_fits(&p, 39));
  assert(rom_patch_result_size(&p, 64) == RESULT_LEN);

  uint8_t *out;
  size_t len;
  assert(rom_patch_apply(&p, source, sizeof source, &out, &len) == BPS_OK);
  assert(len == RESULT_LEN && bps_crc32(0, out, len) == RESULT_CRC);
  assert(!memcmp(out, "HELLO", 5) && !memcmp(out + 45 + 20, "END", 3) && out[73] == '!');
  free(out);

  // Streamed, and cancelled after the first window.
  struct vcdiff_io io = {NULL, src_read, out_read, out_write, NULL};
  assert(vcdiff_apply(&p.vcdiff, &io) == BPS_OK && outLen == RESULT_LEN && bps_crc32(0, outBuf, outLen) == RESULT_CRC);
  outLen = 0;
  io.progress = stop_at_first;
  assert(vcdiff_apply(&p.vcdiff, &io) == BPS_CANCELLED && outLen == 45);

  // Another version of the game: the first window's checksum catches it.
  uint8_t other[64];
  memcpy(other, source, sizeof other);
  other[20] ^= 0x55;
  assert(rom_patch_apply(&p, other, sizeof other, &out, &len) == BPS_CHECK_FAILED && !out);
  // A base too short for the window.
  assert(rom_patch_apply(&p, source, 30, &out, &len) == BPS_WRONG_SOURCE);

  // The same patch with a broken checksum.
  uint8_t bad[sizeof PATCH];
  memcpy(bad, PATCH, sizeof bad);
  bad[33] ^= 1; // the first window's Adler-32
  assert(rom_patch_parse(&p, bad, sizeof bad) == BPS_OK);
  assert(rom_patch_apply(&p, source, sizeof source, &out, &len) == BPS_CHECK_FAILED);

  // Cut off: every length is checked when it's read. A cut right between two windows can't be told from a shorter
  // patch (VCDIFF has no end marker): it parses with fewer windows, and the result is short.
  for (size_t n = 5; n < sizeof PATCH; n++)
    assert(rom_patch_parse(&p, PATCH, n) != BPS_OK || p.vcdiff.windows < 3);

  // A secondary compressor named, nothing packed: read as usual. FGK (16) is refused. A packed section with no
  // compressor named is damaged.
  assert(rom_patch_parse(&p, COMPRESSED, sizeof COMPRESSED) == BPS_OK && p.vcdiff.secondary == VCDIFF_LZMA);
  assert(rom_patch_apply(&p, source, sizeof source, &out, &len) == BPS_OK);
  assert(len == 6 && !memcmp(out, "\0\0\0\0\0!", 6));
  free(out);
  uint8_t fgk[sizeof COMPRESSED];
  memcpy(fgk, COMPRESSED, sizeof fgk);
  fgk[5] = 16;
  assert(rom_patch_parse(&p, fgk, sizeof fgk) == BPS_COMPRESSED);
  static const uint8_t unnamed[] = {0xD6, 0xC3, 0xC4, 0x00, 0x00, 0x00, 0x0A, 0x06, 0x01, 0x02,
                                    0x03, 0x00, 0x00, 0x21, 0x00, 0x05, 0x02};
  assert(rom_patch_parse(&p, unnamed, sizeof unnamed) == BPS_DAMAGED);
  secondary_fixtures();
  assert(!strcmp(rom_patch_reason(BPS_COMPRESSED), "This patch is compressed in a way Ropeaway can't read yet"));

  const char *x = getenv("XDELTA3_CHECK");
  if (x && *x)
    xdelta3_check(x);
  printf("vcdiff ok\n");
  return 0;
}
