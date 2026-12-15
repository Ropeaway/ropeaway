// GPL-3.0. SAVE EDITOR's 3DS part (save_edit_3ds.cpp) on a made-up X save: X's own blocks and table, two Pokemon in
// the party and one in a box, a bag, the cart's tables made up with invented names. Each change is read back from the
// built file, the table's CRCs check, every other byte stays, and broken or unknown saves are refused.
// POCKET_SAVE_EDIT_3DS_SAVE and POCKET_SAVE_EDIT_3DS_CART name a real "main" and its cart to try (read, never written).
#include "../save_edit.h"
#include "gen6.h"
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
const struct se_ops* se_gen6_ops;  // save_edit.c's, which the test doesn't link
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
void made_tables(Gen6Tables& names, Gen6SaveTables& t) {
  names.species.assign(722, "");
  for (int i = 1; i < 722; i++) names.species[size_t(i)] = "Mon" + std::to_string(i);
  names.species[1] = "Sproutle", names.species[2] = "Bloomtle", names.species[3] = "Gruff";
  names.moves.assign(700, "");
  for (int i = 1; i < 700; i++) names.moves[size_t(i)] = "Move" + std::to_string(i);
  names.items.assign(800, "");
  for (int i = 1; i < 800; i++) names.items[size_t(i)] = "Item" + std::to_string(i);
  t.movePp.assign(700, 10);
  t.movePp[0] = 0, t.movePp[1] = 35;
  t.abilities.assign(192, "");
  for (int i = 1; i < 192; i++) t.abilities[size_t(i)] = "Ability" + std::to_string(i);
  t.personal.assign(722, Bytes(0x50, 0));
  for (auto& r : t.personal) {
    for (int s = 0; s < 6; s++) r[size_t(s)] = 50;
    r[0x12] = 127, r[0x15] = 0, r[0x18] = 1, r[0x19] = 2, r[0x20] = 1;
  }
}
save_edit* open_bytes(const Bytes& b, uint64_t id = n3ds::POKEMON_X_USA) {
  Gen6Tables names;
  Gen6SaveTables t;
  made_tables(names, t);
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
Bytes read_file(const char* path) {
  std::ifstream f(path, std::ios::binary);
  return Bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
}  // namespace

int main() {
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
  want.held = 17;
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
  assert(!open_bytes(save, n3ds::POKEMON_SUN_USA));
  assert(!open_bytes(save, n3ds::POKEMON_OR_USA));  // an X save isn't an Omega Ruby one

  // A real save and its cart, read and changed in memory only.
  const char* realSave = std::getenv("POCKET_SAVE_EDIT_3DS_SAVE");
  const char* realCart = std::getenv("POCKET_SAVE_EDIT_3DS_CART");
  if (realSave && realCart) {
    const Bytes real = read_file(realSave);
    e = se_open_gen6(real.data(), real.size(), realCart, err, sizeof err);
    if (!e) std::fprintf(stderr, "real save refused: %s\n", err);
    assert(e);
    int party = 0, boxed = 0;
    for (int i = 0; i < 6; i++) party += e->ops->mon(e, SE_PARTY, i, &m);
    for (int b = 0; b < 31; b++)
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
