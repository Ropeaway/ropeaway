/* PokeDaisy - PC anywhere, FLY and WILD ENCOUNTERS on the Game Boy games: GbField.kt in C (gb_field.h has the how).
 * Every address and signature is the app's (pret/pokeyellow, pokered, pokegold, pokecrystal symbols; the European Yellows'
 * mapped by scripts/port_gen1.py; PureRGB 2.7.6 from its pokered.sym). Keep in sync with GbField.kt. */
#include "gb_field.h"
#include "../app/src/main/cpp/pk_gb_field.h"
#include "pd_gb.h"
#include "pd_guide.h"
#include <mgba/core/core.h>
#include <mgba/internal/gb/gb.h>
#include <string.h>

#define WRAMX(bank, addr) ((uint32_t)(bank) << 16 | (addr))
#define FLY_MOVE_ID 19 /* MOVE_FLY in Gen 1 and 2 */

struct sig {
  uint32_t off;
  const char *hex;
};

struct gen2_field {
  uint32_t queue, scriptRunning, mapEventStatus, battleMode, mapStatus;
  uint32_t defaultSpawn, visitedSpawns, badges, environment, partyCount, partyMoves, cooldown;
  uint32_t mapGroup, backupMapGroup;
  uint8_t pcBank, kantoLandmark;
  uint16_t pcScript;
  const uint16_t (*landmarks)[2];
  const int *landmarkCount;
};

struct gb_field {
  const char *name;
  const struct gen2_field *gen2;
  /* Gen 1 */
  uint16_t loopAfterWait, bankswitch, pcRoutine;
  uint32_t walkCounter, flags5, inBattle, badges, tileset, townsVisited, destination, flags6;
  int32_t pikachuFlags, pikachuImage; /* -1: none (Red / Blue, PureRGB) */
  uint32_t partyCount, partyMoves, curMap, grassRate, waterRate;
  uint16_t wildDataPointers;
  uint8_t pcBank, wildBank;
  struct sig sigs[8];
  uint32_t flypoints; /* Gen 2: Flypoints */
  uint16_t flyScript; /* Gen 2: FlyFunction.FlyScript, bank 03 */
  const char *sha1;
};

/* Crystal (rev 0, rev 1, Australia and Germany share these addresses). */
static const struct gen2_field CRYSTAL_FIELD = {
    .queue = WRAMX(1, 0xD45C), .scriptRunning = WRAMX(1, 0xD438), .mapEventStatus = WRAMX(1, 0xD433),
    .battleMode = WRAMX(1, 0xD22D), .defaultSpawn = WRAMX(1, 0xD001), .visitedSpawns = WRAMX(1, 0xDCA5),
    .badges = WRAMX(1, 0xD857), .environment = WRAMX(1, 0xD19A), .partyCount = WRAMX(1, 0xDCD7),
    .partyMoves = WRAMX(1, 0xDCE1), .cooldown = WRAMX(1, 0xD452),
    .mapGroup = WRAMX(1, 0xDCB5), .backupMapGroup = WRAMX(1, 0xDCAD),
    .pcBank = 0x2F, .pcScript = 0x41A9, .kantoLandmark = 47,
    .landmarks = pd_gb_landmarks_crystal, .landmarkCount = &pd_gb_landmarks_crystal_count,
};

/* pret/pokegold: pokegold.sym and pokesilver.sym agree on these symbols. */
static const struct gen2_field GOLD_SILVER_FIELD = {
    .queue = WRAMX(1, 0xD183),          // wMapReentryScriptQueueFlag, wMapReentryScriptBank, wMapReentryScriptAddress
    .scriptRunning = WRAMX(1, 0xD15F),  // wScriptRunning
    .mapEventStatus = WRAMX(1, 0xD15A), // wMapEventStatus
    .battleMode = WRAMX(1, 0xD116),     // wBattleMode
    .mapStatus = WRAMX(1, 0xD159),      // wMapStatus
    .defaultSpawn = 0xCEEC,             // wDefaultSpawnpoint (WRAM0)
    .visitedSpawns = WRAMX(1, 0xD9EE),  // wVisitedSpawns
    .badges = WRAMX(1, 0xD57C),         // wJohtoBadges
    .environment = WRAMX(1, 0xD083),    // wEnvironment
    .partyCount = WRAMX(1, 0xDA22),     // wPartyCount, then wPartySpecies
    .partyMoves = WRAMX(1, 0xDA2C),     // wPartyMon1Moves
    .cooldown = WRAMX(1, 0xD179),       // wWildEncounterCooldown
    .mapGroup = WRAMX(1, 0xDA00),       // wMapGroup, then wMapNumber
    .backupMapGroup = WRAMX(1, 0xD9F6), // wBackupMapGroup, then wBackupMapNumber
    .pcBank = 0x40, .pcScript = 0x4145, // PCScript
    .kantoLandmark = 46,                // KANTO_LANDMARK
    .landmarks = pd_gb_landmarks_gold_silver, .landmarkCount = &pd_gb_landmarks_gold_silver_count,
};

#define GEN2_FLY_BANK 0x03 /* FlyFunction.FlyScript */
#define GEN2_PARTY_MON_SIZE 0x30
#define GEN2_EGG 0xFD
#define GEN2_KANTO_FLYPOINT 12 /* KANTO_FLYPOINT */
#define GEN2_SPAWN_INDIGO 13  /* SPAWN_INDIGO */
#define GS_FLYPOINTS 0x91BCC  /* 24:5BCC Flypoints */
#define GS_SIGNATURES(flyOffset) { \
    {0x97A61, "fa83d1a7c82185d12a666ffa84d1cd"}, /* 25:7A61 RunMemScript */ \
    {0x100145, "470f1c00499084"},                  /* 40:4145 PCScript */ \
    {flyOffset, "7b0e000a310f3400"},               /* FlyFunction.FlyScript */ \
    {0x967F4, "2179d17ea7c835c837c9"},            /* 25:67F4 CheckWildEncounterCooldown */ \
    {GS_FLYPOINTS, "010e030f"}                    /* Flypoints */ \
}

/* ---- the carts (GbField.kt's GB_FIELD_* and Crystal) ---- */
static const struct gb_field GB_FIELDS[] = {
    {"Yellow", NULL, 0x0248, 0x3E84, 0x66F4, 0xCFC4, 0xD72F, 0xD056, 0xD355, 0xD366, 0xD70A, 0xD719, 0xD731, 0xD42F,
     0xC1F2, 0xD162, 0xD172, 0xD35D, 0xD886, 0xD8A3, 0x4B95, 0x18, 0x03,
     {{0x245, "cd641ecd2a34cd6f1ecde10ffac4cfa7c2c303cd"},
      {0x3E84, "f0b8f578e0b8ea0020cd983e"},
      {0x3F3A, "e08c21673fcd543f2111cfcb"},
      {0x626EE, "fa09c1fe04c0cd293c3e01ea0ccf3e21c33a3ff9"},
      {0x710B4, "7eea19d72131d7cbde23cbfe"},
      {0x710FB, "213dcd36ff23fa0ad75ffa0bd75701"},
      {0xCB62, "21954bfa5dd34f060009092a666f2aea86d8"},
      {0x1510, "e5212fd4cbfe21f2c136ffe1c9"}}},
    {"Yellow DE", NULL, 0x0248, 0x3E89, 0x66F4, 0xCFC9, 0xD734, 0xD05B, 0xD35A, 0xD36B, 0xD70F, 0xD71E, 0xD736, 0xD434,
     0xC1F2, 0xD167, 0xD177, 0xD362, 0xD88B, 0xD8A8, 0x4B95, 0x18, 0x03,
     {{0x245, "cd691ecd2f34cd741ecde10ffac9cfa7c2c303cd"},
      {0x3E89, "f0b8f578e0b8ea0020cd9d3e"},
      {0x3F3F, "e08c216c3fcd593f2116cfcb"},
      {0x626EE, "fa09c1fe04c0cd2e3c3e01ea11cf3e21c33f3ff9"},
      {0x710B2, "7eea1ed72136d7cbde23cbfe"},
      {0x710F9, "213dcd36ff23fa0fd75ffa10d75701"},
      {0xCB62, "21954bfa62d34f060009092a666f2aea8bd8"},
      {0x1510, "e52134d4cbfe21f2c136ffe1c9"}}},
    {"Yellow FR", NULL, 0x0248, 0x3E87, 0x66F4, 0xCFC9, 0xD734, 0xD05B, 0xD35A, 0xD36B, 0xD70F, 0xD71E, 0xD736, 0xD434,
     0xC1F2, 0xD167, 0xD177, 0xD362, 0xD88B, 0xD8A8, 0x4B95, 0x18, 0x03,
     {{0x245, "cd601ecd2d34cd6b1ecde10ffac9cfa7c2c303cd"},
      {0x3E87, "f0b8f578e0b8ea0020cd9b3e"},
      {0x3F3D, "e08c216a3fcd573f2116cfcb"},
      {0x626EE, "fa09c1fe04c0cd2c3c3e01ea11cf3e21c33d3ff9"},
      {0x710B7, "7eea1ed72136d7cbde23cbfe"},
      {0x710FE, "213dcd36ff23fa0fd75ffa10d75701"},
      {0xCB62, "21954bfa62d34f060009092a666f2aea8bd8"},
      {0x150D, "e52134d4cbfe21f2c136ffe1c9"}}},
    {"Yellow IT", NULL, 0x0248, 0x3E82, 0x66F4, 0xCFC9, 0xD734, 0xD05B, 0xD35A, 0xD36B, 0xD70F, 0xD71E, 0xD736, 0xD434,
     0xC1F2, 0xD167, 0xD177, 0xD362, 0xD88B, 0xD8A8, 0x4B95, 0x18, 0x03,
     {{0x245, "cd641ecd2834cd6f1ecde10ffac9cfa7c2c303cd"},
      {0x3E82, "f0b8f578e0b8ea0020cd963e"},
      {0x3F38, "e08c21653fcd523f2116cfcb"},
      {0x626EE, "fa09c1fe04c0cd273c3e01ea11cf3e21c3383ff9"},
      {0x710B5, "7eea1ed72136d7cbde23cbfe"},
      {0x710FC, "213dcd36ff23fa0fd75ffa10d75701"},
      {0xCB62, "21954bfa62d34f060009092a666f2aea8bd8"},
      {0x1510, "e52134d4cbfe21f2c136ffe1c9"}}},
    {"Yellow ES", NULL, 0x0248, 0x3E89, 0x66F4, 0xCFC9, 0xD734, 0xD05B, 0xD35A, 0xD36B, 0xD70F, 0xD71E, 0xD736, 0xD434,
     0xC1F2, 0xD167, 0xD177, 0xD362, 0xD88B, 0xD8A8, 0x4B95, 0x18, 0x03,
     {{0x245, "cd631ecd2f34cd6e1ecde10ffac9cfa7c2c303cd"},
      {0x3E89, "f0b8f578e0b8ea0020cd9d3e"},
      {0x3F3F, "e08c216c3fcd593f2116cfcb"},
      {0x626EE, "fa09c1fe04c0cd2e3c3e01ea11cf3e21c33f3ff9"},
      {0x710B8, "7eea1ed72136d7cbde23cbfe"},
      {0x710FF, "213dcd36ff23fa0fd75ffa10d75701"},
      {0xCB62, "21954bfa62d34f060009092a666f2aea8bd8"},
      {0x1510, "e52134d4cbfe21f2c136ffe1c9"}}},
    {"Red / Blue", NULL, 0x0405, 0x35D6, 0x651C, 0xCFC5, 0xD730, 0xD057, 0xD356, 0xD367, 0xD70B, 0xD71A, 0xD732, -1, -1,
     0xD163, 0xD173, 0xD35E, 0xD887, 0xD8A4, 0x4EEB, 0x18, 0x03,
     {{0x402, "cdaf20cdba20fa36d7cb77c49e03fac5cfa7c2b5"},
      {0x35D6, "f0b8f578e0b8ea002001e435"},
      {0x3EF5, "e08c21223fcd0f3f2111cfcb"},
      {0x62516, "fa09c1fe04c0cd3c3c3e01ea0ccf3e1fc3f53ef9"},
      {0x7102B, "7eea1ad72132d7cbde23cbfe"},
      {0x71070, "213dcd36ff23fa0bd75ffa0cd75701"},
      {0xCEB8, "21eb4efa5ed34f060009092a666f2aea87d8"}}},
    {"PureRGB", NULL, 0x03D7, 0x3297, 0x46B5, 0xCFC5, WRAMX(1, 0xD738), WRAMX(1, 0xD057), WRAMX(1, 0xD35E),
     WRAMX(1, 0xD36F), WRAMX(1, 0xD713), WRAMX(1, 0xD722), WRAMX(1, 0xD73A), -1, -1, WRAMX(1, 0xD16B), WRAMX(1, 0xD17B),
     WRAMX(1, 0xD366), WRAMX(1, 0xD88F), WRAMX(1, 0xD8AC), 0x484A, 0x33, 0x2C,
     {{0x3D6, "d721bd680635c7cdb01efa3ed7cb7728"},
      {0x3297, "f0b8f578cda332cda932c178"},
      {0xCC6AF, "fa09c1fe04c0cd9b363e05c37129"},
      {0x70AE8, "7eea22d7213ad7cbde23cbfe"},
      {0x70B2D, "213dcd3eff22fa13d75ffa14d757"},
      {0xB076A, "214a484f060009092a666f2aea8fd8"}}},
    {"Crystal", &CRYSTAL_FIELD, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0,
     {{0x25 * 0x4000 + (0x7C30 - 0x4000), "fa5cd4a7c8215ed42a666ffa5dd4cd1f"}, // RunMemScript
      {0x2F * 0x4000 + (0x41A9 - 0x4000), "470f1c00499185"},                   // PCScript
      {0x03 * 0x4000 + (0x4AA3 - 0x4000), "7c0e0016300f3500"},                 // FlyScript
      {0x25 * 0x4000 + (0x68C7 - 0x4000), "2152d47ea7c835c837c9"},             // CheckWildEncounterCooldown
      {0x24 * 0x4000 + (0x5C5E - 0x4000), "010e030f"}},
     0x24 * 0x4000 + (0x5C5E - 0x4000), 0x4AA3},                        // Flypoints: NEW BARK, CHERRYGROVE
    /* German Crystal (Kristall, GbField.CrystalDe): Crystal's RAM and scripts, its Flypoints table 0x1E later. */
    {"Crystal DE", &CRYSTAL_FIELD, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0,
     {{0x25 * 0x4000 + (0x7C31 - 0x4000), "fa5cd4a7c8215ed42a666ffa5dd4cd09"}, // RunMemScript
      {0x2F * 0x4000 + (0x41A9 - 0x4000), "470f1c00499185"},                   // PCScript
      {0x03 * 0x4000 + (0x4AA3 - 0x4000), "7c0e0000300f3500"},                 // FlyScript
      {0x25 * 0x4000 + (0x68C7 - 0x4000), "2152d47ea7c835c837c9"},             // CheckWildEncounterCooldown
      {0x24 * 0x4000 + (0x5C7C - 0x4000), "010e030f"}},                        // Flypoints: NEUBORKIA, ROSALIA CITY
     0x24 * 0x4000 + (0x5C7C - 0x4000), 0x4AA3},
    {.name = "Gold", .gen2 = &GOLD_SILVER_FIELD, .sigs = GS_SIGNATURES(0xCAC2),
     .flypoints = GS_FLYPOINTS, .flyScript = 0x4AC2,  // 03:4AC2 FlyFunction.FlyScript
     .sha1 = "d8b8a3600a465308c9953dfa04f0081c05bdcb94"},
    {.name = "Silver", .gen2 = &GOLD_SILVER_FIELD, .sigs = GS_SIGNATURES(0xCAC0),
     .flypoints = GS_FLYPOINTS, .flyScript = 0x4AC0,  // 03:4AC0 FlyFunction.FlyScript
     .sha1 = "49b163f7e57702bc939d642a18f591de55d92dae"},
};

#define G1_JOY_IGNORE 0xCD6B /* the same in every Gen 1 cart */
#define G1_PARTY_MON_SIZE 44
#define G1_NUM_CITY_MAPS 11

/* ---- memory ---- */
static bool rd(struct mCore *c, uint32_t a, uint8_t *out, size_t n) {
  if (a >= 0x10000) {
    unsigned bank = a >> 16, addr = a & 0xFFFF;
    struct GB *gb = c->board;
    if (bank > 7 || addr < 0xD000 || addr >= 0xE000 || n > 0xE000u - addr || !gb->memory.wram)
      return false;
    memcpy(out, gb->memory.wram + bank * 0x1000 + addr - 0xD000, n);
    return true;
  }
  for (size_t i = 0; i < n; i++)
    out[i] = (uint8_t)c->busRead8(c, a + (uint32_t)i);
  return true;
}
static int u8(struct mCore *c, uint32_t a) {
  uint8_t v = 0;
  return rd(c, a, &v, 1) ? v : 0;
}
static void put(struct mCore *c, uint32_t a, uint8_t v) { pk_gb_write(c, a, &v, 1); }
static const uint8_t *rom_at(const uint8_t *rom, size_t len, uint32_t off, size_t n) {
  return rom && off <= len && n <= len - off ? rom + off : NULL;
}

/* ---- finding the cart's config ---- */
static int hexval(char ch) { return ch <= '9' ? ch - '0' : (ch | 32) - 'a' + 10; }
static bool code_matches(const struct gb_field *f, const uint8_t *rom, size_t len) {
  int n = 0;
  for (int i = 0; i < 8 && f->sigs[i].hex; i++, n++) {
    size_t bytes = strlen(f->sigs[i].hex) / 2;
    const uint8_t *p = rom_at(rom, len, f->sigs[i].off, bytes);
    if (!p)
      return false;
    for (size_t k = 0; k < bytes; k++)
      if (p[k] != (hexval(f->sigs[i].hex[2 * k]) << 4 | hexval(f->sigs[i].hex[2 * k + 1])))
        return false;
  }
  return n > 0;
}
const struct gb_field *gb_field_find(const uint8_t *rom, size_t len, const char *sha1) {
  for (size_t i = 0; i < sizeof GB_FIELDS / sizeof *GB_FIELDS; i++) {
    const struct gb_field *f = &GB_FIELDS[i];
    if ((!f->sha1 || (sha1 && !strcmp(f->sha1, sha1))) && code_matches(f, rom, len))
      return f;
  }
  return NULL;
}
const char *gb_field_name(const struct gb_field *f) { return f ? f->name : "none"; }

/* ---- Gen 1 ---- */
// wFontLoaded (right before wWalkCounter in every cart) bit 0: a text box is up.
static bool g1_free(struct mCore *c, const struct gb_field *f) {
  return u8(c, f->walkCounter) == 0 && (u8(c, f->walkCounter - 1) & 1) == 0 && u8(c, G1_JOY_IGNORE) == 0 &&
         (u8(c, f->flags5) & 0xA0) == 0 && u8(c, f->inBattle) == 0 && (u8(c, f->flags6) & 0x1C) == 0;
}
static int g1_flyer(struct mCore *c, const struct gb_field *f) {
  int n = u8(c, f->partyCount);
  if (n > 6)
    n = 6;
  for (int i = 0; i < n; i++) {
    uint8_t m[4];
    if (rd(c, f->partyMoves + (uint32_t)(i * G1_PARTY_MON_SIZE), m, 4))
      for (int k = 0; k < 4; k++)
        if (m[k] == FLY_MOVE_ID)
          return i;
  }
  return -1;
}
static uint8_t g1_pika[2];
static bool g1_pikaSaved;

/* ---- Gen 2 ---- */
static bool g2_free(struct mCore *c, const struct gen2_field *g) {
  return u8(c, g->scriptRunning) == 0 && u8(c, g->mapEventStatus) == 0 && u8(c, g->battleMode) == 0 &&
         u8(c, g->queue) == 0 && (!g->mapStatus || u8(c, g->mapStatus) == 2); // MAPSTATUS_HANDLE
}
static void g2_queue(struct mCore *c, const struct gen2_field *g, uint8_t bank, uint16_t addr) {
  uint8_t q[3] = {bank, (uint8_t)(addr & 0xFF), (uint8_t)(addr >> 8)};
  pk_gb_write(c, g->queue + 1, q, 3);
  put(c, g->queue, 1);
}
static int g2_flyer(struct mCore *c, const struct gen2_field *g) {
  int n = u8(c, g->partyCount);
  if (n > 6)
    n = 6;
  uint8_t species[6] = {0};
  rd(c, g->partyCount + 1, species, 6);
  for (int i = 0; i < n; i++) {
    uint8_t m[4];
    if (species[i] == GEN2_EGG || !rd(c, g->partyMoves + (uint32_t)(i * GEN2_PARTY_MON_SIZE), m, 4))
      continue;
    for (int k = 0; k < 4; k++)
      if (m[k] == FLY_MOVE_ID)
        return i;
  }
  return -1;
}
static bool g2_visited(struct mCore *c, const struct gen2_field *g, int spawn) {
  return (u8(c, g->visitedSpawns + (uint32_t)(spawn / 8)) >> (spawn % 8)) & 1;
}
static int g2_landmark_of(const struct gen2_field *g, int group, int num) {
  int key = group << 8 | num;
  for (int i = 0; i < *g->landmarkCount; i++)
    if (g->landmarks[i][0] == key)
      return g->landmarks[i][1];
  return -1;
}
/* gen2Landmark: a SPECIAL (0) landmark is the backup map's, as the game's own town map does. */
static int g2_landmark(struct mCore *c, const struct gen2_field *g) {
  uint8_t m[2], b[2];
  if (!rd(c, g->mapGroup, m, 2) || !rd(c, g->backupMapGroup, b, 2))
    return 0;
  int lm = g2_landmark_of(g, m[0], m[1]);
  if (lm < 0)
    return 0;
  if (lm == 0) {
    lm = g2_landmark_of(g, b[0], b[1]);
    return lm < 0 ? 0 : lm;
  }
  return lm;
}
/* The Fly map's points as (landmark, spawn), the ROM's own table; FlyMap shows Kanto's from a Kanto landmark once
 * Indigo Plateau is visited, else Johto's. Returns how many, into [lm] / [sp]. */
static int g2_shown_points(const struct gb_field *f, struct mCore *c, const uint8_t *rom, size_t len, int *lm, int *sp) {
  const uint8_t *raw = rom_at(rom, len, f->flypoints, 64);
  if (!raw)
    return 0;
  int all = 0;
  while (all < 32 && raw[2 * all] != 0xFF)
    all++;
  bool kanto = g2_landmark(c, f->gen2) >= f->gen2->kantoLandmark && g2_visited(c, f->gen2, GEN2_SPAWN_INDIGO);
  int from = kanto ? GEN2_KANTO_FLYPOINT : 0, to = kanto ? all : (all < GEN2_KANTO_FLYPOINT ? all : GEN2_KANTO_FLYPOINT), n = 0;
  for (int i = from; i < to; i++, n++) {
    lm[n] = raw[2 * i];
    sp[n] = raw[2 * i + 1];
  }
  return n;
}

/* ---- the actions ---- */
enum item_result gb_field_pc(struct mCore *c, const struct gb_field *f, bool busy) {
  if (!f)
    return ITEM_FAILED;
  if (f->gen2) {
    const struct gen2_field *g = f->gen2;
    if (busy || !g2_free(c, g))
      return u8(c, g->battleMode) ? ITEM_IN_BATTLE : ITEM_NOT_NOW;
    g2_queue(c, g, g->pcBank, g->pcScript);
    return ITEM_USED;
  }
  if (u8(c, f->inBattle))
    return ITEM_IN_BATTLE;
  if (busy || !g1_free(c, f))
    return ITEM_NOT_NOW;
  return pk_gb_call_at(c, f->loopAfterWait, f->bankswitch, 0, f->pcBank, f->pcRoutine, 2) ? ITEM_USED : ITEM_NOT_NOW;
}

/* The Moves table: Pound's record (effect 0, power 40, accuracy FF, 35 PP), then the next move's. Gen 1 keeps it at
 * 0E:4000, six bytes a move with the move's own id first; Gen 2 somewhere in bank 10, seven bytes. 0 = not there. */
static uint32_t moves_table(const struct gb_field *f, const uint8_t *rom, size_t len) {
  static const uint8_t G1[] = {1, 0, 0x28, 0, 0xFF, 0x23, 2, 0, 0x32, 0, 0xFF, 0x19};
  static const uint8_t G2[] = {1, 0, 0x28, 0, 0xFF, 0x23, 0, 2, 0, 0x32};
  if (!f)
    return 0;
  if (!f->gen2) {
    const uint8_t *at = rom_at(rom, len, 0x38000, sizeof G1);
    return at && !memcmp(at, G1, sizeof G1) ? 0x38000 : 0;
  }
  const uint8_t *bank = rom_at(rom, len, 0x40000, 0x4000);
  for (uint32_t i = 0; bank && i + 255 * 7 <= 0x4000; i++)
    if (!memcmp(bank + i, G2, sizeof G2))
      return 0x40000 + i;
  return 0;
}
bool gb_field_heals(const struct gb_field *f, const uint8_t *rom, size_t len) { return moves_table(f, rom, len) != 0; }
enum item_result gb_field_heal(struct mCore *c, const struct gb_field *f, const uint8_t *rom, size_t len, bool busy) {
  const uint32_t table = moves_table(f, rom, len);
  if (!table)
    return ITEM_FAILED;
  const bool two = f->gen2 != NULL;
  if (u8(c, two ? f->gen2->battleMode : f->inBattle))
    return ITEM_IN_BATTLE;
  if (busy || !(two ? g2_free(c, f->gen2) : g1_free(c, f)))
    return ITEM_NOT_NOW;
  enum { MON = GEN2_PARTY_MON_SIZE }; /* Gen 1's 44 bytes fit */
  const int size = two ? GEN2_PARTY_MON_SIZE : G1_PARTY_MON_SIZE, stride = two ? 7 : 6;
  const int hp = two ? 0x22 : 0x01, max = two ? 0x24 : 0x22, status = two ? 0x20 : 0x04, moves = two ? 0x02 : 0x08,
            pp = two ? 0x17 : 0x1D;
  const uint32_t countAt = two ? f->gen2->partyCount : f->partyCount;
  const uint32_t mons = (two ? f->gen2->partyMoves : f->partyMoves) - (uint32_t)moves;
  uint8_t species[6] = {0}, before[6][MON], after[6][MON];
  const int n = u8(c, countAt);
  if (n < 1 || n > 6 || !rd(c, countAt + 1, species, 6))
    return ITEM_FAILED;
  for (int i = 0; i < n; i++) { /* every record worked out before any is written */
    uint8_t *m = after[i];
    if (!rd(c, mons + (uint32_t)(i * size), m, (size_t)size) || (!m[max] && !m[max + 1]))
      return ITEM_FAILED;
    memcpy(before[i], m, (size_t)size);
    if (two && species[i] == GEN2_EGG)
      continue;
    memcpy(m + hp, m + max, 2);
    m[status] = 0;
    for (int k = 0; k < 4; k++) {
      const int move = m[moves + k];
      const uint8_t *base = move ? rom_at(rom, len, table + (uint32_t)((move - 1) * stride + 5), 1) : NULL;
      if (!move)
        continue;
      if (!base || *base < 1 || *base > 40)
        return ITEM_FAILED;
      const int up = *base / 5 > 7 ? 7 : *base / 5; /* a PP Up's fifth, never more than 7 */
      m[pp + k] = (uint8_t)((m[pp + k] & 0xC0) | ((*base + (m[pp + k] >> 6) * up) & 0x3F));
    }
  }
  for (int i = 0; i < n; i++) {
    uint8_t now[MON];
    pk_gb_write(c, mons + (uint32_t)(i * size), after[i], size);
    if (!rd(c, mons + (uint32_t)(i * size), now, (size_t)size) || memcmp(now, after[i], (size_t)size)) {
      for (int j = 0; j <= i; j++)
        pk_gb_write(c, mons + (uint32_t)(j * size), before[j], size);
      return ITEM_FAILED;
    }
  }
  /* Yellow's follower stays away while its own starter is fainted: back behind the player (wPikachuSpawnState 3). */
  if (!two && f->pikachuFlags >= 0) {
    uint8_t id[2], me[5], ot[5];
    rd(c, f->curMap - 5, id, 2);          /* wPlayerID */
    rd(c, f->partyCount - 0xB, me, 5);    /* wPlayerName */
    for (int i = 0; i < n; i++)
      if (before[i][0] == 0x54 && !before[i][hp] && !before[i][hp + 1] && !memcmp(before[i] + 12, id, 2) &&
          rd(c, mons + (uint32_t)(6 * size + i * 11), ot, 5) && !memcmp(ot, me, 5))
        put(c, (uint32_t)f->pikachuFlags + 1, 3);
  }
  return ITEM_USED;
}

void gb_field_fly_targets(struct mCore *c, const struct gb_field *f, const uint8_t *rom, size_t len, bool busy,
                          struct fly_targets *out) {
  memset(out, 0, sizeof *out);
  out->flyerSlot = -1;
  if (!f) {
    out->result = FLY_FAILED;
    return;
  }
  if (f->gen2) {
    const struct gen2_field *g = f->gen2;
    if (u8(c, g->battleMode)) {
      out->result = FLY_IN_BATTLE;
      return;
    }
    if (busy || !g2_free(c, g)) {
      out->result = FLY_NOT_NOW;
      return;
    }
    if (!(u8(c, g->badges) & 0x20)) {
      out->result = FLY_NO_BADGE;
      return;
    }
    int env = u8(c, g->environment);
    if (env < 1 || env > 2) {
      out->result = FLY_CANT_FLY_HERE;
      return;
    }
    if ((out->flyerSlot = g2_flyer(c, g)) < 0) {
      out->result = FLY_NO_FLYER;
      return;
    }
    int lm[32], sp[32], n = g2_shown_points(f, c, rom, len, lm, sp);
    for (int i = 0; i < n && out->count < FLY_MAX_TOWNS; i++)
      if (g2_visited(c, g, sp[i]))
        out->towns[out->count++] = lm[i];
    out->result = FLY_OK;
    return;
  }
  if (u8(c, f->inBattle)) {
    out->result = FLY_IN_BATTLE;
    return;
  }
  if (busy || !g1_free(c, f)) {
    out->result = FLY_NOT_NOW;
    return;
  }
  if (!(u8(c, f->badges) & 0x04)) {
    out->result = FLY_NO_BADGE;
    return;
  }
  int ts = u8(c, f->tileset);
  if (ts != 0 && ts != 23) {
    out->result = FLY_CANT_FLY_HERE;
    return;
  }
  if ((out->flyerSlot = g1_flyer(c, f)) < 0) {
    out->result = FLY_NO_FLYER;
    return;
  }
  uint8_t v[2] = {0};
  rd(c, f->townsVisited, v, 2);
  int bits = v[0] | v[1] << 8;
  // BuildFlyLocationsList's order: the town map ids, visited ones only.
  for (int i = 0; i < G1_NUM_CITY_MAPS; i++)
    if ((bits >> i) & 1)
      out->towns[out->count++] = i;
  out->result = FLY_OK;
}

enum fly_result gb_field_fly(struct mCore *c, const struct gb_field *f, const uint8_t *rom, size_t len, int mapsec,
                             bool busy) {
  struct fly_targets now;
  gb_field_fly_targets(c, f, rom, len, busy, &now);
  if (now.result != FLY_OK)
    return now.result;
  if (f->gen2) {
    const struct gen2_field *g = f->gen2;
    int lm[32], sp[32], n = g2_shown_points(f, c, rom, len, lm, sp), spawn = -1;
    for (int i = 0; i < n && spawn < 0; i++)
      if (lm[i] == mapsec && g2_visited(c, g, sp[i]))
        spawn = sp[i];
    if (spawn < 0)
      return FLY_FAILED;
    put(c, g->defaultSpawn, (uint8_t)spawn);
    g2_queue(c, g, GEN2_FLY_BANK, f->flyScript);
    return FLY_OK;
  }
  bool listed = false;
  for (int i = 0; i < now.count; i++)
    listed |= now.towns[i] == mapsec;
  if (!listed)
    return FLY_FAILED;
  put(c, f->destination, (uint8_t)mapsec);
  g1_pikaSaved = false;
  if (f->pikachuFlags >= 0) {
    g1_pika[0] = (uint8_t)u8(c, (uint32_t)f->pikachuFlags);
    g1_pika[1] = (uint8_t)u8(c, (uint32_t)f->pikachuImage);
    g1_pikaSaved = true;
    put(c, (uint32_t)f->pikachuFlags, g1_pika[0] | 0x80);
    put(c, (uint32_t)f->pikachuImage, 0xFF);
  }
  uint32_t flags7 = f->flags6 + 1;
  put(c, flags7, (uint8_t)(u8(c, flags7) | 0x80));
  put(c, f->flags6, (uint8_t)(u8(c, f->flags6) | 0x08));
  return FLY_OK;
}

bool gb_field_taken(struct mCore *c, const struct gb_field *f) {
  if (!f)
    return true;
  if (f->gen2) {
    const struct gen2_field *g = f->gen2;
    if (u8(c, g->queue) == 0)
      return true;
    put(c, g->queue, 0);
    return false;
  }
  int f6 = u8(c, f->flags6);
  // HandleFlyWarpOrDungeonWarp sets bit 2 on its way; bit 3 still alone = the loop never came by. (A PC call is
  // synchronous: nothing to withdraw.)
  if (!(f6 & 0x08) || (f6 & 0x04))
    return true;
  uint32_t flags7 = f->flags6 + 1;
  put(c, f->flags6, (uint8_t)(f6 & ~0x08));
  put(c, flags7, (uint8_t)(u8(c, flags7) & ~0x80));
  if (f->pikachuFlags >= 0 && g1_pikaSaved) {
    put(c, (uint32_t)f->pikachuFlags, g1_pika[0]);
    put(c, (uint32_t)f->pikachuImage, g1_pika[1]);
  }
  return false;
}

void gb_field_hold_wild(struct mCore *c, const struct gb_field *f) {
  if (!f)
    return;
  if (f->gen2) {
    const struct gen2_field *g = f->gen2;
    // A step meets nothing while the cooldown is still 2 or more when it's counted down.
    if (u8(c, g->cooldown) < 3)
      put(c, g->cooldown, 5);
    return;
  }
  // wGrassRate shares its bytes with a link battle's enemy name: only out of battle.
  if (u8(c, f->inBattle))
    return;
  if (u8(c, f->grassRate))
    put(c, f->grassRate, 0);
  if (u8(c, f->waterRate))
    put(c, f->waterRate, 0);
}

bool gb_field_release_wild(struct mCore *c, const struct gb_field *f, const uint8_t *rom, size_t len) {
  if (!f || f->gen2)
    return true;
  if (u8(c, f->inBattle) || !g1_free(c, f))
    return false;
  if (u8(c, f->grassRate) || u8(c, f->waterRate))
    return true;
  int map = u8(c, f->curMap);
  const uint8_t *p = rom_at(rom, len, (uint32_t)f->wildBank * 0x4000 + (f->wildDataPointers - 0x4000) + 2 * map, 2);
  if (!p)
    return false;
  int ptr = p[0] | p[1] << 8;
  if (ptr < 0x4000 || ptr > 0x7FFF)
    return true;
  const uint8_t *d = rom_at(rom, len, (uint32_t)f->wildBank * 0x4000 + (uint32_t)(ptr - 0x4000), 22);
  if (!d)
    return false;
  int grass = d[0], water = d[grass ? 21 : 1];
  if (grass)
    put(c, f->grassRate, (uint8_t)grass);
  if (water)
    put(c, f->waterRate, (uint8_t)water);
  return true;
}
