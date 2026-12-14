/* GPL-3.0, see ../NOTICE. RETAIL ENGINE on the desktop: a FireRed / Emerald hack nothing knows by its CRC that kept
 * retail's engine gets EXPAND (zoom) and the field reads from retail's row, as the Android app's RetailEngine.kt does. */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* The EXPAND slots of a row (pk_wide.h's PK_WIDE_ADDRS). */
#define RETAIL_ENGINE_SLOTS 36

typedef struct {
  const char *id;      /* the retail build it kept ("FIRERED_REV0"), NULL when none has the ROM's code */
  int ramProven;       /* every RAM global retail's code uses is still where retail has it */
  int rowOk;           /* row[] is whole: every ROM table it needs was followed to where the hack put it */
  uint32_t retailCrc;  /* the retail ROM's CRC32: its row in pk_wide_games.h (pk_wide_add_derived's base) */
  int32_t row[RETAIL_ENGINE_SLOTS];
  char why[160];       /* the first things that failed, for the log */
} RetailEngineProof;

/* Checks ROM (LEN bytes) against its retail build's fingerprints, as RetailEngine.check: returns 1 and fills OUT when
 * a build has the ROM's code and revision (OUT->ramProven / rowOk say how far it got), else 0. Pure. */
int retail_engine_check(const uint8_t *rom, size_t len, RetailEngineProof *out);
