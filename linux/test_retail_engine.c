/* RETAIL ENGINE (retail_engine.c): what it refuses without a ROM, and, with the player's ROMs (PD_RETAIL_ROM = retail
 * FireRed / Emerald, PD_ENGINE_HACK = a hack edited in place, PD_ENGINE_ROW = scripts/gen_retail_engine.py --row's
 * "widerow" line for it), that retail proves itself and the hack's row is the script's (the Android app's rules). */
#include "retail_engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *slurp(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  fseek(f, 0, SEEK_END);
  *len = (size_t)ftell(f);
  fseek(f, 0, SEEK_SET);
  uint8_t *d = malloc(*len);
  assert(d && fread(d, 1, *len, f) == *len);
  fclose(f);
  return d;
}

int main(void) {
  RetailEngineProof p;
  // No build has the code: nothing to say.
  static uint8_t rom[0x200000];
  memcpy(rom + 0xAC, "AXVE", 4);
  assert(!retail_engine_check(rom, sizeof rom, &p) && !p.id);
  assert(!retail_engine_check(rom, 0x40, &p));
  // FireRed rev 0's header on nothing: the build is found, its RAM isn't there.
  memcpy(rom + 0xAC, "BPRE", 4);
  rom[0xBC] = 0;
  assert(retail_engine_check(rom, sizeof rom, &p) == 1);
  assert(!strcmp(p.id, "FIRERED_REV0") && p.retailCrc == 0xDD88761Cu && !p.ramProven && !p.rowOk && p.why[0]);
  rom[0xBC] = 1;
  assert(retail_engine_check(rom, sizeof rom, &p) == 1 && !strcmp(p.id, "FIRERED_REV1"));
  memcpy(rom + 0xAC, "BPEE", 4);
  rom[0xBC] = 0;
  assert(retail_engine_check(rom, sizeof rom, &p) == 1 && !strcmp(p.id, "EMERALD") && !p.ramProven);

  size_t len;
  uint8_t *d = getenv("PD_RETAIL_ROM") ? slurp(getenv("PD_RETAIL_ROM"), &len) : NULL;
  if (d) {
    assert(retail_engine_check(d, len, &p) == 1);
    assert(p.ramProven && p.rowOk);
    free(d);
    printf("retail: %s proves itself\n", p.id);
  }
  d = getenv("PD_ENGINE_HACK") ? slurp(getenv("PD_ENGINE_HACK"), &len) : NULL;
  if (d) {
    assert(retail_engine_check(d, len, &p) == 1);
    printf("hack: %s ram %d row %d %s\n", p.id, p.ramProven, p.rowOk, p.why);
    const char *want = getenv("PD_ENGINE_ROW");
    if (want) {
      char got[600];
      int at = snprintf(got, sizeof got, "widerow %08x ", (unsigned)p.retailCrc);
      for (int i = 0; i < RETAIL_ENGINE_SLOTS; i++)
        at += snprintf(got + at, sizeof got - at, "%s%x", i ? "," : "", (unsigned)p.row[i]);
      if (strcmp(got, want)) {
        printf("got  %s\nwant %s\n", got, want);
        return 1;
      }
    }
    free(d);
  }
  puts("retail engine ok");
  return 0;
}
