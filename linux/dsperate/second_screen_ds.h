// GPL-3.0, see ../../NOTICE. SECOND SCREEN for DS games (../second_screen.h): the DS companion's PARTY, BAG, GUIDE and
// battle card as the JSON the phone's page reads, in the shape the Game Boy Advance companion's has
// (../second_screen_json.c), so one page shows both.
#pragma once
#include <cstddef>
#include "companion.h"
struct pd_snapshot;
struct battle_card_info;

struct DsSecondScreenIn {
  const char* title=nullptr;          // the game's name for the page's title bar
  const DsCompanion* save=nullptr;    // the companion's read (nullptr or !valid: "ok":false)
  bool soulSilver=false;              // GUIDE's SoulSilver tables
  const char* note=nullptr;           // with no read: the line the page shows instead ("THIS GAME HAS NO COMPANION")
  bool inBattle=false;                // a battle runs
  const pd_snapshot* battle=nullptr;  // its read (ds_read_battle_companion), when there is one
  const battle_card_info* card=nullptr;  // the battle cards' facts from it (battle_cards_fill_source)
};
// The JSON into OUT (NUL-ended); its length, 0 when SIZE is too small for even the short form.
size_t ds_second_screen_json(char* out,size_t size,const DsSecondScreenIn& in,int seq);
