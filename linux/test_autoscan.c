/* GPL-3.0, see ../NOTICE. AUTO (pd_autoscan.c): a made-up FireRed hack whose scan result sits in the cache, read as
 * PARTY and BAG only, and gMain's in-battle bit (its names from its own tables, nothing else read); a scan that finds GiveMonToPlayer's loop but not
 * retail's GetMonData behind it reports nothing; the cache's text.
 *
 * With PD_AUTOSCAN_ROMS naming a folder of .gba files, every one the companion knows by hash is scanned as if it didn't,
 * and every field the scan reports is checked against the hand-made config: all must match (the count is printed). */
#include "pd_autoscan.h"
#include "pd_game.h"
#include "pd_settings.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "pocket_os.h"

#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_SIZE 0x40000u
static uint8_t rom[ROM_SIZE];
static uint8_t ewram[0x40000], iwram[0x8000];

static uint8_t *at(uint32_t a) { return rom + (a - 0x08000000u); }
static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) {
  for (int i = 0; i < 4; i++)
    p[i] = (uint8_t)(v >> (8 * i));
}
static uint8_t *ram(uint32_t a) { return a >= 0x03000000u ? iwram + (a - 0x03000000u) : ewram + (a - 0x02000000u); }

// ASCII capitals and spaces in the Gen 3 charset, ended with 0xFF.
static void text(uint8_t *p, const char *s) {
  for (; *s; s++)
    *p++ = *s == ' ' ? 0x00 : (uint8_t)(0xBB + *s - 'A');
  *p = 0xFF;
}

// The bus: EWRAM, IWRAM and the ROM; anything else reads as nothing.
static bool bus(void *ctx, uint32_t addr, void *out, size_t len) {
  (void)ctx;
  if (addr >= 0x02000000u && addr + len <= 0x02000000u + sizeof ewram) memcpy(out, ram(addr), len);
  else if (addr >= 0x03000000u && addr + len <= 0x03000000u + sizeof iwram) memcpy(out, ram(addr), len);
  else if (addr >= 0x08000000u && addr + len <= 0x08000000u + ROM_SIZE) memcpy(out, at(addr), len);
  else return false;
  return true;
}

enum {
  SPECIES = 0x08010000, MOVES = 0x08011000, ITEMS = 0x08012000, STATS = 0x08013000, BATTLE = 0x08014000,
  PARTY = 0x02024284, PARTY_COUNT = 0x02024029, SB2_PTR = 0x0300500C, SB2 = 0x02025000, BAG = 0x0203988C,
  GMAIN = 0x030030F0,
};
static const char *const NAMES[] = {"", "EMBERPUP", "GALEFINCH", "VOLTMOUSE"};
static const char *const MOVE_NAMES[] = {"", "TWIG POKE", "GLOW HUM", "PEBBLE TOSS"};
static const char *const ITEM_NAMES[] = {"", "TRAIL MIX", "LANTERN", "SNACK TIN"};

static void make_rom(void) {
  memset(rom, 0, sizeof rom);
  memcpy(rom + 0xA0, "MADE UP HACK", 12);
  memcpy(rom + 0xAC, "BPRE01", 6);
  rom[0xB2] = 0x96;
  for (int i = 1; i < 4; i++) {
    text(at(SPECIES) + 11 * i, NAMES[i]);
    text(at(MOVES) + 13 * i, MOVE_NAMES[i]);
    text(at(ITEMS) + 44 * i, ITEM_NAMES[i]);
    put16(at(ITEMS) + 44 * i + 0x0E, (unsigned)i);
    at(STATS)[28 * i + 6] = (uint8_t)(9 + i); // types 10, 11, 12
    at(STATS)[28 * i + 7] = 14;
    at(STATS)[28 * i + 0x10] = (uint8_t)(i == 3 ? 255 : 127);
    at(BATTLE)[12 * i + 1] = (uint8_t)(20 * i); // power
    at(BATTLE)[12 * i + 2] = (uint8_t)(10 + i); // type
  }
  // GiveMonToPlayer's loop, with nothing like GetMonData behind its call: the scan must not take it.
  static const uint8_t LOOP[] = {0x64, 0x20, 0x29, 0x1C, 0x41, 0x43, 0x10, 0x48, 0x0C, 0x18, 0x20, 0x1C, 0x0B, 0x21,
                                 0x00, 0x22, 0x00, 0xF0, 0x00, 0xF8, 0x00, 0x28, 0xF0, 0xD1, 0x20, 0x1C, 0x31, 0x1C,
                                 0x64, 0x22, 0x00, 0xF0, 0x00, 0xF8, 0x05, 0x49, 0x68, 0x1C, 0x08, 0x70};
  memcpy(rom + 0x1000, LOOP, sizeof LOOP);
}

static const struct pd_autoscan FOUND = {
    .engine = PD_AUTO_FIRERED, .playerParty = PARTY, .playerPartyCount = PARTY_COUNT, .saveBlock2Ptr = SB2_PTR,
    .encryptionKeyOff = 0xF20, .bagPockets = BAG, .speciesNames = SPECIES, .speciesCount = 4, .moveNames = MOVES,
    .moveCount = 4, .items = ITEMS, .itemCount = 4, .baseStats = STATS, .battleMoves = BATTLE, .gMain = GMAIN,
};

static void write_file(const char *path, const char *s) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs(s, f);
  fclose(f);
}

static void cache_text(void) {
  char buf[1024];
  struct pd_autoscan a;
  assert(pd_autoscan_format(&FOUND, buf, sizeof buf) > 0);
  assert(pd_autoscan_parse(buf, &a) && !memcmp(&a, &FOUND, sizeof a));
  // Another version's result, a line short or a broken value: read as nothing (scanned again).
  char other[1024];
  snprintf(other, sizeof other, "version=%d%s", PD_AUTOSCAN_VERSION + 1, strchr(buf, '\n'));
  assert(!pd_autoscan_parse(other, &a) && !a.engine);
  *strstr(buf, "battleMoves=") = 0;
  assert(!pd_autoscan_parse(buf, &a));
  assert(!pd_autoscan_parse("version=1\nengine=x\n", &a));
  assert(!pd_autoscan_parse("", &a));
}

static void scan_rejects(void) {
  struct pd_autoscan a;
  memset(&a, 0xAA, sizeof a);
  assert(!pd_autoscan_run(rom, ROM_SIZE, &a));
  assert(!a.engine && !a.playerParty && !a.speciesNames);
  assert(!pd_autoscan_run(NULL, 0, &a));
}

static void identify(struct pd_game *g) {
  pd_game_detect(g, rom, ROM_SIZE);
  g->rom = rom;
  g->romSize = ROM_SIZE;
  pd_game_identify_quiet(g);
}

static void auto_game(const char *dir) {
  struct pd_game g;
  char path[1200];
  // Nothing cached: scanned, nothing found, and that kept (the companion says it doesn't know the hack).
  identify(&g);
  assert(!g.autoScan && !g.cfg && g.unsupported && !strstr(g.title, "AUTO"));
  snprintf(path, sizeof path, "%s/%s.txt", dir, g.sha1);
  FILE *f = fopen(path, "rb");
  assert(f);
  char buf[1024];
  buf[fread(buf, 1, sizeof buf - 1, f)] = 0;
  fclose(f);
  struct pd_autoscan a;
  assert(pd_autoscan_parse(buf, &a) && a.engine == PD_AUTO_NONE);

  // A result in the cache: PARTY and BAG, marked AUTO.
  assert(pd_autoscan_format(&FOUND, buf, sizeof buf) > 0);
  write_file(path, buf);
  // (Only for a host that keeps results: with no folder, as on the 3DS, there's no AUTO.)
  pd_autoscan_dir = NULL;
  identify(&g);
  assert(!g.autoScan && !g.cfg);
  pd_autoscan_dir = dir;
  identify(&g);
  assert(g.autoScan && g.cfg && !g.unsupported && g.kind == PD_GAME_FIRERED && g.guide == PD_GUIDE_NONE);
  assert(!strcmp(g.title, "FireRed ROM hack (AUTO)"));
  const struct pd_config *c = g.cfg;
  assert(c->playerParty == PARTY && c->playerPartyCount == PARTY_COUNT && c->partyLayout == &pd_party_layout_vanilla);
  assert(c->bagPockets == BAG && c->bagCount == 5 && c->bagOrder[1] == PD_POCKET_KEY && c->saveBlock2Ptr == SB2_PTR);
  assert(c->gMain == GMAIN && !c->saveBlock1Ptr && !c->mapHeader && !c->battleMons && !c->dexEntries && !c->trainers && !c->cardStyle);
  assert(c->speciesInfo == STATS && c->gItems == ITEMS);
  char name[40];
  for (int i = 1; i < 4; i++) {
    assert(!strcmp(pd_species_name(&g, i, name, sizeof name), NAMES[i]));
    assert(!strcmp(pd_move_name(&g, i, name, sizeof name), MOVE_NAMES[i]));
    assert(!strcmp(pd_item_name(&g, i), ITEM_NAMES[i]));
    assert(pd_move_power(&g, i) == 20 * i && pd_move_type(&g, i) == 10 + i);
  }
  assert(pd_gender_ratio(&g, 1) == 127 && pd_gender_ratio(&g, 3) == 255);
  // An id past its tables: a number, never retail's name.
  assert(!strcmp(pd_species_name(&g, 4, name, sizeof name), "#4"));

  // The game: one Pokemon (a plaintext box, as CFRU keeps it) and two items, the quantity under the key.
  memset(ewram, 0, sizeof ewram);
  memset(iwram, 0, sizeof iwram);
  *ram(PARTY_COUNT) = 1;
  uint8_t *mon = ram(PARTY);
  put32(mon, 0x12345678);
  put32(mon + 4, 0x00010002);
  text(mon + 8, "SPARKY");
  put16(mon + 0x20, 3);      // species
  put16(mon + 0x22, 2);      // held item
  put16(mon + 0x2C, 1);      // moves
  put16(mon + 0x2E, 3);
  mon[0x34] = 35, mon[0x35] = 20; // PP
  mon[0x54] = 12;            // level
  put16(mon + 0x56, 30);     // HP
  put16(mon + 0x58, 31);
  put32(ram(SB2_PTR), SB2);
  put32(ram(SB2 + 0xF20), 0xCAFE1234);
  for (int p = 0; p < 5; p++) {
    put32(ram(BAG + 8 * p), 0x02026000u + 0x100u * (uint32_t)p);
    ram(BAG + 8 * p)[4] = 4;
  }
  put16(ram(0x02026000), 1), put16(ram(0x02026002), 5 ^ 0x1234);  // ITEMS: 5 TRAIL MIX
  put16(ram(0x02026100), 3), put16(ram(0x02026102), 1 ^ 0x1234);  // KEY: SNACK TIN
  // Where a known game keeps its battle and its map: set, and never read (AUTO's config has no address for them).
  struct pd_snapshot s;
  pd_snapshot_read(&s, &g, bus, NULL);
  assert(s.valid && s.partyCount == 1 && s.party[0].species == 3 && s.party[0].level == 12 && s.party[0].hp == 30);
  assert(s.party[0].moves[0] == 1 && s.party[0].moves[1] == 3 && s.party[0].heldItem == 2);
  assert(s.bagOk && s.bag[PD_POCKET_ITEMS].count == 1 && s.bag[PD_POCKET_ITEMS].items[0].id == 1 &&
         s.bag[PD_POCKET_ITEMS].items[0].quantity == 5);
  assert(s.bag[PD_POCKET_KEY].count == 1 && s.bag[PD_POCKET_KEY].items[0].id == 3);
  assert(!s.inBattle && !s.mapsec && s.money == -1 && !s.posOk && !s.flagsOk && !s.dexOk && s.gender == -1);
  // gMain: in battle or not, and its frame counter; still no battlers (BATTLE never opens).
  put32(ram(GMAIN + 0x24), 777);
  *ram(GMAIN + 0x439) = 2;
  pd_snapshot_read(&s, &g, bus, NULL);
  assert(s.inBattle && s.frame == 777 && !s.battlers[PD_POS_PLAYER_LEFT].species && s.partyCount == 1);
  *ram(GMAIN + 0x439) = 0;
  // No gMain found: neither read.
  struct pd_autoscan noMain = FOUND;
  noMain.gMain = 0;
  assert(pd_autoscan_format(&noMain, buf, sizeof buf) > 0);
  write_file(path, buf);
  identify(&g);
  assert(g.autoScan && !g.cfg->gMain);
  *ram(GMAIN + 0x439) = 2;
  pd_snapshot_read(&s, &g, bus, NULL);
  assert(!s.inBattle && !s.frame && s.partyCount == 1);
  *ram(GMAIN + 0x439) = 0;
  // No key found: no bag (its counts can't be read), the party all the same.
  struct pd_autoscan noKey = FOUND;
  noKey.saveBlock2Ptr = 0;
  noKey.encryptionKeyOff = 0;
  assert(pd_autoscan_format(&noKey, buf, sizeof buf) > 0);
  write_file(path, buf);
  identify(&g);
  assert(g.autoScan && !g.cfg->bagCount);
  pd_snapshot_read(&s, &g, bus, NULL);
  assert(s.partyCount == 1 && !s.bagOk);

  // The companion's tabs: PARTY, BAG and the host's own; nothing that needs more than the scan found.
  struct pd_settings settings;
  pd_settings_defaults(&settings);
  struct pd_ui ui;
  pd_ui_init(&ui, &settings);
  ui.hostHasStates = true;
  assert(ui_tab_available(&ui, &g, PD_TAB_PARTY) && ui_tab_available(&ui, &g, PD_TAB_BAG));
  assert(ui_tab_available(&ui, &g, PD_TAB_STATES));
  assert(!ui_tab_available(&ui, &g, PD_TAB_HOME) && !ui_tab_available(&ui, &g, PD_TAB_MAP) &&
         !ui_tab_available(&ui, &g, PD_TAB_DEX) && !ui_tab_available(&ui, &g, PD_TAB_GUIDE) &&
         !ui_tab_available(&ui, &g, PD_TAB_CARD) && !ui_tab_available(&ui, &g, PD_TAB_BOXES));
  remove(path);
}

/* --- every hand-made config on this PC's ROMs, scanned as if unknown --- */

static int reported, matched;
static bool failed;

static void check(const char *rom_name, const char *field, bool ok, const char *detail) {
  reported++;
  if (ok) matched++;
  else {
    failed = true;
    fprintf(stderr, "autoscan: %s: %s differs from its config (%s)\n", rom_name, field, detail);
  }
}

// A name as letters and digits only, in capitals: the configs' tables write some of the cart's names their own way
// ("NIDORAN-F" for the cart's NIDORAN and its female sign, "Thunder Punch" for "ThunderPunch", "POKe" with a plain e).
static void plain(const char *s, char *out, size_t len) {
  size_t n = 0;
  while (*s && n + 1 < len) {
    unsigned char c = (unsigned char)*s;
    if (!strncmp(s, "\xE2\x99\x80", 3)) out[n++] = 'F', s += 3; // the female sign
    else if (!strncmp(s, "\xE2\x99\x82", 3)) out[n++] = 'M', s += 3; // the male sign
    else if (!strncmp(s, "\xC3\xA9", 2) || !strncmp(s, "\xC3\x89", 2)) out[n++] = 'E', s += 2;
    else {
      if (c >= 'a' && c <= 'z') out[n++] = (char)(c - 32);
      else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out[n++] = (char)c;
      s++;
    }
  }
  out[n] = 0;
}

// The same name, or the cart's shortened to fit its 12 letters ("PARLYZ HEAL", "Hi Jump Kick"): the shorter one's letters
// all in the longer one, in order, from the same first letter.
static bool same_name(const char *a, const char *b) {
  char x[80], y[80];
  plain(a, x, sizeof x);
  plain(b, y, sizeof y);
  if (!strcmp(x, y)) return true;
  const char *shorter = strlen(x) < strlen(y) ? x : y, *longer = shorter == x ? y : x;
  if (!*shorter || *shorter != *longer) return false;
  for (const char *p = longer; *p && *shorter; p++)
    if (*p == *shorter) shorter++;
  return !*shorter;
}

// A config's placeholder ("-", "-----", "?"): no name to check against.
static bool placeholder(const char *s) {
  char x[80];
  plain(s, x, sizeof x);
  return !*x;
}

static void real_rom(const char *path, const char *file) {
  FILE *f = fopen(path, "rb");
  if (!f) return;
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (len < 0x200 || len > (64l << 20)) {
    fclose(f);
    return;
  }
  uint8_t *data = malloc((size_t)len);
  bool ok = data && fread(data, 1, (size_t)len, f) == (size_t)len;
  fclose(f);
  if (!ok) {
    free(data);
    return;
  }
  struct pd_game hand;
  pd_game_detect(&hand, data, (size_t)len);
  hand.rom = data;
  hand.romSize = (size_t)len;
  pd_game_identify_quiet(&hand);
  const struct pd_config *c = hand.cfg;
  struct pd_autoscan a;
  bool found = pd_autoscan_run(data, (size_t)len, &a);
  if (!c || c->gb || hand.autoScan || hand.kind == PD_GAME_PMD) {
    printf("autoscan: %-48.48s no config here%s\n", file, found ? ", scan found a party" : "");
    free(data);
    return;
  }
  if (!found) {
    printf("autoscan: %-48.48s nothing reported\n", file);
    free(data);
    return;
  }
  int before = matched, beforeReported = reported;
  char detail[160];
  const struct pd_party_layout *l = c->partyLayout ? c->partyLayout : &pd_party_layout_vanilla;
  snprintf(detail, sizeof detail, "%08X / %08X", (unsigned)a.playerParty, (unsigned)c->playerParty);
  check(file, "gPlayerParty", a.playerParty == c->playerParty, detail);
  snprintf(detail, sizeof detail, "%08X / %08X", (unsigned)a.playerPartyCount, (unsigned)c->playerPartyCount);
  check(file, "gPlayerPartyCount", a.playerPartyCount == c->playerPartyCount, detail);
  snprintf(detail, sizeof detail, "layout %s, masks %X %X %X %X, stride %d", l == &pd_party_layout_vanilla ? "vanilla" : "other",
           c->speciesMask, c->moveMask, c->ppMask, c->heldItemMask, c->monStride);
  check(file, "the party's layout", l == &pd_party_layout_vanilla && c->speciesMask == 0xFFFF && c->moveMask == 0xFFFF &&
                                         c->ppMask == 0xFF && (!c->heldItemMask || c->heldItemMask == 0xFFFF) &&
                                         (!c->monStride || c->monStride == 100),
        detail);
  check(file, "the engine", (a.engine == PD_AUTO_FIRERED) == (hand.kind == PD_GAME_FIRERED), hand.title);
  if (a.bagPockets) {
    snprintf(detail, sizeof detail, "%08X+%X / %08X+%X", (unsigned)a.saveBlock2Ptr, (unsigned)a.encryptionKeyOff,
             (unsigned)c->saveBlock2Ptr, (unsigned)c->encryptionKeyOff);
    check(file, "SaveBlock2's key", a.saveBlock2Ptr == c->saveBlock2Ptr && a.encryptionKeyOff == c->encryptionKeyOff, detail);
    snprintf(detail, sizeof detail, "%08X / %08X, %d pockets", (unsigned)a.bagPockets, (unsigned)c->bagPockets, c->bagCount);
    check(file, "gBagPockets", a.bagPockets == c->bagPockets && c->bagCount == 5 && !c->bagCapacity16 && !c->bagItemPockets, detail);
    const struct pd_config *mine = pd_autoscan_config(&hand, &a);
    check(file, "the pockets' order", mine && !memcmp(mine->bagOrder, c->bagOrder, 5), "by engine");
  }
  if (a.gMain) {
    snprintf(detail, sizeof detail, "%08X / %08X", (unsigned)a.gMain, (unsigned)c->gMain);
    check(file, "gMain", a.gMain == c->gMain && (!c->inBattleOff || c->inBattleOff == 0x439), detail);
  }
  if (c->speciesInfo) {
    snprintf(detail, sizeof detail, "%08X / %08X", (unsigned)a.baseStats, (unsigned)c->speciesInfo);
    check(file, "gBaseStats", a.baseStats == c->speciesInfo, detail);
  }
  if (c->gItems) {
    snprintf(detail, sizeof detail, "%08X / %08X", (unsigned)a.items, (unsigned)c->gItems);
    check(file, "gItems", a.items == c->gItems, detail);
  }
  // The names, against the config's own (its text, else retail's): every id both have.
  struct pd_game mine = hand;
  mine.cfg = pd_autoscan_config(&hand, &a);
  assert(mine.cfg);
  int names = 0, same = 0;
  char x[64], y[64];
  const char *firstOff = NULL;
  int firstId = 0;
  char firstPair[140] = "";
  const struct pd_text *t = c->text;
  int sc = t && t->species ? t->speciesCount : pd_species_names_count;
  for (int id = 1; id < a.speciesCount && id < sc && id < 412; id++) {
    const char *h = pd_species_name(&hand, id, x, sizeof x);
    if (h[0] == '#' || placeholder(h)) continue; // none in the config's table
    names++;
    if (same_name(pd_species_name(&mine, id, y, sizeof y), h)) same++;
    else if (!firstOff) firstOff = "species", firstId = id, snprintf(firstPair, sizeof firstPair, "%s / %s", y, h);
  }
  /* Moves: the power and type (the battle table) at every id, and the name. A config whose moves come from the hack's
   * source (its own text) can spell a name otherwise than the cart, which keeps 12 letters ("Doll Eyes" for the source's
   * longer one) and its own words for moves no one can pick; those count as spelled otherwise, never as different
   * data, and four in five names must still be the same. */
  int mc = t && t->moves ? t->movesCount : pd_moves_count;
  const bool ownText = t && t->moves;
  int spelled = 0;
  for (int id = 1; id < a.moveCount && id < mc; id++) {
    const char *h = pd_move_name(&hand, id, x, sizeof x);
    if (!strncmp(h, "MOVE#", 5) || placeholder(h)) continue;
    names++;
    pd_move_name(&mine, id, y, sizeof y);
    const bool data = pd_move_power(&mine, id) == pd_move_power(&hand, id) && pd_move_type(&mine, id) == pd_move_type(&hand, id);
    const bool name = same_name(y, h);
    if (data && name) {
      same++;
      continue;
    }
    if (data && ownText) spelled++;
    if (getenv("PD_AUTOSCAN_VERBOSE"))
      fprintf(stderr, "  move %d: %s %d %d / %s %d %d\n", id, y, pd_move_power(&mine, id), pd_move_type(&mine, id), h,
              pd_move_power(&hand, id), pd_move_type(&hand, id));
    if (!firstOff && !(data && ownText))
      firstOff = "move", firstId = id,
      snprintf(firstPair, sizeof firstPair, "%s %d %d / %s %d %d", y, pd_move_power(&mine, id), pd_move_type(&mine, id), h,
               pd_move_power(&hand, id), pd_move_type(&hand, id));
  }
  /* Items: against a config's own list. One without falls back to retail's names, which aren't the hack's (its
   * gItems, checked above, is then the proof); the scan names only entries holding their own id. */
  int ic = t && t->items ? t->itemsCount : 0;
  for (int id = 1; id < a.itemCount && id < ic; id++) {
    const char *h = pd_item_name(&hand, id), *m = pd_item_name(&mine, id);
    if (!h || placeholder(h) || !m || !*m) continue;
    names++;
    if (same_name(m, h)) same++;
    else if (getenv("PD_AUTOSCAN_VERBOSE")) fprintf(stderr, "  item %d: %s / %s\n", id, m, h);
    else if (!firstOff) firstOff = "item", firstId = id, snprintf(firstPair, sizeof firstPair, "%s / %s", pd_item_name(&mine, id), h);
  }
  snprintf(detail, sizeof detail, "%d of %d the same, %d spelled otherwise; first %s %d: %s", same, names, spelled,
           firstOff ? firstOff : "-", firstId, firstPair);
  check(file, "the names", names > 0 && same + spelled == names && same * 5 >= names * 4, detail);
  char spelledNote[48] = "";
  if (spelled) snprintf(spelledNote, sizeof spelledNote, ", %d moves spelled as the cart does", spelled);
  printf("autoscan: %-48.48s %d of %d fields match (%s, %d names%s)\n", file, matched - before, reported - beforeReported,
         a.engine == PD_AUTO_EMERALD ? "Emerald" : "FireRed", names, spelledNote);
  free(data);
}

static void real_roms(void) {
  const char *dir = getenv("PD_AUTOSCAN_ROMS");
  if (!dir || !*dir) {
    puts("autoscan: no PD_AUTOSCAN_ROMS, the real ROMs' check skipped");
    return;
  }
  DIR *d = opendir(dir);
  assert(d);
  struct dirent *e;
  int roms = 0;
  while ((e = readdir(d))) {
    size_t n = strlen(e->d_name);
    if (n < 5 || strcmp(e->d_name + n - 4, ".gba")) continue;
    char path[2048];
    snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    real_rom(path, e->d_name);
    roms++;
  }
  closedir(d);
  printf("autoscan: %d ROMs, %d of %d reported fields match their configs\n", roms, matched, reported);
  assert(!failed && matched == reported);
}

int main(void) {
  make_rom();
  cache_text();
  scan_rejects();
  char dir[1100];
  const char *tmp = getenv("TEMP") ? getenv("TEMP") : getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp";
  snprintf(dir, sizeof dir, "%s/pd_autoscan_test", tmp);
  pocket_mkdir(dir);
  pd_autoscan_dir = dir;
  auto_game(dir);
  pd_autoscan_dir = NULL;
  real_roms();
  puts("autoscan tests passed");
  return 0;
}
