// GPL-3.0, see ../NOTICE. The learnsets of DS and 3DS carts (learn_tables.h).
#include "learn_tables.h"

#include <algorithm>
#include <cstring>

namespace {
uint16_t rd16(const std::vector<uint8_t> &b, size_t at) { return uint16_t(b[at] | b[at + 1] << 8); }
constexpr int SMEARGLE = 235, SKETCH = 166, STRUGGLE = 165, CHATTER = 448, EVOLUTION_DEPTH = 4;
} // namespace

LearnTables::LearnTables(int speciesCount, int moveCount) : species(speciesCount), moves(moveCount) {
  const size_t n = size_t(species) + 1;
  up.resize(n), before.assign(n, 0), machines.resize(n), tutors.resize(n), eggs.resize(n), forms.assign(n, false);
  beauty.assign(n, 0);
}

static std::vector<LearnTables::Up> up_moves(const std::vector<uint8_t> &f, bool gen4, int moves, bool *ok) {
  std::vector<LearnTables::Up> out;
  *ok = false;
  for (size_t at = 0; at + 2 <= f.size();) {
    unsigned move = rd16(f, at), level;
    if (move == 0xFFFF) {
      *ok = true;
      break;
    }
    if (gen4)
      level = move >> 9, move &= 0x1FF, at += 2;
    else if (at + 4 <= f.size())
      level = rd16(f, at + 2), at += 4;
    else
      return out;
    if (level > 100 || !move || int(move) > moves)
      return out;
    out.push_back({uint16_t(move), uint8_t(level)});
  }
  *ok |= gen4 && !out.empty(); // Gen 4's longest sets fill their file
  // Lowest level first: a move learnt twice is had from the first.
  std::stable_sort(out.begin(), out.end(), [](const auto &a, const auto &b) { return a.level < b.level; });
  return out;
}

bool LearnTables::read_up(const Member &file, bool gen4) {
  int good = 0;
  for (int s = 1; s <= species; s++) {
    bool ok;
    up[size_t(s)] = up_moves(file(unsigned(s)), gen4, moves, &ok);
    good += ok && !up[size_t(s)].empty();
    if (!ok) // one that doesn't read says nothing
      up[size_t(s)].clear();
  }
  // Every species learns something by itself, and a first form more than one thing. A few may be blank (a hack's gaps).
  if (good >= species * 9 / 10 && up[1].size() >= 4)
    return true;
  up.assign(size_t(species) + 1, {});
  return false;
}

bool LearnTables::read_evolutions(const Member &file, int count, int stride, int beautyMethod) {
  for (int s = 1; s <= species; s++) {
    const Bytes f = file(unsigned(s));
    for (int i = 0; i < count && size_t(i + 1) * size_t(stride) <= f.size(); i++) {
      const size_t at = size_t(i) * size_t(stride);
      const int to = rd16(f, at + 4);
      if (rd16(f, at) && to >= 1 && to <= species && to != s && !before[size_t(to)])
        before[size_t(to)] = uint16_t(s);
      const int need = rd16(f, at + 2);
      if (rd16(f, at) == beautyMethod && to >= 1 && to <= species && need >= 1 && need <= 255)
        beauty[size_t(s)] = uint8_t(need);
    }
  }
  if (species >= 3 && before[2] == 1 && before[3] == 2) { // the first line, in every game and hack of these
    missing &= ~unsigned(SE_MISS_EARLIER);
    return true;
  }
  before.assign(size_t(species) + 1, 0);
  beauty.assign(size_t(species) + 1, 0);
  return false;
}

bool LearnTables::read_eggs_run(const Bytes &d) {
  // From the first species' mark, a few moves, then the second line's: 20001, moves, 20004.
  for (size_t start = 0; start + 4 <= d.size(); start += 2) {
    if (rd16(d, start) != 20001)
      continue;
    size_t p = start + 2;
    while (p + 2 <= d.size() && rd16(d, p) && rd16(d, p) <= moves)
      p += 2;
    if (p < start + 6 || p + 2 > d.size() || rd16(d, p) != 20004)
      continue;
    int at = 0;
    for (p = start; p + 2 <= d.size(); p += 2) {
      const int v = rd16(d, p);
      if (v > 20000 && v <= 20000 + species)
        at = v - 20000;
      else if (at && v >= 1 && v <= moves)
        add_egg(at, v);
      else
        break; // 0xFFFF, or past the table
    }
    missing &= ~unsigned(SE_MISS_EGG);
    return true;
  }
  return false;
}

bool LearnTables::read_eggs_files(const Member &file, bool formWord) {
  const size_t head = formWord ? 4 : 2;
  std::vector<std::vector<uint16_t>> got(size_t(species) + 1);
  int filled = 0;
  for (int s = 1; s <= species; s++) {
    const Bytes f = file(unsigned(s));
    if (f.size() < head)
      continue;
    const size_t count = rd16(f, head - 2);
    if (count > 64 || head + 2 * count > f.size())
      return false;
    for (size_t i = 0; i < count; i++) {
      const int mv = rd16(f, head + 2 * i);
      if (mv > moves)
        return false;
      if (mv)
        got[size_t(s)].push_back(uint16_t(mv));
    }
    filled += !got[size_t(s)].empty();
  }
  if (got[1].empty() || filled < species / 5)
    return false;
  eggs = std::move(got);
  missing &= ~unsigned(SE_MISS_EGG);
  return true;
}

bool LearnTables::read_machines(const Member &personal, size_t offset, const std::vector<se_learn> &table) {
  if (table.empty())
    return false;
  for (int s = 1; s <= species; s++) {
    const Bytes r = personal(unsigned(s));
    for (size_t i = 0; i < table.size(); i++)
      if (offset + i / 8 < r.size() && (r[offset + i / 8] >> (i % 8) & 1))
        machines[size_t(s)].push_back(table[i]);
  }
  missing &= ~unsigned(SE_MISS_TM);
  return true;
}

void LearnTables::read_tutors(const Member &personal, size_t offset, const std::vector<uint16_t> &tutorMoves) {
  for (int s = 1; s <= species; s++) {
    const Bytes r = personal(unsigned(s));
    for (size_t i = 0; i < tutorMoves.size(); i++)
      if (offset + i / 8 < r.size() && (r[offset + i / 8] >> (i % 8) & 1))
        add_tutor(s, tutorMoves[i]);
  }
}
void LearnTables::add_tutor(int s, int move) {
  if (s < 1 || s > species || move < 1 || move > moves)
    return;
  se_learn l{};
  l.move = uint16_t(move), l.how = SE_HOW_TUTOR;
  tutors[size_t(s)].push_back(l);
}
void LearnTables::add_egg(int s, int move) {
  if (s >= 1 && s <= species && move >= 1 && move <= moves)
    eggs[size_t(s)].push_back(uint16_t(move));
}

void LearnTables::read_forms(const Member &file, const std::function<std::vector<unsigned>(int)> &numbers) {
  for (int s = 1; s <= species; s++)
    for (unsigned n : numbers(s)) {
      bool ok;
      const auto own = up_moves(file(n), false, moves, &ok);
      const auto &base = up[size_t(s)];
      if (ok && !own.empty() &&
          (own.size() != base.size() || !std::equal(own.begin(), own.end(), base.begin(), [](const Up &a, const Up &b) {
             return a.move == b.move && a.level == b.level;
           })))
        forms[size_t(s)] = true;
    }
}

int LearnTables::list(int sp, int level, const std::function<bool(int)> &has, se_learn *out, int cap,
                      unsigned *miss) const {
  *miss = 0;
  if (sp < 1 || sp > species || up[1].empty())
    return -1;
  int n = 0;
  auto put = [&](se_learn l) {
    if (has(l.move))
      n = mp_add(out, n, cap, l);
  };
  auto level_up = [&](const Up &u) {
    se_learn l{};
    l.move = u.move, l.how = SE_HOW_LEVEL, l.level = u.level;
    put(l);
  };
  // Sketch copies any move but Struggle and Chatter (a hack may take Sketch away: then it's like the others).
  if (sp == SMEARGLE && std::any_of(up[SMEARGLE].begin(), up[SMEARGLE].end(), [](const Up &u) { return u.move == SKETCH; })) {
    for (int mv = 1; mv <= moves; mv++)
      if (mv != STRUGGLE && mv != CHATTER) {
        se_learn l{};
        l.move = uint16_t(mv), l.how = SE_HOW_SKETCH;
        put(l);
      }
    return n;
  }
  if (up[size_t(sp)].empty())
    return -1;
  *miss = missing | (forms[size_t(sp)] ? unsigned(SE_MISS_FORMS) : 0u);
  int line[EVOLUTION_DEPTH], stages = 0; // itself, then what it evolved from
  for (int s = sp; s && stages < EVOLUTION_DEPTH; s = before[size_t(s)])
    line[stages++] = s;
  for (int i = 0; i < stages; i++)
    for (const Up &u : up[size_t(line[i])])
      if (u.level <= level)
        level_up(u);
  for (int i = 0; i < stages; i++)
    for (const se_learn &l : machines[size_t(line[i])])
      put(l);
  for (int i = 0; i < stages; i++)
    for (const se_learn &l : tutors[size_t(line[i])])
      put(l);
  for (int i = 0; i < stages; i++)
    for (uint16_t mv : eggs[size_t(line[i])]) {
      se_learn l{};
      l.move = mv, l.how = SE_HOW_EGG;
      put(l);
    }
  for (const Up &u : up[size_t(sp)])
    if (u.level > level)
      level_up(u);
  return n;
}

std::vector<uint16_t> machine_table(const std::vector<uint8_t> &code, const std::vector<uint8_t> &prefix, int count,
                                    int firstHm, int moves) {
  static const uint16_t HMS[3] = {15, 19, 57}; // Cut, Fly, Surf: a hack keeps the field moves
  for (auto at = code.begin();; ++at) {
    at = std::search(at, code.end(), prefix.begin(), prefix.end());
    if (at == code.end())
      return {};
    const size_t from = size_t(at - code.begin()) + prefix.size();
    if (from + size_t(count) * 2 > code.size())
      return {};
    std::vector<uint16_t> t;
    for (int i = 0; i < count; i++)
      t.push_back(rd16(code, from + size_t(i) * 2));
    bool ok = std::all_of(t.begin(), t.end(), [&](uint16_t m) { return m && m <= moves; });
    for (int i = 0; ok && firstHm >= 0 && i < 3; i++)
      ok = t[size_t(firstHm + i)] == HMS[i];
    if (ok)
      return t;
  }
}

size_t tutor_table(const std::vector<uint8_t> &d, const std::vector<uint16_t> &known, size_t stride) {
  const size_t len = known.size() * stride;
  for (size_t at = 0; at + len <= d.size(); at += 2) {
    size_t same = 0;
    for (size_t i = 0; i < known.size(); i++) {
      same += rd16(d, at + i * stride) == known[i];
      if (i == 7 && !same) // nothing alike in the first eight: not here
        break;
    }
    if (same * 2 >= known.size())
      return at;
  }
  return SIZE_MAX;
}
