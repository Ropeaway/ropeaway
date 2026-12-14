/* PATCH A ROM's one way in for every patch format it takes: BPS (bps.h), UPS (ups.h), IPS / IPS32 (ips.h) and xdelta
 * (VCDIFF, vcdiff.h), told apart by their first bytes, so the patch picker, a dropped file and patch_rom take them all
 * alike. BPS and UPS name their base ROM by size and CRC32; IPS and xdelta name none (rom_patch_names_base() false),
 * so the player picks it.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_ROM_PATCH_H
#define POCKET_ROM_PATCH_H
#include "bps.h"
#include "ips.h"
#include "ups.h"
#include "vcdiff.h"

enum rom_patch_format { ROM_PATCH_BPS, ROM_PATCH_UPS, ROM_PATCH_IPS, ROM_PATCH_VCDIFF, ROM_PATCH_NONE };

/* The patch picker's filter (rom_dir_entries_with). */
#define ROM_PATCH_EXTS ".bps|.ups|.ips|.xdelta|.vcdiff"

struct rom_patch {
  enum rom_patch_format format;
  struct bps bps;
  struct ups ups;
  struct ips ips;
  struct vcdiff vcdiff;
};

enum rom_patch_format rom_patch_format_of(const uint8_t *head, size_t len);
/* "BPS", "UPS", "IPS", "IPS32", "XDELTA". */
const char *rom_patch_format_name(const struct rom_patch *p);
enum bps_result rom_patch_parse(struct rom_patch *p, const uint8_t *bytes, size_t size);
/* True for BPS and UPS: SIZE and CRC say which ROM the patch is for. */
bool rom_patch_names_base(const struct rom_patch *p, uint64_t *size, uint32_t *crc);
/* Whether a ROM of ROM_SIZE bytes can be the base: its size and CRC for BPS / UPS (CRC 0 = not read yet: size only),
 * ips_fits() for IPS, at least as long as every window reads for xdelta. */
bool rom_patch_fits(const struct rom_patch *p, uint64_t romSize);
/* The result's size from a base of SOURCE_LEN bytes. */
uint64_t rom_patch_result_size(const struct rom_patch *p, uint64_t sourceLen);
enum bps_result rom_patch_apply(const struct rom_patch *p, const uint8_t *source, size_t sourceLen, uint8_t **out,
                                size_t *outLen);
/* A short line for each result, for the notice ("That isn't a .bps, .ups, .ips or .xdelta patch"). */
const char *rom_patch_reason(enum bps_result r);

#endif
