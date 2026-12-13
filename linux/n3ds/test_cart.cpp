// GPL-3.0. n3ds_cart: headers, the save's folder, the format file and the backups before a boot, LOAD SAVE.
#include "n3ds_cart.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace fs = std::filesystem;
using namespace n3ds;

static void put32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = uint8_t(v >> (8 * i)); }
static void put64(uint8_t* p, uint64_t v) { put32(p, uint32_t(v)), put32(p + 4, uint32_t(v >> 32)); }

// A made-up image: the NCSD header and the first partition's NCCH header at 0x4000, nothing else.
static std::vector<uint8_t> image(uint64_t id, bool decrypted) {
  std::vector<uint8_t> b(0x4000 + 0x200, 0);
  std::memcpy(&b[0x100], "NCSD", 4);
  put64(&b[0x108], id);
  put32(&b[0x120], 0x4000 / 0x200);
  std::memcpy(&b[0x4000 + 0x100], "NCCH", 4);
  b[0x4000 + 0x18F] = decrypted ? 0x04 : 0x00;
  return b;
}
static void write(const fs::path& p, const std::vector<uint8_t>& b) {
  fs::create_directories(p.parent_path());
  std::ofstream(p, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
}
static std::vector<uint8_t> read(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}
static size_t count_dirs(const fs::path& p) {
  size_t n = 0;
  for (const auto& e : fs::directory_iterator(p)) n += e.is_directory();
  return n;
}

int main() {
  assert(cart_extension("Pokemon X.3ds") && cart_extension("y.CCI") && !cart_extension("x.nds") && !cart_extension("3ds"));
  assert(supported_title(POKEMON_SUN_USA) && !supported_title(0x0004000000000000ull));
  // Ultra Sun / Ultra Moon: their own saves, a little larger than Sun / Moon's.
  assert(supported_title(POKEMON_US_USA) && supported_title(POKEMON_UM_USA) && game_of(POKEMON_UM_USA) == Game::UltraMoon);
  assert(main_size(POKEMON_US_USA) == 0x6CC00 && std::string(title_of(POKEMON_UM_USA)) == "POKEMON ULTRA MOON");
  // The Mystery Dungeon games boot, but their save format isn't known: no LOAD SAVE, no format written.
  assert(game_of(PMD_GATES_USA) == Game::GatesToInfinity && game_of(PMD_SUPER_MYSTERY_USA) == Game::SuperMystery);
  assert(supported_title(PMD_SUPER_MYSTERY_USA) && main_size(PMD_GATES_USA) == 0);
  assert(game_of(POKEMON_Y_LEGACY) == Game::Y && !std::strcmp(title_of(POKEMON_OR_USA), "POKEMON OMEGA RUBY"));

  const fs::path dir = fs::temp_directory_path() / "pd-n3ds-cart-test";
  fs::remove_all(dir);
  write(dir / "x.3ds", image(POKEMON_X_USA, true));
  write(dir / "enc.3ds", image(POKEMON_MOON_USA, false));
  write(dir / "junk.3ds", std::vector<uint8_t>(0x300, 0x41));
  Header x = header_of(dir / "x.3ds");
  assert(x.cart && x.decrypted && x.titleId == POKEMON_X_USA);
  Header enc = header_of(dir / "enc.3ds");
  assert(enc.cart && !enc.decrypted && enc.titleId == POKEMON_MOON_USA);
  assert(!header_of(dir / "junk.3ds").cart && !header_of(dir / "missing.3ds").cart);

  const fs::path user = dir / "n3ds", backups = dir / "backups";
  const fs::path folder = save_folder(user, POKEMON_X_USA);
  assert(folder.generic_string() == (user / "sdmc/Nintendo 3DS/00000000000000000000000000000000/"
                                              "00000000000000000000000000000000/title/00040000/00055d00/data/00000001")
                                          .generic_string());
  std::string err;
  // A new game: nothing to back up, no format written (the game formats its own).
  assert(prepare_save(user, backups, POKEMON_X_USA, err, "20261204-000000"));
  assert(!fs::exists(save_metadata(user, POKEMON_X_USA)) && !fs::exists(backups));
  // A save put in by hand without its format file: the format is written, the save backed up.
  write(folder / "main", std::vector<uint8_t>(0x65600, 7));
  assert(prepare_save(user, backups, POKEMON_X_USA, err, "20261204-000001"));
  auto meta = read(save_metadata(user, POKEMON_X_USA));
  assert(meta.size() == 16 && meta[0] == 0 && meta[2] == 4 && meta[4] == 1 && meta[8] == 1 && meta[12] == 1);
  assert(read(backups / "0004000000055d00" / "20261204-000001" / "main") == read(folder / "main"));
  // The same save again: no second copy.
  assert(prepare_save(user, backups, POKEMON_X_USA, err, "20261204-000002"));
  assert(count_dirs(backups / "0004000000055d00") == 1);
  // A changed save each time: the newest 10 kept.
  for (int i = 0; i < 12; i++) {
    write(folder / "main", std::vector<uint8_t>(0x65600, uint8_t(10 + i)));
    char stamp[32];
    std::snprintf(stamp, sizeof stamp, "20261204-01%04d", i);
    assert(prepare_save(user, backups, POKEMON_X_USA, err, stamp));
  }
  assert(count_dirs(backups / "0004000000055d00") == 10);
  // A save of a cart PokeDaisy doesn't know, with no format file: refused, untouched.
  const uint64_t other = 0x0004000000123400ull;
  write(save_folder(user, other) / "main", std::vector<uint8_t>(16, 1));
  assert(!prepare_save(user, backups, other, err, "x") && !err.empty());
  // A Mystery Dungeon save without its format file: refused too (its own format isn't known), with no file written.
  err.clear();
  write(save_folder(user, PMD_GATES_USA) / "game_data", std::vector<uint8_t>(16, 2));
  assert(!prepare_save(user, backups, PMD_GATES_USA, err, "x") && !err.empty());
  assert(!fs::exists(save_metadata(user, PMD_GATES_USA)));
  err.clear();
  assert(!load_save(user, backups, PMD_GATES_USA, std::vector<uint8_t>(16, 1), err, "x") && !err.empty());
  // LOAD SAVE: the wrong size is refused; the right one replaces main after a backup.
  err.clear();
  assert(!load_save(user, backups, POKEMON_X_USA, std::vector<uint8_t>(100, 1), err, "20261204-020000") && !err.empty());
  assert(load_save(user, backups, POKEMON_X_USA, std::vector<uint8_t>(0x65600, 99), err, "20261204-020001"));
  assert(read(folder / "main") == std::vector<uint8_t>(0x65600, 99));
  assert(!fs::exists(folder.parent_path() / "main.tmp"));
  // Into a game never played: its folder and format file are made.
  assert(load_save(user, backups, POKEMON_SUN_USA, std::vector<uint8_t>(0x6BE00, 5), err, "20261204-030000"));
  assert(fs::exists(save_metadata(user, POKEMON_SUN_USA)) && fs::file_size(save_folder(user, POKEMON_SUN_USA) / "main") == 0x6BE00);
  // SAVES BESIDE GAMES: DATA/n3ds's save copied to the games' folder once, format file too; the old one stays.
  const fs::path games = dir / "games";
  assert(move_save_beside(user, games, POKEMON_X_USA, err));
  assert(read(save_folder(games, POKEMON_X_USA) / "main") == read(folder / "main"));
  assert(read(save_metadata(games, POKEMON_X_USA)) == read(save_metadata(user, POKEMON_X_USA)));
  assert(fs::exists(folder / "main"));
  // A save already beside the game wins: nothing copied over it.
  write(folder / "main", std::vector<uint8_t>(0x65600, 42));
  assert(move_save_beside(user, games, POKEMON_X_USA, err));
  assert(read(save_folder(games, POKEMON_X_USA) / "main") == std::vector<uint8_t>(0x65600, 99));
  // No save in DATA: nothing made beside the game.
  assert(move_save_beside(user, games, POKEMON_Y_USA, err) && !fs::exists(save_folder(games, POKEMON_Y_USA)));
  // Azahar's user folder kept in the games' folder: its sdmc is the SD card; with none, the games' folder's own.
  const fs::path lib = dir / "lib";
  fs::create_directories(lib / "boxart");
  assert(sd_home(lib) == lib);
  write(lib / "Emulation" / "config" / "config.ini", {});
  assert(sd_home(lib) == lib / "Emulation");
  fs::create_directories(lib / "Azahar" / "sdmc" / "Nintendo 3DS");
  assert(sd_home(lib) == lib / "Azahar");  // a folder already holding a 3DS SD card comes first
  fs::create_directories(lib / "sdmc" / "Nintendo 3DS");
  assert(sd_home(lib) == lib);
  fs::remove_all(dir);
  std::puts("n3ds cart: ok");
  return 0;
}
