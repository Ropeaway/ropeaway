/* GPL-3.0, see ../NOTICE. WORKS on a game's card (game_works.h). */
#include "game_works.h"

#include <stdio.h>
#include <string.h>

#include "pd_game.h"
#include "pd_romart.h"
#include "pd_rom_tweaks.h"
#include "retail_engine.h"
#include "../app/src/main/cpp/pk_wide.h"

static const char *const NAMES[WORKS_COUNT] = {"EXPAND", "AUTO-RUN", "INSTANT TEXT", "REUSABLE TMS", "DAY AND NIGHT"};

const char *game_works_name(int i) { return i >= 0 && i < WORKS_COUNT ? NAMES[i] : ""; }

static bool is_gba(const uint8_t *rom, size_t len) { return len >= 0xC0 && rom[0xB2] == 0x96; }

unsigned game_works_of(const struct pd_game *g, const uint8_t *rom, size_t len) {
  if (!rom || len < 0x150)
    return 0;
  unsigned works = 0;
  uint32_t crc = pd_crc32(rom, len);
  bool gba = is_gba(rom, len);
  // EXPAND and the field read (AUTO-RUN, RUN INDOORS): the game's own row, or retail's for a hack left on retail's
  // engine (RETAIL ENGINE, as the game's start finds it).
  bool wide = pk_wide_knows(crc) != 0, field = gba && pk_field_knows(crc) != 0;
  if (gba && !wide && !field && len <= 0x2000000) {
    RetailEngineProof proof;
    if (retail_engine_check(rom, len, &proof) && proof.ramProven && proof.rowOk)
      wide = field = true;
  }
  if (wide)
    works |= 1u << WORKS_EXPAND;
  if (field)
    works |= 1u << WORKS_AUTO_RUN;
  if (gba) {
    struct pd_tweak_patch p;
    memset(&p, 0, sizeof p);
    if (pd_instant_text_find(rom, len, &p) && p.count > 0)
      works |= 1u << WORKS_INSTANT_TEXT;
    int guide = g ? g->guide : 0;
    memset(&p, 0, sizeof p);
    // Radical Red's, Unbound's and SoulGold's own TMs never run out: they count too.
    if ((pd_reusable_tms_find(rom, len, &p) && p.count > 0) || guide == PD_GUIDE_RADICAL_RED ||
        guide == PD_GUIDE_UNBOUND || guide == PD_GUIDE_SOULGOLD)
      works |= 1u << WORKS_REUSABLE_TMS;
    // DAY AND NIGHT: any GBA game but those with a day and night of their own.
    if (guide != PD_GUIDE_UNBOUND && guide != PD_GUIDE_HEART_AND_SOUL && guide != PD_GUIDE_ELITE_REDUX)
      works |= 1u << WORKS_DAY_NIGHT;
  }
  return works;
}

void game_works_text(unsigned works, char *out, size_t size) {
  if (!out || !size)
    return;
  out[0] = 0;
  size_t n = 0;
  for (int i = 0; i < WORKS_COUNT; i++) {
    if (!(works >> i & 1))
      continue;
    int w = snprintf(out + n, size - n, "%s%s", n ? ", " : "", NAMES[i]);
    if (w < 0 || (size_t)w >= size - n) { // no room for the whole name: the list stops at the last one
      out[n] = 0;
      break;
    }
    n += (size_t)w;
  }
}
