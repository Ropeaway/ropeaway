// GPL-3.0. The DS language carts the desktop's DS companion reads (upstream's NdsPorts / Gen4Reader's French and German
// configs): each runs the US cart's reader on its own SaveData / SaveControl pointer and FieldSystem / GameSystem pointer.
// Shared by game_support.c (the library's SUPPORT column) and dsperate/frontend.cpp (which reader a cart gets).
#pragma once
#include <stdint.h>
#include <string.h>
#ifndef __cplusplus  // the generated header names its structs C++'s way
typedef struct PkNdsPort4 PkNdsPort4;
typedef struct PkNdsPort4P PkNdsPort4P;
typedef struct PkNdsPort5 PkNdsPort5;
#endif
#include "../app/src/main/cpp/nds/pk_nds_ports_gen.h"

enum ds_port_game {
  DS_PORT_NONE, DS_PORT_PLATINUM, DS_PORT_HEARTGOLD, DS_PORT_SOULSILVER, DS_PORT_BLACK, DS_PORT_WHITE, DS_PORT_BLACK2,
  DS_PORT_WHITE2
};
struct ds_port {
  int game;           // enum ds_port_game
  uint32_t saveData;  // Gen 4: sSaveDataPtr; Gen 5: the SaveControl pointer
  uint32_t system;    // Gen 4: the FieldSystem pointer; Gen 5: the GameSystem pointer
};

// A language cart by its header's code and revision; DS_PORT_NONE for the US carts (their own readers) and anything else.
static inline struct ds_port ds_language_port(const char *code, int revision) {
  struct ds_port p = {DS_PORT_NONE, 0, 0};
  // Not in ports.toml: French Platinum, German / French HeartGold and SoulSilver, French Black / White (upstream's
  // GEN4_PLATINUM_FR, GEN4_HEARTGOLD_DE / _FR, GEN4_SOULSILVER_DE / _FR, GEN5_BLACK_FR / GEN5_WHITE_FR).
  static const struct { char code[5]; int game; uint32_t saveData, system; } extra[] = {
      {"CPUF", DS_PORT_PLATINUM, 0x021C0974, 0x021C09BC},   {"IPKD", DS_PORT_HEARTGOLD, 0x021D2208, 0x021D4138},
      {"IPGD", DS_PORT_SOULSILVER, 0x021D2208, 0x021D4138}, {"IPKF", DS_PORT_HEARTGOLD, 0x021D2248, 0x021D4178},
      {"IPGF", DS_PORT_SOULSILVER, 0x021D2248, 0x021D4178}, {"IRBF", DS_PORT_BLACK, 0x020A7218, 0x021461C8},
      {"IRAF", DS_PORT_WHITE, 0x020A7238, 0x021461E8}};
  for (size_t i = 0; i < sizeof extra / sizeof extra[0]; i++)
    if (!memcmp(code, extra[i].code, 4) && revision == 0) {
      p.game = extra[i].game, p.saveData = extra[i].saveData, p.system = extra[i].system;
      return p;
    }
  for (int i = 0; i < PK_NDS_PORTS4P_COUNT; i++)
    if (!memcmp(code, PK_NDS_PORTS4P[i].code, 4) && revision == PK_NDS_PORTS4P[i].revision) {
      p.game = DS_PORT_PLATINUM, p.saveData = PK_NDS_PORTS4P[i].saveDataPtr, p.system = PK_NDS_PORTS4P[i].fieldSystemPtr;
      return p;
    }
  for (int i = 0; i < PK_NDS_PORTS4_COUNT; i++)
    if (!memcmp(code, PK_NDS_PORTS4[i].code, 4) && revision == PK_NDS_PORTS4[i].revision) {
      p.game = code[2] == 'G' ? DS_PORT_SOULSILVER : DS_PORT_HEARTGOLD;
      p.saveData = PK_NDS_PORTS4[i].saveDataPtr, p.system = PK_NDS_PORTS4[i].fieldSystemPtr;
      return p;
    }
  for (int i = 0; i < PK_NDS_PORTS5_COUNT; i++)
    if (!memcmp(code, PK_NDS_PORTS5[i].code, 4) && revision == PK_NDS_PORTS5[i].revision) {
      const int sequel = PK_NDS_PORTS5[i].sequel;
      p.game = sequel ? (code[2] == 'E' ? DS_PORT_BLACK2 : DS_PORT_WHITE2) : (code[2] == 'B' ? DS_PORT_BLACK : DS_PORT_WHITE);
      p.saveData = PK_NDS_PORTS5[i].saveControl, p.system = PK_NDS_PORTS5[i].gameSystem;
      return p;
    }
  return p;
}
