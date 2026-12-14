/* PATCH A ROM: IPS patches, what most older ROM hacks ship as (as the Android app's IpsPatch.kt). `PATCH`, then
 * records (a 3 byte offset and a 2 byte size, then the bytes; size 0 = a run: a 2 byte count and the one byte), then
 * `EOF` and, optionally, a 3 byte size to cut the result to. IPS32 is the same with `IPS32`, 4 byte offsets and
 * `EEOF`. An IPS patch doesn't name the ROM it's for, so the player picks it; ips_fits() says which of their games
 * the patch's offsets fit. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_IPS_H
#define POCKET_IPS_H
#include "bps.h"

struct ips {
  const uint8_t *bytes; // the patch file (not copied: keep it while the patch is used)
  size_t size;
  bool ips32;
  size_t records;
  uint64_t lowest;   // the lowest offset a record writes at
  uint64_t end;      // one past the highest byte a record writes
  bool truncates;    // a size to cut the result to follows the end marker
  uint64_t truncateTo;
};

/* "PATCH" or "IPS32" at the start. */
bool ips_looks_like(const uint8_t *head, size_t len);
/* BYTES read as a patch: every record walked, so a cut-off download fails here, not halfway. */
enum bps_result ips_parse(struct ips *p, const uint8_t *bytes, size_t size);
/* The size SOURCE_LEN bytes come out at: grown to the last record, then cut where the patch says. */
uint64_t ips_result_size(const struct ips *p, uint64_t sourceLen);
/* SOURCE patched into a new buffer (*OUT, freed by the caller). */
enum bps_result ips_apply(const struct ips *p, const uint8_t *source, size_t sourceLen, uint8_t **out, size_t *outLen);
/* Whether a ROM of ROM_SIZE bytes could be the patch's base: the first record lands inside it, and the patch grows it
 * at most to twice its size rounded up to a power of two (a 16 MB GBA game patched to 32 MB). */
bool ips_fits(const struct ips *p, uint64_t romSize);

#endif
