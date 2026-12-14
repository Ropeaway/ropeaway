/* VCDIFF (RFC 3284) patches, as xdelta3 writes them (.xdelta / .vcdiff): its per-window Adler-32 checksum
 * (VCD_ADLER32) and its application header with the file names. Decoded window by window: the base is read one
 * source segment at a time and the result written out as each window is done, so a 256 MB DS game patches without
 * holding both in memory. Secondary compression (DJW, LZMA, FGK) and custom code tables are refused at parse time.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_VCDIFF_H
#define POCKET_VCDIFF_H
#include "bps.h"

/* The most a patched game can be: a 4 Gbit DS cart, twice over. */
#define VCDIFF_MAX_TARGET (1024ull << 20)

struct vcdiff {
  const uint8_t *bytes; // the patch file (not copied: keep it while the patch is used)
  size_t size;
  size_t firstWindow;
  char sourceName[128], targetName[128]; // from xdelta3's application header, "" when it has none
  uint64_t targetSize;  // every window's target, added up
  uint64_t sourceReach; // the furthest byte of the base any window reads (a base shorter than this can't be it)
  uint32_t windows;
  bool checksums; // every window carries an Adler-32 of its result
};

/* Where vcdiff_apply reads and writes. READ_SOURCE reads the base, READ_TARGET what has been written so far (a
 * VCD_TARGET window's segment); both false when the bytes aren't there. PROGRESS (may be NULL) after each window:
 * false cancels. */
struct vcdiff_io {
  void *ctx;
  bool (*read_source)(void *ctx, uint64_t at, uint8_t *buf, size_t len);
  bool (*read_target)(void *ctx, uint64_t at, uint8_t *buf, size_t len);
  bool (*write)(void *ctx, const uint8_t *buf, size_t len);
  bool (*progress)(void *ctx, uint64_t done, uint64_t total);
};

/* 0xD6 0xC3 0xC4 at the start. */
bool vcdiff_looks_like(const uint8_t *head, size_t len);
/* BYTES read as a patch: the header and every window's lengths checked (a cut-off download fails here).
 * BPS_COMPRESSED for secondary compression or a custom code table. */
enum bps_result vcdiff_parse(struct vcdiff *v, const uint8_t *bytes, size_t size);
/* Every window decoded in turn. BPS_CHECK_FAILED when a window's checksum doesn't match (most likely another version
 * of the game), BPS_WRONG_SOURCE when the base is too short, BPS_CANCELLED when PROGRESS said stop. */
enum bps_result vcdiff_apply(const struct vcdiff *v, const struct vcdiff_io *io);
/* The same into a new buffer (*OUT, freed by the caller), for a base already in memory. */
enum bps_result vcdiff_apply_mem(const struct vcdiff *v, const uint8_t *source, size_t sourceLen, uint8_t **out,
                                 size_t *outLen);
/* Adler-32, going on from A (1 to start). */
uint32_t vcdiff_adler32(uint32_t a, const uint8_t *data, size_t len);

#endif
