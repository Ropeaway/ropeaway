// GPL-3.0. SAVE EDITOR's HeartGold / SoulSilver and Platinum part (save_edit.h): the general and PC blocks of the
// battery save, each changed where the game last saved it and its CRC-16 written again, the way the save's own footer
// checks it (pokeheartgold's and pokeplatinum's save_data.c; the Pokemon records are Gen4Reader.kt's). Species, moves, items and abilities are the
// cart's own (its personal / move NARCs and its ability names), so nothing is written that the game doesn't have.
#include "../save_edit.h"

#include "companion.h"
#include "data_gen.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <stdexcept>
#include <string>
#include <vector>

#include "../blz.h"
#include "../contest.h"
#include "../learn_tables.h"

extern "C" {
#include "pd_dex.h"
}

namespace {
using Bytes = std::vector<uint8_t>;

constexpr size_t COPY = 0x40000;
constexpr uint32_t MAGIC = 0x20060623;
constexpr int PARTY_MON = 236, BOX_MON = 136, BOXES = 18, BOX_SLOTS = 30;
constexpr int POCKETS = 8, P_KEY = 1, P_TMHM = 2;
constexpr int SPECIES_MAX = 493, MOVE_MAX = 467, FIRST_HM = 420, LAST_HM = 427;

// Where a game keeps things: its blocks (each ends in a FOOTER-byte footer: the save number, for Platinum the block's
// own count, then the size, the magic, the block id and the CRC), the general block's money / party / bag and the
// PC's boxes, and the cart's tables.
struct Layout {
  size_t general, storageOff, storage, footer;
  size_t money, partyCount, party, bag, boxBase, boxStride;
  int pockets[POCKETS];
  DsGame game;
  const char *personal, *moves, *messages;
  unsigned abilityBank;
};
const Layout JOHTO = {0xF628, 0xF700, 0x12310, 16, 0x78, 0x94, 0x98, 0x644, 0, 0x1000,
                      {165, 50, 101, 12, 40, 64, 24, 30}, DsGame::Johto, "/a/0/0/2", "/a/0/1/1", "/a/0/2/7", 720};
const Layout PLATINUM = {0xCF2C, 0xCF2C, 0x121E4, 20, 0x7C, 0x9C, 0xA0, 0x630, 4, 0xFF0,
                         {165, 50, 100, 12, 40, 64, 15, 30}, DsGame::Platinum, "/poketool/personal/pl_personal.narc",
                         "/poketool/waza/pl_waza_tbl.narc", "/msgdata/pl_msg.narc", 610};
constexpr int SPECIES_UNOWN = 201, SPECIES_SHEDINJA = 292;
const char *const POCKET_NAME[POCKETS] = {"ITEMS",   "KEY ITEMS", "TMs & HMs",  "MAIL",
                                          "MEDICINE", "BERRIES",   "POKé BALLS", "BATTLE ITEMS"};

uint16_t rd16(const uint8_t *p) { return uint16_t(p[0] | p[1] << 8); }
uint32_t rd32(const uint8_t *p) { return rd16(p) | uint32_t(rd16(p + 2)) << 16; }
void wr16(uint8_t *p, unsigned v) { p[0] = uint8_t(v), p[1] = uint8_t(v >> 8); }
void wr32(uint8_t *p, uint32_t v) { wr16(p, v & 0xFFFF), wr16(p + 2, v >> 16); }
void say(char *err, size_t n, const char *why) {
  if (err && n)
    std::snprintf(err, n, "%s", why);
}

uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= uint16_t(p[i] << 8);
    for (int b = 0; b < 8; b++)
      crc = uint16_t(crc & 0x8000 ? crc << 1 ^ 0x1021 : crc << 1);
  }
  return crc;
}

// The block at BASE (SIZE with its FOOTER-byte footer): its save number, or -1 when the footer doesn't check.
long block_number(const uint8_t *save, size_t saveSize, size_t base, size_t size, size_t footer) {
  if (base + size > saveSize)
    return -1;
  const uint8_t *f = save + base + size - footer;
  if (rd32(f + footer - 12) != size || rd32(f + footer - 8) != MAGIC ||
      rd16(f + footer - 2) != crc16(save + base, size - footer))
    return -1;
  return long(rd32(f));
}
// The newer copy of a block that checks, or SIZE_MAX.
size_t active(const uint8_t *save, size_t saveSize, size_t off, size_t size, size_t footer) {
  long a = block_number(save, saveSize, off, size, footer), b = block_number(save, saveSize, COPY + off, size, footer);
  if (a < 0 && b < 0)
    return SIZE_MAX;
  return b > a ? COPY + off : off;
}

// The cart's file system (map_art.cpp's).
Bytes rom_file(const uint8_t *data, size_t size, const std::string &path) {
  struct View {
    const uint8_t *d;
    size_t n;
    size_t size() const { return n; }
    const uint8_t *data() const { return d; }
    uint8_t operator[](size_t i) const { return d[i]; }
    const uint8_t *begin() const { return d; }
  } rom{data, size};
  auto r16 = [&](size_t p) { return p + 2 <= rom.size() ? rd16(rom.data() + p) : throw std::runtime_error("rom"); };
  auto r32 = [&](size_t p) { return p + 4 <= rom.size() ? rd32(rom.data() + p) : throw std::runtime_error("rom"); };
  size_t fnt = r32(0x40);
  unsigned id = 0xF000;
  size_t begin = 1;
  while (begin < path.size()) {
    size_t end = path.find('/', begin);
    std::string name = path.substr(begin, end - begin);
    size_t entry = fnt + (id & 0xFFF) * 8, p = fnt + r32(entry);
    unsigned next = r16(entry + 4);
    bool found = false;
    for (;;) {
      if (p >= rom.size())
        throw std::runtime_error("fnt");
      int len = rom[p++];
      if (!len)
        break;
      int n = len & 127;
      if (p + n > rom.size())
        throw std::runtime_error("fnt");
      std::string label(rom.begin() + p, rom.begin() + p + n);
      p += n;
      unsigned value = (len & 128) ? r16(p) : next++;
      if (len & 128)
        p += 2;
      if (label == name) {
        id = value, found = true;
        break;
      }
    }
    if (!found)
      throw std::runtime_error("missing file");
    if (end == std::string::npos)
      break;
    begin = end + 1;
  }
  size_t fat = r32(0x48) + id * 8, start = r32(fat), end = r32(fat + 4);
  if (end < start || end > rom.size())
    throw std::runtime_error("fat");
  return Bytes(rom.begin() + start, rom.begin() + end);
}
Bytes narc_member(const Bytes &narc, unsigned id) {
  if (narc.size() < 16 || std::memcmp(narc.data(), "NARC", 4))
    throw std::runtime_error("narc");
  auto r16 = [&](size_t p) { return p + 2 <= narc.size() ? rd16(narc.data() + p) : throw std::runtime_error("narc"); };
  auto r32 = [&](size_t p) { return p + 4 <= narc.size() ? rd32(narc.data() + p) : throw std::runtime_error("narc"); };
  size_t fat = r16(12);
  if (id >= r16(fat + 8))
    throw std::runtime_error("member");
  size_t offsets = fat + 12 + id * 8, btnf = fat + r32(fat + 4), base = btnf + r32(btnf + 4) + 8;
  size_t a = r32(offsets), b = r32(offsets + 4);
  if (b < a || base + b > narc.size())
    throw std::runtime_error("member");
  return Bytes(narc.begin() + long(base + a), narc.begin() + long(base + b));
}
unsigned narc_count(const Bytes &narc) {
  if (narc.size() < 16)
    return 0;
  size_t fat = rd16(narc.data() + 12);
  return fat + 10 <= narc.size() ? rd16(narc.data() + fat + 8) : 0;
}

// An ARM9 overlay as the game loads it, and the ARM9 program itself, unpacked (map_art.cpp's ds_overlay / ds_arm9, without
// a copy of the whole cart).
Bytes rom_overlay(const uint8_t *rom, size_t size, unsigned id) {
  auto r32 = [&](size_t p) { return p + 4 <= size ? rd32(rom + p) : throw std::runtime_error("rom"); };
  if (r32(0x54) < (id + 1) * 32)
    throw std::runtime_error("no such overlay");
  const size_t entry = r32(0x50) + id * 32, fat = r32(0x48) + size_t(r32(entry + 0x18)) * 8;
  const size_t start = r32(fat), end = r32(fat + 4);
  if (end <= start || end > size || end - start > (4u << 20))
    throw std::runtime_error("bad overlay");
  const Bytes d(rom + start, rom + end);
  return r32(entry + 0x1C) >> 24 & 1 ? blz_unpack(d) : d;
}
Bytes rom_arm9(const uint8_t *rom, size_t size) {
  const size_t off = rd32(rom + 0x20), len = rd32(rom + 0x2C);
  const uint32_t ram = rd32(rom + 0x28);
  if (off > size || len > size - off)
    throw std::runtime_error("bad ARM9");
  Bytes raw(rom + off, rom + off + len);
  for (size_t i = 0x1C; i + 8 <= raw.size(); i += 4) {
    if (rd32(&raw[i]) != 0xDEC00621u || rd32(&raw[i + 4]) != 0x2106C0DEu)
      continue;
    const uint32_t end = rd32(&raw[i - 0x1C + 0x14]);
    if (!end)
      return raw;
    if (end < ram + 8 || end - ram > raw.size())
      throw std::runtime_error("bad ARM9");
    Bytes out = blz_unpack(Bytes(raw.begin(), raw.begin() + long(end - ram)));
    out.insert(out.end(), raw.begin() + long(end - ram), raw.end());
    return out;
  }
  return raw;
}

// ---- What the Pokemon learn (learn_tables.h) ----
// An archive's files by number, empty where there's none.
LearnTables::Member members(Bytes narc) {
  return [narc = std::move(narc)](unsigned id) { return id < narc_count(narc) ? narc_member(narc, id) : Bytes(); };
}
// One table's reading: a cart without it, or with it somewhere else, keeps the rest (LearnTables says what's missing).
template <class F> void try_read(F read) {
  try {
    read();
  } catch (const std::exception &) {
  }
}
// TM01 on from table entries [0, TMS), then the HMs.
std::vector<se_learn> machines_of(const std::vector<uint16_t> &t, size_t tms) {
  std::vector<se_learn> out;
  for (size_t i = 0; i < t.size(); i++) {
    se_learn l{};
    l.move = t[i], l.how = i < tms ? SE_HOW_TM : SE_HOW_HM, l.number = uint8_t(i < tms ? i + 1 : i - tms + 1);
    out.push_back(l);
  }
  return out;
}
constexpr int VOLT_TACKLE = 344, PICHU = 172;

// Platinum's 38 tutor moves in its field overlay's order; HeartGold / SoulSilver have them and 14 more.
const std::vector<uint16_t> G4_TUTORS = {
    291, 189, 210, 196, 205, 9,   7,   276, 8,   442, 401, 466, 380, 173, 180, 314, 270, 283, 200, 246, 235, 324, 428, 410, 414, 441,
    239, 402, 334, 393, 387, 340, 271, 257, 282, 389, 129, 253, 162, 220, 81,  366, 356, 388, 277, 272, 215, 67,  143, 335, 450, 29};
LearnTables learn4(const uint8_t *rom, size_t size, bool johto) {
  LearnTables t(SPECIES_MAX, MOVE_MAX);
  bool up = false;
  try_read([&] {
    up = t.read_up(members(rom_file(rom, size, johto ? "/a/0/3/3" : "/poketool/personal/wotbl.narc")), true);
  });
  if (!up)
    return t;
  const auto personal = members(rom_file(rom, size, johto ? "/a/0/0/2" : "/poketool/personal/pl_personal.narc"));
  try_read([&] {
    t.read_evolutions(members(rom_file(rom, size, johto ? "/a/0/3/4" : "/poketool/personal/evo.narc")), 7, 6,
                      LearnTables::BEAUTY_GEN4);
  });
  try_read([&] {
    const Bytes prefix = johto ? Bytes{0x1E, 0, 0x32, 0} : Bytes{0xD1, 0, 0xD2, 0, 0xD3, 0, 0xD4, 0};
    t.read_machines(personal, 0x1C, machines_of(machine_table(rom_arm9(rom, size), prefix, 100, 92, MOVE_MAX), 92));
  });
  try_read([&] {
    if (t.read_eggs_run(johto ? narc_member(rom_file(rom, size, "/a/2/2/9"), 0) : rom_overlay(rom, size, 5)))
      t.add_egg(PICHU, VOLT_TACKLE); // the Light Ball's
  });
  try_read([&] {
    const std::vector<uint16_t> known(G4_TUTORS.begin(), johto ? G4_TUTORS.end() : G4_TUTORS.begin() + 38);
    const size_t stride = johto ? 4 : 12, bytes = johto ? 8 : 5;
    const Bytes field = rom_overlay(rom, size, johto ? 1 : 5);
    const size_t at = tutor_table(field, known, stride);
    if (at == SIZE_MAX)
      return;
    std::vector<uint16_t> moves;
    for (size_t i = 0; i < known.size(); i++)
      moves.push_back(rd16(&field[at + i * stride]));
    // Who can learn them: Platinum's bits right after the moves, HeartGold / SoulSilver's in a file of their own.
    const Bytes fits = johto ? rom_file(rom, size, "/fielddata/wazaoshie/waza_oshie.bin")
                             : Bytes(field.begin() + long(at + known.size() * stride), field.end());
    if (fits.size() < SPECIES_MAX * bytes)
      return;
    t.read_tutors(
        [&](unsigned s) { return Bytes(fits.begin() + long((s - 1) * bytes), fits.begin() + long(s * bytes)); }, 0, moves);
    // The tutors with one move each: the starters' last forms' and the Dragons'.
    static const int LAST[3][5] = {{338, 3, 154, 254, 389}, {307, 6, 157, 257, 392}, {308, 9, 160, 260, 395}};
    for (const auto &l : LAST)
      for (int k = 1; k < 5; k++)
        t.add_tutor(l[k], l[0]);
    for (int s = 1; s <= SPECIES_MAX; s++) {
      const Bytes r = personal(unsigned(s));
      if (r.size() > 7 && (r[6] == 16 || r[7] == 16))
        t.add_tutor(s, 434);
    }
    t.missing &= ~unsigned(SE_MISS_TUTOR);
  });
  for (int s : {386, 413, 479, 487, 492}) // the species whose forms the editor doesn't tell apart
    t.forms[size_t(s)] = true;
  return t;
}

const std::vector<uint16_t> TYPE_TUTORS = {520, 519, 518, 338, 307, 308, 434};
// Black 2 / White 2's four tutors, each its own bits in the personal record (0x3C, 0x40, 0x44, 0x48).
const std::vector<uint16_t> G5_TUTORS[4] = {
    {450, 343, 162, 530, 324, 442, 402, 529, 340, 67, 441, 253, 9, 7, 8},
    {277, 335, 414, 492, 356, 393, 334, 387, 276, 527, 196, 401, 399, 428, 406, 304, 231},
    {20, 173, 282, 235, 257, 272, 215, 366, 143, 220, 202, 409, 355},
    {380, 388, 180, 495, 270, 271, 478, 472, 283, 200, 278, 289, 446, 214, 285}};
LearnTables learn5(const uint8_t *rom, size_t size, bool sequel, int species, int moves) {
  LearnTables t(species, moves);
  bool up = false;
  LearnTables::Member learnsets;
  try_read([&] {
    learnsets = members(rom_file(rom, size, "/a/0/1/8"));
    up = t.read_up(learnsets, false);
  });
  if (!up)
    return t;
  const auto personal = members(rom_file(rom, size, "/a/0/1/6"));
  try_read([&] { t.read_evolutions(members(rom_file(rom, size, "/a/0/1/9")), 7, 6, LearnTables::BEAUTY_GEN5); });
  try_read([&] {
    // The program keeps TM01 to TM92, the six HMs, then TM93 to TM95; the bits go TMs, then HMs.
    std::vector<uint16_t> a = machine_table(rom_arm9(rom, size), {0x87, 0x03, 0x88, 0x03}, 101, 92, moves);
    if (a.empty())
      return;
    std::rotate(a.begin() + 92, a.begin() + 98, a.end());
    t.read_machines(personal, 0x28, machines_of(a, 95));
  });
  try_read([&] {
    if (t.read_eggs_files(members(rom_file(rom, size, sequel ? "/a/1/2/4" : "/a/1/2/3")), false))
      t.add_egg(PICHU, VOLT_TACKLE);
  });
  t.read_tutors(personal, 0x38, TYPE_TUTORS);
  for (const auto &own : {std::pair<int, int>{647, 548}, {648, 547}}) // the two taught by their own events
    t.add_tutor(own.first, own.second);
  if (!sequel) {
    t.missing &= ~unsigned(SE_MISS_TUTOR);
  } else {
    try_read([&] {
      // The cart's own list, in its groups' order (a hack swaps some), where it can be found.
      const int order[4] = {2, 0, 3, 1};
      std::vector<uint16_t> known;
      for (int g : order)
        known.insert(known.end(), G5_TUTORS[g].begin(), G5_TUTORS[g].end());
      const Bytes shop = rom_overlay(rom, size, 36);
      const size_t at = tutor_table(shop, known, 12);
      if (at == SIZE_MAX)
        return;
      size_t i = 0;
      for (int g : order) {
        std::vector<uint16_t> own;
        for (size_t k = 0; k < G5_TUTORS[g].size(); k++)
          own.push_back(rd16(&shop[at + 12 * i++]));
        t.read_tutors(personal, 0x3C + 4 * size_t(g), own);
      }
      t.missing &= ~unsigned(SE_MISS_TUTOR);
    });
  }
  t.read_forms(learnsets, [&](int s) {
    std::vector<unsigned> files;
    const Bytes r = personal(unsigned(s));
    if (r.size() > 0x20 && rd16(&r[0x1C]))
      for (unsigned k = 1; k < r[0x20]; k++)
        files.push_back(rd16(&r[0x1C]) + k - 1);
    return files;
  });
  return t;
}

std::string char_text(uint16_t code) {
  for (const auto &c : pd_ds_data::chars)
    if (c.code == code)
      return c.text;
  return "";
}
// A Gen 4 message bank's lines (Gen4Text.kt).
std::vector<std::string> bank_lines(const Bytes &bank) {
  std::vector<std::string> lines;
  if (bank.size() < 4)
    return lines;
  size_t count = rd16(bank.data());
  unsigned key = rd16(bank.data() + 2);
  for (size_t i = 0; i < count; i++) {
    size_t rec = 4 + i * 8;
    if (rec + 8 > bank.size())
      break;
    uint32_t mask = (765u * uint32_t(i + 1) * key) & 0xFFFF, rep = mask | mask << 16;
    size_t start = rd32(bank.data() + rec) ^ rep, length = rd32(bank.data() + rec + 4) ^ rep;
    std::string line;
    if (start <= bank.size() && length <= (bank.size() - start) / 2) {
      uint16_t k = uint16_t(0x91BD3u * uint32_t(i + 1));
      for (size_t j = 0; j < length; j++) {
        uint16_t c = rd16(bank.data() + start + 2 * j) ^ k;
        k = uint16_t(k + 0x493D);
        if (c == 0xFFFF)
          break;
        if (c >= 0xFFFE)
          continue;
        line += char_text(c);
      }
    }
    lines.push_back(line);
  }
  return lines;
}

std::string nick_text(const uint8_t *p) {
  std::string out;
  for (int i = 0; i < 11; i++) {
    uint16_t v = rd16(p + 2 * i);
    if (v == 0xFFFF)
      break;
    out += char_text(v);
  }
  return out;
}
// UTF-8 to the game's codes (10 at most, then the terminator): false for a letter the game has none of.
bool encode_nick(const char *s, uint8_t out[22]) {
  int n = 0;
  while (*s) {
    if (n >= 10)
      return false;
    size_t best = 0;
    uint16_t code = 0;
    for (const auto &c : pd_ds_data::chars) {
      size_t len = std::strlen(c.text);
      if (len > best && c.text[0] != '\\' && !std::strncmp(s, c.text, len))
        best = len, code = c.code;
    }
    if (!best)
      return false;
    wr16(out + 2 * n++, code);
    s += best;
  }
  if (!n)
    return false;
  for (int i = n; i < 11; i++)
    wr16(out + 2 * i, 0xFFFF);
  return true;
}

void crypt(uint8_t *p, size_t n, uint32_t seed) {
  for (size_t i = 0; i + 1 < n; i += 2) {
    seed = seed * 0x41C64E6Du + 0x6073u;
    wr16(p + i, rd16(p + i) ^ (seed >> 16));
  }
}

// One record, its blocks decrypted and put in A, B, C, D order.
struct Mon {
  uint8_t head[8];
  uint8_t data[128];
  uint8_t party[100];
  bool ok;
  uint8_t *A() { return data; }
  uint8_t *B() { return data + 32; }
  uint8_t *C() { return data + 64; }
  uint8_t *D() { return data + 96; }
};
// BALL: the record's 0x83 (block D's 0x1B), and HeartGold / SoulSilver's 0x86 (D's 0x1E) for their own balls (the Apricorn
// ones and the SPORT BALL, 17 to 24), with 0x83 a POKé BALL then so Platinum reads one (pokeheartgold's
// MON_DATA_POKEBALL / MON_DATA_EGG_MET_LOCATION's neighbours; PKHeX's PK4.Ball).
constexpr int BALL_POKE = 4, BALL_HGSS_FIRST = 17;
int ball_in(Mon &m, bool johto) {
  int hgss = johto ? m.D()[0x1E] : 0;
  return hgss ? hgss : m.D()[0x1B];
}
void set_ball(Mon &m, bool johto, int ball) {
  m.D()[0x1B] = uint8_t(johto && ball >= BALL_HGSS_FIRST ? BALL_POKE : ball);
  if (johto)
    m.D()[0x1E] = uint8_t(ball);
}
int ball_list(int last, int *out, int cap) {
  static const int order[] = {4, 3, 2, 1, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
                              17, 18, 19, 20, 21, 22, 23, 24, 25};
  int k = 0;
  for (int b : order)
    if (b <= last && k < cap)
      out[k++] = b;
  return k;
}
bool ball_offered(save_edit *e, int ball) {
  int list[32];
  int k = se_balls(e, list, 32);
  return std::find(list, list + k, ball) != list + k;
}
uint16_t sum128(const uint8_t *p) {
  uint16_t s = 0;
  for (int i = 0; i < 128; i += 2)
    s = uint16_t(s + rd16(p + i));
  return s;
}
Mon decode(const uint8_t *r, bool party, size_t partyLen = 100) {
  Mon m{};
  std::memcpy(m.head, r, 8);
  uint32_t pid = rd32(r);
  uint8_t shuffled[128];
  std::memcpy(shuffled, r + 8, 128);
  if (!(rd16(r + 4) & 2))
    crypt(shuffled, 128, rd16(r + 6));
  const char *order = pd_ds_data::orders[((pid >> 13) & 31) % 24];
  for (int i = 0; i < 4; i++)
    std::memcpy(m.data + 32 * (order[i] - 'A'), shuffled + 32 * i, 32);
  m.ok = sum128(m.data) == rd16(r + 6);
  if (party) {
    std::memcpy(m.party, r + BOX_MON, partyLen);
    if (!(rd16(r + 4) & 1))
      crypt(m.party, partyLen, pid);
  }
  return m;
}
void encode(const Mon &m, uint8_t *r, bool party, size_t partyLen = 100) {
  uint32_t pid = rd32(m.head);
  uint16_t sum = sum128(m.data);
  std::memcpy(r, m.head, 8);
  wr16(r + 4, rd16(m.head + 4) & ~7u); // encrypted, not a bad egg
  wr16(r + 6, sum);
  const char *order = pd_ds_data::orders[((pid >> 13) & 31) % 24];
  for (int i = 0; i < 4; i++)
    std::memcpy(r + 8 + 32 * i, m.data + 32 * (order[i] - 'A'), 32);
  crypt(r + 8, 128, sum);
  if (party) {
    std::memcpy(r + BOX_MON, m.party, partyLen);
    crypt(r + BOX_MON, partyLen, pid);
  }
}

bool is_shiny(uint32_t pid, uint32_t ot) { return ((ot >> 16) ^ (ot & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < 8; }
int unown_letter(uint32_t p) {
  return int((((p >> 24) & 3) << 6 | ((p >> 16) & 3) << 4 | ((p >> 8) & 3) << 2 | (p & 3)) % 28);
}
int nature_up(int n) { return n / 5 == n % 5 ? -1 : n / 5 + 1; }
int nature_down(int n) { return n / 5 == n % 5 ? -1 : n % 5 + 1; }
bool stat_forms(int species) {
  return species == 386 || species == 413 || species == 479 || species == 487 || species == 492;
}

struct G4 {
  const Layout *lay = &JOHTO;
  Bytes raw;
  size_t general = 0, storage = 0; // the active copies' offsets in RAW
  Bytes gen, sto;                  // their bytes, as edited
  std::vector<std::array<uint8_t, 28>> personal;
  std::vector<uint8_t> movePp; // 0 = no such move
  std::vector<std::string> abilityNames;
  std::string title;
  LearnTables learn;
};
G4 *G(save_edit *e) { return static_cast<G4 *>(e->impl); }

const char *species_name(save_edit *e, int id) {
  if (id < 1 || id > SPECIES_MAX)
    return nullptr;
  const char *s = ds_species(id, G(e)->lay->game);
  return *s && std::strcmp(s, "?") ? s : nullptr;
}
int species_max(save_edit *) { return SPECIES_MAX; }
const char *move_name(save_edit *e, int id) {
  if (id < 1 || id > MOVE_MAX || size_t(id) >= G(e)->movePp.size() || !G(e)->movePp[size_t(id)])
    return nullptr;
  const char *s = ds_move(id, G(e)->lay->game);
  return *s && std::strcmp(s, "?") ? s : nullptr;
}
int move_max(save_edit *) { return MOVE_MAX; }
const char *item_name(save_edit *e, int id) {
  if (id < 1)
    return nullptr;
  const char *s = ds_item(id, G(e)->lay->game);
  return *s && std::strcmp(s, "?") ? s : nullptr;
}
int item_max(save_edit *e) {
  return int(G(e)->lay->game == DsGame::Johto ? std::size(pd_ds_data::johtoItems) : std::size(pd_ds_data::items)) - 1;
}
// Items a Pokemon can hold: everything up to the TMs but Mail, and the Apricorn balls.
bool holdable(save_edit *e, int id) {
  return item_name(e, id) && ((id >= 1 && id <= 327 && !(id >= 137 && id <= 148)) || (id >= 492 && id <= 500));
}
const uint8_t *base_stats(G4 *g, int species) {
  return species >= 1 && size_t(species) < g->personal.size() ? g->personal[size_t(species)].data() : nullptr;
}
int growth_rate(G4 *g, int species) {
  const uint8_t *b = base_stats(g, species);
  return b && b[19] < 6 ? b[19] : -1;
}
int level_for(int rate, uint32_t exp) {
  int level = 1;
  while (level < 100 && pd_exp_at(rate, level + 1) <= long(exp))
    level++;
  return level;
}
const char *ability_name(G4 *g, int id) {
  return id > 0 && size_t(id) < g->abilityNames.size() && !g->abilityNames[size_t(id)].empty()
             ? g->abilityNames[size_t(id)].c_str()
             : nullptr;
}
bool abilities(save_edit *e, int species, const char **first, const char **second) {
  G4 *g = G(e);
  const uint8_t *b = base_stats(g, species);
  if (!b)
    return false;
  *first = ability_name(g, b[22]);
  *second = b[23] && b[23] != b[22] ? ability_name(g, b[23]) : nullptr;
  return *first != nullptr;
}

uint8_t *record(G4 *g, int box, int slot) {
  if (box == SE_PARTY)
    return slot >= 0 && slot < 6 && uint32_t(slot) < rd32(g->gen.data() + g->lay->partyCount)
               ? g->gen.data() + g->lay->party + size_t(slot) * PARTY_MON
               : nullptr;
  if (box < 0 || box >= BOXES || slot < 0 || slot >= BOX_SLOTS)
    return nullptr;
  return g->sto.data() + g->lay->boxBase + size_t(box) * g->lay->boxStride + size_t(slot) * BOX_MON;
}
bool empty_record(const uint8_t *r) {
  for (int i = 0; i < BOX_MON; i++)
    if (r[i])
      return false;
  return true;
}

// The contest stats and sheen, a byte each after the EVs (Gen 4 and 5: the record's 0x1E to 0x23).
constexpr int CONTEST_AT = 0x16; // in block A
void get_contest(Mon &m, se_mon *out) {
  out->contest = true;
  for (int i = 0; i < SE_CONTEST; i++)
    out->contestStats[i] = m.A()[CONTEST_AT + i];
}
void set_contest(Mon &m, const se_mon *want) {
  for (int i = 0; want->contest && i < SE_CONTEST; i++)
    m.A()[CONTEST_AT + i] = uint8_t(want->contestStats[i]);
}

bool get_mon(save_edit *e, int box, int slot, se_mon *out) {
  G4 *g = G(e);
  const uint8_t *r = record(g, box, slot);
  if (!r || empty_record(r) || (rd16(r + 4) & 4))
    return false;
  Mon m = decode(r, box == SE_PARTY);
  int species = rd16(m.A());
  if (!m.ok || species < 1 || species > SPECIES_MAX)
    return false;
  *out = se_mon{};
  out->species = species;
  out->held = rd16(m.A() + 2);
  uint32_t exp = rd32(m.A() + 8), iv = rd32(m.B() + 16);
  int rate = growth_rate(g, species);
  out->level = box == SE_PARTY ? m.party[4] : rate >= 0 ? level_for(rate, exp) : 0;
  for (int i = 0; i < 4; i++)
    out->moves[i] = rd16(m.B() + 2 * i);
  for (int i = 0; i < 6; i++) {
    out->evs[i] = m.A()[16 + i];
    out->ivs[i] = int(iv >> (5 * i) & 31);
  }
  out->egg = (iv >> 30) & 1;
  const uint8_t *b = base_stats(g, species);
  out->ability = b && b[23] && b[23] != b[22] && m.A()[13] == b[23] ? 1 : 0;
  uint32_t pid = rd32(m.head);
  out->nature = int(pid % 25);
  out->shiny = is_shiny(pid, rd32(m.A() + 4));
  std::snprintf(out->nick, sizeof out->nick, "%s", nick_text(m.C()).c_str());
  out->ball = ball_in(m, g->lay->game == DsGame::Johto);
  get_contest(m, out);
  if (box == SE_PARTY) {
    out->hp = rd16(m.party + 6);
    out->maxHp = rd16(m.party + 8);
  }
  return true;
}

bool new_personality(G4 *g, int species, uint32_t old, uint32_t ot, int nature, bool shiny, int abilitySlot,
                     uint32_t *out) {
  const uint8_t *b = base_stats(g, species);
  int ratio = b ? b[16] : 255;
  bool gendered = ratio > 0 && ratio < 254, twoAbilities = b && b[23] && b[23] != b[22];
  uint32_t seed = old ^ uint32_t(std::time(nullptr)) ^ 0x9E3779B9u;
  for (long tries = 0; tries < 50000000L; tries++) {
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    uint32_t p = seed;
    if (shiny) {
      uint32_t lo = p & 0xFFFF, hi = ((ot >> 16) ^ (ot & 0xFFFF) ^ lo ^ ((p >> 16) & 7)) & 0xFFFF;
      p = hi << 16 | lo;
    } else if (is_shiny(p, ot))
      continue;
    if (int(p % 25) != nature)
      continue;
    if (gendered && (((p & 0xFF) < uint32_t(ratio)) != ((old & 0xFF) < uint32_t(ratio))))
      continue;
    if (twoAbilities && int(p & 1) != abilitySlot)
      continue;
    if (species == SPECIES_UNOWN && unown_letter(p) != unown_letter(old))
      continue;
    *out = p;
    return true;
  }
  return false;
}

bool set_mon(save_edit *e, int box, int slot, const se_mon *want, char *err, size_t n) {
  G4 *g = G(e);
  uint8_t *r = record(g, box, slot);
  se_mon now;
  if (!r || !get_mon(e, box, slot, &now))
    return say(err, n, "There's no Pokemon there to change"), false;
  if (now.egg)
    return say(err, n, "Eggs aren't changed: hatch it first"), false;
  if (!species_name(e, want->species))
    return say(err, n, "That isn't a Pokemon this game has"), false;
  if (want->level < 1 || want->level > 100)
    return say(err, n, "Levels go from 1 to 100"), false;
  if (want->nature < 0 || want->nature > 24)
    return say(err, n, "That isn't a nature"), false;
  if (want->ball && want->ball != now.ball && !ball_offered(e, want->ball))
    return say(err, n, "That ball isn't one this game has"), false;
  if (!ct_allowed(want, err, n))
    return false;
  int evTotal = 0;
  for (int i = 0; i < 6; i++) {
    if (want->ivs[i] < 0 || want->ivs[i] > 31)
      return say(err, n, "IVs go from 0 to 31"), false;
    if (want->evs[i] < 0 || want->evs[i] > 255)
      return say(err, n, "An EV goes from 0 to 255"), false;
    evTotal += want->evs[i];
  }
  if (evTotal > 510)
    return say(err, n, "EVs add up to 510 at most"), false;
  int moveCount = 0;
  for (int i = 0; i < 4; i++) {
    int m = want->moves[i];
    if (!m)
      continue;
    for (int k = 0; k < i; k++)
      if (want->moves[k] == m)
        return say(err, n, "A Pokemon can't know one move twice"), false;
    moveCount++;
  }
  if (!moveCount)
    return say(err, n, "A Pokemon needs at least one move"), false;
  if (mp_refused(e, &now, want, err, n))
    return false;
  if (want->held && !holdable(e, want->held))
    return say(err, n, "That isn't an item a Pokemon can hold"), false;
  const char *a1 = nullptr, *a2 = nullptr;
  if (!abilities(e, want->species, &a1, &a2))
    return say(err, n, "This game's abilities couldn't be read"), false;
  if (want->ability && !a2)
    return say(err, n, "This Pokemon has only one ability"), false;
  int rate = growth_rate(g, want->species);
  if (rate < 0)
    return say(err, n, "This game's growth tables couldn't be read"), false;

  Mon m = decode(r, box == SE_PARTY);
  int form = m.B()[24] >> 3;
  if (box == SE_PARTY && form && stat_forms(now.species))
    return say(err, n, "This form's stats aren't known here: put it in a box to change it"), false;

  uint8_t nick[22];
  bool rename = false, nicknamed = (rd32(m.B() + 16) >> 31) & 1;
  if (std::strcmp(want->nick, now.nick)) {
    if (!encode_nick(want->nick, nick))
      return say(err, n, "That name has letters the game can't show (10 at most)"), false;
    rename = true;
    nicknamed = std::strcmp(want->nick, species_name(e, want->species));
  } else if (want->species != now.species && !nicknamed) {
    // An unnamed Pokemon takes its new species' name, as an evolution renames it.
    rename = encode_nick(species_name(e, want->species), nick);
  }

  uint32_t pid = rd32(m.head), ot = rd32(m.A() + 4);
  const uint8_t *b = base_stats(g, want->species);
  bool twoAbilities = b[23] && b[23] != b[22];
  if (want->nature != int(pid % 25) || want->shiny != is_shiny(pid, ot) ||
      (twoAbilities && int(pid & 1) != want->ability) ||
      (want->species == SPECIES_UNOWN) != (now.species == SPECIES_UNOWN)) {
    if (!new_personality(g, want->species, pid, ot, want->nature, want->shiny, want->ability, &pid))
      return say(err, n, "Couldn't find a personality with that nature"), false;
  }
  int stats[6] = {0};
  if (box == SE_PARTY) {
    for (int s = 0; s < 6; s++) {
      int v = (2 * b[s] + want->ivs[s] + want->evs[s] / 4) * want->level / 100;
      if (s == 0)
        stats[0] = want->species == SPECIES_SHEDINJA ? 1 : v + want->level + 10;
      else {
        v += 5;
        if (s == nature_up(want->nature))
          v = v * 110 / 100;
        if (s == nature_down(want->nature))
          v = v * 90 / 100;
        stats[s] = v;
      }
    }
  }

  wr32(m.head, pid);
  wr16(m.A(), unsigned(want->species));
  wr16(m.A() + 2, unsigned(want->held));
  if (want->ball && want->ball != now.ball)
    set_ball(m, g->lay->game == DsGame::Johto, want->ball);
  if (want->level != now.level || want->species != now.species || level_for(rate, rd32(m.A() + 8)) != want->level)
    wr32(m.A() + 8, uint32_t(pd_exp_at(rate, want->level)));
  m.A()[13] = want->ability ? b[23] : b[22];
  for (int i = 0; i < 6; i++)
    m.A()[16 + i] = uint8_t(want->evs[i]);
  set_contest(m, want);
  for (int i = 0; i < 4; i++) {
    int mv = want->moves[i];
    if (mv != rd16(m.B() + 2 * i)) {
      wr16(m.B() + 2 * i, unsigned(mv));
      m.B()[8 + i] = mv ? g->movePp[size_t(mv)] : 0;
      m.B()[12 + i] = 0;
    }
  }
  uint32_t iv = rd32(m.B() + 16) & (1u << 30);
  for (int i = 0; i < 6; i++)
    iv |= uint32_t(want->ivs[i]) << (5 * i);
  if (nicknamed)
    iv |= 1u << 31;
  wr32(m.B() + 16, iv);
  // Gender (from the personality, as the game works it out) and the form: a new species starts on its first form.
  int ratio = b[16];
  int gender = ratio == 255 ? 4 : ratio == 254 || (ratio && (pid & 0xFF) < uint32_t(ratio)) ? 2 : 0;
  if (want->species != now.species)
    form = want->species == SPECIES_UNOWN ? unown_letter(pid) : 0;
  m.B()[24] = uint8_t((m.B()[24] & 1) | gender | form << 3);
  if (rename)
    std::memcpy(m.C(), nick, 22);
  if (box == SE_PARTY) {
    int oldMax = rd16(m.party + 8), oldHp = rd16(m.party + 6);
    m.party[4] = uint8_t(want->level);
    for (int s = 0; s < 6; s++)
      wr16(m.party + 8 + 2 * s, unsigned(stats[s]));
    int hp = oldMax ? int(long(oldHp) * stats[0] / oldMax) : stats[0];
    if (oldHp && !hp)
      hp = 1;
    wr16(m.party + 6, unsigned(hp > stats[0] ? stats[0] : hp));
  }
  encode(m, r, box == SE_PARTY);
  e->dirty = true;
  return true;
}

int heal(save_edit *e) {
  G4 *g = G(e);
  uint32_t count = rd32(g->gen.data() + g->lay->partyCount);
  int healed = 0;
  for (uint32_t i = 0; i < count && i < 6; i++) {
    uint8_t *r = g->gen.data() + g->lay->party + i * PARTY_MON;
    Mon m = decode(r, true);
    if (!m.ok || !rd16(m.A()) || ((rd32(m.B() + 16) >> 30) & 1))
      continue;
    bool changed = rd32(m.party) || rd16(m.party + 6) != rd16(m.party + 8);
    for (int k = 0; k < 4; k++) {
      int mv = rd16(m.B() + 2 * k);
      if (mv < 1 || size_t(mv) >= g->movePp.size())
        continue;
      int base = g->movePp[size_t(mv)], full = base + base * m.B()[12 + k] / 5;
      if (m.B()[8 + k] != full)
        m.B()[8 + k] = uint8_t(full), changed = true;
    }
    if (!changed)
      continue;
    wr32(m.party, 0);
    wr16(m.party + 6, rd16(m.party + 8));
    encode(m, r, true);
    healed++;
  }
  if (healed)
    e->dirty = true;
  return healed;
}

const char *title(save_edit *e) { return G(e)->title.c_str(); }
long money(save_edit *e) { return long(rd32(G(e)->gen.data() + G(e)->lay->money)); }
long money_max(save_edit *) { return 999999; }
bool set_money(save_edit *e, long v, char *err, size_t n) {
  if (v < 0 || v > 999999)
    return say(err, n, "Money goes from 0 to 999999"), false;
  wr32(G(e)->gen.data() + G(e)->lay->money, uint32_t(v));
  e->dirty = true;
  return true;
}
long coins(save_edit *) { return -1; }
bool set_coins(save_edit *, long, char *err, size_t n) {
  return say(err, n, "Coins aren't covered for this game"), false;
}
int pockets(save_edit *) { return POCKETS; }
const char *pocket_name(save_edit *, int p) { return p >= 0 && p < POCKETS ? POCKET_NAME[p] : ""; }
int pocket_slots(save_edit *e, int p) { return p >= 0 && p < POCKETS ? G(e)->lay->pockets[p] : 0; }
uint8_t *pocket_base(G4 *g, int p) {
  size_t off = g->lay->bag;
  for (int i = 0; i < p; i++)
    off += size_t(g->lay->pockets[i]) * 4;
  return g->gen.data() + off;
}
bool pocket_item(save_edit *e, int p, int i, se_item *out) {
  if (p < 0 || p >= POCKETS || i < 0 || i >= pocket_slots(e, p))
    return false;
  const uint8_t *s = pocket_base(G(e), p) + i * 4;
  out->id = rd16(s);
  out->count = out->id ? rd16(s + 2) : 0;
  return true;
}
const char *pocket_locked(save_edit *, int p) {
  return p == P_KEY ? "Key items are the story's: the editor leaves them be" : nullptr;
}
int item_max_count(save_edit *, int p, int id) {
  if (p == P_TMHM)
    return id >= FIRST_HM && id <= LAST_HM ? 1 : 99;
  return 999;
}
bool set_item(save_edit *e, int p, int i, int id, int count, char *err, size_t n) {
  if (p < 0 || p >= POCKETS || i < 0 || i >= pocket_slots(e, p))
    return say(err, n, "There's no such bag slot"), false;
  if (pocket_locked(e, p))
    return say(err, n, pocket_locked(e, p)), false;
  se_item old;
  pocket_item(e, p, i, &old);
  if (old.id >= FIRST_HM && old.id <= LAST_HM && p == P_TMHM)
    return say(err, n, "HMs are the story's: the editor leaves them be"), false;
  uint8_t *base = pocket_base(G(e), p);
  const int slots = pocket_slots(e, p);
  if (!count || !id) {
    if (!old.id)
      return true;
    std::memmove(base + i * 4, base + (i + 1) * 4, size_t(slots - i - 1) * 4);
    wr32(base + (slots - 1) * 4, 0);
    e->dirty = true;
    return true;
  }
  if (!old.id || id != old.id)
    return say(err, n, "In DS games the editor changes how many you have, or takes an item out; it doesn't add new ones"),
           false;
  if (count < 1 || count > item_max_count(e, p, id)) {
    std::snprintf(err, n, "One stack holds 1 to %d", item_max_count(e, p, id));
    return false;
  }
  wr16(base + i * 4 + 2, unsigned(count));
  e->dirty = true;
  return true;
}
int boxes(save_edit *) { return BOXES; }
int box_slots(save_edit *) { return BOX_SLOTS; }

void finish(Bytes &out, size_t base, size_t size, size_t footer, const Bytes &block) {
  std::memcpy(out.data() + base, block.data(), size - footer);
  wr16(out.data() + base + size - 2, crc16(out.data() + base, size - footer));
}
bool verify(save_edit *e, const uint8_t *b, size_t size, char *err, size_t n) {
  G4 *g = G(e);
  const Layout &L = *g->lay;
  if (size != g->raw.size())
    return say(err, n, "The save's size changed"), false;
  if (active(b, size, 0, L.general, L.footer) != g->general ||
      active(b, size, L.storageOff, L.storage, L.footer) != g->storage)
    return say(err, n, "The game wouldn't load the changed save"), false;
  if (std::memcmp(b + g->general, g->gen.data(), L.general - L.footer) ||
      std::memcmp(b + g->storage, g->sto.data(), L.storage - L.footer))
    return say(err, n, "The save read back differently"), false;
  for (size_t i = 0; i < size; i++) {
    bool inGeneral = i >= g->general && i < g->general + L.general;
    bool inStorage = i >= g->storage && i < g->storage + L.storage;
    if (!inGeneral && !inStorage && b[i] != g->raw[i])
      return say(err, n, "A byte outside the game's save blocks changed"), false;
    // Inside them only the data and the CRC may change: the save numbers, sizes and magic stay.
    size_t at = inGeneral ? i - g->general : inStorage ? i - g->storage : 0;
    size_t blockSize = inGeneral ? L.general : L.storage;
    if ((inGeneral || inStorage) && at >= blockSize - L.footer && at < blockSize - 2 && b[i] != g->raw[i])
      return say(err, n, "The save's footer changed"), false;
  }
  return true;
}
bool build(save_edit *e, uint8_t **out, size_t *size, char *err, size_t n) {
  G4 *g = G(e);
  Bytes bytes = g->raw;
  finish(bytes, g->general, g->lay->general, g->lay->footer, g->gen);
  finish(bytes, g->storage, g->lay->storage, g->lay->footer, g->sto);
  if (!verify(e, bytes.data(), bytes.size(), err, n))
    return false;
  *out = static_cast<uint8_t *>(std::malloc(bytes.size()));
  if (!*out)
    return say(err, n, "Out of memory"), false;
  std::memcpy(*out, bytes.data(), bytes.size());
  *size = bytes.size();
  return true;
}
// The pocket an item goes in (POCKET_NAME's order), -1 for none: Gen 4's own ranges, the same in Platinum and
// HeartGold / SoulSilver (checked against both carts' full bags), with HeartGold / SoulSilver's Apricorn balls and
// their own key items after Platinum's.
int item_pocket(save_edit *e, int id) {
  enum { ITEMS, KEY, TMHM, MAIL, MEDICINE, BERRIES, BALLS, BATTLE };
  if (!item_name(e, id))
    return -1;
  const bool johto = G(e)->lay->game == DsGame::Johto;
  if ((id >= 1 && id <= 16) || (johto && id >= 492 && id <= 500))
    return BALLS;
  if (id <= 54)
    return MEDICINE;
  if (id <= 67)
    return BATTLE;
  if (id <= 136 || (id >= 213 && id <= 327))
    return ITEMS;
  if (id <= 148)
    return MAIL;
  if (id <= 212)
    return BERRIES;
  if (id <= 427)
    return TMHM;
  if (id <= (johto ? 536 : 467))
    return KEY;
  return -1;
}
void free_edit(save_edit *e) {
  delete G(e);
  delete e;
}

// The personal record starts HP, Attack, Defense, Speed, Sp. Atk, Sp. Def: se_mon's order.
bool base_six(save_edit *e, int species, int out[6]) {
  const uint8_t *b = base_stats(G(e), species);
  if (!b)
    return false;
  for (int i = 0; i < 6; i++)
    out[i] = b[i];
  return true;
}

// Diamond, Pearl and Platinum: retail's twelve and Gen 4's four (DUSK to CHERISH); HeartGold / SoulSilver add theirs.
int balls(save_edit *e, int *out, int cap) { return ball_list(G(e)->lay->game == DsGame::Johto ? 24 : 16, out, cap); }

int learn_list(save_edit *e, int species, int level, se_learn *out, int cap, unsigned *missing) {
  return G(e)->learn.list(species, level, [e](int mv) { return move_name(e, mv) != nullptr; }, out, cap, missing);
}
bool move_info(save_edit *e, int move, const char **type, int *power, int *pp) {
  if (!move_name(e, move))
    return false;
  const DsGame game = G(e)->lay->game;
  *type = pd_type_name(nullptr, ds_move_type(move, game));
  *power = ds_move_power(move, game);
  *pp = G(e)->movePp[size_t(move)];
  return true;
}

int evo_beauty(save_edit *e, int species, bool *) {
  const auto &beauty = G(e)->learn.beauty;
  return species > 0 && size_t(species) < beauty.size() ? beauty[size_t(species)] : 0;
}

const se_ops G4_OPS = {
    title,         money,      money_max,    set_money,    coins,     set_coins,  pockets,
    pocket_name,   pocket_slots, pocket_item, pocket_locked, set_item, item_max_count, boxes,
    box_slots,     get_mon,    set_mon,      heal,         species_name, species_max, move_name,
    move_max,      item_name,  item_max,     abilities,    build,     verify,     free_edit, item_pocket,
    mp_learnable,  base_six,   balls,        learn_list,   move_info,  evo_beauty, false,
};

// ---- Black / White and Black 2 / White 2 ----
// The battery save holds two copies (the second COPY5 bytes on); in each the game's blocks end in a footer (a u16
// save count, then the block's CRC-16), and a table near the copy's end keeps every block's CRC again, in block
// order, with its own CRC after it (pokemon-bw save layout, checked on real saves). The editor changes the PC's
// boxes (blocks 1 to 24), the bag (25), the party (26) and the block that keeps the money (52); each changed block's
// CRC is written in its footer and the table, the table's CRC again, and the copy is mirrored to the second one
// when the two matched.
struct Layout5 {
  size_t copy, table, tableLen, bagLen, money, moneyLen;
  DsGame game;
  unsigned abilityBank;
  int species, moves;
};
const Layout5 UNOVA = {0x24000, 0x23F00, 0x8C, 0x9C0, 0x21200, 0xEC, DsGame::Black, 182, 649, 559};
const Layout5 SEQUEL = {0x26000, 0x25F00, 0x94, 0x9EC, 0x21100, 0xF0, DsGame::Black2, 374, 649, 559};
constexpr size_t G5_PARTY_BLOCK = 0x18E00, G5_PARTY_LEN = 0x534, G5_PARTY_COUNT = 0x18E04, G5_PARTY = 0x18E08;
constexpr size_t G5_BAG = 0x18400, G5_BOXES = 0x400, G5_BOX_STRIDE = 0x1000, G5_BOX_LEN = 0xFF0;
constexpr int G5_PARTY_MON = 220, G5_PARTY_EXTRA = G5_PARTY_MON - BOX_MON, G5_BOX_COUNT = 24, G5_POCKETS = 5;
constexpr int G5_POCKET_SLOTS[G5_POCKETS] = {310, 83, 109, 48, 64};
const char *const G5_POCKET_NAME[G5_POCKETS] = {"ITEMS", "KEY ITEMS", "TMs & HMs", "MEDICINE", "BERRIES"};
constexpr int G5_FIRST_HM = 420, G5_LAST_HM = 425, G5_MONEY_BLOCK = 52, G5_BAG_BLOCK = 25, G5_PARTY_INDEX = 26;
constexpr int P5_KEY = 1, P5_TMHM = 2;
// Gen 5's own codes for the gender signs.
constexpr uint16_t G5_MALE = 0x246D, G5_FEMALE = 0x246E;

struct Block5 {
  size_t start, len;
  int index;
};

struct G5 {
  const Layout5 *lay = &UNOVA;
  DsGame game = DsGame::Black;
  Bytes raw;   // the file as read
  Bytes main;  // the first copy, as edited
  bool mirror; // the second copy matched the first: it's written the same
  std::vector<Bytes> personal; // each record (forms after the species, as the cart has them)
  std::vector<uint8_t> movePp;
  std::vector<std::string> abilityNames;
  std::string title;
  int speciesMax = 649, moveMax = 559;
  LearnTables learn;
};
G5 *G5_(save_edit *e) { return static_cast<G5 *>(e->impl); }

std::vector<Block5> g5_blocks(const Layout5 &L) {
  std::vector<Block5> b;
  for (int i = 0; i < G5_BOX_COUNT; i++)
    b.push_back({G5_BOXES + size_t(i) * G5_BOX_STRIDE, G5_BOX_LEN, 1 + i});
  b.push_back({G5_BAG, L.bagLen, G5_BAG_BLOCK});
  b.push_back({G5_PARTY_BLOCK, G5_PARTY_LEN, G5_PARTY_INDEX});
  b.push_back({L.money, L.moneyLen, G5_MONEY_BLOCK});
  return b;
}
// Do the blocks the editor changes, and the table, check in the copy at C?
bool g5_checks(const Layout5 &L, const uint8_t *c) {
  for (const Block5 &b : g5_blocks(L)) {
    uint16_t crc = crc16(c + b.start, b.len);
    if (rd16(c + b.start + b.len + 2) != crc || rd16(c + L.table + 2 * size_t(b.index)) != crc)
      return false;
  }
  return rd16(c + L.table + L.tableLen + 0xE) == crc16(c + L.table, L.tableLen);
}

void put_utf8(std::string &out, unsigned c) {
  if (c < 0x80)
    out += char(c);
  else if (c < 0x800)
    out += char(0xC0 | c >> 6), out += char(0x80 | (c & 63));
  else
    out += char(0xE0 | c >> 12), out += char(0x80 | (c >> 6 & 63)), out += char(0x80 | (c & 63));
}
std::string g5_char(uint16_t c) {
  std::string s;
  put_utf8(s, c == G5_MALE ? 0x2642u : c == G5_FEMALE ? 0x2640u : c);
  return s;
}
// A Gen 5 text file's lines (its first section): each line is encrypted on its own, from its end backwards.
std::vector<std::string> g5_lines(const Bytes &f) {
  std::vector<std::string> lines;
  if (f.size() < 16)
    return lines;
  size_t entries = rd16(f.data() + 2), section = rd32(f.data() + 12);
  if (section + 4 + entries * 8 > f.size())
    return lines;
  for (size_t i = 0; i < entries; i++) {
    const uint8_t *e = f.data() + section + 4 + i * 8;
    size_t at = section + rd32(e), len = rd16(e + 4);
    std::string line;
    if (len && at + len * 2 <= f.size()) {
      std::vector<uint16_t> c(len);
      for (size_t k = 0; k < len; k++)
        c[k] = rd16(f.data() + at + 2 * k);
      uint16_t key = uint16_t(c[len - 1] ^ 0xFFFF);
      for (size_t k = len; k-- > 0;) {
        c[k] ^= key;
        key = uint16_t(key >> 3 | key << 13);
      }
      for (size_t k = 0; k < len; k++) {
        if (c[k] == 0xFFFF)
          break;
        if (c[k] >= 0xF000) { // a variable or a line break: names have none
          line.clear();
          break;
        }
        line += g5_char(c[k]);
      }
    }
    lines.push_back(line);
  }
  return lines;
}
std::string g5_nick(const uint8_t *p) {
  std::string out;
  for (int i = 0; i < 11; i++) {
    uint16_t v = rd16(p + 2 * i);
    if (v == 0xFFFF || !v)
      break;
    out += g5_char(v);
  }
  return out;
}
// UTF-8 to the game's UTF-16 (10 letters at most, the terminator, then the rest 0xFFFF as the game leaves it):
// false for a letter the game's font has none of.
bool g5_encode_nick(const char *s, uint8_t out[22]) {
  int n = 0;
  const unsigned char *u = reinterpret_cast<const unsigned char *>(s);
  while (*u) {
    unsigned c;
    if (*u < 0x80)
      c = *u++;
    else if ((*u & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80)
      c = (u[0] & 31u) << 6 | (u[1] & 63u), u += 2;
    else if ((*u & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80)
      c = (u[0] & 15u) << 12 | (u[1] & 63u) << 6 | (u[2] & 63u), u += 3;
    else
      return false;
    if (c == 0x2642)
      c = G5_MALE;
    else if (c == 0x2640)
      c = G5_FEMALE;
    else if (c < 0x20 || (c > 0x7E && c < 0xA0) || (c > 0xFF && c != 0x2026))
      return false;
    if (n >= 10)
      return false;
    wr16(out + 2 * n++, c);
  }
  if (!n)
    return false;
  for (int i = n; i < 11; i++)
    wr16(out + 2 * i, 0xFFFF);
  return true;
}

const char *g5_species_name(save_edit *e, int id) {
  G5 *g = G5_(e);
  if (id < 1 || id > g->speciesMax)
    return nullptr;
  const char *s = ds_species(id, g->game);
  return *s && std::strcmp(s, "?") ? s : nullptr;
}
int g5_species_max(save_edit *e) { return G5_(e)->speciesMax; }
const char *g5_move_name(save_edit *e, int id) {
  G5 *g = G5_(e);
  if (id < 1 || id > g->moveMax || size_t(id) >= g->movePp.size() || !g->movePp[size_t(id)])
    return nullptr;
  const char *s = ds_move(id, g->game);
  return *s && std::strcmp(s, "?") ? s : nullptr;
}
int g5_move_max(save_edit *e) { return G5_(e)->moveMax; }
const char *g5_item_name(save_edit *e, int id) {
  if (id < 1)
    return nullptr;
  const char *s = ds_item(id, G5_(e)->game);
  return *s && std::strcmp(s, "?") ? s : nullptr;
}
int g5_item_max(save_edit *e) {
  return int(ds_unova_sequel(G5_(e)->game) ? std::size(pd_ds_data::sequelItems) : std::size(pd_ds_data::unovaItems)) -
         1;
}
// Items a Pokemon can hold: Gen 4's (no Mail), and Gen 5's new hold items, Wings, fossils, Dream Ball and relics.
bool g5_holdable(save_edit *e, int id) {
  if (!g5_item_name(e, id))
    return false;
  return (id >= 1 && id <= 327 && !(id >= 137 && id <= 148)) || (id >= 537 && id <= 573) || id == 576 ||
         (id >= 580 && id <= 591);
}
// The record for SPECIES in FORM: forms with their own stats have records after the last species.
const uint8_t *g5_base(G5 *g, int species, int form = 0) {
  if (species < 1 || size_t(species) >= g->personal.size() || g->personal[size_t(species)].size() < 0x28)
    return nullptr;
  const uint8_t *b = g->personal[size_t(species)].data();
  size_t first = rd16(b + 0x1C);
  if (form > 0 && first && form < b[0x20]) {
    size_t at = first + size_t(form) - 1;
    if (at < g->personal.size() && g->personal[at].size() >= 0x28)
      return g->personal[at].data();
  }
  return b;
}
int g5_growth(G5 *g, int species) {
  const uint8_t *b = g5_base(g, species);
  return b && b[0x15] < 6 ? b[0x15] : -1;
}
const char *g5_ability_name(G5 *g, int id) {
  return id > 0 && size_t(id) < g->abilityNames.size() && !g->abilityNames[size_t(id)].empty()
             ? g->abilityNames[size_t(id)].c_str()
             : nullptr;
}
bool g5_abilities(save_edit *e, int species, const char **first, const char **second) {
  G5 *g = G5_(e);
  const uint8_t *b = g5_base(g, species);
  if (!b)
    return false;
  *first = g5_ability_name(g, b[0x18]);
  *second = b[0x19] && b[0x19] != b[0x18] ? g5_ability_name(g, b[0x19]) : nullptr;
  return *first != nullptr;
}

uint8_t *g5_record(G5 *g, int box, int slot) {
  if (box == SE_PARTY)
    return slot >= 0 && slot < 6 && uint32_t(slot) < rd32(g->main.data() + G5_PARTY_COUNT)
               ? g->main.data() + G5_PARTY + size_t(slot) * G5_PARTY_MON
               : nullptr;
  if (box < 0 || box >= G5_BOX_COUNT || slot < 0 || slot >= BOX_SLOTS)
    return nullptr;
  return g->main.data() + G5_BOXES + size_t(box) * G5_BOX_STRIDE + size_t(slot) * BOX_MON;
}

bool g5_mon(save_edit *e, int box, int slot, se_mon *out) {
  G5 *g = G5_(e);
  const uint8_t *r = g5_record(g, box, slot);
  if (!r || empty_record(r) || (rd16(r + 4) & 4))
    return false;
  Mon m = decode(r, box == SE_PARTY, G5_PARTY_EXTRA);
  int species = rd16(m.A());
  if (!m.ok || species < 1 || species > g->speciesMax)
    return false;
  *out = se_mon{};
  out->species = species;
  out->held = rd16(m.A() + 2);
  uint32_t exp = rd32(m.A() + 8), iv = rd32(m.B() + 16);
  int rate = g5_growth(g, species);
  out->level = box == SE_PARTY ? m.party[4] : rate >= 0 ? level_for(rate, exp) : 0;
  for (int i = 0; i < 4; i++)
    out->moves[i] = rd16(m.B() + 2 * i);
  for (int i = 0; i < 6; i++) {
    out->evs[i] = m.A()[16 + i];
    out->ivs[i] = int(iv >> (5 * i) & 31);
  }
  out->egg = (iv >> 30) & 1;
  const uint8_t *b = g5_base(g, species, m.B()[24] >> 3);
  out->ability = b && b[0x19] && b[0x19] != b[0x18] && m.A()[13] == b[0x19] ? 1 : 0;
  uint32_t pid = rd32(m.head);
  out->nature = m.B()[25] < 25 ? m.B()[25] : int(pid % 25);
  out->shiny = is_shiny(pid, rd32(m.A() + 4));
  std::snprintf(out->nick, sizeof out->nick, "%s", g5_nick(m.C()).c_str());
  out->ball = m.D()[0x1B];
  get_contest(m, out);
  if (box == SE_PARTY) {
    out->hp = rd16(m.party + 6);
    out->maxHp = rd16(m.party + 8);
  }
  return true;
}

bool g5_set_mon(save_edit *e, int box, int slot, const se_mon *want, char *err, size_t n) {
  G5 *g = G5_(e);
  uint8_t *r = g5_record(g, box, slot);
  se_mon now;
  if (!r || !g5_mon(e, box, slot, &now))
    return say(err, n, "There's no Pokemon there to change"), false;
  if (now.egg)
    return say(err, n, "Eggs aren't changed: hatch it first"), false;
  if (!g5_species_name(e, want->species))
    return say(err, n, "That isn't a Pokemon this game has"), false;
  if (want->level < 1 || want->level > 100)
    return say(err, n, "Levels go from 1 to 100"), false;
  if (want->nature < 0 || want->nature > 24)
    return say(err, n, "That isn't a nature"), false;
  if (want->ball && want->ball != now.ball && !ball_offered(e, want->ball))
    return say(err, n, "That ball isn't one this game has"), false;
  if (!ct_allowed(want, err, n))
    return false;
  int evTotal = 0;
  for (int i = 0; i < 6; i++) {
    if (want->ivs[i] < 0 || want->ivs[i] > 31)
      return say(err, n, "IVs go from 0 to 31"), false;
    if (want->evs[i] < 0 || want->evs[i] > 255)
      return say(err, n, "An EV goes from 0 to 255"), false;
    evTotal += want->evs[i];
  }
  if (evTotal > 510)
    return say(err, n, "EVs add up to 510 at most"), false;
  int moveCount = 0;
  for (int i = 0; i < 4; i++) {
    int mv = want->moves[i];
    if (!mv)
      continue;
    for (int k = 0; k < i; k++)
      if (want->moves[k] == mv)
        return say(err, n, "A Pokemon can't know one move twice"), false;
    moveCount++;
  }
  if (!moveCount)
    return say(err, n, "A Pokemon needs at least one move"), false;
  if (mp_refused(e, &now, want, err, n))
    return false;
  if (want->held && want->held != now.held && !g5_holdable(e, want->held))
    return say(err, n, "That isn't an item a Pokemon can hold"), false;
  const char *a1 = nullptr, *a2 = nullptr;
  if (!g5_abilities(e, want->species, &a1, &a2))
    return say(err, n, "This game's abilities couldn't be read"), false;
  if (want->ability && !a2 && want->ability != now.ability)
    return say(err, n, "This Pokemon has only one ability"), false;
  int rate = g5_growth(g, want->species);
  if (rate < 0)
    return say(err, n, "This game's growth tables couldn't be read"), false;

  Mon m = decode(r, box == SE_PARTY, G5_PARTY_EXTRA);
  int form = m.B()[24] >> 3;
  const bool sameSpecies = want->species == now.species;
  if (!sameSpecies)
    form = 0; // a new species starts on its first form
  const uint8_t *b = g5_base(g, want->species, form);

  uint8_t nick[22];
  bool rename = false, nicknamed = (rd32(m.B() + 16) >> 31) & 1;
  if (std::strcmp(want->nick, now.nick)) {
    if (!g5_encode_nick(want->nick, nick))
      return say(err, n, "That name has letters the game can't show (10 at most)"), false;
    rename = true;
    nicknamed = std::strcmp(want->nick, g5_species_name(e, want->species));
  } else if (!sameSpecies && !nicknamed) {
    // An unnamed Pokemon takes its new species' name, as an evolution renames it.
    rename = g5_encode_nick(g5_species_name(e, want->species), nick);
  }

  // The nature is its own byte here; the personality changes only for shininess, keeping its low half (the gender)
  // and the bit the game ties to the ability.
  uint32_t pid = rd32(m.head), ot = rd32(m.A() + 4);
  if (want->shiny != is_shiny(pid, ot)) {
    uint32_t lo = pid & 0xFFFF, hi = pid >> 16;
    if (want->shiny) {
      uint32_t base = ((ot >> 16) ^ (ot & 0xFFFF) ^ lo) & 0xFFFF;
      hi = base ^ ((base ^ hi) & 1); // stays shiny: differs by at most bit 0
    } else
      hi ^= 0x8000;
    pid = hi << 16 | lo;
  }
  int stats[6] = {0};
  if (box == SE_PARTY) {
    for (int s = 0; s < 6; s++) {
      int v = (2 * b[s] + want->ivs[s] + want->evs[s] / 4) * want->level / 100;
      if (s == 0)
        stats[0] = want->species == SPECIES_SHEDINJA ? 1 : v + want->level + 10;
      else {
        v += 5;
        if (s == nature_up(want->nature))
          v = v * 110 / 100;
        if (s == nature_down(want->nature))
          v = v * 90 / 100;
        stats[s] = v;
      }
    }
  }

  wr32(m.head, pid);
  wr16(m.A(), unsigned(want->species));
  wr16(m.A() + 2, unsigned(want->held));
  if (want->ball && want->ball != now.ball)
    set_ball(m, false, want->ball);
  if (want->level != now.level || !sameSpecies || level_for(rate, rd32(m.A() + 8)) != want->level)
    wr32(m.A() + 8, uint32_t(pd_exp_at(rate, want->level)));
  // The ability: kept (a hidden one too) unless the species or the pick changes.
  if (!sameSpecies || want->ability != now.ability) {
    m.A()[13] = want->ability && b[0x19] ? b[0x19] : b[0x18];
    m.B()[26] &= uint8_t(~1u); // not the hidden ability
  }
  for (int i = 0; i < 6; i++)
    m.A()[16 + i] = uint8_t(want->evs[i]);
  set_contest(m, want);
  for (int i = 0; i < 4; i++) {
    int mv = want->moves[i];
    if (mv != rd16(m.B() + 2 * i)) {
      wr16(m.B() + 2 * i, unsigned(mv));
      m.B()[8 + i] = mv ? g->movePp[size_t(mv)] : 0;
      m.B()[12 + i] = 0;
    }
  }
  uint32_t iv = rd32(m.B() + 16) & (1u << 30);
  for (int i = 0; i < 6; i++)
    iv |= uint32_t(want->ivs[i]) << (5 * i);
  if (nicknamed)
    iv |= 1u << 31;
  wr32(m.B() + 16, iv);
  int ratio = b[0x12];
  int gender = ratio == 255 ? 4 : ratio == 254 || (ratio && (pid & 0xFF) < uint32_t(ratio)) ? 2 : 0;
  m.B()[24] = uint8_t((m.B()[24] & 1) | gender | form << 3);
  m.B()[25] = uint8_t(want->nature);
  if (rename)
    std::memcpy(m.C(), nick, 22);
  if (box == SE_PARTY) {
    int oldMax = rd16(m.party + 8), oldHp = rd16(m.party + 6);
    m.party[4] = uint8_t(want->level);
    for (int s = 0; s < 6; s++)
      wr16(m.party + 8 + 2 * s, unsigned(stats[s]));
    int hp = oldMax ? int(long(oldHp) * stats[0] / oldMax) : stats[0];
    if (oldHp && !hp)
      hp = 1;
    wr16(m.party + 6, unsigned(hp > stats[0] ? stats[0] : hp));
  }
  encode(m, r, box == SE_PARTY, G5_PARTY_EXTRA);
  e->dirty = true;
  return true;
}

int g5_heal(save_edit *e) {
  G5 *g = G5_(e);
  uint32_t count = rd32(g->main.data() + G5_PARTY_COUNT);
  int healed = 0;
  for (uint32_t i = 0; i < count && i < 6; i++) {
    uint8_t *r = g->main.data() + G5_PARTY + i * G5_PARTY_MON;
    Mon m = decode(r, true, G5_PARTY_EXTRA);
    if (!m.ok || !rd16(m.A()) || ((rd32(m.B() + 16) >> 30) & 1))
      continue;
    bool changed = rd32(m.party) || rd16(m.party + 6) != rd16(m.party + 8);
    for (int k = 0; k < 4; k++) {
      int mv = rd16(m.B() + 2 * k);
      if (mv < 1 || size_t(mv) >= g->movePp.size())
        continue;
      int base = g->movePp[size_t(mv)], full = base + base * m.B()[12 + k] / 5;
      if (m.B()[8 + k] != full)
        m.B()[8 + k] = uint8_t(full), changed = true;
    }
    if (!changed)
      continue;
    wr32(m.party, 0);
    wr16(m.party + 6, rd16(m.party + 8));
    encode(m, r, true, G5_PARTY_EXTRA);
    healed++;
  }
  if (healed)
    e->dirty = true;
  return healed;
}

const char *g5_title(save_edit *e) { return G5_(e)->title.c_str(); }
long g5_money(save_edit *e) { return long(rd32(G5_(e)->main.data() + G5_(e)->lay->money)); }
long g5_money_max(save_edit *) { return 9999999; }
bool g5_set_money(save_edit *e, long v, char *err, size_t n) {
  if (v < 0 || v > 9999999)
    return say(err, n, "Money goes from 0 to 9999999"), false;
  wr32(G5_(e)->main.data() + G5_(e)->lay->money, uint32_t(v));
  e->dirty = true;
  return true;
}
int g5_pockets(save_edit *) { return G5_POCKETS; }
const char *g5_pocket_name(save_edit *, int p) { return p >= 0 && p < G5_POCKETS ? G5_POCKET_NAME[p] : ""; }
int g5_pocket_slots(save_edit *, int p) { return p >= 0 && p < G5_POCKETS ? G5_POCKET_SLOTS[p] : 0; }
uint8_t *g5_pocket_base(G5 *g, int p) {
  size_t off = G5_BAG;
  for (int i = 0; i < p; i++)
    off += size_t(G5_POCKET_SLOTS[i]) * 4;
  return g->main.data() + off;
}
bool g5_pocket_item(save_edit *e, int p, int i, se_item *out) {
  if (p < 0 || p >= G5_POCKETS || i < 0 || i >= G5_POCKET_SLOTS[p])
    return false;
  const uint8_t *s = g5_pocket_base(G5_(e), p) + i * 4;
  out->id = rd16(s);
  out->count = out->id ? rd16(s + 2) : 0;
  return true;
}
const char *g5_pocket_locked(save_edit *, int p) {
  return p == P5_KEY ? "Key items are the story's: the editor leaves them be" : nullptr;
}
// TMs and HMs are never used up in Gen 5: the game keeps one of each.
int g5_item_max_count(save_edit *, int p, int) { return p == P5_TMHM ? 1 : 999; }
bool g5_set_item(save_edit *e, int p, int i, int id, int count, char *err, size_t n) {
  if (p < 0 || p >= G5_POCKETS || i < 0 || i >= G5_POCKET_SLOTS[p])
    return say(err, n, "There's no such bag slot"), false;
  if (g5_pocket_locked(e, p))
    return say(err, n, g5_pocket_locked(e, p)), false;
  se_item old;
  g5_pocket_item(e, p, i, &old);
  if (p == P5_TMHM && old.id >= G5_FIRST_HM && old.id <= G5_LAST_HM)
    return say(err, n, "HMs are the story's: the editor leaves them be"), false;
  uint8_t *base = g5_pocket_base(G5_(e), p);
  const int slots = G5_POCKET_SLOTS[p];
  if (!count || !id) {
    if (!old.id)
      return true;
    std::memmove(base + i * 4, base + (i + 1) * 4, size_t(slots - i - 1) * 4);
    wr32(base + (slots - 1) * 4, 0);
    e->dirty = true;
    return true;
  }
  if (!old.id || id != old.id)
    return say(err, n, "In DS games the editor changes how many you have, or takes an item out; it doesn't add new ones"),
           false;
  if (count < 1 || count > g5_item_max_count(e, p, id)) {
    std::snprintf(err, n, "One stack holds 1 to %d", g5_item_max_count(e, p, id));
    return false;
  }
  wr16(base + i * 4 + 2, unsigned(count));
  e->dirty = true;
  return true;
}
int g5_boxes(save_edit *) { return G5_BOX_COUNT; }

// The file with the edited copy in: each changed block's CRC in its footer and the table, the table's own CRC,
// and the second copy the same when it matched.
Bytes g5_bytes(G5 *g) {
  const Layout5 &L = *g->lay;
  Bytes out = g->raw;
  uint8_t *c = out.data();
  bool any = false;
  for (const Block5 &b : g5_blocks(L)) {
    if (!std::memcmp(g->main.data() + b.start, g->raw.data() + b.start, b.len))
      continue;
    std::memcpy(c + b.start, g->main.data() + b.start, b.len);
    uint16_t crc = crc16(c + b.start, b.len);
    wr16(c + b.start + b.len + 2, crc);
    wr16(c + L.table + 2 * size_t(b.index), crc);
    any = true;
  }
  if (any)
    wr16(c + L.table + L.tableLen + 0xE, crc16(c + L.table, L.tableLen));
  if (g->mirror)
    std::memcpy(c + L.copy, c, L.copy);
  return out;
}
bool g5_verify(save_edit *e, const uint8_t *b, size_t size, char *err, size_t n) {
  G5 *g = G5_(e);
  const Layout5 &L = *g->lay;
  if (size != g->raw.size())
    return say(err, n, "The save's size changed"), false;
  if (!g5_checks(L, b))
    return say(err, n, "The game wouldn't load the changed save"), false;
  for (const Block5 &bl : g5_blocks(L))
    if (std::memcmp(b + bl.start, g->main.data() + bl.start, bl.len))
      return say(err, n, "The save read back differently"), false;
  Bytes want = g5_bytes(g);
  if (std::memcmp(b, want.data(), size))
    return say(err, n, "A byte outside the edited blocks changed"), false;
  // Outside the blocks, their CRCs and the table's, the first copy is as it was.
  std::vector<bool> may(L.copy, false);
  for (const Block5 &bl : g5_blocks(L)) {
    for (size_t i = 0; i < bl.len; i++)
      may[bl.start + i] = true;
    may[bl.start + bl.len + 2] = may[bl.start + bl.len + 3] = true;
    may[L.table + 2 * size_t(bl.index)] = may[L.table + 2 * size_t(bl.index) + 1] = true;
  }
  may[L.table + L.tableLen + 0xE] = may[L.table + L.tableLen + 0xF] = true;
  for (size_t i = 0; i < L.copy; i++)
    if (!may[i] && b[i] != g->raw[i])
      return say(err, n, "A byte outside the game's save blocks changed"), false;
  for (size_t i = 2 * L.copy; i < size; i++)
    if (b[i] != g->raw[i])
      return say(err, n, "A byte outside the game's save blocks changed"), false;
  return true;
}
bool g5_build(save_edit *e, uint8_t **out, size_t *size, char *err, size_t n) {
  G5 *g = G5_(e);
  Bytes bytes = g5_bytes(g);
  if (!g5_verify(e, bytes.data(), bytes.size(), err, n))
    return false;
  *out = static_cast<uint8_t *>(std::malloc(bytes.size()));
  if (!*out)
    return say(err, n, "Out of memory"), false;
  std::memcpy(*out, bytes.data(), bytes.size());
  *size = bytes.size();
  return true;
}
void g5_free(save_edit *e) {
  delete G5_(e);
  delete e;
}
bool g5_base_six(save_edit *e, int species, int out[6]) {
  const uint8_t *b = g5_base(G5_(e), species);
  if (!b)
    return false;
  for (int i = 0; i < 6; i++)
    out[i] = b[i];
  return true;
}

// Black / White on: every ball to the DREAM BALL.
int g5_balls(save_edit *, int *out, int cap) { return ball_list(25, out, cap); }

int g5_learn_list(save_edit *e, int species, int level, se_learn *out, int cap, unsigned *missing) {
  return G5_(e)->learn.list(species, level, [e](int mv) { return g5_move_name(e, mv) != nullptr; }, out, cap, missing);
}
bool g5_move_info(save_edit *e, int move, const char **type, int *power, int *pp) {
  if (!g5_move_name(e, move))
    return false;
  const DsGame game = G5_(e)->game;
  *type = pd_type_name(nullptr, ds_move_type(move, game));
  *power = ds_move_power(move, game);
  *pp = G5_(e)->movePp[size_t(move)];
  return true;
}

int g5_evo_beauty(save_edit *e, int species, bool *) {
  const auto &beauty = G5_(e)->learn.beauty;
  return species > 0 && size_t(species) < beauty.size() ? beauty[size_t(species)] : 0;
}

const se_ops G5_OPS = {
    g5_title,         g5_money,          g5_money_max,     g5_set_money,       coins,          set_coins,
    g5_pockets,       g5_pocket_name,    g5_pocket_slots,  g5_pocket_item,     g5_pocket_locked, g5_set_item,
    g5_item_max_count, g5_boxes,         box_slots,        g5_mon,             g5_set_mon,     g5_heal,
    g5_species_name,  g5_species_max,    g5_move_name,     g5_move_max,        g5_item_name,   g5_item_max,
    g5_abilities,     g5_build,          g5_verify,        g5_free,            nullptr /* item_pocket */,
    mp_learnable,     g5_base_six,       g5_balls,         g5_learn_list,      g5_move_info,
    g5_evo_beauty,    false,
};

save_edit *open_gen5(const uint8_t *save, size_t saveSize, const uint8_t *rom, size_t romSize, const char *code,
                     char *err, size_t errSize) {
  const bool sequel = code[2] == 'E' || code[2] == 'D';
  if (code[3] != 'O')
    return say(err, errSize, "Only English Black / White and Black 2 / White 2 saves are covered so far"), nullptr;
  auto g = std::make_unique<G5>();
  g->lay = sequel ? &SEQUEL : &UNOVA;
  const Layout5 &L = *g->lay;
  g->game = code[2] == 'B' ? DsGame::Black : code[2] == 'A' ? DsGame::White : code[2] == 'E' ? DsGame::Black2 : DsGame::White2;
  if (saveSize < 2 * L.copy)
    return say(err, errSize, "This save is too small to be a DS save"), nullptr;
  if (!g5_checks(L, save))
    return say(err, errSize, "The save doesn't check out, so the editor won't change it"), nullptr;
  g->raw.assign(save, save + saveSize);
  g->main.assign(save, save + L.copy);
  g->mirror = !std::memcmp(save, save + L.copy, L.copy);
  if (rd32(g->main.data() + G5_PARTY_COUNT) > 6)
    return say(err, errSize, "The save's party doesn't read right, so the editor won't change it"), nullptr;
  try {
    Bytes personal = rom_file(rom, romSize, "/a/0/1/6"), moves = rom_file(rom, romSize, "/a/0/2/1");
    unsigned records = narc_count(personal);
    for (unsigned s = 0; s < records; s++)
      g->personal.push_back(narc_member(personal, s));
    g->speciesMax = int(std::min<unsigned>(records ? records - 1 : 0, unsigned(L.species)));
    g->movePp.assign(size_t(L.moves) + 1, 0);
    for (unsigned mv = 1; mv <= unsigned(L.moves) && mv < narc_count(moves); mv++) {
      Bytes rec = narc_member(moves, mv);
      if (rec.size() >= 6)
        g->movePp[mv] = rec[5];
    }
    g->moveMax = int(std::min<unsigned>(narc_count(moves) ? narc_count(moves) - 1 : 0, unsigned(L.moves)));
    g->abilityNames = g5_lines(narc_member(rom_file(rom, romSize, "/a/0/0/2"), L.abilityBank));
  } catch (const std::exception &) {
    return say(err, errSize, "This cart's tables couldn't be read, so the editor won't change its save"), nullptr;
  }
  // The ability names (Overgrow where every Gen 5 cart has it), a whole personal table and the first move's PP prove
  // the tables are the ones read here (hacks such as Volt White 2 Redux change Bulbasaur's abilities, so not those).
  if (g->speciesMax < 493 || !g5_base(g.get(), 1) || g->abilityNames.size() < 124 ||
      g->abilityNames[65] != "Overgrow" || !g->movePp[1])
    return say(err, errSize, "This cart's tables aren't the ones the editor knows"), nullptr;
  g->learn = learn5(rom, romSize, sequel, g->speciesMax, g->moveMax);
  g->title = g->game == DsGame::Black    ? "POKéMON BLACK"
             : g->game == DsGame::White  ? "POKéMON WHITE"
             : g->game == DsGame::Black2 ? "POKéMON BLACK 2"
                                         : "POKéMON WHITE 2";
  auto *e = new save_edit{};
  e->ops = se_gen5_ops = &G5_OPS;
  e->impl = g.release();
  std::free(const_cast<uint8_t *>(rom)); // owned on success (se_open's contract); the tables are copied out
  return e;
}
} // namespace

extern "C" struct save_edit *se_open_gen4(const uint8_t *save, size_t saveSize, const uint8_t *rom, size_t romSize,
                                          char *err, size_t errSize) {
  if (romSize < 0x200)
    return say(err, errSize, "This isn't a DS game the editor knows"), nullptr;
  char code[5] = {};
  std::memcpy(code, rom + 0x0C, 4);
  if (code[0] == 'I' && code[1] == 'R' && std::strchr("BAED", code[2]))
    return open_gen5(save, saveSize, rom, romSize, code, err, errSize);
  const bool johto = !std::strncmp(code, "IPK", 3) || !std::strncmp(code, "IPG", 3);
  const bool platinum = !std::strncmp(code, "CPU", 3);
  if (!johto && !platinum)
    return say(err, errSize, "The save editor covers HeartGold / SoulSilver, Platinum, Black / White and Black 2 / White 2 among the DS games so far"),
           nullptr;
  if (code[3] != 'E')
    return say(err, errSize, "Only English HeartGold / SoulSilver and Platinum saves are covered so far"), nullptr;
  if (saveSize < 2 * COPY)
    return say(err, errSize, "This save is too small to be a DS save"), nullptr;
  auto g = std::make_unique<G4>();
  g->lay = platinum ? &PLATINUM : &JOHTO;
  const Layout &L = *g->lay;
  g->raw.assign(save, save + saveSize);
  g->general = active(save, saveSize, 0, L.general, L.footer);
  g->storage = active(save, saveSize, L.storageOff, L.storage, L.footer);
  if (g->general == SIZE_MAX || g->storage == SIZE_MAX)
    return say(err, errSize, "The save doesn't check out, so the editor won't change it"), nullptr;
  if (block_number(save, saveSize, g->general, L.general, L.footer) !=
      block_number(save, saveSize, g->storage, L.storage, L.footer))
    return say(err, errSize, "The save's blocks are from different saves: save in the game once, then try again"),
           nullptr;
  g->gen.assign(save + g->general, save + g->general + L.general);
  g->sto.assign(save + g->storage, save + g->storage + L.storage);
  if (rd32(g->gen.data() + L.partyCount) > 6)
    return say(err, errSize, "The save's party doesn't read right, so the editor won't change it"), nullptr;
  try {
    Bytes personal = rom_file(rom, romSize, L.personal), moves = rom_file(rom, romSize, L.moves);
    g->personal.resize(SPECIES_MAX + 1);
    for (int s = 1; s <= SPECIES_MAX; s++) {
      Bytes rec = narc_member(personal, unsigned(s));
      if (rec.size() < 28)
        throw std::runtime_error("personal");
      std::memcpy(g->personal[size_t(s)].data(), rec.data(), 28);
    }
    g->movePp.assign(MOVE_MAX + 1, 0);
    for (unsigned mv = 1; mv <= MOVE_MAX && mv < narc_count(moves); mv++) {
      Bytes rec = narc_member(moves, mv);
      if (rec.size() >= 7)
        g->movePp[mv] = rec[6];
    }
    g->abilityNames = bank_lines(narc_member(rom_file(rom, romSize, L.messages), L.abilityBank));
  } catch (const std::exception &) {
    return say(err, errSize, "This cart's tables couldn't be read, so the editor won't change its save"), nullptr;
  }
  // Bulbasaur's record and the first ability's name prove the tables are the ones read here.
  if (g->personal[1][0] != 45 || g->personal[1][22] != 65 || g->abilityNames.size() < 124 ||
      g->abilityNames[65] != "Overgrow" || g->movePp[33] != 35)
    return say(err, errSize, "This cart's tables aren't the ones the editor knows"), nullptr;
  g->learn = learn4(rom, romSize, johto);
  g->title = platinum ? "POKéMON PLATINUM" : code[2] == 'K' ? "POKéMON HEARTGOLD" : "POKéMON SOULSILVER";
  auto *e = new save_edit{};
  e->ops = &G4_OPS;
  e->impl = g.release();
  std::free(const_cast<uint8_t *>(rom)); // owned on success (se_open's contract); the tables are copied out
  return e;
}

std::vector<uint8_t> ds_move_pp(const uint8_t *rom, size_t romSize, DsGame game) {
  if (!ds_unova(game))
    return ds_gen4_move_pp(rom, romSize, game);
  try {
    Bytes moves = rom_file(rom, romSize, "/a/0/2/1");
    std::vector<uint8_t> pp(narc_count(moves), 0);
    for (unsigned mv = 1; mv < pp.size(); mv++) {
      Bytes rec = narc_member(moves, mv);
      if (rec.size() >= 6)
        pp[mv] = rec[5];
    }
    return pp.size() > 559 && pp[33] == 35 && pp[1] == 35 ? pp : std::vector<uint8_t>{}; // Tackle's and Pound's 35
  } catch (const std::exception &) {
    return {};
  }
}
std::vector<uint8_t> ds_gen4_move_pp(const uint8_t *rom, size_t romSize, DsGame game) {
  if (game != DsGame::Platinum && game != DsGame::Johto)
    return {};
  try {
    Bytes moves = rom_file(rom, romSize, game == DsGame::Johto ? JOHTO.moves : PLATINUM.moves);
    std::vector<uint8_t> pp(narc_count(moves), 0);
    for (unsigned mv = 1; mv < pp.size(); mv++) {
      Bytes rec = narc_member(moves, mv);
      if (rec.size() >= 7)
        pp[mv] = rec[6];
    }
    return pp.size() > 33 && pp[33] == 35 ? pp : std::vector<uint8_t>{}; // Tackle's 35: the table read right
  } catch (const std::exception &) {
    return {};
  }
}
