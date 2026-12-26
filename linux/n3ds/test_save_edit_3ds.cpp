// GPL-3.0. SAVE EDITOR's 3DS part (save_edit_3ds.cpp) on made-up X and Ultra Sun saves: each game's own blocks and
// table, two Pokemon in the party and one in a box, a bag, the cart's tables made up with invented names. Each change
// is read back from the built file, the table's CRCs (and Ultra Sun's signature) check, every other byte stays, and
// broken or unknown saves are refused. memecrypto.cpp's hashes and AES are checked on their published vectors.
// POCKET_SAVE_EDIT_3DS_SAVE and POCKET_SAVE_EDIT_3DS_CART name a real "main" and its cart to try (read, never written);
// an Ultra Sun save may be tried with an Ultra Moon cart, whose tables are the same.
#include "../save_edit.h"
#include "gen6.h"
#include "memecrypto.h"
#include "n3ds_cart.h"
#include "tests/gen6_fixture.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

extern "C" {
const struct se_ops *se_gen6_ops, *se_gen7_ops;  // save_edit.c's, which the test doesn't link
}

using namespace gen6_fixture;
using Bytes = std::vector<uint8_t>;

namespace {
// X's blocks, by length (a real save's table).
const size_t XY_BLOCKS[] = {0x2c8, 0xb88, 0x2c, 0x38, 0x150, 0x4, 0x8, 0x1c0, 0xbe, 0x24, 0x2100, 0x140, 0x440,
                            0x574, 0x4e28, 0x4e28, 0x4e28, 0x170, 0x61c, 0x504, 0x6a0, 0x644, 0x104, 0x4, 0x420, 0x64,
                            0x3f0, 0x70c, 0x180, 0x4, 0xc, 0x48, 0x54, 0x644, 0x5c8, 0x2f8, 0x1b40, 0x1f4, 0x1f0,
                            0x216, 0x390, 0x1a90, 0x308, 0x618, 0x25c, 0x834, 0x318, 0x7d0, 0xc48, 0x78, 0x200, 0xc84,
                            0x628, 0x34ad0, 0xe058};
constexpr size_t SIZE = 0x65600, TABLE = SIZE - 0x1F0;
uint16_t rd16(const Bytes& b, size_t at) { return uint16_t(b[at] | b[at + 1] << 8); }
uint16_t crc16(const uint8_t* p, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= uint16_t(p[i] << 8);
    for (int b = 0; b < 8; b++) crc = uint16_t(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
  }
  return crc;
}
// Each block's start, in order.
std::vector<size_t> starts() {
  std::vector<size_t> s;
  size_t at = 0;
  for (size_t len : XY_BLOCKS) s.push_back(at), at = (at + len + 0x1FF) & ~size_t(0x1FF);
  return s;
}
void seal(Bytes& b) {
  const auto s = starts();
  for (size_t i = 0; i < s.size(); i++) put16(b, TABLE + 4 + 8 * i + 6, crc16(&b[s[i]], XY_BLOCKS[i]));
}
bool table_checks(const Bytes& b) {
  const auto s = starts();
  for (size_t i = 0; i < s.size(); i++)
    if (rd16(b, TABLE + 4 + 8 * i + 6) != crc16(&b[s[i]], XY_BLOCKS[i])) return false;
  return true;
}
// A plain stored record (PK6_STORED, plus the party's part) for SPECIES with EXP.
Bytes plain(uint32_t ec, int species, uint32_t exp, int level) {
  Bytes p(PK6_PARTY, 0);
  put32(p, 0, ec);
  put16(p, 0x08, uint32_t(species)), put16(p, 0x0C, 1111), put16(p, 0x0E, 2222);
  put32(p, 0x10, exp);
  p[0x14] = 1, p[0x15] = 1;
  put32(p, 0x18, 0x00010001);
  p[0x1C] = 3;
  const char16_t name[] = u"Sproutle";
  for (int i = 0; i < 8; i++) put16(p, 0x40 + 2 * i, name[i]);
  put16(p, 0x5A, 1), p[0x62] = 35;
  put32(p, 0x74, 31u | 31u << 5);
  p[0xEC] = uint8_t(level), put16(p, 0xF0, 10), put16(p, 0xF2, 30);
  return p;
}
Bytes made_save() {
  Bytes b(SIZE, 0);
  put32(b, TABLE, 0x42454546);
  for (size_t i = 0; i < std::size(XY_BLOCKS); i++) {
    put32(b, TABLE + 4 + 8 * i, uint32_t(XY_BLOCKS[i]));
    put16(b, TABLE + 4 + 8 * i + 4, uint32_t(i));
  }
  b[0x14000 + 0x2D] = 2;               // English
  put32(b, 0x4200 + 8, 1234);          // money
  put16(b, 0x400, 4), put16(b, 0x402, 10);              // ITEMS: item 4 x10
  put16(b, 0x404, 17), put16(b, 0x406, 3);              // and item 17 x3
  put16(b, 0x400 + 0x640, 600), put16(b, 0x402 + 0x640, 1);  // a key item
  put16(b, 0x400 + 0x7C0, 420), put16(b, 0x402 + 0x7C0, 1);  // an HM
  put16(b, 0x400 + 0x7C0 + 4, 328), put16(b, 0x402 + 0x7C0 + 4, 1);  // a TM
  uint8_t raw[PK6_PARTY];
  for (int i = 0; i < 2; i++) {
    const Bytes p = plain(0x1234567u + 77u * uint32_t(i), 1 + i, 125, 5);
    pk6_encrypt(p.data(), raw, true);
    std::memcpy(&b[0x14200 + PK6_PARTY * size_t(i)], raw, PK6_PARTY);
  }
  b[0x14200 + 0x618] = 2;
  const Bytes boxed = plain(0xCAFEF00Du, 3, 8000, 0);  // level 20 on medium fast
  pk6_encrypt(boxed.data(), raw, false);
  std::memcpy(&b[0x22600 + (3 * 30 + 7) * PK6_STORED], raw, PK6_STORED);
  seal(b);
  return b;
}
void made_tables(Gen6Tables& names, Gen6SaveTables& t, int species = 721) {
  names.species.assign(size_t(species) + 1, "");
  for (int i = 1; i <= species; i++) names.species[size_t(i)] = "Mon" + std::to_string(i);
  names.species[1] = "Sproutle", names.species[2] = "Bloomtle", names.species[3] = "Gruff";
  names.moves.assign(730, "");
  for (int i = 1; i < 730; i++) names.moves[size_t(i)] = "Move" + std::to_string(i);
  names.items.assign(1000, "");
  for (int i = 1; i < 1000; i++) names.items[size_t(i)] = "Item" + std::to_string(i);
  t.movePp.assign(730, 10);
  t.movePp[0] = 0, t.movePp[1] = 35;
  t.abilities.assign(240, "");
  for (int i = 1; i < 240; i++) t.abilities[size_t(i)] = "Ability" + std::to_string(i);
  t.personal.assign(size_t(species) + 1, Bytes(0x54, 0));
  for (auto& r : t.personal) {
    for (int s = 0; s < 6; s++) r[size_t(s)] = 50;
    r[0x12] = 127, r[0x15] = 0, r[0x18] = 1, r[0x19] = 2, r[0x20] = 1;
  }
}
save_edit* open_bytes(const Bytes& b, uint64_t id = n3ds::POKEMON_X_USA) {
  Gen6Tables names;
  Gen6SaveTables t;
  made_tables(names, t, id == n3ds::POKEMON_US_USA || id == n3ds::POKEMON_UM_USA ? 807 : 721);
  char err[200] = "";
  save_edit* e = se_open_gen6_tables(b.data(), b.size(), id, &names, &t, err, sizeof err);
  if (!e) std::fprintf(stderr, "refused: %s\n", err);
  return e;
}
Bytes built(save_edit* e) {
  uint8_t* out = nullptr;
  size_t size = 0;
  char err[200] = "";
  const bool ok = e->ops->build(e, &out, &size, err, sizeof err);
  if (!ok) std::fprintf(stderr, "build: %s\n", err);
  assert(ok);
  Bytes b(out, out + size);
  std::free(out);
  return b;
}
// Ultra Sun's blocks, by length (PKHeX's table, the same as a real save's).
const size_t USUM_BLOCKS[] = {0xe28,  0x7c,   0x14,   0xc0,  0x61c,  0xe00,  0xf78,  0x228, 0x30c, 0x1fc,
                              0x4c,   0x4,    0x58,   0x5e6, 0x36600, 0x572c, 0x8,    0x1218, 0x1a08, 0x6408,
                              0x6408, 0x3998, 0x100,  0x100, 0x10528, 0x204,  0xb60,  0x3f50, 0x358, 0x728,
                              0x200,  0x718,  0x1fc,  0x200, 0x120,  0x1c8,  0x200,  0x39c, 0x400};
constexpr size_t SIZE7 = 0x6CC00, TABLE7 = SIZE7 - 0x1F0, SIG7 = 0x6C100;
uint16_t crc16_7(const uint8_t* p, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= p[i];
    for (int b = 0; b < 8; b++) crc = uint16_t(crc & 1 ? crc >> 1 ^ 0xA001 : crc >> 1);
  }
  return uint16_t(~crc);
}
void clear_sig(Bytes& block) {  // the signature's 0x80 bytes, 0x100 into the last block
  for (size_t k = 0x100; k < 0x180 && k < block.size(); k++) block[k] = 0;
}
std::vector<size_t> starts7() {
  std::vector<size_t> s;
  size_t at = 0;
  for (size_t len : USUM_BLOCKS) s.push_back(at), at = (at + len + 0x1FF) & ~size_t(0x1FF);
  return s;
}
// Each block's CRC (the last one's with the signature cleared), then the signature.
bool table_checks7(const Bytes& b) {
  const auto s = starts7();
  for (size_t i = 0; i < s.size(); i++) {
    Bytes block(b.begin() + long(s[i]), b.begin() + long(s[i] + USUM_BLOCKS[i]));
    if (i == 36) clear_sig(block);
    if (rd16(b, TABLE7 + 4 + 8 * i + 6) != crc16_7(block.data(), block.size())) return false;
  }
  return true;
}
void seal7(Bytes& b) {
  const auto s = starts7();
  for (size_t i = 0; i < s.size(); i++) {
    Bytes block(b.begin() + long(s[i]), b.begin() + long(s[i] + USUM_BLOCKS[i]));
    if (i == 36) clear_sig(block);
    put16(b, TABLE7 + 4 + 8 * i + 6, crc16_7(block.data(), block.size()));
  }
  meme_sign_save(b.data(), b.size());
}
uint32_t slot7(int id, int count, uint32_t extra = 0) { return uint32_t(id) | uint32_t(count) << 10 | extra; }
Bytes made_save7() {
  Bytes b(SIZE7, 0);
  put32(b, TABLE7, 0x42454546);
  for (size_t i = 0; i < std::size(USUM_BLOCKS); i++) {
    put32(b, TABLE7 + 4 + 8 * i, uint32_t(USUM_BLOCKS[i]));
    put16(b, TABLE7 + 4 + 8 * i + 4, uint32_t(i));
  }
  b[0x1400 + 0x35] = 2;                             // English
  put32(b, 0x4400 + 4, 4321);                       // money
  put32(b, 0, slot7(4, 10, 7u << 20 | 1u << 30));   // ITEMS: item 4 x10, its bag order and NEW mark set
  put32(b, 4, slot7(17, 3));
  put32(b, 0x6AC, slot7(600, 1));                   // a key item
  put32(b, 0x9C4, slot7(328, 1));                   // a TM
  put32(b, 0xD70, slot7(776, 1));                   // a Z-Crystal
  uint8_t raw[PK6_PARTY];
  for (int i = 0; i < 2; i++) {
    const Bytes p = plain(0x7654321u + 77u * uint32_t(i), 1 + i, 125, 5);
    pk6_encrypt(p.data(), raw, true);
    std::memcpy(&b[0x1600 + PK6_PARTY * size_t(i)], raw, PK6_PARTY);
  }
  b[0x1600 + 0x618] = 2;
  for (int k = 0; k < 2; k++) {  // two in the PC: box 4 slot 8 and box 4 slot 9
    const Bytes boxed = plain(0xBEEFF00Du + uint32_t(k), 3, 8000, 0);
    pk6_encrypt(boxed.data(), raw, false);
    std::memcpy(&b[0x5200 + (3 * 30 + 7 + size_t(k)) * PK6_STORED], raw, PK6_STORED);
  }
  // The PC's layout: box names (so it isn't a blank one), and battle team 1 holding box 4 slot 9, locked.
  b[0x4C00] = 'B';
  for (int i = 0; i < 36; i++) put16(b, 0x4C00 + 0x4C4 + 2 * size_t(i), 0xFFFF);
  put16(b, 0x4C00 + 0x4C4, 3 << 8 | 8);
  b[0x4C00 + 0x5BA] = 1;
  seal7(b);
  return b;
}
Bytes read_file(const char* path) {
  std::ifstream f(path, std::ios::binary);
  return Bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
}  // namespace

// A cart's own learnsets, X's layout: level up, eggs, evolutions, and TM01 (bit 0) from the program's table. Species 1
// learns moves 10 to 14 at levels 1, 11, 21, 31, 41 and evolves into 2, then 3.
void learnsets() {
  Gen6Tables names;
  Gen6SaveTables t;
  made_tables(names, t);
  names.moveMeta.assign(730, {12, 90, 2});
  const size_t files = t.personal.size();
  t.levelUp.assign(files, Bytes()), t.eggs.assign(files, Bytes(2, 0)), t.evolutions.assign(files, Bytes(48, 0));
  for (size_t s = 1; s < files; s++) {
    Bytes& f = t.levelUp[s];
    f.assign(24, 0xFF);
    for (uint32_t k = 0; k < 5; k++) put16(f, 4 * k, uint32_t(s % 100) * 5 + 5 + k), put16(f, 4 * k + 2, 1 + 10 * k);
    t.eggs[s] = Bytes(4, 0);
    put16(t.eggs[s], 0, 1), put16(t.eggs[s], 2, 600);
  }
  for (uint32_t s = 1; s < 3; s++) put16(t.evolutions[s], 0, 4), put16(t.evolutions[s], 2, 16), put16(t.evolutions[s], 4, s + 1);
  put16(t.evolutions[4], 0, 16), put16(t.evolutions[4], 2, 170), put16(t.evolutions[4], 4, 5);  // by beauty
  t.personal[1][0x28] = 1, t.personal[1][0x38] = 2;  // TM01 and the second type tutor
  t.code.assign(16, 0);
  for (uint32_t v : {0xD4u, 0x2AEu, 0x2AFu, 0x2B0u}) t.code.push_back(uint8_t(v)), t.code.push_back(uint8_t(v >> 8));
  for (uint32_t i = 0; i < 105; i++) {
    const uint32_t mv = i == 92 ? 15 : i == 93 ? 19 : i == 94 ? 57 : 610 + i % 100;
    t.code.push_back(uint8_t(mv)), t.code.push_back(uint8_t(mv >> 8));
  }
  const Bytes save = made_save();
  char err[200] = "";
  save_edit* e = se_open_gen6_tables(save.data(), save.size(), n3ds::POKEMON_X_USA, &names, &t, err, sizeof err);
  assert(e);
  se_learn l[1024];
  unsigned missing = 99;
  const int n = e->ops->learn_list(e, 1, 5, l, 1024, &missing);
  assert(!missing && n == 8);
  assert(l[0].move == 10 && l[0].how == SE_HOW_LEVEL && l[0].level == 1);
  assert(l[1].move == 610 && l[1].how == SE_HOW_TM && l[1].number == 1);
  assert(l[2].move == 519 && l[2].how == SE_HOW_TUTOR && l[3].move == 600 && l[3].how == SE_HOW_EGG);
  assert(l[4].move == 11 && l[4].level == 11 && l[7].level == 41);
  bool national = false;
  assert(e->ops->evo_beauty(e, 4, &national) == 170 && !e->ops->evo_beauty(e, 1, &national) && !national);
  const char* type;
  int power, pp;
  assert(e->ops->move_info(e, 10, &type, &power, &pp) && !std::strcmp(type, "ELECTRIC") && power == 90 && pp == 10);
  // The bad moves all at once; what it can learn, and what it knew, go in.
  se_mon m;
  assert(e->ops->mon(e, SE_PARTY, 0, &m) && m.moves[0] == 1);
  se_mon want = m;
  want.moves[1] = 12, want.moves[2] = 729, want.moves[3] = 700;
  assert(!e->ops->set_mon(e, SE_PARTY, 0, &want, err, sizeof err));
  assert(!std::strcmp(err, "Can't learn yet: Move12 (level 21). Can't learn in this game: Move729, Move700"));
  want.moves[1] = 610, want.moves[2] = 600, want.moves[3] = 10;
  assert(e->ops->set_mon(e, SE_PARTY, 0, &want, err, sizeof err));
  e->ops->free(e);
  // Without the program's code the TMs aren't known: nothing is refused for it.
  t.code.clear();
  e = se_open_gen6_tables(save.data(), save.size(), n3ds::POKEMON_X_USA, &names, &t, err, sizeof err);
  assert(e && e->ops->learn_list(e, 1, 5, l, 1024, &missing) == 7 && missing == SE_MISS_TM);
  want.moves[1] = 700;
  assert(e->ops->set_mon(e, SE_PARTY, 0, &want, err, sizeof err));
  e->ops->free(e);
}

int main() {
  learnsets();
  // pk6_encrypt is pk6_decrypt's inverse, party or box.
  {
    const Bytes p = plain(0x89ABCDEFu, 25, 9000, 21);
    uint8_t raw[PK6_PARTY], back[PK6_PARTY];
    pk6_encrypt(p.data(), raw, true);
    assert(pk6_decrypt(raw, back) && !std::memcmp(back + 8, p.data() + 8, PK6_PARTY - 8));
    std::memset(raw, 0, sizeof raw);
    pk6_encrypt(p.data(), raw, false);
    assert(pk6_decrypt(raw, back) && !std::memcmp(back + 8, p.data() + 8, PK6_STORED - 8));
  }

  const Bytes save = made_save();
  assert(table_checks(save));
  char err[200] = "";
  save_edit* e = open_bytes(save);
  assert(e && !std::strcmp(e->ops->title(e), "POKéMON X") && e->ops == se_gen6_ops);
  assert(e->ops->money(e) == 1234 && e->ops->coins(e) == -1 && e->ops->boxes(e) == 31 && e->ops->box_slots(e) == 30);

  // What the save holds.
  se_mon m;
  assert(e->ops->mon(e, SE_PARTY, 0, &m) && m.species == 1 && m.level == 5 && !std::strcmp(m.nick, "Sproutle"));
  assert(m.nature == 3 && m.ivs[0] == 31 && m.ivs[1] == 31 && m.moves[0] == 1 && m.hp == 10 && m.maxHp == 30 && !m.shiny);
  assert(e->ops->mon(e, SE_PARTY, 1, &m) && m.species == 2);
  assert(!e->ops->mon(e, SE_PARTY, 2, &m));
  assert(e->ops->mon(e, 3, 7, &m) && m.species == 3 && m.level == 20);
  assert(!e->ops->mon(e, 3, 8, &m));
  se_item it;
  assert(e->ops->pocket_item(e, 0, 0, &it) && it.id == 4 && it.count == 10);
  assert(!std::strcmp(e->ops->pocket_name(e, 3), "MEDICINE") && e->ops->pocket_slots(e, 2) == 106);

  // Changes, each refused where the game wouldn't take it.
  assert(!e->ops->set_money(e, 10000000, err, sizeof err) && e->ops->set_money(e, 555555, err, sizeof err));
  assert(e->ops->set_item(e, 0, 0, 4, 99, err, sizeof err));
  assert(!e->ops->set_item(e, 0, 2, 5, 1, err, sizeof err));          // no new items
  assert(!e->ops->set_item(e, 1, 0, 600, 0, err, sizeof err));        // key items stay
  assert(!e->ops->set_item(e, 2, 0, 420, 0, err, sizeof err));        // HMs stay
  assert(!e->ops->set_item(e, 2, 1, 328, 2, err, sizeof err));        // one TM each
  assert(e->ops->mon(e, SE_PARTY, 0, &m));
  se_mon want = m;
  want.level = 50, want.moves[1] = 7, want.shiny = true, want.evs[0] = 252, want.evs[1] = 252;
  std::snprintf(want.nick, sizeof want.nick, "Zippo");
  se_mon bad = want;
  bad.evs[2] = 252;
  assert(!e->ops->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));     // over 510
  bad = want, bad.moves[1] = 1;
  assert(!e->ops->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));     // a move twice
  bad = want, bad.held = 99;
  assert(!e->ops->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));     // not an item the bag holds
  bad = want, std::snprintf(bad.nick, sizeof bad.nick, "ThirteenChars");
  assert(!e->ops->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));
  bad = want, bad.contestStats[SE_CUTE] = 256;
  assert(!e->ops->set_mon(e, SE_PARTY, 0, &bad, err, sizeof err));     // a contest stat over a byte
  want.held = 17;
  assert(want.contest);
  for (int i = 0; i < SE_CONTEST; i++) want.contestStats[i] = 200 + i;
  assert(e->ops->set_mon(e, SE_PARTY, 0, &want, err, sizeof err));
  assert(e->ops->mon(e, 3, 7, &m));
  want = m, want.species = 4, want.level = 30;
  assert(e->ops->set_mon(e, 3, 7, &want, err, sizeof err));
  assert(e->ops->heal(e) == 2 && e->dirty);
  assert(e->ops->set_item(e, 0, 0, 0, 0, err, sizeof err));            // taken out: the next moves up

  const Bytes out = built(e);
  assert(out.size() == SIZE && table_checks(out));
  assert(e->ops->verify(e, out.data(), out.size(), err, sizeof err));
  // Only the edited blocks and their CRCs differ.
  const auto s = starts();
  for (size_t i = 0; i < SIZE; i++) {
    if (out[i] == save[i]) continue;
    bool inside = false;
    for (size_t k = 0; k < s.size() && !inside; k++)
      inside = (i >= s[k] && i < s[k] + XY_BLOCKS[k] && (k == 1 || k == 11 || k == 18 || k == 53)) ||
               i == TABLE + 4 + 8 * k + 6 || i == TABLE + 4 + 8 * k + 7;
    assert(inside);
  }
  Bytes tampered = out;
  tampered[0x100] ^= 1;
  assert(!e->ops->verify(e, tampered.data(), tampered.size(), err, sizeof err));
  e->ops->free(e);

  // Read back from the built file.
  e = open_bytes(out);
  assert(e && e->ops->money(e) == 555555);
  assert(e->ops->pocket_item(e, 0, 0, &it) && it.id == 17 && it.count == 3);
  assert(e->ops->mon(e, SE_PARTY, 0, &m) && m.species == 1 && m.level == 50 && m.shiny && !std::strcmp(m.nick, "Zippo"));
  assert(m.contestStats[SE_COOL] == 200 && m.contestStats[SE_BEAUTY] == 201 && m.contestStats[SE_SHEEN] == 205);
  assert(m.moves[1] == 7 && m.held == 17 && m.evs[0] == 252 && m.hp == m.maxHp && m.maxHp == (100 + 31 + 63) * 50 / 100 + 60);
  assert(e->ops->mon(e, SE_PARTY, 1, &m) && m.hp == m.maxHp);
  assert(e->ops->mon(e, 3, 7, &m) && m.species == 4 && m.level == 30 && !std::strcmp(m.nick, "Mon4"));
  e->ops->free(e);

  // Refused: a broken block, a save of another size, a game the editor doesn't cover.
  Bytes broken = save;
  broken[0x1000] ^= 1;
  assert(!open_bytes(broken));
  Bytes small(save.begin(), save.end() - 0x200);
  assert(!open_bytes(small));
  assert(!open_bytes(save, n3ds::POKEMON_SUN_USA));  // an X save isn't a Sun one
  assert(!open_bytes(save, n3ds::POKEMON_OR_USA));   // nor an Omega Ruby one

  // The signature's parts on their published vectors, and signing on a made-up table.
  {
    uint8_t h[32];
    sha1(reinterpret_cast<const uint8_t*>("abc"), 3, h);
    const uint8_t sha1abc[] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
                               0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d};
    assert(!std::memcmp(h, sha1abc, 20));
    sha256(reinterpret_cast<const uint8_t*>("abc"), 3, h);
    const uint8_t sha256abc[] = {0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40,
                                 0xde, 0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17,
                                 0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad};
    assert(!std::memcmp(h, sha256abc, 32));
    const std::string million(1000000, 'a');  // a long input (FIPS 180's third vector, first bytes)
    sha256(reinterpret_cast<const uint8_t*>(million.data()), million.size(), h);
    assert(h[0] == 0xcd && h[1] == 0xc7 && h[2] == 0x6e && h[31] == 0xd0);
    uint8_t key[16], block[16];
    for (int i = 0; i < 16; i++) key[i] = uint8_t(i), block[i] = uint8_t(i * 0x11);
    aes128_encrypt(key, block);
    const uint8_t fips197[] = {0x69, 0xc4, 0xe0, 0xd8, 0x6a, 0x7b, 0x04, 0x30,
                               0xd8, 0xcd, 0xb7, 0x80, 0x70, 0xb4, 0xc5, 0x5a};
    assert(!std::memcmp(block, fips197, 16));
    aes128_decrypt(key, block);
    for (int i = 0; i < 16; i++) assert(block[i] == uint8_t(i * 0x11));
  }

  // Ultra Sun: u32 bag slots, 32 boxes, the reflected CRC and the signature.
  {
    const Bytes save7 = made_save7();
    assert(table_checks7(save7) && meme_verify_save(save7.data(), save7.size()));
    Bytes resigned = save7;
    meme_sign_save(resigned.data(), resigned.size());
    assert(resigned == save7);  // the same table signs the same way
    e = open_bytes(save7, n3ds::POKEMON_US_USA);
    assert(e && !std::strcmp(e->ops->title(e), "POKéMON ULTRA SUN") && e->ops == se_gen7_ops);
    assert(e->ops->money(e) == 4321 && e->ops->boxes(e) == 32 && e->ops->pockets(e) == 7);
    assert(!std::strcmp(e->ops->pocket_name(e, 2), "TMs") && !std::strcmp(e->ops->pocket_name(e, 5), "Z-CRYSTALS"));
    assert(e->ops->species_max(e) == 807);
    assert(e->ops->pocket_item(e, 0, 0, &it) && it.id == 4 && it.count == 10);
    assert(e->ops->pocket_item(e, 0, 1, &it) && it.id == 17 && it.count == 3);
    assert(e->ops->pocket_item(e, 5, 0, &it) && it.id == 776);
    assert(e->ops->mon(e, SE_PARTY, 1, &m) && m.species == 2 && e->ops->mon(e, 3, 7, &m) && m.species == 3);
    assert(e->ops->set_item(e, 0, 0, 4, 250, err, sizeof err));
    assert(!e->ops->set_item(e, 5, 0, 776, 0, err, sizeof err));     // Z-Crystals stay
    assert(!e->ops->set_item(e, 2, 0, 328, 2, err, sizeof err));     // one TM each
    assert(e->ops->set_money(e, 7654321, err, sizeof err));
    assert(e->ops->mon(e, SE_PARTY, 0, &m));
    want = m, want.level = 40, want.held = 776;                      // a Z-Crystal may be held
    assert(e->ops->set_mon(e, SE_PARTY, 0, &want, err, sizeof err));
    assert(e->ops->mon(e, 3, 8, &m));
    want = m, want.level = 60;
    assert(!e->ops->set_mon(e, 3, 8, &want, err, sizeof err));       // on a locked battle team
    assert(e->ops->mon(e, 3, 7, &m));
    want = m, want.level = 60, want.species = 5;
    assert(e->ops->set_mon(e, 3, 7, &want, err, sizeof err));
    const Bytes out7 = built(e);
    assert(table_checks7(out7) && meme_verify_save(out7.data(), out7.size()));
    assert(e->ops->verify(e, out7.data(), out7.size(), err, sizeof err));
    const auto s7 = starts7();
    for (size_t i = 0; i < SIZE7; i++) {
      if (out7[i] == save7[i]) continue;
      bool inside = i >= SIG7 && i < SIG7 + 0x80;
      for (size_t k = 0; k < s7.size() && !inside; k++)
        inside = (i >= s7[k] && i < s7[k] + USUM_BLOCKS[k] && (k == 0 || k == 4 || k == 9 || k == 14)) ||
                 i == TABLE7 + 4 + 8 * k + 6 || i == TABLE7 + 4 + 8 * k + 7;
      assert(inside);
    }
    assert(std::memcmp(&out7[SIG7], &save7[SIG7], 0x80));  // signed again
    Bytes tampered7 = out7;
    tampered7[TABLE7 + 4 + 6] ^= 1;  // a CRC changed after signing
    assert(!meme_verify_save(tampered7.data(), tampered7.size()));
    assert(!e->ops->verify(e, tampered7.data(), tampered7.size(), err, sizeof err));
    e->ops->free(e);
    e = open_bytes(out7, n3ds::POKEMON_US_USA);
    assert(e && e->ops->money(e) == 7654321);
    assert(e->ops->pocket_item(e, 0, 0, &it) && it.id == 4 && it.count == 250);
    assert(rd16(out7, 2) >> 4 == ((7u << 20 | 1u << 30 | 250u << 10) >> 20) && (out7[3] & 0x40));  // order, NEW kept
    assert(e->ops->mon(e, SE_PARTY, 0, &m) && m.level == 40 && m.held == 776);
    assert(e->ops->mon(e, 3, 7, &m) && m.species == 5 && m.level == 60);
    e->ops->free(e);
    // Refused: an unsigned save, a broken signature, the signature's block changed.
    Bytes unsigned7 = save7;
    std::fill(unsigned7.begin() + long(SIG7), unsigned7.begin() + long(SIG7 + 0x80), 0);
    assert(!open_bytes(unsigned7, n3ds::POKEMON_US_USA));
    Bytes badSig = save7;
    badSig[SIG7 + 0x50] ^= 1;
    assert(!open_bytes(badSig, n3ds::POKEMON_US_USA));
    assert(!open_bytes(save7, n3ds::POKEMON_SUN_USA));  // an Ultra Sun save isn't a Sun one
  }

  // A real save and its cart, read and changed in memory only.
  const char* realSave = std::getenv("POCKET_SAVE_EDIT_3DS_SAVE");
  const char* realCart = std::getenv("POCKET_SAVE_EDIT_3DS_CART");
  if (realSave && realCart) {
    const Bytes real = read_file(realSave);
    e = se_open_gen6(real.data(), real.size(), realCart, err, sizeof err);
    if (!e) std::fprintf(stderr, "real save refused: %s\n", err);
    if (real.size() == kSaveSizeUSUM || real.size() == kSaveSizeSM) {  // its own signature checks, and signs the same
      Bytes again = real;
      assert(meme_verify_save(real.data(), real.size()) && meme_sign_save(again.data(), again.size()) && again == real);
    }
    assert(e);
    int party = 0, boxed = 0;
    for (int i = 0; i < 6; i++) party += e->ops->mon(e, SE_PARTY, i, &m);
    for (int b = 0; b < e->ops->boxes(e); b++)
      for (int i = 0; i < 30; i++) boxed += e->ops->mon(e, b, i, &m);
    std::printf("%s: money %ld, %d in the party, %d in the boxes\n", e->ops->title(e), e->ops->money(e), party, boxed);
    assert(party >= 1);
    assert(e->ops->mon(e, SE_PARTY, 0, &m));
    const char *a1 = nullptr, *a2 = nullptr;
    assert(e->ops->abilities(e, m.species, &a1, &a2) && a1);
    std::printf("first: %s, level %d, %s, ability %s, move %s\n", e->ops->species_name(e, m.species), m.level, m.nick, a1,
                e->ops->move_name(e, m.moves[0]) ? e->ops->move_name(e, m.moves[0]) : "?");
    // Unchanged, it builds byte for byte; changed, only its blocks move.
    assert(built(e) == real);
    want = m, want.level = m.level < 100 ? m.level + 1 : 99;
    assert(e->ops->set_mon(e, SE_PARTY, 0, &want, err, sizeof err));
    assert(e->ops->set_money(e, e->ops->money(e) == 0 ? 1 : e->ops->money(e) - 1, err, sizeof err));
    const Bytes changed = built(e);
    e->ops->free(e);
    e = se_open_gen6(changed.data(), changed.size(), realCart, err, sizeof err);
    assert(e && e->ops->mon(e, SE_PARTY, 0, &m) && m.level == want.level);
    e->ops->free(e);
  }
  std::printf("save_edit_3ds: ok\n");
  return 0;
}
