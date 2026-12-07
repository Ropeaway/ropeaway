// GPL-3.0. gen6.h on made-up data: a PK6 encrypted the game's way, a GARC, a text file, a RomFS in a cart image, the
// type chart, and a game's memory read through the config.
#include "gen6.h"
#include "tests/gen6_fixture.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>

using namespace n3ds;
using namespace gen6_fixture;
namespace fs = std::filesystem;

int main() {
  // A PK6: decrypted, unshuffled, decoded; a broken one refused.
  for (uint32_t ec : {0x12345678u, 0xDEADBEEFu, 0x0000A000u}) {
    const auto raw = mon(ec, 658, 36, 33);
    uint8_t plain[PK6_PARTY];
    assert(pk6_decrypt(raw.data(), plain));
    Gen6Mon m;
    assert(pk6_decode(plain, m) && m.species == 658 && m.level == 36 && m.hp == 33 && m.maxHp == 40 && m.heldItem == 50);
    assert(m.female && m.form == 1 && m.nature == 3 && m.evs[0] == 252 && m.ivs[0] == 31 && m.ivs[1] == 7 && !m.egg);
    assert(m.moves[0] == 33 && m.pp[0] == 35 && m.friendship == 70 && m.stats[1] == 21 && m.nickname == "Pip\xC3\xA9");
    auto bad = raw;
    bad[0x20] ^= 0x55;
    assert(!pk6_decrypt(bad.data(), plain));
  }

  // A text file, a GARC of them.
  const auto t = text({u"", u"Plip", u"Grumboé"});
  const auto lines = text_lines(t);
  assert(lines.size() == 3 && lines[1] == "Plip" && lines[2] == "Grumbo\xC3\xA9");
  const auto g = garc({{1, 2, 3}, t, {}});
  const auto files = garc_files(g);
  assert(files.size() == 3 && files[0] == std::vector<uint8_t>({1, 2, 3}) && files[1] == t && files[2].empty());
  assert(garc_files({1, 2, 3}).empty());

  // LZ11: literals, then a short and a long back reference.
  {
    const std::vector<uint8_t> packedData = {0x11, 0x16, 0, 0, 0x30, 'a', 'b', 0x30, 0x01, 0x00, 0x00, 0x01};
    const auto un = lz11(packedData);
    assert(un.size() == 0x16 && un[0] == 'a' && un[1] == 'b' && un[2] == 'a' && un[5] == 'b' && un[21] == 'b');
    assert(lz11({0x10, 1, 0, 0}).empty());
  }
  // A 4-bit icon: two colours (0 clear, 1 opaque red), its first tile's first pixel the red.
  {
    std::vector<uint8_t> icon(4 + 4 + 32 * 32, 0);
    icon[2] = 2;
    put16(icon, 6, 31u << 11 | 1);
    icon[8] = 0x10;
    const auto img = gen6_icon(icon);
    assert(img.size() == 40 * 30 && img[0] == 0xFFFF0000u && img[1] == 0 && img[40] == 0);
  }

  // Types: Water on Fire twice, Normal on Ghost nothing; Fairy is the DS companion's 9.
  assert(gen6_type_percent(10, 9) == 200 && gen6_type_percent(0, 7) == 0 && gen6_type_percent(17, 15) == 200);
  assert(gen6_type_percent(15, 17) == 0 && gen6_type_percent(9, 9) == 50 && gen6_type_percent(0, 0) == 100);
  assert(gen6_to_ds_type(17) == 9 && gen6_to_ds_type(9) == 10 && gen6_to_ds_type(16) == 17 && gen6_to_ds_type(3) == 3);

  // A cart's tables, X / Y's layout, English (archive 4).
  std::vector<std::vector<uint8_t>> textFiles(100);
  textFiles[80] = text({u"Egg", u"Plip", u"Grumbo"});
  textFiles[13] = text({u"-", u"Bonk", u"Zap"});
  textFiles[96] = text({u"None", u"Ball"});
  textFiles[72] = text({u"Nowhere", u"Mossy Town"});
  std::vector<uint8_t> personal1(8, 0), personal2(8, 0);
  personal1[6] = 11, personal1[7] = 3, personal2[6] = 17, personal2[7] = 17;
  std::vector<uint8_t> move1(36, 0), move2(36, 0);
  move1[0] = 0, move1[2] = 1, move1[3] = 40, move2[0] = 12, move2[2] = 2, move2[3] = 90;
  std::vector<uint8_t> zones(0x38 * 3, 0);
  put16(zones, 0x38 * 2 + 0x1C, 0x201);  // zone 2: line 1 (the low 9 bits)
  const std::map<std::string, std::vector<uint8_t>> romfs = {
      {"a/0/7/4", garc(textFiles)},
      {"a/2/1/8", garc({std::vector<uint8_t>(8, 0), personal1, personal2})},
      {"a/2/1/2", garc({std::vector<uint8_t>(36, 0), move1, move2})},
      {"a/0/1/2", garc({{9}, zones})},
  };
  const fs::path dir = fs::temp_directory_path() / "pd-n3ds-gen6-test";
  fs::create_directories(dir);
  const fs::path cartPath = dir / "made-up.3ds";
  {
    const auto img = cart(romfs);
    std::ofstream(cartPath, std::ios::binary).write(reinterpret_cast<const char*>(img.data()), std::streamsize(img.size()));
  }
  RomFs rf;
  std::vector<uint8_t> got;
  assert(rf.open(cartPath) && rf.read("a/2/1/8", got) && got == romfs.at("a/2/1/8") && !rf.read("a/2/1/9", got));
  Gen6Tables tables;
  assert(load_tables(cartPath, GEN6_XY, 2, tables));
  assert(tables.species.size() == 3 && tables.species[1] == "Plip" && tables.moves[2] == "Zap" && tables.items[1] == "Ball");
  assert(tables.speciesTypes.size() == 3 && tables.speciesTypes[1][0] == 11 && tables.speciesTypes[2][1] == 17);
  assert(tables.moveMeta.size() == 3 && tables.moveMeta[2][0] == 12 && tables.moveMeta[2][1] == 90 && tables.moveMeta[2][2] == 2);
  assert(tables.zonePlaces.size() == 3 && tables.zonePlaces[2] == 1 && tables.places[1] == "Mossy Town");
  // French (archive 5) isn't on this cart: nothing.
  assert(!load_tables(cartPath, GEN6_XY, 3, tables));
  assert(!load_tables(dir / "none.3ds", GEN6_XY, 2, tables));

  // A game's memory: X's config, two party slots, a name, two pockets.
  const Gen6Config& x = *gen6_config(0x0004000000055D00ull);
  assert(gen6_config(0x000400000011C500ull) && gen6_layout(0x000400000011C500ull) == &GEN6_ORAS);
  assert(gen6_config(0x000400000FF5C400ull) == gen6_config(0x000400000011C400ull));  // Rising Ruby reads as ORAS
  assert(gen6_layout(0x000400000FF5C500ull) == &GEN6_ORAS);
  assert(gen6_layout(0x0004000000055E00ull) == &GEN6_XY && !gen6_config(0x00040000000BA800ull));  // Mystery Dungeon: none
  assert(gen6_config(0x000400000FF5B100ull) == gen6_config(0x00040000001B5100ull));  // Prismatic Moon reads as Ultra Moon
  assert(gen6_layout(0x000400000FF5B100ull) == &GEN7_USUM);
  assert(gen6_layout(0x00040000001B5100ull) == &GEN7_USUM && gen6_config(0x00040000001B5100ull)->bag == 0x33011934);
  assert(GEN7_USUM.speciesFile == 60 && !GEN7_USUM.zonesPath && GEN7_USUM.eggIcon() == 808);
  std::map<uint32_t, std::vector<uint8_t>> ram;
  std::vector<uint8_t> party(size_t(x.partyStride) * 6, 0);
  for (int slot = 0; slot < 2; slot++) {
    const auto raw = mon(0x1000u + uint32_t(slot) * 0x2345u, 1 + slot, 5 + slot, 10);
    std::memcpy(&party[size_t(slot) * x.partyStride], raw.data(), PK6_STORED);
    std::memcpy(&party[size_t(slot) * x.partyStride + x.partyStatsAt], raw.data() + PK6_STORED, PK6_PARTY - PK6_STORED);
  }
  ram[x.party] = party;
  std::vector<uint8_t> my(0x170, 0);
  my[x.languageAt] = 2;
  const char16_t trainer[] = u"Robin";
  for (int i = 0; i < 5; i++) put16(my, x.nameAt + 2 * i, trainer[i]);
  ram[x.myStatus] = my;
  std::vector<uint8_t> bag(0xE68 + 64 * 4, 0);
  put16(bag, 0x400, 4), put16(bag, 0x402, 12), put16(bag, 0x404, 17), put16(bag, 0x406, 3);
  put16(bag, 0xA40, 431), put16(bag, 0xA42, 1);
  ram[x.bag] = bag;
  ram[x.zone] = {2, 0};
  auto read = [&](uint32_t addr, void* out, uint32_t size) {
    for (const auto& [base, bytes] : ram)
      if (addr >= base && addr + size <= base + bytes.size()) {
        std::memcpy(out, &bytes[addr - base], size);
        return true;
      }
    return false;
  };
  const Gen6Sample s = gen6_read(x, read);
  assert(s.valid && s.party.size() == 2 && s.party[1].species == 2 && s.party[1].level == 6 && s.trainer == "Robin");
  assert(s.bag.size() == 3 && s.bag[1].id == 17 && s.bag[1].count == 3 && s.bag[2].pocket == 1 && s.zone == 2 && s.language == 2);
  assert(!gen6_read(x, [](uint32_t, void*, uint32_t) { return false; }).valid);

  // Sun / Moon (Gen 7): the layout and config, u32 bag entries, the trainer at +0x38, a/0/3 text, LZ11 zones.
  {
    assert(gen6_layout(0x0004000000175E00ull) == &GEN7_SM && gen6_config(0x0004000000164800ull)->bagGen7);
    assert(GEN7_SM.eggIcon() == 808 && GEN6_XY.eggIcon() == 722 && GEN7_SM.textArchive(7) == "a/0/3/6");
    const Gen6Config& m = *gen6_config(0x0004000000175E00ull);
    std::map<uint32_t, std::vector<uint8_t>> mem;
    std::vector<uint8_t> p(size_t(m.partyStride) * 6, 0);
    const auto raw = mon(0x7777u, 745, 40, 99);
    std::memcpy(&p[0], raw.data(), PK6_STORED);
    std::memcpy(&p[m.partyStatsAt], raw.data() + PK6_STORED, PK6_PARTY - PK6_STORED);
    mem[m.party] = p;
    std::vector<uint8_t> st(0x170, 0);
    st[0x35] = 2;
    for (int i = 0; i < 5; i++) put16(st, 0x38 + 2 * i, trainer[i]);
    mem[m.myStatus] = st;
    std::vector<uint8_t> b(0xD68 + 30 * 4, 0);
    const uint32_t e1 = 4u | 12u << 10, e2 = 777u | 1u << 10 | 0x55u << 20;  // the top bits aren't the count
    for (int k = 0; k < 4; k++) b[size_t(k)] = uint8_t(e1 >> (8 * k)), b[size_t(0xD68 + k)] = uint8_t(e2 >> (8 * k));
    mem[m.bag] = b;
    mem[m.zone] = {7, 1};
    auto rd = [&](uint32_t addr, void* out, uint32_t size) {
      for (const auto& [base, bytes] : mem)
        if (addr >= base && addr + size <= base + bytes.size()) {
          std::memcpy(out, &bytes[addr - base], size);
          return true;
        }
      return false;
    };
    const Gen6Sample s7 = gen6_read(m, rd);
    assert(s7.valid && s7.party.size() == 1 && s7.party[0].species == 745 && s7.trainer == "Robin" && s7.zone == 0x107);
    assert(s7.bag.size() == 2 && s7.bag[0].id == 4 && s7.bag[0].count == 12 && s7.bag[1].id == 777 && s7.bag[1].count == 1);
    assert(s7.bag[1].pocket == 1);

    std::vector<std::vector<uint8_t>> sm(120);
    sm[55] = text({u"Egg", u"Plip"});
    sm[113] = text({u"-", u"Bonk"});
    sm[36] = text({u"None", u"Ball"});
    sm[67] = text({u"Nowhere", u"Reef Town"});
    std::vector<uint8_t> z(0x54 * 2, 0);
    put16(z, 0x54 + 0x1C, 1);
    // The zones LZ11-packed: literal blocks of 8 bytes behind a 0 flag byte.
    std::vector<uint8_t> lz = {0x11, uint8_t(z.size()), uint8_t(z.size() >> 8), 0};
    for (size_t i = 0; i < z.size(); i += 8) {
      lz.push_back(0);
      lz.insert(lz.end(), z.begin() + long(i), z.begin() + long(std::min(z.size(), i + 8)));
    }
    std::vector<uint8_t> movesPack(4 + 4 * 3, 0);
    put16(movesPack, 2, 2);
    std::vector<uint8_t> mv(40, 0);
    mv[0] = 12, mv[2] = 2, mv[3] = 90;
    put16(movesPack, 4, uint32_t(movesPack.size())), put16(movesPack, 8, uint32_t(movesPack.size() + 40));
    put16(movesPack, 12, uint32_t(movesPack.size() + 80));
    movesPack.insert(movesPack.end(), 40, 0);
    movesPack.insert(movesPack.end(), mv.begin(), mv.end());
    std::vector<uint8_t> pers(0x54, 0);
    pers[6] = 5, pers[7] = 17;
    const std::map<std::string, std::vector<uint8_t>> rom7 = {
        {"a/0/3/2", garc(sm)},
        {"a/0/1/7", garc({std::vector<uint8_t>(0x54, 0), pers})},
        {"a/0/1/1", garc({movesPack})},
        {"a/0/7/7", garc({lz})},
    };
    const fs::path moon = dir / "moon.3ds";
    {
      const auto img = cart(rom7);
      std::ofstream(moon, std::ios::binary).write(reinterpret_cast<const char*>(img.data()), std::streamsize(img.size()));
    }
    Gen6Tables t7;
    assert(load_tables(moon, GEN7_SM, 2, t7) && t7.species[1] == "Plip" && t7.speciesTypes[1][1] == 17);
    assert(t7.moveMeta.size() == 2 && t7.moveMeta[1][1] == 90 && t7.zonePlaces.size() == 2 && t7.zonePlaces[1] == 1);

    // A BFLIM icon: 64 x 32 stored turned, its "FLIM" footer; the icon's top-left is stored(12, 30).
    std::vector<uint8_t> flim(0x1000 + 0x28, 0);
    std::memcpy(&flim[0x1000], "FLIM", 4);
    {
      const int y = 12, x = 30, tile = y / 8 * 4 + x / 8, ix = x % 8, iy = y % 8;
      int i = 0;
      for (int bit = 0; bit < 3; bit++) i |= (ix >> bit & 1) << (2 * bit) | (iy >> bit & 1) << (2 * bit + 1);
      put16(flim, size_t(tile * 64 + i) * 2, 31u << 11 | 1);
    }
    const auto img7 = gen7_icon(flim);
    assert(img7.size() == 40 * 30 && img7[0] == 0xFFFF0000u && img7[1] == 0 && gen7_icon({1, 2, 3}).empty());
  }

  fs::remove_all(dir);
  std::puts("n3ds gen6: ok");
  return 0;
}
