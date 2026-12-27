// GPL-3.0. EDIT SAVE's moves (move_picks.h, learn_tables.h) on made-up tables: what a Pokemon learns now and later, each
// game's layouts, tables that don't read left out and said to be missing, and every bad move named at once.
#include "blz.h"
#include "contest.h"
#include "learn_tables.h"

extern "C" {
#include "gba_learn.h"
#include "pd_machines.h"
}
#include "save_tables_gen.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

using Bytes = std::vector<uint8_t>;
namespace {
void put16(Bytes &b, unsigned v) { b.push_back(uint8_t(v)), b.push_back(uint8_t(v >> 8)); }
constexpr int SPECIES = 20, MOVES = 600;

LearnTables *shown;
char nameBuf[32]; // one buffer for every name, as some games' ops have
const char *species_name(save_edit *, int id) { return id >= 1 && id <= SPECIES ? "Someone" : nullptr; }
int species_max(save_edit *) { return SPECIES; }
const char *move_name(save_edit *, int id) {
  if (id < 1 || id > MOVES)
    return nullptr;
  std::snprintf(nameBuf, sizeof nameBuf, "M%d", id);
  return nameBuf;
}
int move_max(save_edit *) { return MOVES; }
int learn_list(save_edit *, int species, int level, se_learn *out, int cap, unsigned *missing) {
  return shown->list(species, level, [](int) { return true; }, out, cap, missing);
}
bool move_info(save_edit *, int move, const char **type, int *power, int *pp) {
  *type = "NORMAL", *power = 40, *pp = move == 599 ? -1 : 20;
  return true;
}
const se_learn *find(const std::vector<se_learn> &v, int move) {
  for (const auto &l : v)
    if (l.move == move)
      return &l;
  return nullptr;
}
std::vector<se_learn> list(const LearnTables &t, int species, int level, unsigned *missing) {
  std::vector<se_learn> v(MP_CAP);
  const int n = t.list(species, level, [](int) { return true; }, v.data(), MP_CAP, missing);
  v.resize(n < 0 ? 0 : size_t(n));
  return v;
}
// Species 1 to 3 are one line. Each learns 10 S + k at level 1 + 10 k (k 0 to 4).
Bytes up_file(unsigned s, bool gen4) {
  Bytes b;
  if (s >= 1 && s <= SPECIES)
    for (unsigned k = 0; k < 5; k++) {
      const unsigned move = 10 * s + k, level = 1 + 10 * k;
      if (gen4)
        put16(b, level << 9 | move);
      else
        put16(b, move), put16(b, level);
    }
  put16(b, 0xFFFF);
  if (!gen4)
    put16(b, 0xFFFF);
  return b;
}
Bytes evo_file(unsigned s) {
  Bytes b(6 * 7, 0);
  if (s == 1 || s == 2)
    b[0] = 4, b[2] = 16, b[4] = uint8_t(s + 1);
  if (s == 6) // by beauty in Gen 4 (method 15), a level up of another kind in Gen 5's numbering, then the other way
    b[6] = 15, b[8] = 170, b[10] = 7;
  if (s == 7)
    b[0] = 16, b[2] = 160, b[4] = 8;
  if (s == 5) // a beauty no stat can reach: not one
    b[0] = 15, b[2] = 0x2C, b[3] = 1, b[4] = 6;
  return b;
}

void tables() {
  for (bool gen4 : {true, false}) {
    LearnTables t(SPECIES, MOVES);
    unsigned missing;
    assert(t.list(1, 5, [](int) { return true; }, nullptr, 0, &missing) == -1); // nothing read
    assert(t.read_up([&](unsigned s) { return up_file(s, gen4); }, gen4));
    assert(t.read_evolutions(evo_file, 7, 6, gen4 ? LearnTables::BEAUTY_GEN4 : LearnTables::BEAUTY_GEN5));
    assert(t.beauty[6] == (gen4 ? 170 : 0) && t.beauty[7] == (gen4 ? 0 : 160) && !t.beauty[5] && !t.beauty[1]);
    // Species 2 at level 15: its own first two and its first form's; its later three wait for their levels.
    auto v = list(t, 2, 15, &missing);
    assert(missing == (SE_MISS_TM | SE_MISS_TUTOR | SE_MISS_EGG));
    assert(find(v, 20) && find(v, 21) && find(v, 10) && find(v, 11) && !find(v, 12) && v.size() == 7);
    assert(find(v, 22)->level == 21 && find(v, 24)->level == 41 && find(v, 24)->how == SE_HOW_LEVEL);

    // Machines: bit 0 TM01 (move 300), bit 9 HM02 (move 19); a move learnt by level keeps its level.
    std::vector<se_learn> machines;
    for (int i = 0; i < 10; i++) {
      se_learn l{};
      l.move = uint16_t(i == 1 ? 21 : 300 + i), l.how = i < 8 ? SE_HOW_TM : SE_HOW_HM, l.number = uint8_t(i < 8 ? i + 1 : i - 7);
      machines.push_back(l);
    }
    auto personal = [](unsigned s) {
      Bytes r(0x40, 0);
      if (s == 2)
        r[0x1C] = 3, r[0x1D] = 2, r[0x38] = 1;
      return r;
    };
    assert(!t.read_machines(personal, 0x1C, {}) && (t.missing & SE_MISS_TM)); // no table found
    assert(t.read_machines(personal, 0x1C, machines));
    t.read_tutors(personal, 0x38, {520});
    t.missing &= ~unsigned(SE_MISS_TUTOR);

    // Eggs, both ways.
    if (gen4) {
      Bytes run(6, 9); // something else first
      for (unsigned x : {20001u, 400u, 401u, 20004u, 402u, 0xFFFFu, 403u})
        put16(run, x);
      assert(t.read_eggs_run(run));
      assert(!LearnTables(SPECIES, MOVES).read_eggs_run(Bytes(100, 0)));
    } else {
      auto eggs = [](unsigned s) {
        Bytes b;
        put16(b, s < 5 ? 2 : 0);
        if (s < 5)
          put16(b, s == 1 ? 400 : 404), put16(b, s == 1 ? 401 : 405);
        return b;
      };
      assert(t.read_eggs_files(eggs, false));
      assert(!LearnTables(SPECIES, MOVES).read_eggs_files([](unsigned) { return Bytes(40, 0xFF); }, false));
    }
    v = list(t, 2, 15, &missing);
    assert(!missing);
    assert(find(v, 300)->how == SE_HOW_TM && find(v, 300)->number == 1);
    assert(find(v, 309)->how == SE_HOW_HM && find(v, 309)->number == 2);
    assert(find(v, 21)->how == SE_HOW_LEVEL && find(v, 520)->how == SE_HOW_TUTOR);
    assert(find(v, 400)->how == SE_HOW_EGG && find(v, 401) && !find(v, 402)); // its first form's

    // A form with moves of its own: the species' list says it may be missing some.
    t.read_forms([](unsigned) { return up_file(7, false); }, [](int s) { return std::vector<unsigned>(s == 5 ? 1 : 0, 99); });
    list(t, 5, 5, &missing);
    assert(missing == SE_MISS_FORMS);
  }
  // Tables that aren't learnsets are refused whole.
  LearnTables bad(SPECIES, MOVES);
  assert(!bad.read_up([](unsigned) { return Bytes(64, 0x7F); }, false) && !bad.read_up([](unsigned) { return Bytes(); }, true));
  assert(!bad.read_evolutions([](unsigned) { return Bytes(42, 1); }, 7, 6, 257) && (bad.missing & SE_MISS_EARLIER));
  assert(std::all_of(bad.beauty.begin(), bad.beauty.end(), [](uint8_t b) { return !b; }));
}

void finds() {
  // The TM table: a look-alike of its prefix first, then the real one with Cut, Fly and Surf where the HMs are.
  Bytes code = {1, 2, 0x87, 3, 0x88, 3, 0, 0, 9, 9, 9, 9, 9, 9, 9, 9, 0x87, 3, 0x88, 3};
  for (unsigned v : {264u, 337u, 15u, 19u, 57u})
    put16(code, v);
  const auto t = machine_table(code, {0x87, 3, 0x88, 3}, 5, 2, MOVES);
  assert(t.size() == 5 && t[0] == 264 && t[4] == 57);
  assert(machine_table(code, {0x87, 3, 0x88, 4}, 5, 2, MOVES).empty() && machine_table(code, {0x87, 3, 0x88, 3}, 5, 1, MOVES).empty());
  // The tutors': four of six the same, one move every 4 bytes.
  const std::vector<uint16_t> known = {291, 189, 210, 196, 205, 9};
  Bytes d(10, 0);
  for (unsigned v : {291u, 189u, 500u, 501u, 205u, 9u})
    put16(d, v), put16(d, 0);
  assert(tutor_table(d, known, 4) == 10 && tutor_table(Bytes(200, 0), known, 4) == SIZE_MAX);
  // What isn't BLZ says so (dsperate/test.cpp unpacks a real stream).
  try {
    blz_unpack({1, 2, 3});
    assert(false);
  } catch (const std::runtime_error &) {
  }
}

// Evolving by beauty: what says no first, and each line it shows.
bool early; // the game stops it before the National Dex
int evo_beauty(save_edit *, int species, bool *national) {
  *national = early;
  return species == 6 ? 170 : 0;
}
void contest() {
  se_ops ops{};
  save_edit e{};
  e.ops = &ops;
  se_mon m{};
  m.species = 6, m.level = 20, m.contest = true, m.contestStats[SE_BEAUTY] = 169;
  int need = 1;
  assert(ct_state(&e, &m, &need) == CT_NONE && !need); // a game that can't say
  ops.evo_beauty = evo_beauty;
  char line[120];
  auto says = [&](int state, const char *part) {
    const int is = ct_state(&e, &m, &need);
    ct_hint(is, need, line, sizeof line);
    return is == state && std::strstr(line, part) != nullptr;
  };
  assert(says(CT_LOW, "170"));
  m.contestStats[SE_BEAUTY] = 170;
  assert(says(CT_READY, "next level up"));
  early = true;
  assert(says(CT_NATIONAL, "National Dex"));
  m.held = 229;
  assert(says(CT_EVERSTONE, "Everstone"));
  ops.gen3 = true; // where 229 is another item
  assert(says(CT_NATIONAL, "National Dex"));
  m.held = 195, m.level = 100;
  assert(says(CT_LEVEL_100, "level 100"));
  early = false, m.held = 0, m.level = 20, m.species = 7;
  assert(says(CT_NONE, "") && !*line);
  m.species = 6, m.contest = false; // a record that keeps none
  assert(says(CT_NONE, ""));
  assert(!std::strcmp(ct_name(SE_COOL), "COOL") && !std::strcmp(ct_name(SE_SHEEN), "SHEEN") && !*ct_name(SE_CONTEST));
}

void problems() {
  LearnTables t(SPECIES, MOVES);
  t.read_up([](unsigned s) { return up_file(s, false); }, false);
  t.missing = 0;
  shown = &t;
  se_ops ops{};
  ops.species_name = species_name, ops.species_max = species_max, ops.move_name = move_name, ops.move_max = move_max;
  ops.learn_list = learn_list, ops.move_info = move_info, ops.learnable = mp_learnable;
  save_edit e{};
  e.ops = &ops;
  se_mon now{}, want{};
  now.species = want.species = 2, now.level = want.level = 15;
  now.moves[0] = 20, now.moves[1] = 900, now.moves[2] = 555; // one the game hasn't, one it never learns: kept
  want = now;
  char err[200];
  mp_problem p[4];
  assert(!mp_problems(&e, &now, &want, p) && !mp_refused(&e, &now, &want, err, sizeof err));
  // Four bad ones, all named, those not in the game first.
  want.moves[0] = 23, want.moves[1] = 700, want.moves[2] = 77, want.moves[3] = 701;
  assert(mp_problems(&e, &now, &want, p) == 4 && p[0].why == MP_LATER && p[0].level == 31 && p[2].why == MP_NEVER);
  assert(mp_refused(&e, &now, &want, err, sizeof err));
  assert(!std::strcmp(err, "Not in this game: Move 700, Move 701. Can't learn yet: M23 (level 31). Can't learn in this game: M77"));
  char small[20];
  assert(mp_refused(&e, &now, &want, small, sizeof small) && std::strlen(small) == 19);
  // KEEP THE REST: a good new move stays, the bad ones go back to what it knew.
  want.moves[0] = 21, want.moves[1] = 700, want.moves[2] = 77, want.moves[3] = 0;
  want.ppUps[1] = 2;
  int n = mp_problems(&e, &now, &want, p);
  mp_keep_rest(&now, &want, p, n);
  assert(n == 2 && want.moves[0] == 21 && want.moves[1] == 900 && want.moves[2] == 555 && !want.moves[3] && !want.ppUps[1]);
  // One that can't go back anywhere leaves no gap.
  want.moves[0] = 700, want.moves[1] = 20, want.moves[2] = 900, want.moves[3] = 555;
  n = mp_problems(&e, &now, &want, p);
  mp_keep_rest(&now, &want, p, n);
  assert(want.moves[0] == 20 && want.moves[1] == 900 && want.moves[2] == 555 && !want.moves[3]);
  // PP that can't be read, and a list that's missing some: only what's certain is refused.
  want = now, want.moves[3] = 599;
  assert(mp_problems(&e, &now, &want, p) == 1 && p[0].why == MP_NO_PP);
  t.missing = SE_MISS_EGG;
  want.moves[3] = 77;
  assert(!mp_problems(&e, &now, &want, p));
  want.moves[3] = 700;
  assert(mp_problems(&e, &now, &want, p) == 1 && p[0].why == MP_NOT_HERE);
  uint16_t can[64];
  bool complete;
  assert(ops.learnable(&e, 2, 15, can, 64, &complete) == 2 && !complete);
  char how[16];
  se_learn l{};
  l.how = SE_HOW_TM, l.number = 5;
  assert(!std::strcmp(mp_how(&l, how, sizeof how), "TM05"));
  l.how = SE_HOW_LEVEL, l.level = 13;
  assert(!std::strcmp(mp_how(&l, how, sizeof how), "LV 13"));
}

// A GBA game's egg moves: a table a hack moved is read where the code points, not where the old one was left; a run is
// told from retail's; and a slot given to another Pokemon is told from a translated or rebalanced one.
void gba_eggs() {
  Bytes rom(0x1000, 0);
  auto put = [&](size_t at, std::vector<unsigned> v) {
    for (unsigned x : v)
      rom[at] = uint8_t(x), rom[at + 1] = uint8_t(x >> 8), at += 2;
  };
  put(0x200, {20001, 113, 130, 219, 204, 80, 345, 320, 174, 20004, 187, 246, 20295, 235, 75, 230, 73, 175, 55, 20298, 1, 0xFFFF});
  assert(mp_egg_table(rom.data(), rom.size(), 354, true) == 0x200);
  assert(mp_egg_table(rom.data(), rom.size(), 354, false) == 0); // nothing points at it
  put(0x800, {0x200, 0x0800});
  assert(mp_egg_table(rom.data(), rom.size(), 354, false) == 0x200);
  uint16_t egg[8];
  bool retail;
  assert(mp_egg_run(rom.data(), rom.size(), 0x200, 295, egg, 8, &retail) == 6 && retail && egg[1] == 75);
  assert(mp_egg_run(rom.data(), rom.size(), 0x200, 298, egg, 8, &retail) == 1 && !retail);
  assert(mp_egg_run(rom.data(), rom.size(), 0x200, 300, egg, 8, &retail) == 0 && !retail);
  put(0x400, {20001, 113, 130, 20004, 187, 20295, 98, 423, 0xFFFF}); // the hack's own, further on
  put(0x800, {0x400, 0x0800});
  assert(mp_egg_table(rom.data(), rom.size(), 600, false) == 0x400);
  assert(mp_egg_run(rom.data(), rom.size(), 0x400, 295, egg, 8, &retail) == 2 && !retail && egg[0] == 98);

  const uint16_t lotad[] = {1 << 9 | 310, 3 << 9 | 45, 7 << 9 | 71, 13 << 9 | 267}, shinx[] = {33, 43, 268, 209};
  const uint16_t same[] = {310, 45, 71, 55};
  assert(mp_replaced("Shinx", "Lotad", shinx, 4, lotad, 4));
  assert(!mp_replaced("LOTAD", "Lotad", shinx, 4, lotad, 4));    // itself, other moves
  assert(!mp_replaced("NENUPIOT", "Lotad", same, 4, lotad, 4)); // itself, in French
  assert(mp_replaced("Lotadx", "Lotad", shinx, 4, lotad, 4));
}

/* A GBA hack's TM / HM lists found by what they hold: retail's with other TMs, moved further on, and the CFRU games' 128. */
void gba_machines_found() {
  Bytes rom(0x40000, 0);
  auto word = [&](size_t at, uint32_t to) {
    for (int i = 0; i < 4; i++)
      rom[at + i] = uint8_t((0x08000000u + to) >> 8 * i);
  };
  auto place = [&](size_t moves, size_t sets, const uint16_t *m) {
    for (int i = 0; i < 58; i++)
      rom[moves + 2 * i] = uint8_t(m[i]), rom[moves + 2 * i + 1] = uint8_t(m[i] >> 8);
    for (int s = 0; s < 412; s++)
      for (int i = 0; i < 8; i++)
        rom[sets + 8 * s + i] = uint8_t(ST_TMHM_RS[s] >> 8 * i);
  };
  gba_machines t;
  uint16_t own[58];
  std::copy(ST_TMHM_MOVES, ST_TMHM_MOVES + 58, own);
  place(0x1000, 0x2000, own);
  assert(!gba_find_machines(rom.data(), rom.size(), 354, &t)); // nothing points at them
  word(0x100, 0x1000);
  assert(!gba_find_machines(rom.data(), rom.size(), 354, &t)); // the moves alone don't tell
  word(0x104, 0x2000);
  assert(gba_find_machines(rom.data(), rom.size(), 354, &t) && t.moves == 0x1000 && t.learnsets == 0x2000);
  assert(t.count == 58 && t.tms == 50);
  for (int s = 1; s < 412; s++)
    for (int i = 0; i < 58; i++)
      assert(gba_machine_fits(rom.data(), rom.size(), &t, s, i) == bool(ST_TMHM_RS[s] >> i & 1));
  assert(gba_machine_move(rom.data(), &t, 50) == 15 && !gba_machine_fits(rom.data(), rom.size(), &t, 0, 1));
  own[0] = 400, own[1] = 401, own[2] = 402; // a hack's own TMs, its Bulbasaur learning others
  place(0x8000, 0x9000, own);
  rom[0x9000 + 8] ^= 1;
  word(0x100, 0x8000), word(0x104, 0x9000);
  assert(gba_find_machines(rom.data(), rom.size(), 420, &t) && t.moves == 0x8000 && t.learnsets == 0x9000);
  assert(gba_machine_move(rom.data(), &t, 0) == 400 && gba_machine_fits(rom.data(), rom.size(), &t, 1, 0));
  assert(!gba_find_machines(rom.data(), rom.size(), 354, &t)); // moves the game doesn't have

  auto cfru = [&](const uint16_t *m, const uint8_t *sets, int size, int last) {
    std::fill(rom.begin(), rom.end(), 0);
    for (int i = 0; i < 128; i++)
      rom[0x1000 + 2 * i] = uint8_t(m[i]), rom[0x1001 + 2 * i] = uint8_t(m[i] >> 8);
    std::copy(sets, sets + size, rom.begin() + 0x2000);
    word(0x100, 0x1000), word(0x104, 0x2000);
    assert(gba_find_machines(rom.data(), rom.size(), last, &t) && t.moves == 0x1000 && t.learnsets == 0x2000);
    assert(t.count == 128 && t.tms == 120 && gba_machine_move(rom.data(), &t, 120) == 15);
  };
  cfru(pd_unbound_machine_moves, pd_unbound_machine_learnsets, pd_unbound_machine_learnsets_count, 1000);
  cfru(pd_radical_red_machine_moves, pd_radical_red_machine_learnsets, pd_radical_red_machine_learnsets_count, 1000);
}
} // namespace

int main() {
  gba_machines_found();
  gba_eggs();
  tables();
  finds();
  problems();
  contest();
  std::puts("PASS moves: learnt now and later, each layout, all the bad ones named");
}
