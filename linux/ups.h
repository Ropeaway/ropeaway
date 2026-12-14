/* PATCH A ROM: UPS patches (as the Android app's UpsPatch.kt). `UPS1`, the source and target sizes, then runs: a
 * number of bytes to skip, then bytes XORed into the source up to a 0, and last the source, target and patch CRC32s.
 * Like BPS it names its base ROM by size and CRC32. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_UPS_H
#define POCKET_UPS_H
#include "bps.h"

struct ups {
  const uint8_t *bytes; // the patch file (not copied: keep it while the patch is used)
  size_t size;
  uint64_t sourceSize, targetSize;
  size_t runs; // where the runs start
  uint32_t sourceCrc, targetCrc;
};

/* "UPS1" at the start. */
bool ups_looks_like(const uint8_t *head, size_t len);
/* BYTES read as a patch, its own CRC checked. */
enum bps_result ups_parse(struct ups *p, const uint8_t *bytes, size_t size);
/* SOURCE patched into a new buffer (*OUT, freed by the caller): SOURCE checked against the patch's size and CRC
 * first, the result against the target's after. */
enum bps_result ups_apply(const struct ups *p, const uint8_t *source, size_t sourceLen, uint8_t **out, size_t *outLen);

#endif
