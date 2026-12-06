// GPL-3.0. Finds a 3DS game's addresses in a memory dump (POCKET_N3DS_DUMP) and reads a cart's RomFS, for mapping a
// game's companion (linux/n3ds/gen6.h). The host's build makes it (target n3ds_find) with the 3DS tests.
//
//   n3ds_find pk DUMP BASE             every Gen 6 / 7 Pokemon record (checksum good) with its address; "party" when
//                                      the party stats 0x158 past it decrypt too (level, HP)
//   n3ds_find blob DUMP BASE FILE OFF LEN   where FILE's LEN bytes from OFF (hex) sit in the dump (a save block)
//   n3ds_find name DUMP BASE NAME      where a UTF-16 name (ASCII here) sits in the dump
//   n3ds_find garc CART PATH           a RomFS file: its size, and as a GARC its file count
//   n3ds_find text CART PATH FILE [N]  a GARC text archive's file FILE, its first N lines
//   n3ds_find texts CART PREFIX WORD   every a/x/y/z under PREFIX ("a/0/3") whose text holds WORD: file and line
// Dumps hold the save's data: keep them in a scratch folder, never commit them.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "../gen6.h"

using namespace n3ds;

static std::vector<uint8_t> load(const char* p) {
  std::ifstream f(p, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}

int main(int argc, char** argv) {
  if (argc < 4) {
    std::fprintf(stderr, "see the comment at the top of n3ds_find.cpp\n");
    return 2;
  }
  const std::string mode = argv[1];
  if (mode == "pk" || mode == "blob" || mode == "name") {
    const auto dump = load(argv[2]);
    const uint32_t base = uint32_t(std::strtoul(argv[3], nullptr, 16));
    if (mode == "pk") {
      for (size_t o = 0; o + PK6_PARTY <= dump.size(); o += 4) {
        uint8_t raw[PK6_PARTY], plain[PK6_PARTY];
        std::memcpy(raw, &dump[o], PK6_STORED);
        std::memset(raw + PK6_STORED, 0, PK6_PARTY - PK6_STORED);
        if (!dump[o] && !dump[o + 1] && !dump[o + 2] && !dump[o + 3]) continue;
        if (!pk6_decrypt(raw, plain)) continue;
        Gen6Mon m;
        if (!pk6_decode(plain, m) || m.species > 807) continue;
        std::string party;
        if (o + 0x158 + (PK6_PARTY - PK6_STORED) <= dump.size()) {
          std::memcpy(raw + PK6_STORED, &dump[o + 0x158], PK6_PARTY - PK6_STORED);
          if (pk6_decrypt(raw, plain) && pk6_decode(plain, m) && m.level >= 1 && m.level <= 100 && m.hp <= m.maxHp)
            party = " party Lv" + std::to_string(m.level) + " " + std::to_string(m.hp) + "/" + std::to_string(m.maxHp);
        }
        std::printf("%08zx species %d%s\n", base + o, m.species, party.c_str());
      }
    } else if (mode == "blob") {
      if (argc < 7) return 2;
      const auto file = load(argv[4]);
      const size_t off = std::strtoul(argv[5], nullptr, 16), len = std::strtoul(argv[6], nullptr, 16);
      if (off + len > file.size() || !len) return 2;
      for (size_t o = 0; o + len <= dump.size(); o++)
        if (!std::memcmp(&dump[o], &file[off], len)) std::printf("%08zx\n", base + o);
    } else {
      std::vector<uint8_t> want;
      for (const char* c = argv[4]; *c; c++) want.push_back(uint8_t(*c)), want.push_back(0);
      for (size_t o = 0; o + want.size() <= dump.size(); o += 2)
        if (!std::memcmp(&dump[o], want.data(), want.size())) std::printf("%08zx\n", base + o);
    }
    return 0;
  }
  RomFs fs;
  if (!fs.open(argv[2])) {
    std::fprintf(stderr, "not a decrypted cart with a RomFS\n");
    return 1;
  }
  std::vector<uint8_t> blob;
  if (mode == "garc") {
    if (!fs.read(argv[3], blob)) return 1;
    std::printf("%s: %zu bytes, %zu GARC files\n", argv[3], blob.size(), garc_files(blob).size());
  } else if (mode == "text" && argc >= 5) {
    if (!fs.read(argv[3], blob)) return 1;
    const auto files = garc_files(blob);
    const size_t file = std::strtoul(argv[4], nullptr, 10), n = argc > 5 ? std::strtoul(argv[5], nullptr, 10) : 20;
    if (file >= files.size()) return 1;
    const auto lines = text_lines(files[file]);
    for (size_t i = 0; i < lines.size() && i < n; i++) std::printf("%zu: %s\n", i, lines[i].c_str());
  } else if (mode == "texts" && argc >= 5) {
    // PREFIX is like "a/0/3": try its ten files a/0/3/0..9.
    for (int z = 0; z < 10; z++) {
      const std::string path = std::string(argv[3]) + "/" + std::to_string(z);
      if (!fs.read(path, blob)) continue;
      const auto files = garc_files(blob);
      for (size_t f = 0; f < files.size(); f++) {
        const auto lines = text_lines(files[f]);
        for (size_t l = 0; l < lines.size(); l++)
          if (lines[l] == argv[4]) std::printf("%s file %zu line %zu (%zu lines)\n", path.c_str(), f, l, lines.size());
      }
    }
  } else {
    return 2;
  }
  return 0;
}
