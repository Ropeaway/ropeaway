// GPL-3.0. SAVE EDITOR's 3DS part (save_edit.h): X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon and Ultra Sun / Ultra
// Moon's one save file, "main" in the cart's save folder. The file is a row of blocks (each starting on a 0x200
// boundary) and a table 0x1F0 bytes from its end: the magic "BEEF", then each block's length, number and CRC-16 (X to
// Alpha Sapphire: gen6.cpp's DS kind, start 0xFFFF, not inverted; Sun on: the reflected kind, 0xA001, start and end
// inverted), checked on the players' own saves. The editor changes the bag, the block that keeps the money, the party
// and the PC, writes each changed block's CRC in the table again and leaves every other byte as it was. Sun on also
// sign the table (memecrypto.h) in their last block, whose CRC is taken with the signature cleared: the editor signs
// it again as the game does. The Pokemon are gen6.cpp's PK6 records (Sun's PK7 are the same). Species, moves, items
// and abilities are the cart's own (load_tables, load_save_tables), in the save's language, so nothing is written that
// the game doesn't have.
#include "../contest.h"
#include "../learn_tables.h"
#include "../save_edit.h"

#include "gen6.h"
#include "memecrypto.h"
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
constexpr int BOX_SLOTS = 30, MAX_POCKETS = 7, P_ITEMS = 0, P_KEY = 1, P_TMHM = 2, P_MEDICINE = 3, P_BERRIES = 4,
              P_Z = 5;
constexpr int SPECIES_SHEDINJA = 292;

// Where a game keeps things: the file's size, the blocks the editor changes (each found by where it starts and how
// long it is), the bag's pockets and the PC.
struct Layout6 {
  int gen;  // 6: X to Alpha Sapphire, 7: Sun on (u32 bag slots, the reflected CRC, the signature)
  size_t size;
  size_t bag, bagLen, misc, miscLen, money, party, partyLen, pc, status, statusLen, language;
  size_t boxLayout;  // Sun on: the PC's layout block, with the battle teams (0: none)
  int pocketCount;
  size_t pockets[MAX_POCKETS];
  int slots[MAX_POCKETS];
  int boxes, speciesMax;
  const char* names[2];  // the two games' titles
};
// PKHeX's maps of the games' saves (docs/CREDITS.md), checked on the players' own saves.
const Layout6 XY = {6, 0x65600, 0x400, 0xB88, 0x4200, 0x140, 0x8, 0x14200, 0x61C, 0x22600, 0x14000, 0x170, 0x2D, 0,
                    5, {0, 0x640, 0x7C0, 0x968, 0xA68}, {400, 96, 106, 64, 72}, 31, 721, {"POKéMON X", "POKéMON Y"}};
const Layout6 ORAS = {6, 0x76000, 0x400, 0xB90, 0x4200, 0x130, 0x8, 0x14200, 0x61C, 0x33000, 0x14000, 0x170, 0x2D, 0,
                      5, {0, 0x640, 0x7C0, 0x970, 0xA70}, {400, 96, 108, 64, 72}, 31, 721,
                      {"POKéMON OMEGA RUBY", "POKéMON ALPHA SAPPHIRE"}};
const Layout6 SM = {7, n3ds::kSaveSizeSM, 0, 0xDE0, 0x4000, 0x200, 0x4, 0x1400, 0x61C, 0x4E00, 0x1200, 0xC0, 0x35, 0x4800,
                    6, {0, 0x6B8, 0x998, 0xB48, 0xC48, 0xD68}, {430, 184, 108, 64, 72, 30}, 32, 802,
                    {"POKéMON SUN", "POKéMON MOON"}};
const Layout6 USUM = {7, n3ds::kSaveSizeUSUM, 0, 0xE28, 0x4400, 0x1FC, 0x4, 0x1600, 0x61C, 0x5200, 0x1400, 0xC0, 0x35,
                      0x4C00, 7, {0, 0x6AC, 0x9C4, 0xB74, 0xC64, 0xD70, 0xDFC}, {427, 198, 108, 60, 67, 35, 11}, 32, 807,
                      {"POKéMON ULTRA SUN", "POKéMON ULTRA MOON"}};
size_t pc_len(const Layout6& L) { return size_t(L.boxes) * BOX_SLOTS * n3ds::PK6_STORED; }
constexpr size_t PARTY_COUNT = 0x618;  // a byte after the six records
constexpr size_t BOX_LAYOUT_LEN = 0x5E6;
const char* const POCKET_NAME[MAX_POCKETS] = {"ITEMS", "KEY ITEMS", "TMs & HMs", "MEDICINE", "BERRIES", "Z-CRYSTALS",
                                              "POWERS"};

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
// Sun on: the reflected CRC-16 (0xA001), started and finished inverted.
uint16_t crc16_7(const uint8_t* p, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= p[i];
    for (int b = 0; b < 8; b++) crc = uint16_t(crc & 1 ? crc >> 1 ^ 0xA001 : crc >> 1);
  }
  return uint16_t(~crc);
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
// Where Sun on keep the signature: inside the last block, which is checked with it cleared.
size_t sig_offset(size_t size) {
  size_t sig = 0, table = 0, len = 0;
  return n3ds::meme_save_regions(size, &sig, &table, &len) ? sig : 0;
}
constexpr size_t SIG_LEN = 0x80;
uint16_t block_crc(int gen, const uint8_t* s, size_t size, const Block& b) {
  if (gen == 6) return crc16(s + b.start, b.len);
  const size_t sig = sig_offset(size);
  if (sig && sig >= b.start && sig + SIG_LEN <= b.start + b.len) {
    Bytes copy(s + b.start, s + b.start + b.len);
    std::memset(copy.data() + (sig - b.start), 0, SIG_LEN);
    return crc16_7(copy.data(), copy.size());
  }
  return crc16_7(s + b.start, b.len);
}
bool blocks_check(int gen, const uint8_t* s, size_t size, const std::vector<Block>& bl) {
  for (const Block& b : bl)
    if (rd16(s + b.entry + 6) != block_crc(gen, s, size, b)) return false;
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
  int speciesMax = 721;
  LearnTables learn;
  std::vector<int> bagItems;  // what the bag holds (Items, Medicine, Berries): what a Pokemon may be given to hold
};
G6* G(save_edit* e) { return static_cast<G6*>(e->impl); }

const char* name_at(const std::vector<std::string>& v, int id) {
  return id > 0 && size_t(id) < v.size() && !v[size_t(id)].empty() ? v[size_t(id)].c_str() : nullptr;
}
const char* species_name(save_edit* e, int id) {
  return id <= G(e)->speciesMax ? name_at(G(e)->names.species, id) : nullptr;
}
int species_max(save_edit* e) { return G(e)->speciesMax; }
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
  if (box < 0 || box >= L.boxes || slot < 0 || slot >= BOX_SLOTS) return nullptr;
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

constexpr int CONTEST_AT = 0x24;  // the contest stats and sheen, a byte each after the EVs
bool get_mon(save_edit* e, int box, int slot, se_mon* out) {
  G6* g = G(e);
  uint8_t p[n3ds::PK6_PARTY];
  if (!plain_at(g, box, slot, p)) return false;
  const int species = rd16(p + 0x08);
  if (species < 1 || species > g->speciesMax) return false;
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
  out->contest = true;
  for (int i = 0; i < SE_CONTEST; i++) out->contestStats[i] = p[CONTEST_AT + i];
  if (box == SE_PARTY) out->hp = rd16(p + 0xF0), out->maxHp = rd16(p + 0xF2);
  return true;
}

void write_record(G6* g, int box, int slot, const uint8_t* plain) {
  n3ds::pk6_encrypt(plain, record(g, box, slot), box == SE_PARTY);
}
// Sun on: a stat that was hyper trained counts its IV as 31 (the flags at +0xDE: HP, Attack, Defense, Sp. Atk, Sp. Def,
// Speed; the IVs are kept HP, Attack, Defense, Speed, Sp. Atk, Sp. Def).
int trained_iv(const uint8_t* p, int gen, int s, int iv) {
  static const int BIT[6] = {0, 1, 2, 5, 3, 4};
  return gen == 7 && (p[0xDE] >> BIT[s] & 1) ? 31 : iv;
}
void party_stats(const uint8_t* b, const uint8_t* p, int gen, const se_mon* want, int species, int stats[6]) {
  for (int s = 0; s < 6; s++) {
    int v = (2 * b[s] + trained_iv(p, gen, s, want->ivs[s]) + want->evs[s] / 4) * want->level / 100;
    if (s == 0) stats[0] = species == SPECIES_SHEDINJA ? 1 : v + want->level + 10;
    else {
      v += 5;
      if (s == nature_up(want->nature)) v = v * 110 / 100;
      if (s == nature_down(want->nature)) v = v * 90 / 100;
      stats[s] = v;
    }
  }
}

// Sun on: a PC slot on one of the battle teams the player locked (the BOX block's team table at +0x4C4, six teams of
// six u16 box << 8 | slot, the lock bytes counting down from +0x5BA). A save with nothing before the table keeps none.
bool team_locked(G6* g, int box, int slot) {
  const Layout6& L = *g->lay;
  if (!L.boxLayout || box == SE_PARTY) return false;
  const uint8_t* b = g->cur.data() + L.boxLayout;
  if (std::all_of(b, b + 0x4C4, [](uint8_t v) { return !v; })) return false;
  for (int team = 0; team < 6; team++) {
    if (b[0x5C0 - 6 - team] != 1) continue;
    for (int k = 0; k < 6; k++) {
      const int16_t v = int16_t(rd16(b + 0x4C4 + 2 * (team * 6 + k)));
      if (v >= 0 && v >> 8 == box && (v & 0xFF) == slot) return true;
    }
  }
  return false;
}

bool set_mon(save_edit* e, int box, int slot, const se_mon* want, char* err, size_t n) {
  G6* g = G(e);
  se_mon now;
  uint8_t p[n3ds::PK6_PARTY];
  if (!get_mon(e, box, slot, &now) || !plain_at(g, box, slot, p))
    return say(err, n, "There's no Pokemon there to change"), false;
  if (team_locked(g, box, slot))
    return say(err, n, "This Pokemon is on a locked battle team: unlock the team in the game first"), false;
  if (now.egg) return say(err, n, "Eggs aren't changed: hatch it first"), false;
  if (!species_name(e, want->species)) return say(err, n, "That isn't a Pokemon this game has"), false;
  if (want->level < 1 || want->level > 100) return say(err, n, "Levels go from 1 to 100"), false;
  if (want->nature < 0 || want->nature > 24) return say(err, n, "That isn't a nature"), false;
  if (!ct_allowed(want, err, n)) return false;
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
    for (int k = 0; k < i; k++)
      if (want->moves[k] == mv) return say(err, n, "A Pokemon can't know one move twice"), false;
    moveCount++;
  }
  if (!moveCount) return say(err, n, "A Pokemon needs at least one move"), false;
  if (mp_refused(e, &now, want, err, n)) return false;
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
    p[0x15] = uint8_t((p[0x15] & ~7) | (want->ability && b[0x19] ? 2 : 1));  // Sun on keep other bits above
  }
  for (int i = 0; i < 6; i++) p[0x1E + i] = uint8_t(want->evs[i]);
  for (int i = 0; want->contest && i < SE_CONTEST; i++) p[CONTEST_AT + i] = uint8_t(want->contestStats[i]);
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
    party_stats(b, p, g->lay->gen, want, want->species, stats);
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
long money(save_edit* e) { return long(rd32(G(e)->cur.data() + G(e)->lay->misc + G(e)->lay->money)); }
long money_max(save_edit*) { return 9999999; }
bool set_money(save_edit* e, long v, char* err, size_t n) {
  if (v < 0 || v > 9999999) return say(err, n, "Money goes from 0 to 9999999"), false;
  wr32(G(e)->cur.data() + G(e)->lay->misc + G(e)->lay->money, uint32_t(v));
  e->dirty = true;
  return true;
}
long coins(save_edit*) { return -1; }
bool set_coins(save_edit*, long, char* err, size_t n) { return say(err, n, "This game keeps no coins"), false; }
int pockets(save_edit* e) { return G(e)->lay->pocketCount; }
bool pocket_ok(save_edit* e, int p) { return p >= 0 && p < pockets(e); }
const char* pocket_name(save_edit* e, int p) {
  if (!pocket_ok(e, p)) return "";
  return p == P_TMHM && G(e)->lay->gen == 7 ? "TMs" : POCKET_NAME[p];
}
int pocket_slots(save_edit* e, int p) { return pocket_ok(e, p) ? G(e)->lay->slots[p] : 0; }
uint8_t* pocket_base(G6* g, int p) { return g->cur.data() + g->lay->bag + g->lay->pockets[p]; }
// A slot's item and count: X to Alpha Sapphire two u16s, Sun on one u32 (item 10 bits, count 10, then the bag's own
// order and the NEW mark, which the editor keeps).
void slot_read(int gen, const uint8_t* s, int* id, int* count) {
  if (gen == 6) *id = rd16(s), *count = rd16(s + 2);
  else *id = int(rd32(s) & 0x3FF), *count = int(rd32(s) >> 10 & 0x3FF);
}
void slot_count(int gen, uint8_t* s, int count) {
  if (gen == 6) wr16(s + 2, unsigned(count));
  else wr32(s, (rd32(s) & ~(0x3FFu << 10)) | uint32_t(count) << 10);
}
bool pocket_item(save_edit* e, int p, int i, se_item* out) {
  if (!pocket_ok(e, p) || i < 0 || i >= pocket_slots(e, p)) return false;
  int id = 0, count = 0;
  slot_read(G(e)->lay->gen, pocket_base(G(e), p) + i * 4, &id, &count);
  out->id = id;
  out->count = id ? count : 0;
  return true;
}
const char* pocket_locked(save_edit*, int p) {
  if (p == P_KEY) return "Key items are the story's: the editor leaves them be";
  if (p == P_Z) return "Z-Crystals are the story's: the editor leaves them be";
  return nullptr;
}
bool is_hm(int id) { return (id >= 420 && id <= 425) || id == 737; }
// TMs are never used up from X and Y on: the game keeps one of each.
int item_max_count(save_edit*, int p, int) { return p == P_TMHM ? 1 : 999; }
bool set_item(save_edit* e, int p, int i, int id, int count, char* err, size_t n) {
  if (!pocket_ok(e, p) || i < 0 || i >= pocket_slots(e, p)) return say(err, n, "There's no such bag slot"), false;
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
  slot_count(G(e)->lay->gen, base + i * 4, count);
  e->dirty = true;
  return true;
}
int boxes(save_edit* e) { return G(e)->lay->boxes; }
int box_slots(save_edit*) { return BOX_SLOTS; }

// The editor's blocks: the bag, the money's, the party and the PC.
std::vector<Block> edited(G6* g) {
  const Layout6& L = *g->lay;
  std::vector<Block> out;
  for (const Block& b : g->blocks)
    if ((b.start == L.bag && b.len == L.bagLen) || (b.start == L.misc && b.len == L.miscLen) ||
        (b.start == L.party && b.len == L.partyLen) || (b.start == L.pc && b.len == pc_len(L)))
      out.push_back(b);
  return out;
}
// The file as read, with the changed blocks in, their CRCs written in the table again and (Sun on) the table signed.
Bytes bytes_of(G6* g) {
  Bytes out = g->raw;
  bool changed = false;
  for (const Block& b : edited(g)) {
    if (!std::memcmp(g->cur.data() + b.start, g->raw.data() + b.start, b.len)) continue;
    std::memcpy(out.data() + b.start, g->cur.data() + b.start, b.len);
    wr16(out.data() + b.entry + 6, block_crc(g->lay->gen, out.data(), out.size(), b));
    changed = true;
  }
  if (changed && g->lay->gen == 7) n3ds::meme_sign_save(out.data(), out.size());
  return out;
}
bool verify(save_edit* e, const uint8_t* b, size_t size, char* err, size_t n) {
  G6* g = G(e);
  if (size != g->raw.size()) return say(err, n, "The save's size changed"), false;
  const int gen = g->lay->gen;
  if (!blocks_check(gen, b, size, blocks_of(b, size)) || (gen == 7 && !n3ds::meme_verify_save(b, size)))
    return say(err, n, "The game wouldn't load the changed save"), false;
  const Bytes want = bytes_of(g);
  if (std::memcmp(b, want.data(), size)) return say(err, n, "The save read back differently"), false;
  // Outside the edited blocks and their CRCs, every byte is as it was.
  std::vector<bool> may(size, false);
  for (const Block& bl : edited(g)) {
    std::fill(may.begin() + long(bl.start), may.begin() + long(bl.start + bl.len), true);
    may[bl.entry + 6] = may[bl.entry + 7] = true;
  }
  if (gen == 7) std::fill(may.begin() + long(sig_offset(size)), may.begin() + long(sig_offset(size) + SIG_LEN), true);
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

// ---- what the Pokemon learn (learn_tables.h) ----
const std::vector<uint16_t> TYPE_TUTORS = {520, 519, 518, 338, 307, 308, 434, 620};
// Omega Ruby / Alpha Sapphire's four tutors, each its own bits in the personal record (0x40, 0x44, 0x48, 0x4C).
const std::vector<uint16_t> ORAS_TUTORS[4] = {
    {450, 343, 162, 530, 324, 442, 402, 529, 340, 67, 441, 253, 9, 7, 8},
    {277, 335, 414, 492, 356, 393, 334, 387, 276, 527, 196, 401, 399, 428, 406, 304, 231},
    {20, 173, 282, 235, 257, 272, 215, 366, 143, 220, 202, 409, 355, 264, 351, 352},
    {380, 388, 180, 495, 270, 271, 478, 472, 283, 200, 278, 289, 446, 214, 285}};
// Ultra Sun / Ultra Moon's tutors on the beaches, bits from 0x3C.
const std::vector<uint16_t> USUM_TUTORS = {
    450, 343, 162, 530, 324, 442, 402, 529, 340, 67,  441, 253, 9,   7,   8,   277, 335, 414, 492, 356, 393, 334, 387,
    276, 527, 196, 401, 428, 406, 304, 231, 20,  173, 282, 235, 257, 272, 215, 366, 143, 220, 202, 409, 264, 351, 352,
    380, 388, 180, 495, 270, 271, 478, 472, 283, 200, 278, 289, 446, 285, 477, 502, 432, 710, 707, 675, 673};
constexpr int VOLT_TACKLE = 344, PICHU = 172;

// TM01 to TM100 and the HMs, in the personal record's bit order, from the program's own table.
std::vector<se_learn> machines_of(const n3ds::Gen6Layout* layout, const Bytes& code, int moves) {
  std::vector<uint16_t> t;
  if (layout->family == n3ds::Gen6Layout::SM) {
    t = machine_table(code, layout == &n3ds::GEN7_USUM ? Bytes{0x03, 0xBC, 0x03, 0xBD, 0x03, 0xBE, 0x03, 0xBF, 0x03}
                                                       : Bytes{0x03, 0x40, 0x03, 0x41, 0x03, 0x42, 0x03, 0x43, 0x03},
                      100, -1, moves);
  } else {
    // TM01 to TM92, HM01 to HM05 (Omega Ruby / Alpha Sapphire's HM06 too), TM93 to TM100, their HM07.
    const bool oras = layout->family == n3ds::Gen6Layout::ORAS;
    t = machine_table(code, {0xD4, 0x00, 0xAE, 0x02, 0xAF, 0x02, 0xB0, 0x02}, oras ? 107 : 105, 92, moves);
    if (!t.empty()) std::rotate(t.begin() + 92, t.begin() + (oras ? 98 : 97), t.begin() + (oras ? 106 : 105));
  }
  std::vector<se_learn> out;
  for (size_t i = 0; i < t.size(); i++) {
    se_learn l{};
    l.move = t[i], l.how = i < 100 ? SE_HOW_TM : SE_HOW_HM, l.number = uint8_t(i < 100 ? i + 1 : i - 99);
    out.push_back(l);
  }
  return out;
}
LearnTables learn_of(const n3ds::Gen6Layout* layout, const n3ds::Gen6SaveTables& c, int species, int moves) {
  LearnTables t(species, moves);
  auto files = [](const std::vector<Bytes>& v) {
    return [&v](unsigned id) { return id < v.size() ? v[id] : Bytes(); };
  };
  const auto levelUp = files(c.levelUp), personal = files(c.personal);
  const bool seven = layout->family == n3ds::Gen6Layout::SM;
  if (!t.read_up(levelUp, false)) return t;
  t.read_evolutions(files(c.evolutions), 8, seven ? 8 : 6, LearnTables::BEAUTY_GEN5);
  t.read_machines(personal, 0x28, machines_of(layout, c.code, moves));
  if (t.read_eggs_files(files(c.eggs), seven)) t.add_egg(PICHU, VOLT_TACKLE);
  t.read_tutors(personal, 0x38, TYPE_TUTORS);
  t.add_tutor(647, 548), t.add_tutor(648, 547);  // the two taught by their own events
  if (layout->family == n3ds::Gen6Layout::ORAS)
    for (int g = 0; g < 4; g++) t.read_tutors(personal, 0x40 + 4 * size_t(g), ORAS_TUTORS[g]);
  if (layout == &n3ds::GEN7_USUM) t.read_tutors(personal, 0x3C, USUM_TUTORS);
  t.missing &= ~unsigned(SE_MISS_TUTOR);
  t.read_forms(levelUp, [&](int s) {
    std::vector<unsigned> out;
    const Bytes& r = c.personal[size_t(s)];
    if (r.size() > 0x20 && rd16(&r[0x1C]))
      for (unsigned k = 1; k < r[0x20]; k++) out.push_back(rd16(&r[0x1C]) + k - 1);
    return out;
  });
  return t;
}
int learn_list(save_edit* e, int species, int level, se_learn* out, int cap, unsigned* missing) {
  return G(e)->learn.list(species, level, [e](int mv) { return move_name(e, mv) != nullptr; }, out, cap, missing);
}
int evo_beauty(save_edit* e, int species, bool*) {
  const auto& beauty = G(e)->learn.beauty;
  return species > 0 && size_t(species) < beauty.size() ? beauty[size_t(species)] : 0;
}
bool move_info(save_edit* e, int move, const char** type, int* power, int* pp) {
  static const char* const TYPES[18] = {"NORMAL", "FIGHTING", "FLYING", "POISON", "GROUND",   "ROCK",
                                        "BUG",    "GHOST",    "STEEL",  "FIRE",   "WATER",    "GRASS",
                                        "ELECTRIC", "PSYCHIC", "ICE",   "DRAGON", "DARK",     "FAIRY"};
  G6* g = G(e);
  if (!move_name(e, move) || size_t(move) >= g->names.moveMeta.size()) return false;
  const auto& m = g->names.moveMeta[size_t(move)];
  *type = m[0] < 18 ? TYPES[m[0]] : "?";
  *power = m[1], *pp = g->tables.movePp[size_t(move)];
  return true;
}

#define SE_3DS_OPS                                                                                                 \
  {title,        money,        money_max,   set_money,     coins,         set_coins,      pockets,     pocket_name,    \
   pocket_slots, pocket_item,  pocket_locked, set_item,    item_max_count, boxes,        box_slots,   get_mon,        \
   set_mon,      heal,         species_name, species_max,  move_name,     move_max,       item_name,   item_max,       \
   abilities,    build,        verify,      free_edit,     nullptr /* item_pocket */,    mp_learnable,                  \
   base_six,     nullptr /* balls */, learn_list, move_info, evo_beauty, false}
const se_ops G7_OPS = SE_3DS_OPS;  // the same, told apart so se_generation says 7 (PRESETS by generation)
const se_ops G6_OPS = SE_3DS_OPS;
#undef SE_3DS_OPS
}  // namespace

// Opens SAVE (the "main" file's bytes) for the cart at CART, read from the cart itself; TABLES may be given (tests).
extern "C" struct save_edit* se_open_gen6_tables(const uint8_t* save, size_t saveSize, uint64_t titleId,
                                                 const void* names, const void* tables, char* err, size_t errSize) {
  const n3ds::Gen6Layout* layout = n3ds::gen6_layout(titleId);
  if (!layout) return say(err, errSize, "This isn't a 3DS game the save editor knows"), nullptr;
  auto g = std::make_unique<G6>();
  g->lay = layout->family == n3ds::Gen6Layout::ORAS ? &ORAS
           : layout == &n3ds::GEN7_USUM            ? &USUM
           : layout->family == n3ds::Gen6Layout::SM ? &SM
                                                     : &XY;
  const Layout6& L = *g->lay;
  if (saveSize != L.size) return say(err, errSize, "This save isn't the size this game's save is"), nullptr;
  g->blocks = blocks_of(save, saveSize);
  if (!blocks_check(L.gen, save, saveSize, g->blocks) || (L.gen == 7 && !n3ds::meme_verify_save(save, saveSize)))
    return say(err, errSize, "The save doesn't check out, so the editor won't change it"), nullptr;
  if (!has_block(g->blocks, L.bag, L.bagLen) || !has_block(g->blocks, L.misc, L.miscLen) ||
      !has_block(g->blocks, L.party, L.partyLen) || !has_block(g->blocks, L.pc, pc_len(L)) ||
      !has_block(g->blocks, L.status, L.statusLen) || (L.boxLayout && !has_block(g->blocks, L.boxLayout, BOX_LAYOUT_LEN)))
    return say(err, errSize, "This save's blocks aren't the ones the editor knows"), nullptr;
  if (save[L.party + PARTY_COUNT] < 1 || save[L.party + PARTY_COUNT] > 6)
    return say(err, errSize, "The save's party doesn't read right, so the editor won't change it"), nullptr;
  g->raw.assign(save, save + saveSize);
  g->cur = g->raw;
  g->speciesMax = L.speciesMax;
  g->names = *static_cast<const n3ds::Gen6Tables*>(names);
  g->tables = *static_cast<const n3ds::Gen6SaveTables*>(tables);
  // A whole personal table, the names and the first move's PP prove the tables are the cart's.
  const bool seven = L.gen == 7;
  if (g->tables.personal.size() <= size_t(L.speciesMax) || g->names.species.size() <= size_t(L.speciesMax) ||
      g->tables.movePp.size() < (seven ? 700u : 600u) || g->tables.movePp[1] != 35 || !base_of(g.get(), 1) ||
      g->tables.abilities.size() < (seven ? 230u : 180u))
    return say(err, errSize, "This cart's tables aren't the ones the editor knows"), nullptr;
  g->learn = learn_of(layout, g->tables, L.speciesMax, int(g->tables.movePp.size()) - 1);
  g->tables.code = {};  // read: it's megabytes
  // What a Pokemon may be given to hold: what the Items, Medicine and Berries pockets (and Sun's Z-Crystals) carry.
  for (int p : {P_ITEMS, P_MEDICINE, P_BERRIES, P_Z})
    if (p < L.pocketCount)
      for (int i = 0; i < L.slots[p]; i++) {
        int id = 0, count = 0;
        slot_read(L.gen, save + L.bag + L.pockets[p] + 4 * i, &id, &count);
        if (id) g->bagItems.push_back(id);
      }
  const bool second = titleId == n3ds::POKEMON_Y_USA || titleId == n3ds::POKEMON_Y_LEGACY ||
                      titleId == n3ds::POKEMON_AS_USA || titleId == n3ds::POKEMON_SINKING_SAPPHIRE ||
                      titleId == n3ds::POKEMON_MOON_USA || titleId == n3ds::POKEMON_UM_USA ||
                      titleId == n3ds::POKEMON_PRISMATIC_MOON;
  g->title = L.names[second ? 1 : 0];
  auto* e = new save_edit{};
  if (seven) e->ops = se_gen7_ops = &G7_OPS;
  else e->ops = se_gen6_ops = &G6_OPS;
  e->impl = g.release();
  return e;
}

extern "C" struct save_edit* se_open_gen6(const uint8_t* save, size_t saveSize, const char* cart, char* err,
                                          size_t errSize) {
  const std::filesystem::path path(reinterpret_cast<const char8_t*>(cart));  // UTF-8
  const n3ds::Header header = n3ds::header_of(path);
  const n3ds::Gen6Layout* layout = header.cart ? n3ds::gen6_layout(header.titleId) : nullptr;
  if (!layout) return say(err, errSize, "This isn't a 3DS game the save editor knows"), nullptr;
  const bool seven = layout->family == n3ds::Gen6Layout::SM;
  const size_t status = seven ? (layout == &n3ds::GEN7_USUM ? USUM : SM).status : XY.status;
  const size_t languageAt = status + (seven ? SM.language : XY.language);
  if (saveSize <= languageAt) return say(err, errSize, "This save is too small to be this game's"), nullptr;
  const int language = save[languageAt];
  n3ds::Gen6Tables names;
  n3ds::Gen6SaveTables tables;
  if (!n3ds::load_tables(path, *layout, language, names) ||
      !n3ds::load_save_tables(path, *layout, language, tables))
    return say(err, errSize, "This cart's tables couldn't be read, so the editor won't change its save"), nullptr;
  return se_open_gen6_tables(save, saveSize, header.titleId, &names, &tables, err, errSize);
}
