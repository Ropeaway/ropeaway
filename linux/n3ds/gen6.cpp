// GPL-3.0. See gen6.h.
#include "gen6.h"

#include "../blz.h"
#include "gen6_icons.h"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace n3ds {
namespace {
uint16_t le16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
uint32_t le32(const uint8_t* p) { return uint32_t(le16(p)) | uint32_t(le16(p + 2)) << 16; }
uint64_t le64(const uint8_t* p) { return uint64_t(le32(p)) | uint64_t(le32(p + 4)) << 32; }

void put_utf8(std::string& s, uint32_t c) {
  if (c < 0x80) s += char(c);
  else if (c < 0x800) s += char(0xC0 | c >> 6), s += char(0x80 | (c & 0x3F));
  else s += char(0xE0 | c >> 12), s += char(0x80 | ((c >> 6) & 0x3F)), s += char(0x80 | (c & 0x3F));
}
// A UTF-16 name (up to n characters, ended by 0) as UTF-8. The games' private symbols (U+E000..) are left out.
std::string utf16(const uint8_t* p, size_t n) {
  std::string s;
  for (size_t i = 0; i < n; i++) {
    const uint16_t c = le16(p + 2 * i);
    if (!c) break;
    if (c >= 0xE000 && c < 0xF900) continue;
    put_utf8(s, c);
  }
  return s;
}
}  // namespace

// ---- layouts (N3dsLayout.kt: found on the US carts) ----

// The save's language (1 Japanese, 2 English, 3 French, 4 Italian, 5 German, 7 Spanish, 8 Korean) to its archive.
const Gen6Layout GEN6_XY{Gen6Layout::XY, {-1, 3, 4, 5, 6, 7, -1, 8, 9}, 80, 13, 96, 72, "a/2/1/2", false, "a/2/1/8",
                         "a/0/1/2", -1, 721, "a/0/9/3", "a/0/7/", 0x38, 0x1FF, GEN6_XY_ICONS, 722};
const Gen6Layout GEN6_ORAS{Gen6Layout::ORAS, {-1, 2, 3, 4, 5, 6, -1, 7, 8}, 98, 14, 114, 90, "a/1/8/9", true, "a/1/9/5",
                           "a/0/1/3", -2, 721, "a/0/9/1", "a/0/7/", 0x38, 0x1FF, GEN6_ORAS_ICONS, 722};
// Sun / Moon: text a/0/3/<n> (Chinese has no archive the DS shell's font can draw, so English stands in), the zones'
// 0x54-byte records LZ11-packed in a/0/7/7's first file with a u16 place line, BFLIM icons.
const Gen6Layout GEN7_SM{Gen6Layout::SM, {-1, 1, 2, 3, 4, 5, -1, 6, 7}, 55, 113, 36, 67, "a/0/1/1", true, "a/0/1/7",
                         "a/0/7/7", 0, 807, "a/0/6/2", "a/0/3/", 0x54, 0xFFFF, GEN7_SM_ICONS, 803};
// Ultra Sun / Ultra Moon (found on Ultra Moon's US cart, 2026-12-06): Sun / Moon's paths with their own text files
// (species 60, moves 118, items 40, places 72). Its zone records and icon table aren't mapped yet: no PLACE, no icons.
const Gen6Layout GEN7_USUM{Gen6Layout::SM, {-1, 1, 2, 3, 4, 5, -1, 6, 7}, 60, 118, 40, 72, "a/0/1/1", true, "a/0/1/7",
                           nullptr, 0, 807, "a/0/6/2", "a/0/3/", 0x54, 0xFFFF, nullptr, 0};

std::string Gen6Layout::textArchive(int language) const {
  const int n = language >= 0 && language < int(textArchives.size()) && textArchives[language] >= 0
                    ? textArchives[language] : textArchives[2];
  return textPrefix + std::to_string(n);
}

// ---- RomFS ----

bool RomFs::readAt(uint64_t at, void* out, size_t n) const {
  std::ifstream f(cart_, std::ios::binary);
  if (!f) return false;
  f.seekg(std::streamoff(at));
  f.read(static_cast<char*>(out), std::streamsize(n));
  return size_t(f.gcount()) == n;
}

bool RomFs::open(const std::filesystem::path& cart) {
  cart_ = cart;
  uint8_t h[0x200], n[0x200], iv[0x60], l3[0x28];
  if (!readAt(0, h, sizeof h) || std::memcmp(h + 0x100, "NCSD", 4)) return false;
  const uint64_t part0 = uint64_t(le32(h + 0x120)) * 0x200;
  if (!readAt(part0, n, sizeof n) || std::memcmp(n + 0x100, "NCCH", 4) || !(n[0x18F] & 0x04)) return false;
  ncch_ = part0;
  const uint64_t romfs = part0 + uint64_t(le32(n + 0x1B0)) * 0x200;
  if (!le32(n + 0x1B0) || !readAt(romfs, iv, sizeof iv) || std::memcmp(iv, "IVFC", 4)) return false;
  const uint64_t master = le32(iv + 8), shift = le32(iv + 0x4C);
  if (shift > 24) return false;
  const uint64_t block = 1ull << shift, level3 = romfs + (0x60 + master + block - 1) / block * block;
  if (!readAt(level3, l3, sizeof l3)) return false;
  const uint32_t dirSize = le32(l3 + 0x10), fileSize = le32(l3 + 0x20);
  if (dirSize > (16u << 20) || fileSize > (16u << 20)) return false;
  dirs_.resize(dirSize), files_.resize(fileSize);
  data_ = level3 + le32(l3 + 0x24);
  return readAt(level3 + le32(l3 + 0x0C), dirs_.data(), dirSize) && readAt(level3 + le32(l3 + 0x1C), files_.data(), fileSize);
}

bool RomFs::find(const std::string& path, uint64_t& at, uint64_t& size) const {
  constexpr uint32_t NONE = 0xFFFFFFFFu;
  auto name_is = [](const std::vector<uint8_t>& meta, uint32_t o, uint32_t lenOff, const std::string& want) {
    if (size_t(o) + lenOff + 4 > meta.size()) return false;
    const uint32_t len = le32(&meta[o + lenOff]);
    if (len != want.size() * 2 || size_t(o) + lenOff + 4 + len > meta.size()) return false;
    for (size_t i = 0; i < want.size(); i++)
      if (le16(&meta[o + lenOff + 4 + 2 * i]) != uint8_t(want[i])) return false;
    return true;
  };
  std::vector<std::string> parts;
  for (size_t s = 0; s <= path.size();) {
    const size_t e = std::min(path.find('/', s), path.size());
    if (e > s) parts.push_back(path.substr(s, e - s));
    s = e + 1;
  }
  uint32_t dir = 0;
  for (size_t i = 0; i < parts.size(); i++) {
    if (size_t(dir) + 0x18 > dirs_.size()) return false;
    if (i + 1 == parts.size()) {
      for (uint32_t file = le32(&dirs_[dir + 0x0C]), guard = 0; file != NONE && guard < 100000; guard++) {
        if (size_t(file) + 0x20 > files_.size()) return false;
        if (name_is(files_, file, 0x1C, parts[i])) {
          at = data_ + le64(&files_[file + 0x08]), size = le64(&files_[file + 0x10]);
          return true;
        }
        file = le32(&files_[file + 0x04]);
      }
      return false;
    }
    uint32_t child = le32(&dirs_[dir + 0x08]);
    for (int guard = 0; child != NONE && guard < 100000 && !name_is(dirs_, child, 0x14, parts[i]); guard++) {
      if (size_t(child) + 0x18 > dirs_.size()) return false;
      child = le32(&dirs_[child + 0x04]);
    }
    if (child == NONE) return false;
    dir = child;
  }
  return false;
}

bool RomFs::read(const std::string& path, std::vector<uint8_t>& out) {
  uint64_t at = 0, size = 0;
  if (!find(path, at, size) || size > (256ull << 20)) return false;
  out.resize(size_t(size));
  return readAt(at, out.data(), out.size());
}

bool RomFs::code(std::vector<uint8_t>& out) const {
  uint8_t n[0x200], h[0x200], packed;
  if (!readAt(ncch_, n, sizeof n) || !le32(n + 0x1A0)) return false;
  const uint64_t exefs = ncch_ + uint64_t(le32(n + 0x1A0)) * 0x200;
  if (!readAt(exefs, h, sizeof h) || !readAt(ncch_ + 0x20D, &packed, 1)) return false;  // the extended header's flags
  for (int i = 0; i < 10; i++) {
    if (std::memcmp(h + 16 * i, ".code\0\0\0", 8)) continue;
    const uint32_t at = le32(h + 16 * i + 8), size = le32(h + 16 * i + 12);
    if (!size || size > (64u << 20)) return false;
    out.resize(size);
    if (!readAt(exefs + 0x200 + at, out.data(), size)) return false;
    try {
      if (packed & 1) out = blz_unpack(out);
    } catch (const std::runtime_error&) {
      return false;
    }
    return true;
  }
  return false;
}

// ---- GARC, packed files, text ----

std::vector<std::vector<uint8_t>> garc_files(const std::vector<uint8_t>& b) {
  std::vector<std::vector<uint8_t>> out;
  if (b.size() < 0x1C || std::memcmp(b.data(), "CRAG", 4)) return out;
  const uint32_t headerSize = le32(&b[4]), dataOff = le32(&b[0x10]);
  size_t o = headerSize;
  if (o + 8 > b.size() || std::memcmp(&b[o], "OTAF", 4)) return out;
  o += le32(&b[o + 4]);
  if (o + 12 > b.size() || std::memcmp(&b[o], "BTAF", 4)) return out;
  const uint32_t count = le32(&b[o + 8]);
  size_t p = o + 12;
  for (uint32_t i = 0; i < count && p + 4 <= b.size(); i++) {
    const uint32_t bits = le32(&b[p]);
    p += 4;
    std::vector<uint8_t> first;
    bool got = false;
    for (int bit = 0; bit < 32; bit++)
      if (bits >> bit & 1) {
        if (p + 12 > b.size()) return {};
        const uint64_t start = uint64_t(dataOff) + le32(&b[p]), end = uint64_t(dataOff) + le32(&b[p + 4]);
        p += 12;
        if (!got && end >= start && end <= b.size()) first.assign(b.begin() + long(start), b.begin() + long(end));
        got = true;
      }
    out.push_back(std::move(first));
  }
  return out;
}

std::vector<std::vector<uint8_t>> packed_files(const std::vector<uint8_t>& f) {
  std::vector<std::vector<uint8_t>> out;
  if (f.size() < 8) return out;
  const uint32_t n = le16(&f[2]);
  if (4 + 4 * size_t(n + 1) > f.size()) return out;
  for (uint32_t i = 0; i < n; i++) {
    const uint32_t a = le32(&f[4 + 4 * i]), z = le32(&f[8 + 4 * i]);
    out.push_back(z <= f.size() && a <= z ? std::vector<uint8_t>(f.begin() + a, f.begin() + z) : std::vector<uint8_t>());
  }
  return out;
}

std::vector<std::string> text_lines(const std::vector<uint8_t>& f) {
  std::vector<std::string> out;
  if (f.size() < 0x10) return out;
  const uint32_t lines = le16(&f[2]), base = le32(&f[0x0C]);
  uint16_t key = 0x7C89;
  for (uint32_t i = 0; i < lines; i++) {
    const size_t entry = size_t(base) + 4 + i * 8;
    if (entry + 6 > f.size()) break;
    const size_t off = size_t(base) + le32(&f[entry]), len = le16(&f[entry + 4]);
    std::vector<uint16_t> chars(len);
    uint16_t k = key;
    for (size_t j = 0; j < len && off + 2 * j + 2 <= f.size(); j++) {
      chars[j] = le16(&f[off + 2 * j]) ^ k;
      k = uint16_t(k << 3 | k >> 13);
    }
    key = uint16_t(key + 0x2983);
    std::string s;
    for (size_t j = 0; j < len;) {
      const uint16_t c = chars[j];
      if (!c) break;
      if (c == 0x10) {  // a variable: 0x10, its word count, its words
        j += 2 + (j + 1 < len ? chars[j + 1] : 0);
        continue;
      }
      if (c < 0xE000 || c >= 0xF900) put_utf8(s, c);
      j++;
    }
    out.push_back(std::move(s));
  }
  return out;
}

// ---- icons (Gen6Icons.kt) ----

std::vector<uint8_t> lz11(const std::vector<uint8_t>& in) {
  if (in.size() < 4 || in[0] != 0x11) return {};
  size_t size = in[1] | in[2] << 8 | in[3] << 16, at = 4;
  if (!size) {
    if (in.size() < 8) return {};
    size = le32(&in[4]), at = 8;
  }
  if (size > (16u << 20)) return {};
  std::vector<uint8_t> out;
  out.reserve(size);
  while (out.size() < size && at < in.size()) {
    const uint8_t flags = in[at++];
    for (int bit = 7; bit >= 0 && out.size() < size; bit--) {
      if (!(flags >> bit & 1)) {
        if (at >= in.size()) return {};
        out.push_back(in[at++]);
        continue;
      }
      if (at + 1 >= in.size()) return {};
      const uint8_t b0 = in[at];
      size_t len, disp;
      if (b0 >> 4 == 0) {
        if (at + 2 >= in.size()) return {};
        len = ((b0 & 0xF) << 4 | in[at + 1] >> 4) + 0x11, disp = ((in[at + 1] & 0xF) << 8 | in[at + 2]) + 1, at += 3;
      } else if (b0 >> 4 == 1) {
        if (at + 3 >= in.size()) return {};
        len = ((b0 & 0xF) << 12 | in[at + 1] << 4 | in[at + 2] >> 4) + 0x111, disp = ((in[at + 2] & 0xF) << 8 | in[at + 3]) + 1, at += 4;
      } else {
        len = (b0 >> 4) + 1, disp = ((b0 & 0xF) << 8 | in[at + 1]) + 1, at += 2;
      }
      if (disp > out.size()) return {};
      for (size_t i = 0; i < len && out.size() < size; i++) out.push_back(out[out.size() - disp]);
    }
  }
  return out.size() == size ? out : std::vector<uint8_t>();
}

std::vector<uint32_t> gen6_icon(const std::vector<uint8_t>& file) {
  constexpr int W = 40, H = 30;
  const std::vector<uint8_t> d = !file.empty() && file[0] == 0x11 ? lz11(file) : file;
  if (d.size() < 4) return {};
  const uint32_t n = le16(&d[2]);
  if (!n || n > 256 || d.size() < 4 + 2 * size_t(n)) return {};
  const bool wide = n > 16;
  auto c5 = [](uint32_t v) { return (v & 31) * 255 / 31; };
  std::vector<uint32_t> pal(n);
  for (uint32_t i = 0; i < n; i++) {
    const uint32_t v = le16(&d[4 + 2 * i]);
    pal[i] = v & 1 ? 0xFF000000u | c5(v >> 11) << 16 | c5(v >> 6) << 8 | c5(v >> 1) : 0;
  }
  const size_t base = 4 + 2 * size_t(n);
  std::vector<uint32_t> img(size_t(W) * H, 0);
  for (int t = 0; t < 32; t++) {
    const int tx = t % 8 * 8, ty = t / 8 * 8;
    for (int i = 0; i < 64; i++) {
      const size_t k = wide ? base + size_t(t) * 64 + size_t(i) : base + size_t(t) * 32 + size_t(i) / 2;
      const uint32_t byte = k < d.size() ? d[k] : 0;
      const uint32_t idx = wide ? byte : i & 1 ? byte & 0xF : byte >> 4;
      const int x = tx + ((i & 1) | (i >> 1 & 2) | (i >> 2 & 4)), y = ty + ((i >> 1 & 1) | (i >> 2 & 2) | (i >> 3 & 4));
      if (x < W && y < H && idx < n) img[size_t(y) * W + size_t(x)] = pal[idx];
    }
  }
  return img;
}

std::vector<uint32_t> gen7_icon(const std::vector<uint8_t>& file) {
  constexpr int W = 40, H = 30;
  const std::vector<uint8_t> d = !file.empty() && file[0] == 0x11 ? lz11(file) : file;
  if (d.size() < 0x1028 || std::memcmp(&d[d.size() - 0x28], "FLIM", 4)) return {};
  // stored(y, x) of the 32 x 64 texture, from its 8 x 8 Morton tiles (4 across); the icon is stored(x + 12, 30 - y).
  auto stored = [&](int y, int x) -> uint32_t {
    const int t = y / 8 * 4 + x / 8, ix = x % 8, iy = y % 8;
    int i = 0;
    for (int bit = 0; bit < 3; bit++) i |= (ix >> bit & 1) << (2 * bit) | (iy >> bit & 1) << (2 * bit + 1);
    const uint32_t v = le16(&d[size_t(t * 64 + i) * 2]);
    auto c5 = [](uint32_t c) { return (c & 31) * 255 / 31; };
    return v & 1 ? 0xFF000000u | c5(v >> 11) << 16 | c5(v >> 6) << 8 | c5(v >> 1) : 0;
  };
  std::vector<uint32_t> img(size_t(W) * H);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) img[size_t(y) * W + size_t(x)] = stored(x + 12, 30 - y);
  return img;
}

bool load_icons(const std::filesystem::path& cart, const Gen6Layout& layout, std::vector<std::vector<uint32_t>>& out) {
  out.clear();
  RomFs fs;
  std::vector<uint8_t> blob;
  if (!fs.open(cart) || !fs.read(layout.iconPath, blob)) return false;
  const auto files = garc_files(blob);
  if (files.empty()) return false;
  const int egg = layout.eggIcon();
  out.resize(size_t(egg) + 1);
  for (int species = 1; species <= egg; species++) {
    const int at = species == egg ? 0 : species;  // the egg: the table's 0 (the archive's first)
    if (at >= layout.iconCount) continue;
    const size_t index = layout.icons[at];
    if (index >= files.size()) continue;
    const auto icon = layout.gen7() ? gen7_icon(files[index]) : gen6_icon(files[index]);
    if (icon.empty()) continue;
    // 40 x 30 into the DS companion's 32 x 32: the middle 32 columns, 2 rows down.
    std::vector<uint32_t> sq(32 * 32, 0);
    for (int y = 0; y < 30; y++)
      for (int x = 0; x < 32; x++) sq[size_t(y + 2) * 32 + size_t(x)] = icon[size_t(y) * 40 + size_t(x + 4)];
    out[size_t(species)] = std::move(sq);
  }
  return true;
}

// ---- types ----

int gen6_type_percent(int atk, int def) {
  enum { NOR, FIG, FLY, POI, GRO, ROC, BUG, GHO, STE, FIR, WAT, GRA, ELE, PSY, ICE, DRA, DAR, FAI };
  struct Rule {
    std::vector<int> twice, half, none;
  };
  static const Rule RULES[18] = {
      {{}, {ROC, STE}, {GHO}},
      {{NOR, ROC, STE, ICE, DAR}, {FLY, POI, BUG, PSY, FAI}, {GHO}},
      {{FIG, BUG, GRA}, {ROC, STE, ELE}, {}},
      {{GRA, FAI}, {POI, GRO, ROC, GHO}, {STE}},
      {{POI, ROC, STE, FIR, ELE}, {BUG, GRA}, {FLY}},
      {{FLY, BUG, FIR, ICE}, {FIG, GRO, STE}, {}},
      {{GRA, PSY, DAR}, {FIG, FLY, POI, GHO, STE, FIR, FAI}, {}},
      {{GHO, PSY}, {DAR}, {NOR}},
      {{ROC, ICE, FAI}, {STE, FIR, WAT, ELE}, {}},
      {{BUG, STE, GRA, ICE}, {ROC, FIR, WAT, DRA}, {}},
      {{GRO, ROC, FIR}, {WAT, GRA, DRA}, {}},
      {{GRO, ROC, WAT}, {FLY, POI, BUG, STE, FIR, GRA, DRA}, {}},
      {{FLY, WAT}, {GRA, ELE, DRA}, {GRO}},
      {{FIG, POI}, {STE, PSY}, {DAR}},
      {{FLY, GRO, GRA, DRA}, {STE, FIR, WAT, ICE}, {}},
      {{DRA}, {STE}, {FAI}},
      {{GHO, PSY}, {FIG, DAR, FAI}, {}},
      {{FIG, DRA, DAR}, {POI, STE, FIR}, {}},
  };
  if (atk < 0 || atk >= 18 || def < 0 || def >= 18) return 100;
  const Rule& r = RULES[atk];
  auto has = [&](const std::vector<int>& v) { return std::find(v.begin(), v.end(), def) != v.end(); };
  return has(r.twice) ? 200 : has(r.half) ? 50 : has(r.none) ? 0 : 100;
}

int gen6_to_ds_type(int t) { return t < 0 || t > 17 ? -1 : t < 9 ? t : t == 17 ? 9 : t + 1; }

// ---- the cart's tables ----

bool load_tables(const std::filesystem::path& cart, const Gen6Layout& layout, int language, Gen6Tables& out) {
  out = {};
  RomFs fs;
  if (!fs.open(cart)) return false;
  std::vector<uint8_t> blob;
  if (!fs.read(layout.textArchive(language), blob)) return false;
  {
    const auto text = garc_files(blob);
    auto lines = [&](int file) { return size_t(file) < text.size() ? text_lines(text[size_t(file)]) : std::vector<std::string>(); };
    out.species = lines(layout.speciesFile);
    out.moves = lines(layout.movesFile);
    out.items = lines(layout.itemsFile);
    out.places = lines(layout.placesFile);
  }
  // The personal records: +6 / +7 the two types (the same twice for one).
  if (fs.read(layout.personalPath, blob))
    for (const auto& f : garc_files(blob)) out.speciesTypes.push_back(f.size() >= 8 ? std::array<uint8_t, 2>{f[6], f[7]} : std::array<uint8_t, 2>{255, 255});
  // The moves' records: +0 type, +2 category, +3 power.
  if (fs.read(layout.movesPath, blob)) {
    auto files = garc_files(blob);
    if (layout.movesPacked) files = files.empty() ? files : packed_files(files[0]);
    for (const auto& f : files) out.moveMeta.push_back(f.size() >= 6 ? std::array<uint8_t, 3>{f[0], f[3], f[2]} : std::array<uint8_t, 3>{255, 0, 0});
  }
  // The zones' records (zoneRecord bytes each, LZ11-packed in Gen 7; +0x1C's u16 under zonePlaceMask the place's line).
  if (layout.zonesPath && fs.read(layout.zonesPath, blob)) {
    const auto files = garc_files(blob);
    const long at = layout.zoneRecordsFile < 0 ? long(files.size()) + layout.zoneRecordsFile : layout.zoneRecordsFile;
    if (at >= 0 && size_t(at) < files.size()) {
      const auto& f = files[size_t(at)];
      const std::vector<uint8_t> all = !f.empty() && f[0] == 0x11 ? lz11(f) : f;
      const size_t rec = size_t(layout.zoneRecord);
      if (!all.empty() && all.size() % rec == 0)
        for (size_t z = 0; z < all.size() / rec; z++) out.zonePlaces.push_back(uint16_t(le16(&all[z * rec + 0x1C]) & layout.zonePlaceMask));
    }
  }
  return out.ok();
}

// ---- configs (Gen6Reader.kt: found headless on the players' saves) ----

namespace {
const std::vector<Gen6Pocket> POCKETS_XY = {{0x400, 400, 0}, {0xA40, 96, 1}, {0xBC0, 106, 2}, {0xD68, 64, 3}, {0xE68, 64, 4}};
const Gen6Config CONFIG_X{0x08CE1CE8, 0x1E4, 0x158, 0x08C79C2C, 0x08C67154, 0x08C6709E, POCKETS_XY};
// X / Y Legacy 1.0: X's update 1.5 code, the save's blocks 0x10 later.
const Gen6Config CONFIG_X_LEGACY{0x08CE1CF8, 0x1E4, 0x158, 0x08C79C3C, 0x08C67164, 0x08C670AE, POCKETS_XY};
// Omega Ruby / Alpha Sapphire (rev 2): X's structures at their own addresses, the live zone.
const Gen6Config CONFIG_ORAS{0x08CF727C, 0x1E4, 0x158, 0x08C7D350, 0x08C6A880, 0x08C6A7B2, POCKETS_XY};
// Sun / Moon (upstream's, from a Moon save's dumps in Seafolk Village): the heap at 0x30000000 up, X's party shape,
// six pockets of u32 entries (PKHeX's MyItem7SM; the Z-Crystals shown with the key items), MyStatus' language at
// +0x35 and name at +0x38, the live zone (the save's situation keeps the last save's place).
const Gen6Config CONFIG_SM{0x34195E10, 0x1E4, 0x158, 0x330D67D0, 0x330D5934, 0x300019AC,
                           {{0x000, 430, 0}, {0x6B8, 184, 1}, {0x998, 108, 2}, {0xB48, 64, 3}, {0xC48, 72, 4}, {0xD68, 30, 1}},
                           0x35, 0x38, true};
// Ultra Sun / Ultra Moon (found headless on an Ultra Moon v1.2 save, 2026-12-06: the live party decoded, all six; the
// bag's 0xDE0 bytes equal the save's MyItem; the zone 35 in the bedroom, 36 in the living room, 0 in a cutscene).
// The pockets are PKHeX's MyItem7USUM (the TMs from TM01 at +0x9C4). Ultra Sun's are taken to be the same, unchecked.
const Gen6Config CONFIG_USUM{0x33F7FA44, 0x1E4, 0x158, 0x33012818, 0x33011934, 0x300019CC,
                             {{0x000, 427, 0}, {0x6AC, 198, 1}, {0x9C4, 108, 2}, {0xB74, 60, 3}, {0xC64, 67, 4}, {0xD70, 35, 1}},
                             0x35, 0x38, true};
}  // namespace

const Gen6Config* gen6_config(uint64_t id) {
  switch (id) {
    case 0x0004000000055D00ull: case 0x0004000000055E00ull: return &CONFIG_X;   // X, Y: every address X's
    case 0x000400000E4C3100ull: case 0x000400000E4C3200ull: return &CONFIG_X_LEGACY;
    case 0x000400000011C400ull: case 0x000400000011C500ull: return &CONFIG_ORAS;
    case 0x000400000FF5C400ull: case 0x000400000FF5C500ull: return &CONFIG_ORAS;  // Rising Ruby, Sinking Sapphire
    case 0x0004000000164800ull: case 0x0004000000175E00ull: return &CONFIG_SM;  // Sun, Moon
    case 0x00040000001B5000ull: case 0x00040000001B5100ull: return &CONFIG_USUM;  // Ultra Sun, Ultra Moon
    case 0x000400000FF5B100ull: return &CONFIG_USUM;  // Prismatic Moon (Ultra Moon 1.2)
    default: return nullptr;
  }
}
const Gen6Layout* gen6_layout(uint64_t id) {
  if (!gen6_config(id)) return nullptr;
  if (id == 0x000400000011C400ull || id == 0x000400000011C500ull || id == 0x000400000FF5C400ull ||
      id == 0x000400000FF5C500ull)
    return &GEN6_ORAS;
  if (id == 0x0004000000164800ull || id == 0x0004000000175E00ull) return &GEN7_SM;
  if (id == 0x00040000001B5000ull || id == 0x00040000001B5100ull || id == 0x000400000FF5B100ull) return &GEN7_USUM;
  return &GEN6_XY;
}

// ---- PK6 ----

bool pk6_decrypt(const uint8_t* raw, uint8_t* out) {
  static const char* const ORDERS[24] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC",
                                         "BCAD", "BCDA", "BDAC", "BDCA", "CABD", "CADB", "CBAD", "CBDA",
                                         "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};
  const uint32_t ec = le32(raw);
  uint8_t dec[PK6_PARTY];
  std::memcpy(dec, raw, 8);
  uint32_t seed = ec;
  for (size_t i = 8; i < PK6_PARTY; i += 2) {
    if (i == PK6_STORED) seed = ec;  // the party stats: the cipher started again
    seed = seed * 0x41C64E6Du + 0x6073u;
    const uint16_t v = uint16_t(le16(raw + i) ^ (seed >> 16));
    dec[i] = uint8_t(v), dec[i + 1] = uint8_t(v >> 8);
  }
  std::memcpy(out, dec, PK6_PARTY);
  const char* order = ORDERS[((ec >> 13) & 31) % 24];
  for (int k = 0; k < 4; k++) std::memcpy(out + 8 + 56 * (order[k] - 'A'), dec + 8 + 56 * k, 56);
  uint16_t sum = 0;
  for (size_t j = 8; j < PK6_STORED; j += 2) sum = uint16_t(sum + le16(out + j));
  return sum == le16(out + 6);
}

void pk6_encrypt(const uint8_t* plain, uint8_t* raw, bool party) {
  static const char* const ORDERS[24] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC",
                                         "BCAD", "BCDA", "BDAC", "BDCA", "CABD", "CADB", "CBAD", "CBDA",
                                         "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};
  const size_t size = party ? PK6_PARTY : PK6_STORED;
  uint8_t p[PK6_PARTY], shuffled[PK6_PARTY];
  std::memcpy(p, plain, size);
  uint16_t sum = 0;
  for (size_t j = 8; j < PK6_STORED; j += 2) sum = uint16_t(sum + le16(p + j));
  p[6] = uint8_t(sum), p[7] = uint8_t(sum >> 8);
  const uint32_t ec = le32(p);
  std::memcpy(shuffled, p, size);
  const char* order = ORDERS[((ec >> 13) & 31) % 24];
  for (int k = 0; k < 4; k++) std::memcpy(shuffled + 8 + 56 * k, p + 8 + 56 * (order[k] - 'A'), 56);
  std::memcpy(raw, shuffled, 8);
  uint32_t seed = ec;
  for (size_t i = 8; i < size; i += 2) {
    if (i == PK6_STORED) seed = ec;
    seed = seed * 0x41C64E6Du + 0x6073u;
    const uint16_t v = uint16_t(le16(shuffled + i) ^ (seed >> 16));
    raw[i] = uint8_t(v), raw[i + 1] = uint8_t(v >> 8);
  }
}

bool load_save_tables(const std::filesystem::path& cart, const Gen6Layout& layout, int language, Gen6SaveTables& out) {
  out = {};
  RomFs fs;
  if (!fs.open(cart)) return false;
  std::vector<uint8_t> blob;
  if (!fs.read(layout.personalPath, blob)) return false;
  out.personal = garc_files(blob);
  // The last file is every record again in one (Gen 6 / 7 keep it there): it isn't a species.
  if (!out.personal.empty() && out.personal.back().size() > 0x100) out.personal.pop_back();
  if (!fs.read(layout.movesPath, blob)) return false;
  auto moves = garc_files(blob);
  if (layout.movesPacked) moves = moves.empty() ? moves : packed_files(moves[0]);
  for (const auto& f : moves) out.movePp.push_back(f.size() >= 6 ? f[5] : 0);
  // The ability names' text file (found on the US carts, the line of each ability by its number).
  const int abilityFile = layout.family == Gen6Layout::XY ? 34 : layout.family == Gen6Layout::ORAS ? 37
                          : &layout == &GEN7_USUM ? 101 : 96;
  if (!fs.read(layout.textArchive(language), blob)) return false;
  const auto text = garc_files(blob);
  if (size_t(abilityFile) < text.size()) out.abilities = text_lines(text[size_t(abilityFile)]);
  // What the moves come from (Universal Pokemon Randomizer ZX's paths): level up, egg moves, evolutions.
  const std::array<const char*, 3> learn =
      layout.family == Gen6Layout::XY     ? std::array<const char*, 3>{"a/2/1/4", "a/2/1/3", "a/2/1/5"}
      : layout.family == Gen6Layout::ORAS ? std::array<const char*, 3>{"a/1/9/1", "a/1/9/0", "a/1/9/2"}
                                          : std::array<const char*, 3>{"a/0/1/3", "a/0/1/2", "a/0/1/4"};
  if (fs.read(learn[0], blob)) out.levelUp = garc_files(blob);
  if (fs.read(learn[1], blob)) out.eggs = garc_files(blob);
  if (fs.read(learn[2], blob)) out.evolutions = garc_files(blob);
  if (!fs.code(out.code)) out.code.clear();
  return !out.personal.empty() && !out.movePp.empty() && !out.abilities.empty();
}

bool pk6_decode(const uint8_t* p, Gen6Mon& m) {
  m = {};
  m.species = le16(p + 0x08);
  if (!m.species) return false;
  m.encryptionConstant = le32(p);
  m.heldItem = le16(p + 0x0A);
  const uint16_t tid = le16(p + 0x0C), sid = le16(p + 0x0E);
  m.exp = le32(p + 0x10);
  m.ability = p[0x14];
  m.pid = le32(p + 0x18);
  m.nature = p[0x1C];
  m.female = p[0x1D] & 2;
  m.genderless = p[0x1D] & 4;
  m.form = p[0x1D] >> 3;
  for (int i = 0; i < 6; i++) m.evs[size_t(i)] = p[0x1E + i];
  m.nickname = utf16(p + 0x40, 12);
  for (int i = 0; i < 4; i++) m.moves[size_t(i)] = le16(p + 0x5A + 2 * i), m.pp[size_t(i)] = p[0x62 + i];
  const uint32_t iv = le32(p + 0x74);
  for (int i = 0; i < 6; i++) m.ivs[size_t(i)] = int(iv >> (5 * i) & 31);
  m.egg = iv >> 30 & 1;
  m.friendship = p[0xA2];
  m.shiny = ((tid ^ sid ^ (m.pid >> 16) ^ (m.pid & 0xFFFF)) & 0xFFFF) < 16;
  m.status = le32(p + 0xE8);
  m.level = p[0xEC];
  m.hp = le16(p + 0xF0);
  m.maxHp = le16(p + 0xF2);
  m.stats[0] = m.maxHp;
  for (int i = 0; i < 5; i++) m.stats[size_t(i + 1)] = le16(p + 0xF4 + 2 * i);
  return true;
}

Gen6Sample gen6_read(const Gen6Config& c, const ReadMemory& read) {
  Gen6Sample s;
  std::vector<uint8_t> party(size_t(c.partyStride) * 6);
  uint8_t status[0x170];
  if (!read(c.party, party.data(), uint32_t(party.size())) || !read(c.myStatus, status, sizeof status)) return s;
  for (int slot = 0; slot < 6; slot++) {
    uint8_t raw[PK6_PARTY], plain[PK6_PARTY];
    const uint8_t* at = &party[size_t(slot) * c.partyStride];
    std::memcpy(raw, at, PK6_STORED);
    std::memcpy(raw + PK6_STORED, at + c.partyStatsAt, PK6_PARTY - PK6_STORED);
    Gen6Mon m;
    if (pk6_decrypt(raw, plain) && pk6_decode(plain, m) && m.level >= 1 && m.level <= 100) s.party.push_back(std::move(m));
  }
  s.language = status[c.languageAt];
  s.trainer = utf16(status + c.nameAt, 13);
  for (const auto& p : c.pockets) {
    std::vector<uint8_t> bytes(size_t(p.capacity) * 4);
    if (!read(c.bag + p.offset, bytes.data(), uint32_t(bytes.size()))) return s;
    for (uint32_t i = 0; i < p.capacity; i++) {
      const uint32_t v = le32(&bytes[i * 4]);
      const int id = c.bagGen7 ? int(v & 0x3FF) : int(v & 0xFFFF), count = c.bagGen7 ? int(v >> 10 & 0x3FF) : int(v >> 16);
      if (!id) break;
      s.bag.push_back({id, count, p.pocket});
    }
  }
  uint8_t zone[2];
  if (read(c.zone, zone, 2)) s.zone = le16(zone);
  if (c.bagGen7 && s.zone == 0) s.zone = -1;  // Gen 7's live zone reads 0 in cutscenes
  s.valid = true;
  return s;
}

}  // namespace n3ds
