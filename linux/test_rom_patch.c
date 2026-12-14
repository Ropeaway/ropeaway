/* PATCH A ROM's IPS, IPS32 and UPS readers and the one way in (rom_patch.h): patches built here, applied, and their
 * checks. The same bytes and the same result CRCs are in the Android app's IpsPatchTest / UpsPatchTest, so both apps
 * patch alike. */
#include "rom_patch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t source[64];

/* IPS: "ABC" at 2, a run of five 'Z' at 10, "XY" at 70 (past the end: the result grows to 72), EOF. */
static const uint8_t IPS[] = {'P', 'A', 'T', 'C', 'H', 0, 0, 2, 0, 3, 'A', 'B', 'C', 0, 0, 10, 0, 0, 0, 5, 'Z',
                              0, 0, 70, 0, 2, 'X', 'Y', 'E', 'O', 'F'};
/* The same with a cut to 48 bytes after EOF. */
static const uint8_t IPS_CUT[] = {'P', 'A', 'T', 'C', 'H', 0, 0, 2, 0, 3, 'A', 'B', 'C', 0, 0, 10, 0, 0, 0, 5, 'Z',
                                  'E', 'O', 'F', 0, 0, 48};
/* IPS32: "Q" at 0x01000005 (past 16 MB) on a 4 byte offset, EEOF. */
static const uint8_t IPS32[] = {'I', 'P', 'S', '3', '2', 1, 0, 0, 5, 0, 1, 'Q', 'E', 'E', 'O', 'F'};

static uint8_t ups[256];
static size_t upsLen;
static void num(uint64_t v) {
  for (;;) {
    uint8_t x = v & 0x7F;
    v >>= 7;
    if (!v) {
      ups[upsLen++] = 0x80 | x;
      return;
    }
    ups[upsLen++] = x;
    v--;
  }
}
static void u32(uint32_t v) {
  for (int i = 0; i < 4; i++)
    ups[upsLen++] = (uint8_t)(v >> (8 * i));
}

int main(void) {
  for (int i = 0; i < 64; i++)
    source[i] = (uint8_t)(i * 7 + 3);
  struct rom_patch p;
  uint8_t *out;
  size_t olen;

  // IPS: every record kind, and growing past the end.
  assert(rom_patch_format_of(IPS, sizeof IPS) == ROM_PATCH_IPS);
  assert(rom_patch_parse(&p, IPS, sizeof IPS) == BPS_OK && p.ips.records == 3 && !p.ips.ips32);
  assert(p.ips.lowest == 2 && p.ips.end == 72 && !p.ips.truncates);
  uint64_t sz;
  uint32_t crc;
  assert(!rom_patch_names_base(&p, &sz, &crc) && !strcmp(rom_patch_format_name(&p), "IPS"));
  assert(rom_patch_result_size(&p, 64) == 72);
  assert(rom_patch_apply(&p, source, 64, &out, &olen) == BPS_OK && olen == 72);
  uint8_t want[72];
  memcpy(want, source, 64);
  memset(want + 64, 0, 8);
  memcpy(want + 2, "ABC", 3);
  memset(want + 10, 'Z', 5);
  memcpy(want + 70, "XY", 2);
  assert(!memcmp(out, want, 72));
  printf("IPS result CRC %08X\n", (unsigned)bps_crc32(0, out, olen));
  assert(bps_crc32(0, out, olen) == 0xDACA60F5u);
  free(out);
  // Which games it fits: the first record inside, the end within twice the next power of two.
  assert(rom_patch_fits(&p, 64) && rom_patch_fits(&p, 40) && !rom_patch_fits(&p, 2) && !rom_patch_fits(&p, 32));
  assert(!rom_patch_fits(&p, 0));

  // IPS with a cut after EOF.
  assert(rom_patch_parse(&p, IPS_CUT, sizeof IPS_CUT) == BPS_OK && p.ips.truncates && p.ips.truncateTo == 48);
  assert(rom_patch_apply(&p, source, 64, &out, &olen) == BPS_OK && olen == 48 && !memcmp(out, want, 48));
  printf("IPS cut result CRC %08X\n", (unsigned)bps_crc32(0, out, olen));
  assert(bps_crc32(0, out, olen) == 0x00EE424Du);
  free(out);

  // IPS32: a 4 byte offset past what IPS reaches; a 16 MB base fits it, a 64 byte one doesn't.
  assert(rom_patch_parse(&p, IPS32, sizeof IPS32) == BPS_OK && p.ips.ips32 && p.ips.lowest == 0x01000005);
  assert(!strcmp(rom_patch_format_name(&p), "IPS32"));
  assert(rom_patch_fits(&p, 16u << 20 | 0x10) && !rom_patch_fits(&p, 64));
  assert(rom_patch_result_size(&p, 64) == 0x01000006);

  // Damaged IPS: cut off in a record, cut off before EOF, a record and no end, no records at all.
  assert(ips_parse(&p.ips, IPS, sizeof IPS - 6) == BPS_DAMAGED);
  assert(ips_parse(&p.ips, IPS, sizeof IPS - 3) == BPS_DAMAGED);
  static const uint8_t EMPTY[] = {'P', 'A', 'T', 'C', 'H', 'E', 'O', 'F'};
  assert(ips_parse(&p.ips, EMPTY, sizeof EMPTY) == BPS_DAMAGED);
  assert(rom_patch_parse(&p, (const uint8_t *)"HELLO", 5) == BPS_NOT_BPS);
  assert(!strcmp(rom_patch_reason(BPS_NOT_BPS), "That isn't a .bps, .ups, .ips or .xdelta patch"));

  // UPS: source 64 bytes, target 66. Skip 3, XOR 0x11 0x22 (then the 0); skip 50, XOR into the last two source bytes
  // and the two new ones (0x5A x4).
  uint8_t target[66];
  memcpy(target, source, 64);
  target[64] = target[65] = 0;
  target[3] ^= 0x11, target[4] ^= 0x22;
  for (int i = 62; i < 66; i++)
    target[i] ^= 0x5A;
  upsLen = 0;
  memcpy(ups, "UPS1", 4), upsLen = 4;
  num(64), num(66);
  num(3), ups[upsLen++] = 0x11, ups[upsLen++] = 0x22, ups[upsLen++] = 0;
  num(62 - 6);
  for (int i = 0; i < 4; i++)
    ups[upsLen++] = 0x5A;
  ups[upsLen++] = 0;
  u32(bps_crc32(0, source, 64));
  u32(bps_crc32(0, target, 66));
  u32(bps_crc32(0, ups, upsLen));
  printf("UPS bytes (%zu):", upsLen);
  for (size_t i = 0; i < upsLen; i++)
    printf(" %02X", ups[i]);
  printf("\n");
  assert(rom_patch_format_of(ups, upsLen) == ROM_PATCH_UPS);
  assert(rom_patch_parse(&p, ups, upsLen) == BPS_OK && p.ups.sourceSize == 64 && p.ups.targetSize == 66);
  assert(rom_patch_names_base(&p, &sz, &crc) && sz == 64 && crc == bps_crc32(0, source, 64));
  assert(rom_patch_fits(&p, 64) && !rom_patch_fits(&p, 65));
  assert(rom_patch_apply(&p, source, 64, &out, &olen) == BPS_OK && olen == 66 && !memcmp(out, target, 66));
  printf("UPS result CRC %08X\n", (unsigned)bps_crc32(0, out, olen));
  assert(bps_crc32(0, out, olen) == 0xB18F86F9u);
  free(out);
  // The wrong base: one byte off.
  source[0] ^= 1;
  assert(rom_patch_apply(&p, source, 64, &out, &olen) == BPS_WRONG_SOURCE && !out);
  source[0] ^= 1;
  // Damaged: a byte flipped (its own CRC), cut short.
  ups[8] ^= 0xFF;
  assert(rom_patch_parse(&p, ups, upsLen) == BPS_DAMAGED);
  ups[8] ^= 0xFF;
  assert(rom_patch_parse(&p, ups, upsLen - 1) == BPS_DAMAGED);

  // BPS still goes through: "BPS1" is told apart from the others.
  assert(rom_patch_format_of((const uint8_t *)"BPS1", 4) == ROM_PATCH_BPS);
  puts("rom patch ok");
  return 0;
}
