// GPL-3.0. The DS console language a DS game boots with on the desktop (melonDS's firmware user settings, bits 0-2 of
// Settings: 0 Japanese, 1 English, 2 French, 3 German, 4 Italian, 5 Spanish), as upstream PokeDaisy 1.7.1 sets it.
// Europe's multi-language carts (Mystery Dungeon: Explorers, ...) read the firmware chip and started in English on a
// French or German setup: a one-language cart gets its own language, a European cart the menus' language
// (LANGUAGE, pd_tr_language), and everything else keeps the generated firmware's English (-1).
#pragma once
#include "pd_tr.h"

static inline int ds_firmware_language(const char* code, int uiLanguage) {
  switch (code[3]) {
  case 'J': return 0;
  case 'F': return 2;
  case 'D': return 3;
  case 'I': return 4;
  case 'S': return 5;
  case 'P': case 'X': case 'Y': case 'Z': case 'V': // Europe, more than one language on the cart
    switch (uiLanguage) {
    case PD_LANG_FR: return 2;
    case PD_LANG_DE: return 3;
    case PD_LANG_IT: return 4;
    case PD_LANG_ES: return 5;
    default: return -1;
    }
  default: return -1;
  }
}
