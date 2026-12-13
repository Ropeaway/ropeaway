// GPL-3.0. See n3ds_cart.h.
#include "n3ds_cart.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <system_error>

namespace n3ds {
namespace fs = std::filesystem;
namespace {
uint32_t le32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
uint64_t le64(const uint8_t* p) { return uint64_t(le32(p)) | uint64_t(le32(p + 4)) << 32; }

struct Known {
  uint64_t id;
  Game game;
  const char* title;
  uint32_t mainSize;
};
// The save sizes are the games' own "main" (X / Y's checked on Citra saves; the Android app's N3dsSaves.MAIN_SIZES).
const Known KNOWN[] = {
    {POKEMON_X_USA, Game::X, "POKEMON X", 0x65600},
    {POKEMON_Y_USA, Game::Y, "POKEMON Y", 0x65600},
    {POKEMON_X_LEGACY, Game::X, "X LEGACY", 0x65600},
    {POKEMON_Y_LEGACY, Game::Y, "Y LEGACY", 0x65600},
    {POKEMON_OR_USA, Game::OmegaRuby, "POKEMON OMEGA RUBY", 0x76000},
    {POKEMON_AS_USA, Game::AlphaSapphire, "POKEMON ALPHA SAPPHIRE", 0x76000},
    {POKEMON_RISING_RUBY, Game::OmegaRuby, "RISING RUBY", 0x76000},
    {POKEMON_SINKING_SAPPHIRE, Game::AlphaSapphire, "SINKING SAPPHIRE", 0x76000},
    {POKEMON_SUN_USA, Game::Sun, "POKEMON SUN", 0x6BE00},
    {POKEMON_MOON_USA, Game::Moon, "POKEMON MOON", 0x6BE00},
    {POKEMON_US_USA, Game::UltraSun, "POKEMON ULTRA SUN", 0x6CC00},
    {POKEMON_UM_USA, Game::UltraMoon, "POKEMON ULTRA MOON", 0x6CC00},
    {POKEMON_PRISMATIC_MOON, Game::UltraMoon, "PRISMATIC MOON", 0x6CC00},
    {PMD_GATES_USA, Game::GatesToInfinity, "GATES TO INFINITY", 0},
    {PMD_SUPER_MYSTERY_USA, Game::SuperMystery, "SUPER MYSTERY DUNGEON", 0},
};
const Known* known(uint64_t id) {
  for (const auto& k : KNOWN)
    if (k.id == id) return &k;
  return nullptr;
}
const char* ZEROS = "00000000000000000000000000000000";

std::vector<uint8_t> read_all(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}
bool write_all(const fs::path& p, const uint8_t* data, size_t size) {
  std::FILE* f = nullptr;
#ifdef _WIN32
  f = _wfopen(p.c_str(), L"wb");
#else
  f = std::fopen(p.c_str(), "wb");
#endif
  if (!f) return false;
  bool ok = std::fwrite(data, 1, size, f) == size;
  ok = std::fflush(f) == 0 && ok;
  ok = std::fclose(f) == 0 && ok;
  return ok;
}
std::vector<fs::path> files_in(const fs::path& dir) {
  std::vector<fs::path> out;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(dir, ec))
    if (e.is_regular_file(ec)) out.push_back(e.path());
  std::sort(out.begin(), out.end());
  return out;
}
std::string hex_id(uint64_t id) {
  char s[17];
  std::snprintf(s, sizeof s, "%016llx", (unsigned long long)id);
  return s;
}
// The save archive's format as the game makes it (FS:FormatSaveData, Azahar's ArchiveFormatInfo): every game here
// makes the same one (0x40000 bytes, a directory, a file, duplicated data), seen from each making its own new save.
bool write_format(const fs::path& file) {
  uint8_t b[16] = {};
  const uint32_t total = 0x40000, dirs = 1, files = 1;
  std::memcpy(b, &total, 4), std::memcpy(b + 4, &dirs, 4), std::memcpy(b + 8, &files, 4);
  b[12] = 1;
  return write_all(file, b, sizeof b);
}
// The save's files into backups/<id>/<stamp>/, unless the newest backup holds the same bytes; the newest 10 are kept.
bool backup(const fs::path& backupsDir, uint64_t id, const std::vector<fs::path>& files, const std::string& stamp,
            std::string& err) {
  std::error_code ec;
  const fs::path dir = backupsDir / hex_id(id);
  std::vector<fs::path> previous;
  for (const auto& e : fs::directory_iterator(dir, ec))
    if (e.is_directory(ec)) previous.push_back(e.path());
  std::sort(previous.begin(), previous.end());
  if (!previous.empty()) {
    const fs::path& last = previous.back();
    bool same = true;
    for (const auto& f : files)
      if (!fs::is_regular_file(last / f.filename(), ec) || read_all(last / f.filename()) != read_all(f)) same = false;
    if (same) return true;
  }
  const fs::path to = dir / stamp;
  fs::create_directories(to, ec);
  for (const auto& f : files) {
    const auto bytes = read_all(f);
    if (!write_all(to / f.filename(), bytes.data(), bytes.size())) {
      err = "Can't back up the save to " + to.string();
      return false;
    }
  }
  previous.push_back(to);
  std::sort(previous.begin(), previous.end());
  previous.erase(std::unique(previous.begin(), previous.end()), previous.end());
  while (previous.size() > 10) {
    fs::remove_all(previous.front(), ec);
    previous.erase(previous.begin());
  }
  return true;
}
}  // namespace

Game game_of(uint64_t id) { return known(id) ? known(id)->game : Game::Unknown; }
const char* title_of(uint64_t id) { return known(id) ? known(id)->title : nullptr; }
bool supported_title(uint64_t id) { return known(id) != nullptr; }
uint32_t main_size(uint64_t id) { return known(id) ? known(id)->mainSize : 0; }

bool cart_extension(const std::string& name) {
  const auto dot = name.find_last_of('.');
  if (dot == std::string::npos) return false;
  std::string ext = name.substr(dot + 1);
  for (auto& c : ext) c = char(std::tolower((unsigned char)c));
  return ext == "3ds" || ext == "cci";
}

uint32_t first_partition_offset(const uint8_t* ncsd, size_t size) {
  if (size < 0x200 || std::memcmp(ncsd + 0x100, "NCSD", 4)) return 0;
  return le32(ncsd + 0x120) * 0x200u;
}

Header parse_header(const uint8_t* ncsd, size_t ncsdSize, const uint8_t* ncch, size_t ncchSize) {
  Header h;
  if (!first_partition_offset(ncsd, ncsdSize) || ncchSize < 0x200 || std::memcmp(ncch + 0x100, "NCCH", 4)) return h;
  h.cart = true;
  h.titleId = le64(ncsd + 0x108);
  h.decrypted = (ncch[0x18F] & 0x04) != 0;
  return h;
}

Header header_of(const fs::path& file) {
  std::ifstream f(file, std::ios::binary);
  if (!f) return {};
  return read_header([&](uint64_t at, uint8_t* out, size_t n) {
    f.clear();
    f.seekg(std::streamoff(at));
    f.read(reinterpret_cast<char*>(out), std::streamsize(n));
    return size_t(f.gcount()) == n;
  });
}

fs::path save_folder(const fs::path& user, uint64_t id) {
  char high[9], low[9];
  std::snprintf(high, sizeof high, "%08x", unsigned(id >> 32));
  std::snprintf(low, sizeof low, "%08x", unsigned(id));
  return user / "sdmc" / "Nintendo 3DS" / ZEROS / ZEROS / "title" / high / low / "data" / "00000001";
}
fs::path save_metadata(const fs::path& user, uint64_t id) {
  return save_folder(user, id).parent_path() / "00000001.metadata";
}

bool prepare_save(const fs::path& user, const fs::path& backupsDir, uint64_t id, std::string& err,
                  const std::string& stamp) {
  const auto files = files_in(save_folder(user, id));
  if (files.empty()) return true;  // a new game: it formats its own save
  std::error_code ec;
  if (!fs::is_regular_file(save_metadata(user, id), ec)) {
    if (!main_size(id)) {  // only the main series' format is known
      err = "This game's save has no format file, and Ropeaway doesn't know the game's own.";
      return false;
    }
    if (!write_format(save_metadata(user, id))) {
      err = "Can't write the save's format file";
      return false;
    }
  }
  return backup(backupsDir, id, files, stamp, err);
}

fs::path sd_home(const fs::path& games) {
  std::error_code ec;
  if (fs::is_directory(games / "sdmc" / "Nintendo 3DS", ec)) return games;
  std::vector<fs::path> subs;
  for (const auto& e : fs::directory_iterator(games, ec))
    if (e.is_directory(ec) && e.path().filename() != "sdmc") subs.push_back(e.path());
  std::sort(subs.begin(), subs.end());
  for (const auto& d : subs)
    if (fs::is_directory(d / "sdmc" / "Nintendo 3DS", ec)) return d;
  for (const auto& d : subs)
    if (fs::is_regular_file(d / "config" / "config.ini", ec)) return d;
  return games;
}

bool move_save_beside(const fs::path& from, const fs::path& to, uint64_t id, std::string& err) {
  const auto have = files_in(save_folder(to, id)), old = files_in(save_folder(from, id));
  if (!have.empty() || old.empty()) return true;
  std::vector<std::pair<fs::path, fs::path>> copies;  // source, destination
  for (const auto& f : old) copies.push_back({f, save_folder(to, id) / f.filename()});
  std::error_code ec;
  if (fs::is_regular_file(save_metadata(from, id), ec) && !fs::exists(save_metadata(to, id), ec))
    copies.push_back({save_metadata(from, id), save_metadata(to, id)});
  fs::create_directories(save_folder(to, id), ec);
  std::vector<fs::path> made;
  for (const auto& [src, dst] : copies) {
    const auto bytes = read_all(src);
    if (!write_all(dst, bytes.data(), bytes.size()) || read_all(dst) != bytes) {
      for (const auto& m : made) fs::remove(m, ec);
      fs::remove(dst, ec);
      err = "Can't copy the 3DS save beside the game";
      return false;
    }
    made.push_back(dst);
  }
  return true;
}

bool load_save(const fs::path& user, const fs::path& backupsDir, uint64_t id, const std::vector<uint8_t>& main,
               std::string& err, const std::string& stamp) {
  const uint32_t size = main_size(id);
  if (!size) {
    err = "Ropeaway can't load a save into this game yet";
    return false;
  }
  if (main.size() != size) {
    err = "That isn't a save of this game";
    return false;
  }
  const fs::path folder = save_folder(user, id);
  std::error_code ec;
  fs::create_directories(folder, ec);
  const auto files = files_in(folder);
  if (!files.empty() && !backup(backupsDir, id, files, stamp, err)) return false;
  // Beside the archive's folder, never in it: every file in there is one of the save's.
  const fs::path tmp = folder.parent_path() / "main.tmp";
  if (!write_all(tmp, main.data(), main.size())) {
    err = "Can't write the save";
    return false;
  }
  if (!fs::is_regular_file(save_metadata(user, id), ec) && !write_format(save_metadata(user, id))) {
    fs::remove(tmp, ec);
    err = "Can't write the save";
    return false;
  }
  fs::rename(tmp, folder / "main", ec);
  if (ec) {
    fs::remove(tmp, ec);
    err = "Can't write the save";
    return false;
  }
  return true;
}

}  // namespace n3ds
