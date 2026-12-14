/* PATCH A ROM's xdelta (VCDIFF) reader: a patch built by hand from the default code table, with every instruction
 * kind (ADD, RUN, COPY from the base and from the result, overlapping), every address mode kind (SELF, HERE, NEAR,
 * SAME), three windows (from the base with a checksum, from the result, from nothing without one) and xdelta3's
 * application header. The same bytes and result CRC are in the Android app's VcdiffPatchTest, so both apps patch
 * alike. Run with XDELTA3_CHECK=<xdelta3> to also compare against patches xdelta3 itself makes. */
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
/* Secondary compression (LZMA) in the header: refused before anything is read. */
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

/* XDELTA3_CHECK: two random files, xdelta3 -S none in two window sizes, each applied here and compared. */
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
  static const char *const opts[] = {"-S none", "-S none -B 524288 -W 65536", "-S none -n"};
  for (int o = 0; o < 3; o++) {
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

  assert(rom_patch_parse(&p, COMPRESSED, sizeof COMPRESSED) == BPS_COMPRESSED);
  assert(!strcmp(rom_patch_reason(BPS_COMPRESSED), "This patch is compressed in a way Ropeaway can't read yet"));

  const char *x = getenv("XDELTA3_CHECK");
  if (x && *x)
    xdelta3_check(x);
  printf("vcdiff ok\n");
  return 0;
}
