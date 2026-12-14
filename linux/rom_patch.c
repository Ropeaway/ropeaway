/* PATCH A ROM's formats in one place (rom_patch.h). GPL-3.0, see ../NOTICE. */
#include "rom_patch.h"
#include <string.h>

enum rom_patch_format rom_patch_format_of(const uint8_t *head, size_t len) {
  if (bps_looks_like(head, len))
    return ROM_PATCH_BPS;
  if (ups_looks_like(head, len))
    return ROM_PATCH_UPS;
  if (ips_looks_like(head, len))
    return ROM_PATCH_IPS;
  if (vcdiff_looks_like(head, len))
    return ROM_PATCH_VCDIFF;
  return ROM_PATCH_NONE;
}

const char *rom_patch_format_name(const struct rom_patch *p) {
  switch (p->format) {
  case ROM_PATCH_BPS: return "BPS";
  case ROM_PATCH_UPS: return "UPS";
  case ROM_PATCH_IPS: return p->ips.ips32 ? "IPS32" : "IPS";
  case ROM_PATCH_VCDIFF: return "XDELTA";
  default: return "";
  }
}

enum bps_result rom_patch_parse(struct rom_patch *p, const uint8_t *bytes, size_t size) {
  memset(p, 0, sizeof *p);
  p->format = rom_patch_format_of(bytes, size);
  switch (p->format) {
  case ROM_PATCH_BPS: return bps_parse(&p->bps, bytes, size);
  case ROM_PATCH_UPS: return ups_parse(&p->ups, bytes, size);
  case ROM_PATCH_IPS: return ips_parse(&p->ips, bytes, size);
  case ROM_PATCH_VCDIFF: return vcdiff_parse(&p->vcdiff, bytes, size);
  default: return BPS_NOT_BPS;
  }
}

bool rom_patch_names_base(const struct rom_patch *p, uint64_t *size, uint32_t *crc) {
  if (p->format == ROM_PATCH_BPS) {
    *size = p->bps.sourceSize, *crc = p->bps.sourceCrc;
    return true;
  }
  if (p->format == ROM_PATCH_UPS) {
    *size = p->ups.sourceSize, *crc = p->ups.sourceCrc;
    return true;
  }
  *size = 0, *crc = 0;
  return false;
}

bool rom_patch_fits(const struct rom_patch *p, uint64_t romSize) {
  uint64_t size;
  uint32_t crc;
  if (rom_patch_names_base(p, &size, &crc))
    return romSize == size;
  if (p->format == ROM_PATCH_VCDIFF)
    return romSize >= p->vcdiff.sourceReach && romSize > 0;
  return p->format == ROM_PATCH_IPS && ips_fits(&p->ips, romSize);
}

uint64_t rom_patch_result_size(const struct rom_patch *p, uint64_t sourceLen) {
  switch (p->format) {
  case ROM_PATCH_BPS: return p->bps.targetSize;
  case ROM_PATCH_UPS: return p->ups.targetSize;
  case ROM_PATCH_IPS: return ips_result_size(&p->ips, sourceLen);
  case ROM_PATCH_VCDIFF: return p->vcdiff.targetSize;
  default: return 0;
  }
}

enum bps_result rom_patch_apply(const struct rom_patch *p, const uint8_t *source, size_t sourceLen, uint8_t **out,
                                size_t *outLen) {
  switch (p->format) {
  case ROM_PATCH_BPS: return bps_apply(&p->bps, source, sourceLen, out, outLen);
  case ROM_PATCH_UPS: return ups_apply(&p->ups, source, sourceLen, out, outLen);
  case ROM_PATCH_IPS: return ips_apply(&p->ips, source, sourceLen, out, outLen);
  case ROM_PATCH_VCDIFF: return vcdiff_apply_mem(&p->vcdiff, source, sourceLen, out, outLen);
  default: *out = NULL, *outLen = 0; return BPS_NOT_BPS;
  }
}

const char *rom_patch_reason(enum bps_result r) {
  return r == BPS_NOT_BPS ? "That isn't a .bps, .ups, .ips or .xdelta patch" : bps_reason(r);
}
