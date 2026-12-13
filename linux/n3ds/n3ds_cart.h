// GPL-3.0. 3DS carts and their saves on the desktop host, without Azahar: what a .3ds / .cci file is, whether it plays,
// and what has to be in place before it boots. The Android app's N3dsCart.kt and N3dsSaves.kt, ported.
#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace n3ds {

// The carts PokeDaisy plays (the US carts hold every language).
constexpr uint64_t POKEMON_X_USA = 0x0004000000055D00ull;
constexpr uint64_t POKEMON_Y_USA = 0x0004000000055E00ull;
constexpr uint64_t POKEMON_OR_USA = 0x000400000011C400ull;  // Omega Ruby, revision 2
constexpr uint64_t POKEMON_AS_USA = 0x000400000011C500ull;  // Alpha Sapphire, revision 2
constexpr uint64_t POKEMON_SUN_USA = 0x0004000000164800ull;
constexpr uint64_t POKEMON_MOON_USA = 0x0004000000175E00ull;
constexpr uint64_t POKEMON_US_USA = 0x00040000001B5000ull;  // Ultra Sun
constexpr uint64_t POKEMON_UM_USA = 0x00040000001B5100ull;  // Ultra Moon
// X Legacy / Y Legacy v1.0: hacks built from the player's own X / Y under title ids of their own (own saves).
constexpr uint64_t POKEMON_X_LEGACY = 0x000400000E4C3100ull;
constexpr uint64_t POKEMON_Y_LEGACY = 0x000400000E4C3200ull;
// Rising Ruby / Sinking Sapphire 2.1: Drayano's hacks built from the player's own Omega Ruby / Alpha Sapphire 1.4 under
// title ids of their own (own saves); the game code is unchanged, so they read as ORAS.
constexpr uint64_t POKEMON_RISING_RUBY = 0x000400000FF5C400ull;
constexpr uint64_t POKEMON_SINKING_SAPPHIRE = 0x000400000FF5C500ull;
// Prismatic Moon: a hack built from the player's own Ultra Moon with its 1.2 update merged in, under a title id of its
// own (own save); it reads as Ultra Moon 1.2.
constexpr uint64_t POKEMON_PRISMATIC_MOON = 0x000400000FF5B100ull;
// The Mystery Dungeon games: they play (both screens), with no companion. Their save formats aren't known here, so a
// save without its format file is refused rather than given the main series' format, and LOAD SAVE isn't offered.
constexpr uint64_t PMD_GATES_USA = 0x00040000000BA800ull;           // Gates to Infinity
constexpr uint64_t PMD_SUPER_MYSTERY_USA = 0x0004000000174600ull;   // Super Mystery Dungeon

enum class Game { Unknown, X, Y, OmegaRuby, AlphaSapphire, Sun, Moon, UltraSun, UltraMoon, GatesToInfinity, SuperMystery };
Game game_of(uint64_t titleId);
// "POKEMON X", "X LEGACY", ...; nullptr for a cart PokeDaisy doesn't know.
const char* title_of(uint64_t titleId);
bool supported_title(uint64_t titleId);

// True for the file names a 3DS cart image goes by (.3ds, .cci; any case).
bool cart_extension(const std::string& name);

struct Header {
  bool cart = false;       // "NCSD" at 0x100 and an "NCCH" first partition
  uint64_t titleId = 0;    // the media id at 0x108
  bool decrypted = false;  // the first partition's NoCrypto flag (NCCH flags[7] bit 2, +0x18F)
};
// From the image's first bytes: the NCSD header (0x200) and its first partition's NCCH header (0x200), which sits at
// the partition table's first offset (0x120, in 0x200-byte units). read(offset, out, size) fills out or fails.
template <typename Read> Header read_header(Read read);
Header header_of(const std::filesystem::path& file);
Header parse_header(const uint8_t* ncsd, size_t ncsdSize, const uint8_t* ncch, size_t ncchSize);
uint32_t first_partition_offset(const uint8_t* ncsd, size_t ncsdSize);  // bytes; 0 = none

// Azahar's user folder holds the emulated SD card; a cart's save archive is a folder in it:
// sdmc/Nintendo 3DS/<32 zeros>/<32 zeros>/title/<high>/<low>/data/00000001, its format in 00000001.metadata beside it.
std::filesystem::path save_folder(const std::filesystem::path& userDir, uint64_t titleId);
std::filesystem::path save_metadata(const std::filesystem::path& userDir, uint64_t titleId);
// The size of each game's one save file, "main" (0 for a game without one known: its save format isn't known either).
uint32_t main_size(uint64_t titleId);

// Before a boot. Without the format file the game is told its save isn't formatted and formats it again, deleting it
// (seen headless on Android), so a save without one gets the game's own format written, or the boot is refused for a
// game whose format isn't known. The save as it is now is copied to backups/<title id>/<time>/ first (the newest 10
// that differ are kept). False with the reason in err when the game mustn't boot.
bool prepare_save(const std::filesystem::path& userDir, const std::filesystem::path& backupsDir, uint64_t titleId,
                  std::string& err, const std::string& stamp);
// SAVES BESIDE GAMES: the folder whose sdmc is the SD card of the games in GAMES. An Azahar user folder kept in the
// games' folder (a direct subfolder holding sdmc/Nintendo 3DS, or else config/config.ini, as Azahar on Android makes
// when the player picks one there) wins, so both share every save; else GAMES itself (GAMES/sdmc).
std::filesystem::path sd_home(const std::filesystem::path& games);
// SAVES BESIDE GAMES: a save the game has only at FROM (DATA/n3ds) is copied to TO (the games' folder) the first time,
// byte-checked, its format file with it; FROM is left as it was. Nothing happens when TO has a save already or FROM has
// none. False with the reason in err (and nothing left half-copied at TO) when the copy failed.
bool move_save_beside(const std::filesystem::path& from, const std::filesystem::path& to, uint64_t titleId,
                      std::string& err);
// LOAD SAVE: another emulator's or a console's "main" becomes the game's save (checked by size, the current one
// backed up, the format written, replaced in one rename).
bool load_save(const std::filesystem::path& userDir, const std::filesystem::path& backupsDir, uint64_t titleId,
               const std::vector<uint8_t>& main, std::string& err, const std::string& stamp);

template <typename Read> Header read_header(Read read) {
  uint8_t ncsd[0x200], ncch[0x200];
  if (!read(0, ncsd, sizeof ncsd)) return {};
  const uint32_t at = first_partition_offset(ncsd, sizeof ncsd);
  if (!at || !read(at, ncch, sizeof ncch)) return {};
  return parse_header(ncsd, sizeof ncsd, ncch, sizeof ncch);
}

}  // namespace n3ds
