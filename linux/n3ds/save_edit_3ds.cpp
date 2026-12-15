// GPL-3.0. SAVE EDITOR's 3DS part (save_edit.h): X / Y and Omega Ruby / Alpha Sapphire's one save file, "main" in the
// cart's save folder. The file is a row of blocks (each starting on a 0x200 boundary) and a table 0x1F0 bytes from its
// end: the magic "BEEF", then each block's length, number and CRC-16 (gen6.cpp's DS kind, start 0xFFFF, not
// inverted), checked on the players' own saves. The editor changes the bag (block 1), the block that keeps the money
// (11), the party (18) and the PC (the last but one), writes each changed block's CRC in the table again and leaves
// every other byte as it was. The Pokemon are gen6.cpp's PK6 records. Species, moves, items and abilities are the
// cart's own (load_tables, load_save_tables), in the save's language, so nothing is written that the game doesn't have.
#include "../save_edit.h"

#include "gen6.h"
#include "n3ds_cart.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {
using Bytes = std::vector<uint8_t>;

constexpr uint32_t BEEF = 0x42454546;
constexpr size_t TABLE_FROM_END = 0x1F0;
constexpr int BOXES = 31, BOX_SLOTS = 30, POCKETS = 5, P_KEY = 1, P_TMHM = 2;
constexpr int SPECIES_MAX = 721, SPECIES_SHEDINJA = 292;

// Where a game keeps things: the file's size, the blocks the editor changes (each found by where it starts and how
// long it is), the bag's pockets and the PC.
struct Layout6 {
  size_t size;
  size_t bag, bagLen, misc, miscLen, party, partyLen, pc;
  size_t pockets[POCKETS];
  int slots[POCKETS];
  const char* names[2];  // the two games' titles
};
constexpr size_t STATUS = 0x14000;  // MyStatus: the trainer's IDs, the save's language at +0x2D
const Layout6 XY = {0x65600, 0x400, 0xB88, 0x4200, 0x140, 0x14200, 0x61C, 0x22600,
                    {0, 0x640, 0x7C0, 0x968, 0xA68}, {400, 96, 106, 64, 72}, {"POKéMON X", "POKéMON Y"}};
const Layout6 ORAS = {0x76000, 0x400, 0xB90, 0x4200, 0x130, 0x14200, 0x61C, 0x33000,
                      {0, 0x640, 0x7C0, 0x970, 0xA70}, {400, 96, 108, 64, 72},
                      {"POKéMON OMEGA RUBY", "POKéMON ALPHA SAPPHIRE"}};
constexpr size_t PC_LEN = size_t(BOXES) * BOX_SLOTS * n3ds::PK6_STORED;
constexpr size_t MONEY = 0x8;  // in the misc block
constexpr size_t PARTY_COUNT = 0x618;  // a byte after the six records
const char* const POCKET_NAME[POCKETS] = {"ITEMS", "KEY ITEMS", "TMs & HMs", "MEDICINE", "BERRIES"};

uint16_t rd16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
uint32_t rd32(const uint8_t* p) { return rd16(p) | uint32_t(rd16(p + 2)) << 16; }
void wr16(uint8_t* p, unsigned v) { p[0] = uint8_t(v), p[1] = uint8_t(v >> 8); }
void wr32(uint8_t* p, uint32_t v) { wr16(p, v & 0xFFFF), wr16(p + 2, v >> 16); }
void say(char* err, size_t n, const char* why) {
  if (err && n) std::snprintf(err, n, "%s", why);
}
uint16_t crc16(const uint8_t* p, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= uint16_t(p[i] << 8);
    for (int b = 0; b < 8; b++) crc = uint16_t(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
  }
  return crc;
}

struct Block {
  size_t start, len, entry;  // entry: its row in the table (its CRC at +6)
};
// The file's blocks from its table; empty when the table doesn't read as one.
std::vector<Block> blocks_of(const uint8_t* s, size_t size) {
  std::vector<Block> out;
  if (size < 0x400 || rd32(s + size - TABLE_FROM_END) != BEEF) return out;
  size_t at = 0;
  for (size_t row = size - TABLE_FROM_END + 4; row + 8 <= size; row += 8) {
    const size_t len = rd32(s + row);
    if (!len) break;
    if (rd16(s + row + 4) != out.size() || at + len > size - 0x200) return {};
    out.push_back({at, len, row});
    at = (at + len + 0x1FF) & ~size_t(0x1FF);
  }
  return out;
}
bool blocks_check(const uint8_t* s, const std::vector<Block>& bl) {
  for (const Block& b : bl)
    if (rd16(s + b.entry + 6) != crc16(s + b.start, b.len)) return false;
  return !bl.empty();
}
bool has_block(const std::vector<Block>& bl, size_t start, size_t len) {
  return std::any_of(bl.begin(), bl.end(), [&](const Block& b) { return b.start == start && b.len == len; });
}

// UTF-16 to UTF-8 and back (the names the game shows: 12 letters at most).
std::string nick_text(const uint8_t* p) {
  std::string out;
  for (int i = 0; i < 12; i++) {
    const unsigned c = rd16(p + 2 * i);
    if (!c) break;
    if (c < 0x80) out += char(c);
    else if (c < 0x800) out += char(0xC0 | c >> 6), out += char(0x80 | (c & 63));
    else out += char(0xE0 | c >> 12), out += char(0x80 | (c >> 6 & 63)), out += char(0x80 | (c & 63));
  }
  return out;
}
// False for a letter the editor won't write (the Latin letters, digits and signs every Western font has, 12 at most).
bool encode_nick(const char* s, uint8_t out[0x1A]) {
  std::memset(out, 0, 0x1A);
  int n = 0;
  const unsigned char* u = reinterpret_cast<const unsigned char*>(s);
  while (*u) {
    unsigned c;
    if (*u < 0x80) c = *u++;
    else if ((*u & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80) c = (u[0] & 31u) << 6 | (u[1] & 63u), u += 2;
    else if ((*u & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80)
      c = (u[0] & 15u) << 12 | (u[1] & 63u) << 6 | (u[2] & 63u), u += 3;
    else return false;
    if (c < 0x20 || (c > 0x7E && c < 0xA0) || c > 0xFF || n >= 12) return false;
    wr16(out + 2 * n++, c);
  }
  return n > 0;
}

bool is_shiny(uint32_t pid, uint32_t ids) {
  return ((ids >> 16) ^ (ids & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < 16;
}
int nature_up(int n) { return n / 5 == n % 5 ? -1 : n / 5 + 1; }
int nature_down(int n) { return n / 5 == n % 5 ? -1 : n % 5 + 1; }
// The EXP a level starts at on each of the six growth rates (the personal record's +0x15), as the games work it out.
long exp_at(int rate, int level) {
  if (level <= 1) return 0;
  const long n = level, c = n * n * n;
  switch (rate) {
    case 1:  // erratic
      return n < 50 ? c * (100 - n) / 50 : n < 68 ? c * (150 - n) / 100 : n < 98 ? c * ((1911 - 10 * n) / 3) / 500
                                                                                  : c * (160 - n) / 100;
    case 2:  // fluctuating
      return n < 15 ? c * ((n + 1) / 3 + 24) / 50 : n < 36 ? c * (n + 14) / 50 : c * (n / 2 + 32) / 50;
    case 3: return 6 * c / 5 - 15 * n * n + 100 * n - 140;  // medium slow
    case 4: return 4 * c / 5;                                // fast
    case 5: return 5 * c / 4;                                // slow
    default: return c;                                       // medium fast
  }
}
int level_for(int rate, uint32_t exp) {
  int level = 1;
  while (level < 100 && uint32_t(exp_at(rate, level + 1)) <= exp) level++;
  return level;
}

struct G6 {
  const Layout6* lay = &XY;
  Bytes raw, cur;  // the file as read, and as edited
  std::vector<Block> blocks;
  n3ds::Gen6Tables names;
  n3ds::Gen6SaveTables tables;
  std::string title;
  std::vector<int> bagItems;  // what the bag holds (Items, Medicine, Berries): what a Pokemon may be given to hold
};
G6* G(save_edit* e) { return static_cast<G6*>(e->impl); }

const char* name_at(const std::vector<std::string>& v, int id) {
  return id > 0 && size_t(id) < v.size() && !v[size_t(id)].empty() ? v[size_t(id)].c_str() : nullptr;
}
const char* species_name(save_edit* e, int id) { return id <= SPECIES_MAX ? name_at(G(e)->names.species, id) : nullptr; }
int species_max(save_edit*) { return SPECIES_MAX; }
const char* move_name(save_edit* e, int id) {
  G6* g = G(e);
  return size_t(id) < g->tables.movePp.size() && g->tables.movePp[size_t(id)] ? name_at(g->names.moves, id) : nullptr;
}
int move_max(save_edit* e) { return int(std::min(G(e)->names.moves.size(), G(e)->tables.movePp.size())) - 1; }
const char* item_name(save_edit* e, int id) { return name_at(G(e)->names.items, id); }
int item_max(save_edit* e) { return int(G(e)->names.items.size()) - 1; }
bool holdable(save_edit* e, int id) {
  const auto& v = G(e)->bagItems;
  return item_name(e, id) && std::find(v.begin(), v.end(), id) != v.end();
}
// The record for SPECIES in FORM: forms with their own stats have records after the last species.
const uint8_t* base_of(G6* g, int species, int form = 0) {
  const auto& p = g->tables.personal;
  if (species < 1 || size_t(species) >= p.size() || p[size_t(species)].size() < 0x40) return nullptr;
  const uint8_t* b = p[size_t(species)].data();
  const size_t first = rd16(b + 0x1C);
  if (form > 0 && first && form < b[0x20]) {
    const size_t at = first + size_t(form) - 1;
    if (at < p.size() && p[at].size() >= 0x40) return p[at].data();
  }
  return b;
}
int growth(G6* g, int species) {
  const uint8_t* b = base_of(g, species);
  return b && b[0x15] < 6 ? b[0x15] : -1;
}
const char* ability_name(G6* g, int id) { return name_at(g->tables.abilities, id); }
bool abilities(save_edit* e, int species, const char** first, const char** second) {
  const uint8_t* b = base_of(G(e), species);
  if (!b) return false;
  *first = ability_name(G(e), b[0x18]);
  *second = b[0x19] && b[0x19] != b[0x18] ? ability_name(G(e), b[0x19]) : nullptr;
  return *first != nullptr;
}

uint8_t* record(G6* g, int box, int slot) {
  const Layout6& L = *g->lay;
  if (box == SE_PARTY)
    return slot >= 0 && slot < 6 && slot < g->cur[L.party + PARTY_COUNT]
               ? g->cur.data() + L.party + size_t(slot) * n3ds::PK6_PARTY
               : nullptr;
  if (box < 0 || box >= BOXES || slot < 0 || slot >= BOX_SLOTS) return nullptr;
  return g->cur.data() + L.pc + (size_t(box) * BOX_SLOTS + size_t(slot)) * n3ds::PK6_STORED;
}
// The record at BOX / SLOT decrypted into PLAIN: false when the slot is empty or doesn't read.
bool plain_at(G6* g, int box, int slot, uint8_t plain[n3ds::PK6_PARTY]) {
  const uint8_t* r = record(g, box, slot);
  if (!r) return false;
  uint8_t raw[n3ds::PK6_PARTY] = {};
  std::memcpy(raw, r, box == SE_PARTY ? n3ds::PK6_PARTY : n3ds::PK6_STORED);
  return std::any_of(raw, raw + n3ds::PK6_STORED, [](uint8_t b) { return b; }) && n3ds::pk6_decrypt(raw, plain) &&
         rd16(plain + 0x08);
}

bool get_mon(save_edit* e, int box, int slot, se_mon* out) {
  G6* g = G(e);
  uint8_t p[n3ds::PK6_PARTY];
  if (!plain_at(g, box, slot, p)) return false;
  const int species = rd16(p + 0x08);
  if (species < 1 || species > SPECIES_MAX) return false;
  *out = se_mon{};
  out->species = species;
  out->held = rd16(p + 0x0A);
  const uint32_t iv = rd32(p + 0x74), pid = rd32(p + 0x18);
  const int rate = growth(g, species);
  out->level = box == SE_PARTY ? p[0xEC] : rate >= 0 ? level_for(rate, rd32(p + 0x10)) : 0;
  for (int i = 0; i < 4; i++) out->moves[i] = rd16(p + 0x5A + 2 * i);
  for (int i = 0; i < 6; i++) out->evs[i] = p[0x1E + i], out->ivs[i] = int(iv >> (5 * i) & 31);
  out->egg = (iv >> 30) & 1;
  const uint8_t* b = base_of(g, species, p[0x1D] >> 3);
  out->ability = b && b[0x19] && b[0x19] != b[0x18] && p[0x14] == b[0x19] ? 1 : 0;
  out->nature = p[0x1C] < 25 ? p[0x1C] : 0;
  out->shiny = is_shiny(pid, rd32(p + 0x0C));
  std::snprintf(out->nick, sizeof out->nick, "%s", nick_text(p + 0x40).c_str());
  if (box == SE_PARTY) out->hp = rd16(p + 0xF0), out->maxHp = rd16(p + 0xF2);
  return true;
}

void write_record(G6* g, int box, int slot, const uint8_t* plain) {
  n3ds::pk6_encrypt(plain, record(g, box, slot), box == SE_PARTY);
}
void party_stats(const uint8_t* b, const se_mon* want, int species, int stats[6]) {
  for (int s = 0; s < 6; s++) {
    int v = (2 * b[s] + want->ivs[s] + want->evs[s] / 4) * want->level / 100;
    if (s == 0) stats[0] = species == SPECIES_SHEDINJA ? 1 : v + want->level + 10;
    else {
      v += 5;
      if (s == nature_up(want->nature)) v = v * 110 / 100;
      if (s == nature_down(want->nature)) v = v * 90 / 100;
      stats[s] = v;
    }
  }
}

bool set_mon(save_edit* e, int box, int slot, const se_mon* want, char* err, size_t n) {
  G6* g = G(e);
  se_mon now;
  uint8_t p[n3ds::PK6_PARTY];
  if (!get_mon(e, box, slot, &now) || !plain_at(g, box, slot, p))
    return say(err, n, "There's no Pokemon there to change"), false;
  if (now.egg) return say(err, n, "Eggs aren't changed: hatch it first"), false;
  if (!species_name(e, want->species)) return say(err, n, "That isn't a Pokemon this game has"), false;
  if (want->level < 1 || want->level > 100) return say(err, n, "Levels go from 1 to 100"), false;
  if (want->nature < 0 || want->nature > 24) return say(err, n, "That isn't a nature"), false;
  int evTotal = 0;
  for (int i = 0; i < 6; i++) {
    if (want->ivs[i] < 0 || want->ivs[i] > 31) return say(err, n, "IVs go from 0 to 31"), false;
    if (want->evs[i] < 0 || want->evs[i] > 252) return say(err, n, "An EV goes from 0 to 252"), false;
    evTotal += want->evs[i];
  }
  if (evTotal > 510) return say(err, n, "EVs add up to 510 at most"), false;
  int moveCount = 0;
  for (int i = 0; i < 4; i++) {
    const int mv = want->moves[i];
    if (!mv) continue;
    if (!move_name(e, mv)) return say(err, n, "That isn't a move this game has"), false;
    for (int k = 0; k < i; k++)
      if (want->moves[k] == mv) return say(err, n, "A Pokemon can't know one move twice"), false;
    moveCount++;
  }
  if (!moveCount) return say(err, n, "A Pokemon needs at least one move"), false;
  if (want->held && want->held != now.held && !holdable(e, want->held))
    return say(err, n, "A Pokemon can be given an item the bag holds"), false;
  const char *a1 = nullptr, *a2 = nullptr;
  if (!abilities(e, want->species, &a1, &a2)) return say(err, n, "This game's abilities couldn't be read"), false;
  if (want->ability && !a2 && want->ability != now.ability) return say(err, n, "This Pokemon has only one ability"), false;
  const int rate = growth(g, want->species);
  if (rate < 0) return say(err, n, "This game's growth tables couldn't be read"), false;

  const bool sameSpecies = want->species == now.species;
  const int form = sameSpecies ? p[0x1D] >> 3 : 0;  // a new species starts on its first form
  const uint8_t* b = base_of(g, want->species, form);
  if (!b) return say(err, n, "This game's tables couldn't be read"), false;

  uint8_t nick[0x1A];
  bool rename = false, nicknamed = (rd32(p + 0x74) >> 31) & 1;
  if (std::strcmp(want->nick, now.nick)) {
    if (!encode_nick(want->nick, nick)) return say(err, n, "That name has letters the game can't show (12 at most)"), false;
    rename = true;
    nicknamed = std::strcmp(want->nick, species_name(e, want->species)) != 0;
  } else if (!sameSpecies && !nicknamed) {
    rename = encode_nick(species_name(e, want->species), nick);  // as an evolution renames it
  }

  // The nature, the gender and the ability are bytes of their own: the personality changes only for shininess.
  uint32_t pid = rd32(p + 0x18);
  const uint32_t ids = rd32(p + 0x0C);
  if (want->shiny != is_shiny(pid, ids)) {
    const uint32_t lo = pid & 0xFFFF;
    const uint32_t hi = want->shiny ? ((ids >> 16) ^ (ids & 0xFFFF) ^ lo) & 0xFFFF : (pid >> 16) ^ 0x8000;
    pid = hi << 16 | lo;
  }
  wr32(p + 0x18, pid);
  wr16(p + 0x08, unsigned(want->species));
  wr16(p + 0x0A, unsigned(want->held));
  if (want->level != now.level || !sameSpecies || level_for(rate, rd32(p + 0x10)) != want->level)
    wr32(p + 0x10, uint32_t(exp_at(rate, want->level)));
  // The ability: kept (a hidden one too) unless the species or the pick changes.
  if (!sameSpecies || want->ability != now.ability) {
    p[0x14] = want->ability && b[0x19] ? b[0x19] : b[0x18];
    p[0x15] = want->ability && b[0x19] ? 2 : 1;
  }
  for (int i = 0; i < 6; i++) p[0x1E + i] = uint8_t(want->evs[i]);
  p[0x1C] = uint8_t(want->nature);
  for (int i = 0; i < 4; i++) {
    const int mv = want->moves[i];
    if (mv != rd16(p + 0x5A + 2 * i)) {
      wr16(p + 0x5A + 2 * i, unsigned(mv));
      p[0x62 + i] = mv ? g->tables.movePp[size_t(mv)] : 0;
      p[0x66 + i] = 0;
    }
  }
  uint32_t iv = rd32(p + 0x74) & (1u << 30);
  for (int i = 0; i < 6; i++) iv |= uint32_t(want->ivs[i]) << (5 * i);
  if (nicknamed) iv |= 1u << 31;
  wr32(p + 0x74, iv);
  if (!sameSpecies) {
    const int ratio = b[0x12];
    const int gender = ratio == 255 ? 4 : ratio == 254 || (ratio && (pid & 0xFF) < uint32_t(ratio)) ? 2 : 0;
    p[0x1D] = uint8_t((p[0x1D] & 1) | gender);
  }
  if (rename) std::memcpy(p + 0x40, nick, 0x1A);
  if (box == SE_PARTY) {
    int stats[6];
    party_stats(b, want, want->species, stats);
    const int oldMax = rd16(p + 0xF2), oldHp = rd16(p + 0xF0);
    p[0xEC] = uint8_t(want->level);
    for (int s = 0; s < 6; s++) wr16(p + 0xF2 + 2 * s, unsigned(stats[s]));
    int hp = oldMax ? int(long(oldHp) * stats[0] / oldMax) : stats[0];
    if (oldHp && !hp) hp = 1;
    wr16(p + 0xF0, unsigned(std::min(hp, stats[0])));
  }
  write_record(g, box, slot, p);
  e->dirty = true;
  return true;
}

int heal(save_edit* e) {
  G6* g = G(e);
  int healed = 0;
  for (int i = 0; i < 6; i++) {
    uint8_t p[n3ds::PK6_PARTY];
    if (!plain_at(g, SE_PARTY, i, p) || ((rd32(p + 0x74) >> 30) & 1)) continue;
    bool changed = rd32(p + 0xE8) || rd16(p + 0xF0) != rd16(p + 0xF2);
    for (int k = 0; k < 4; k++) {
      const int mv = rd16(p + 0x5A + 2 * k);
      if (mv < 1 || size_t(mv) >= g->tables.movePp.size()) continue;
      const int base = g->tables.movePp[size_t(mv)], full = base + base * p[0x66 + k] / 5;
      if (p[0x62 + k] != full) p[0x62 + k] = uint8_t(full), changed = true;
    }
    if (!changed) continue;
    wr32(p + 0xE8, 0);
    wr16(p + 0xF0, rd16(p + 0xF2));
    write_record(g, SE_PARTY, i, p);
    healed++;
  }
  if (healed) e->dirty = true;
  return healed;
}

const char* title(save_edit* e) { return G(e)->title.c_str(); }
long money(save_edit* e) { return long(rd32(G(e)->cur.data() + G(e)->lay->misc + MONEY)); }
long money_max(save_edit*) { return 9999999; }
bool set_money(save_edit* e, long v, char* err, size_t n) {
  if (v < 0 || v > 9999999) return say(err, n, "Money goes from 0 to 9999999"), false;
  wr32(G(e)->cur.data() + G(e)->lay->misc + MONEY, uint32_t(v));
  e->dirty = true;
  return true;
}
long coins(save_edit*) { return -1; }
bool set_coins(save_edit*, long, char* err, size_t n) { return say(err, n, "This game keeps no coins"), false; }
int pockets(save_edit*) { return POCKETS; }
const char* pocket_name(save_edit*, int p) { return p >= 0 && p < POCKETS ? POCKET_NAME[p] : ""; }
int pocket_slots(save_edit* e, int p) { return p >= 0 && p < POCKETS ? G(e)->lay->slots[p] : 0; }
uint8_t* pocket_base(G6* g, int p) { return g->cur.data() + g->lay->bag + g->lay->pockets[p]; }
bool pocket_item(save_edit* e, int p, int i, se_item* out) {
  if (p < 0 || p >= POCKETS || i < 0 || i >= pocket_slots(e, p)) return false;
  const uint8_t* s = pocket_base(G(e), p) + i * 4;
  out->id = rd16(s);
  out->count = out->id ? rd16(s + 2) : 0;
  return true;
}
const char* pocket_locked(save_edit*, int p) {
  return p == P_KEY ? "Key items are the story's: the editor leaves them be" : nullptr;
}
bool is_hm(int id) { return (id >= 420 && id <= 425) || id == 737; }
// TMs are never used up from X and Y on: the game keeps one of each.
int item_max_count(save_edit*, int p, int) { return p == P_TMHM ? 1 : 999; }
bool set_item(save_edit* e, int p, int i, int id, int count, char* err, size_t n) {
  if (p < 0 || p >= POCKETS || i < 0 || i >= pocket_slots(e, p)) return say(err, n, "There's no such bag slot"), false;
  if (pocket_locked(e, p)) return say(err, n, pocket_locked(e, p)), false;
  se_item old;
  pocket_item(e, p, i, &old);
  if (p == P_TMHM && is_hm(old.id)) return say(err, n, "HMs are the story's: the editor leaves them be"), false;
  uint8_t* base = pocket_base(G(e), p);
  const int slots = pocket_slots(e, p);
  if (!count || !id) {
    if (!old.id) return true;
    std::memmove(base + i * 4, base + (i + 1) * 4, size_t(slots - i - 1) * 4);
    wr32(base + (slots - 1) * 4, 0);
    e->dirty = true;
    return true;
  }
  if (!old.id || id != old.id)
    return say(err, n, "In 3DS games the editor changes how many you have, or takes an item out; it doesn't add new ones"),
           false;
  if (count < 1 || count > item_max_count(e, p, id)) {
    std::snprintf(err, n, "One stack holds 1 to %d", item_max_count(e, p, id));
    return false;
  }
  wr16(base + i * 4 + 2, unsigned(count));
  e->dirty = true;
  return true;
}
int boxes(save_edit*) { return BOXES; }
int box_slots(save_edit*) { return BOX_SLOTS; }

// The editor's blocks: the bag, the money's, the party and the PC.
std::vector<Block> edited(G6* g) {
  const Layout6& L = *g->lay;
  std::vector<Block> out;
  for (const Block& b : g->blocks)
    if ((b.start == L.bag && b.len == L.bagLen) || (b.start == L.misc && b.len == L.miscLen) ||
        (b.start == L.party && b.len == L.partyLen) || (b.start == L.pc && b.len == PC_LEN))
      out.push_back(b);
  return out;
}
// The file as read, with the changed blocks in and their CRCs written in the table again.
Bytes bytes_of(G6* g) {
  Bytes out = g->raw;
  for (const Block& b : edited(g)) {
    if (!std::memcmp(g->cur.data() + b.start, g->raw.data() + b.start, b.len)) continue;
    std::memcpy(out.data() + b.start, g->cur.data() + b.start, b.len);
    wr16(out.data() + b.entry + 6, crc16(out.data() + b.start, b.len));
  }
  return out;
}
bool verify(save_edit* e, const uint8_t* b, size_t size, char* err, size_t n) {
  G6* g = G(e);
  if (size != g->raw.size()) return say(err, n, "The save's size changed"), false;
  if (!blocks_check(b, blocks_of(b, size))) return say(err, n, "The game wouldn't load the changed save"), false;
  const Bytes want = bytes_of(g);
  if (std::memcmp(b, want.data(), size)) return say(err, n, "The save read back differently"), false;
  // Outside the edited blocks and their CRCs, every byte is as it was.
  std::vector<bool> may(size, false);
  for (const Block& bl : edited(g)) {
    std::fill(may.begin() + long(bl.start), may.begin() + long(bl.start + bl.len), true);
    may[bl.entry + 6] = may[bl.entry + 7] = true;
  }
  for (size_t i = 0; i < size; i++)
    if (!may[i] && b[i] != g->raw[i]) return say(err, n, "A byte outside the game's save blocks changed"), false;
  return true;
}
bool build(save_edit* e, uint8_t** out, size_t* size, char* err, size_t n) {
  const Bytes bytes = bytes_of(G(e));
  if (!verify(e, bytes.data(), bytes.size(), err, n)) return false;
  *out = static_cast<uint8_t*>(std::malloc(bytes.size()));
  if (!*out) return say(err, n, "Out of memory"), false;
  std::memcpy(*out, bytes.data(), bytes.size());
  *size = bytes.size();
  return true;
}
void free_edit(save_edit* e) {
  delete G(e);
  delete e;
}
bool base_six(save_edit* e, int species, int out[6]) {
  const uint8_t* b = base_of(G(e), species);
  if (!b) return false;
  for (int i = 0; i < 6; i++) out[i] = b[i];
  return true;
}

const se_ops G6_OPS = {
    title,        money,        money_max,   set_money,      coins,          set_coins,  pockets,
    pocket_name,  pocket_slots, pocket_item, pocket_locked,  set_item,       item_max_count, boxes,
    box_slots,    get_mon,      set_mon,     heal,           species_name,   species_max, move_name,
    move_max,     item_name,    item_max,    abilities,      build,          verify,     free_edit,
    nullptr /* item_pocket */,  nullptr /* learnable */,     base_six,
};
}  // namespace

// Opens SAVE (the "main" file's bytes) for the cart at CART, read from the cart itself; TABLES may be given (tests).
extern "C" struct save_edit* se_open_gen6_tables(const uint8_t* save, size_t saveSize, uint64_t titleId,
                                                 const void* names, const void* tables, char* err, size_t errSize) {
  const n3ds::Gen6Layout* layout = n3ds::gen6_layout(titleId);
  if (!layout || layout->family == n3ds::Gen6Layout::SM)
    return say(err, errSize, "The save editor covers X, Y, Omega Ruby and Alpha Sapphire among the 3DS games so far"),
           nullptr;
  auto g = std::make_unique<G6>();
  g->lay = layout->family == n3ds::Gen6Layout::ORAS ? &ORAS : &XY;
  const Layout6& L = *g->lay;
  if (saveSize != L.size) return say(err, errSize, "This save isn't the size this game's save is"), nullptr;
  g->blocks = blocks_of(save, saveSize);
  if (!blocks_check(save, g->blocks))
    return say(err, errSize, "The save doesn't check out, so the editor won't change it"), nullptr;
  if (!has_block(g->blocks, L.bag, L.bagLen) || !has_block(g->blocks, L.misc, L.miscLen) ||
      !has_block(g->blocks, L.party, L.partyLen) || !has_block(g->blocks, L.pc, PC_LEN) ||
      !has_block(g->blocks, STATUS, 0x170))
    return say(err, errSize, "This save's blocks aren't the ones the editor knows"), nullptr;
  if (save[L.party + PARTY_COUNT] < 1 || save[L.party + PARTY_COUNT] > 6)
    return say(err, errSize, "The save's party doesn't read right, so the editor won't change it"), nullptr;
  g->raw.assign(save, save + saveSize);
  g->cur = g->raw;
  g->names = *static_cast<const n3ds::Gen6Tables*>(names);
  g->tables = *static_cast<const n3ds::Gen6SaveTables*>(tables);
  // A whole personal table, the names and the first move's PP prove the tables are the cart's.
  if (g->tables.personal.size() <= SPECIES_MAX || g->names.species.size() <= SPECIES_MAX || g->tables.movePp.size() < 600 ||
      g->tables.movePp[1] != 35 || !base_of(g.get(), 1) || g->tables.abilities.size() < 180)
    return say(err, errSize, "This cart's tables aren't the ones the editor knows"), nullptr;
  for (int p = 0; p < POCKETS; p++)
    if (p == 0 || p == 3 || p == 4)
      for (int i = 0; i < L.slots[p]; i++) {
        const int id = rd16(save + L.bag + L.pockets[p] + 4 * i);
        if (id) g->bagItems.push_back(id);
      }
  const bool second = titleId == n3ds::POKEMON_Y_USA || titleId == n3ds::POKEMON_Y_LEGACY ||
                      titleId == n3ds::POKEMON_AS_USA || titleId == n3ds::POKEMON_SINKING_SAPPHIRE;
  g->title = L.names[second ? 1 : 0];
  auto* e = new save_edit{};
  e->ops = se_gen6_ops = &G6_OPS;
  e->impl = g.release();
  return e;
}

extern "C" struct save_edit* se_open_gen6(const uint8_t* save, size_t saveSize, const char* cart, char* err,
                                          size_t errSize) {
  const std::filesystem::path path(reinterpret_cast<const char8_t*>(cart));  // UTF-8
  const n3ds::Header header = n3ds::header_of(path);
  const n3ds::Gen6Layout* layout = header.cart ? n3ds::gen6_layout(header.titleId) : nullptr;
  if (!layout) return say(err, errSize, "This isn't a 3DS game the save editor knows"), nullptr;
  if (layout->family == n3ds::Gen6Layout::SM)
    return say(err, errSize, "The save editor covers X, Y, Omega Ruby and Alpha Sapphire among the 3DS games so far"),
           nullptr;
  if (saveSize < STATUS + 0x170) return say(err, errSize, "This save is too small to be this game's"), nullptr;
  const int language = save[STATUS + 0x2D];
  n3ds::Gen6Tables names;
  n3ds::Gen6SaveTables tables;
  if (!n3ds::load_tables(path, *layout, language, names) ||
      !n3ds::load_save_tables(path, *layout, language, tables))
    return say(err, errSize, "This cart's tables couldn't be read, so the editor won't change its save"), nullptr;
  return se_open_gen6_tables(save, saveSize, header.titleId, &names, &tables, err, errSize);
}
