// GPL-3.0. Made-up Gen 6 data for the tests (test_gen6.cpp, test_companion.cpp): a PK6 encrypted the game's way, a
// GARC, a text file and a cart image whose RomFS holds them.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../gen6.h"

namespace gen6_fixture {
using namespace n3ds;
inline void put16(std::vector<uint8_t>& b, size_t at, uint32_t v) { b[at] = uint8_t(v), b[at + 1] = uint8_t(v >> 8); }
inline void put32(std::vector<uint8_t>& b, size_t at, uint32_t v) { put16(b, at, v), put16(b, at + 2, v >> 16); }
inline void put64(std::vector<uint8_t>& b, size_t at, uint64_t v) { put32(b, at, uint32_t(v)), put32(b, at + 4, uint32_t(v >> 32)); }

// A plain PK6 shuffled and encrypted as the game keeps it (the inverse of pk6_decrypt).
inline std::vector<uint8_t> encrypt(const std::vector<uint8_t>& plain) {
  static const char* const ORDERS[24] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC",
                                         "BCAD", "BCDA", "BDAC", "BDCA", "CABD", "CADB", "CBAD", "CBDA",
                                         "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};
  const uint32_t ec = plain[0] | plain[1] << 8 | plain[2] << 16 | uint32_t(plain[3]) << 24;
  std::vector<uint8_t> shuffled = plain;
  const char* order = ORDERS[((ec >> 13) & 31) % 24];
  for (int k = 0; k < 4; k++) std::memcpy(&shuffled[8 + 56 * k], &plain[8 + 56 * (order[k] - 'A')], 56);
  uint32_t seed = ec;
  for (size_t i = 8; i < PK6_PARTY; i += 2) {
    if (i == PK6_STORED) seed = ec;
    seed = seed * 0x41C64E6Du + 0x6073u;
    put16(shuffled, i, (shuffled[i] | shuffled[i + 1] << 8) ^ (seed >> 16));
  }
  return shuffled;
}

inline std::vector<uint8_t> mon(uint32_t ec, int species, int level, int hp) {
  std::vector<uint8_t> p(PK6_PARTY, 0);
  put32(p, 0, ec);
  put16(p, 0x08, species), put16(p, 0x0A, 50), put16(p, 0x0C, 1234), put16(p, 0x0E, 5678);
  put32(p, 0x10, 1000);
  p[0x1C] = 3, p[0x1D] = 2 | 1 << 3;  // female, form 1
  p[0x1E] = 252;
  const char16_t name[] = u"Pipé";
  for (int i = 0; i < 4; i++) put16(p, 0x40 + 2 * i, name[i]);
  put16(p, 0x5A, 33), p[0x62] = 35;
  put32(p, 0x74, 31u | 7u << 5);
  p[0xA2] = 70;
  uint16_t sum = 0;
  for (size_t j = 8; j < PK6_STORED; j += 2) sum = uint16_t(sum + (p[j] | p[j + 1] << 8));
  put16(p, 6, sum);
  p[0xEC] = uint8_t(level), put16(p, 0xF0, hp), put16(p, 0xF2, 40), put16(p, 0xF4, 21);
  return encrypt(p);
}

// A GARC holding each file once.
inline std::vector<uint8_t> garc(const std::vector<std::vector<uint8_t>>& files) {
  const size_t n = files.size(), fato = 0x1C, fatb = fato + 0xC + 4 * n, fimb = fatb + 0xC + 16 * n;
  std::vector<uint8_t> b(fimb + 0xC, 0);
  std::memcpy(&b[0], "CRAG", 4), put32(b, 4, 0x1C), put32(b, 0x10, uint32_t(fimb + 0xC));
  std::memcpy(&b[fato], "OTAF", 4), put32(b, fato + 4, uint32_t(fatb - fato));
  std::memcpy(&b[fatb], "BTAF", 4), put32(b, fatb + 8, uint32_t(n));
  uint32_t at = 0;
  for (size_t i = 0; i < n; i++) {
    const size_t e = fatb + 0xC + 16 * i;
    put32(b, e, 1), put32(b, e + 4, at), put32(b, e + 8, at + uint32_t(files[i].size())), put32(b, e + 12, uint32_t(files[i].size()));
    at += uint32_t(files[i].size());
  }
  for (const auto& f : files) b.insert(b.end(), f.begin(), f.end());
  return b;
}

// A text file with these lines, each encrypted the game's way.
inline std::vector<uint8_t> text(const std::vector<std::u16string>& lines) {
  const size_t base = 0x10, table = base + 4, data = 4 + 8 * lines.size();
  std::vector<uint8_t> f(base + data, 0);
  put16(f, 2, uint32_t(lines.size())), put32(f, 0x0C, base);
  uint16_t key = 0x7C89;
  size_t off = data;
  for (size_t i = 0; i < lines.size(); i++) {
    std::u16string line = lines[i] + u'\0';
    put32(f, table + 8 * i, uint32_t(off)), put16(f, table + 8 * i + 4, uint32_t(line.size()));
    f.resize(base + off + 2 * line.size());
    uint16_t k = key;
    for (size_t j = 0; j < line.size(); j++) {
      put16(f, base + off + 2 * j, uint16_t(line[j]) ^ k);
      k = uint16_t(k << 3 | k >> 13);
    }
    key = uint16_t(key + 0x2983);
    off += 2 * line.size();
  }
  return f;
}

// A cart image whose RomFS holds these files (paths like "a/0/7/4"), with directories as they come.
inline std::vector<uint8_t> cart(const std::map<std::string, std::vector<uint8_t>>& files) {
  struct Dir {
    std::string name;
    int parent;
    std::vector<int> dirs;
    std::vector<std::pair<std::string, const std::vector<uint8_t>*>> files;
  };
  std::vector<Dir> dirs{{"", 0, {}, {}}};
  for (const auto& [path, bytes] : files) {
    int d = 0;
    size_t s = 0;
    for (size_t e; (e = path.find('/', s)) != std::string::npos; s = e + 1) {
      const std::string part = path.substr(s, e - s);
      int found = -1;
      for (int c : dirs[size_t(d)].dirs)
        if (dirs[size_t(c)].name == part) found = c;
      if (found < 0) {
        dirs.push_back({part, d, {}, {}});
        found = int(dirs.size()) - 1;
        dirs[size_t(d)].dirs.push_back(found);
      }
      d = found;
    }
    dirs[size_t(d)].files.push_back({path.substr(s), &bytes});
  }
  auto name_bytes = [](const std::string& n) { return (n.size() * 2 + 3) / 4 * 4; };
  std::vector<uint32_t> dirOff(dirs.size());
  uint32_t o = 0;
  for (size_t i = 0; i < dirs.size(); i++) dirOff[i] = o, o += uint32_t(0x18 + name_bytes(dirs[i].name));
  std::vector<uint8_t> dirMeta(o, 0), fileMeta, data;
  std::vector<std::vector<uint32_t>> fileOff(dirs.size());
  uint32_t fo = 0;
  for (size_t i = 0; i < dirs.size(); i++)
    for (const auto& f : dirs[i].files) fileOff[i].push_back(fo), fo += uint32_t(0x20 + name_bytes(f.first));
  fileMeta.assign(fo, 0);
  for (size_t i = 0; i < dirs.size(); i++) {
    const Dir& d = dirs[i];
    const uint32_t at = dirOff[i];
    put32(dirMeta, at, dirOff[size_t(d.parent)]);
    const auto& sib = dirs[size_t(d.parent)].dirs;
    const auto me = std::find(sib.begin(), sib.end(), int(i));
    put32(dirMeta, at + 4, i && me + 1 != sib.end() ? dirOff[size_t(*(me + 1))] : 0xFFFFFFFFu);
    put32(dirMeta, at + 8, d.dirs.empty() ? 0xFFFFFFFFu : dirOff[size_t(d.dirs[0])]);
    put32(dirMeta, at + 0xC, d.files.empty() ? 0xFFFFFFFFu : fileOff[i][0]);
    put32(dirMeta, at + 0x14, uint32_t(d.name.size() * 2));
    for (size_t c = 0; c < d.name.size(); c++) put16(dirMeta, at + 0x18 + 2 * c, uint8_t(d.name[c]));
    for (size_t k = 0; k < d.files.size(); k++) {
      const uint32_t f = fileOff[i][k];
      put32(fileMeta, f, at), put32(fileMeta, f + 4, k + 1 < d.files.size() ? fileOff[i][k + 1] : 0xFFFFFFFFu);
      put64(fileMeta, f + 8, data.size()), put64(fileMeta, f + 0x10, d.files[k].second->size());
      put32(fileMeta, f + 0x1C, uint32_t(d.files[k].first.size() * 2));
      for (size_t c = 0; c < d.files[k].first.size(); c++) put16(fileMeta, f + 0x20 + 2 * c, uint8_t(d.files[k].first[c]));
      data.insert(data.end(), d.files[k].second->begin(), d.files[k].second->end());
    }
  }
  // Level 3: its header, the directory and file tables, the data.
  std::vector<uint8_t> l3(0x28, 0);
  put32(l3, 0, 0x28), put32(l3, 0x0C, 0x28), put32(l3, 0x10, uint32_t(dirMeta.size()));
  put32(l3, 0x1C, uint32_t(0x28 + dirMeta.size())), put32(l3, 0x20, uint32_t(fileMeta.size()));
  put32(l3, 0x24, uint32_t(0x28 + dirMeta.size() + fileMeta.size()));
  l3.insert(l3.end(), dirMeta.begin(), dirMeta.end());
  l3.insert(l3.end(), fileMeta.begin(), fileMeta.end());
  l3.insert(l3.end(), data.begin(), data.end());
  // The image: NCSD at 0x100, the partition at 0x4000 (NCCH, decrypted), its RomFS 0x200 in: IVFC with a 0x20-byte
  // master hash and 0x1000-byte blocks, so level 3 starts 0x1000 in.
  std::vector<uint8_t> img(0x4000 + 0x200 + 0x1000, 0);
  std::memcpy(&img[0x100], "NCSD", 4), put32(img, 0x120, 0x4000 / 0x200);
  std::memcpy(&img[0x4000 + 0x100], "NCCH", 4), img[0x4000 + 0x18F] = 4, put32(img, 0x4000 + 0x1B0, 1);
  std::memcpy(&img[0x4200], "IVFC", 4), put32(img, 0x4200 + 8, 0x20), put32(img, 0x4200 + 0x4C, 12);
  img.insert(img.end(), l3.begin(), l3.end());
  return img;
}


// A made-up 4-bit party icon (40 x 30 drawn in a 64 x 32 texture): a round body of one colour with a dark outline.
inline std::vector<uint8_t> icon(uint16_t rgb555) {
  std::vector<uint8_t> f(4 + 2 * 3 + 32 * 32, 0);
  f[2] = 3;
  put16(f, 6, uint32_t(rgb555) << 1 | 1), put16(f, 8, 1u << 11 | 1u << 6 | 1u << 1 | 1);
  for (int y = 0; y < 30; y++)
    for (int x = 0; x < 40; x++) {
      const int dx = x - 20, dy = y - 17, d = dx * dx * 4 / 3 + dy * dy;
      const int c = d < 100 ? 1 : d < 130 ? 2 : 0;
      if (!c) continue;
      const int t = y / 8 * 8 + x / 8, ix = x % 8, iy = y % 8;
      int i = 0;
      for (int b = 0; b < 3; b++) i |= (ix >> b & 1) << (2 * b) | (iy >> b & 1) << (2 * b + 1);
      uint8_t& byte = f[10 + size_t(t) * 32 + size_t(i) / 2];
      byte |= i & 1 ? uint8_t(c) : uint8_t(c << 4);
    }
  return f;
}
}  // namespace gen6_fixture
