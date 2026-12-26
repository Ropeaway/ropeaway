// GPL-3.0. The 3DS games' companion data, without Azahar: the cart's names and records (its RomFS, GARC archives and
// text files), and the party, bag and trainer read from the running game's memory. The Android app's Gen6Reader.kt,
// Gen6Text.kt (RomFs, Gen6Moves, Gen6Personal, Gen6Types, Gen6Zones) and N3dsLayout.kt, ported. Names are always read
// from the player's own cart, never bundled.
#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace n3ds {

// Where a cart keeps what the companion reads (N3dsLayout): X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon (Gen 7).
struct Gen6Layout {
  enum Family { XY, ORAS, SM } family;
  std::array<int, 9> textArchives;  // by the save's language (MyStatus): <textPrefix><n>; -1 = none (English's then)
  int speciesFile, movesFile, itemsFile, placesFile;
  const char* movesPath;
  bool movesPacked;  // one file of records (ORAS) instead of one file a move (X / Y)
  const char* personalPath;
  const char* zonesPath;  // nullptr: no zone records known (no PLACE)
  int zoneRecordsFile;  // negative: from the end
  int maxSpecies;
  const char* iconPath;  // the party icons' archive (X / ORAS: CLIM; Gen 7: a BFLIM stored turned)
  const char* textPrefix = "a/0/7/";
  int zoneRecord = 0x38;            // each zone record's size (the place's line a u16 at +0x1C)
  uint16_t zonePlaceMask = 0x1FF;
  const uint16_t* icons = nullptr;  // the icon table by species (0 the egg's), iconCount long
  int iconCount = 0;
  std::string textArchive(int language) const;
  bool gen7() const { return family == SM; }
  // The DS shell's slot for the egg's icon (after the last species).
  int eggIcon() const { return maxSpecies + 1; }
};
extern const Gen6Layout GEN6_XY, GEN6_ORAS, GEN7_SM, GEN7_USUM;

// A decrypted cart image's RomFS (NCSD, the first NCCH partition, IVFC level 3): files by path ("a/0/7/4").
class RomFs {
 public:
  // False when the file isn't a decrypted cart with a RomFS.
  bool open(const std::filesystem::path& cart);
  // The file at path, whole; false when there's none.
  bool read(const std::string& path, std::vector<uint8_t>& out);
  // The program's code (the first partition's ExeFS ".code", unpacked when the cart packs it); false without one.
  bool code(std::vector<uint8_t>& out) const;

 private:
  std::filesystem::path cart_;
  std::vector<uint8_t> dirs_, files_;
  uint64_t data_ = 0, ncch_ = 0;
  bool find(const std::string& path, uint64_t& at, uint64_t& size) const;
  bool readAt(uint64_t at, void* out, size_t n) const;
};

// A GARC's files (each one's first sub-file), in order; empty when it isn't one.
std::vector<std::vector<uint8_t>> garc_files(const std::vector<uint8_t>& blob);
// A packed file (u16 count at +2, then count + 1 u32 offsets): its parts (ORAS' moves).
std::vector<std::vector<uint8_t>> packed_files(const std::vector<uint8_t>& f);
// A Gen 6 text file's lines as UTF-8, the game's variables (0x10, a count, its words) left out.
std::vector<std::string> text_lines(const std::vector<uint8_t>& f);

// An LZ11 stream (0x11, its size, then flagged blocks) unpacked; empty when it isn't one.
std::vector<uint8_t> lz11(const std::vector<uint8_t>& in);
// One Gen 7 party icon file (compressed or not: a BFLIM, 64 x 32 RGBA5551 stored turned, then a "FLIM" footer) as
// 40 x 30 ARGB, laid out as Gen 6's; empty when it isn't one.
std::vector<uint32_t> gen7_icon(const std::vector<uint8_t>& file);
// One party icon file (compressed or not: u16, u16 colour count, RGBA5551 colours, then 4- or 8-bit pixels in Morton
// tiles over 64 x 32) as 40 x 30 ARGB; empty when it isn't one.
std::vector<uint32_t> gen6_icon(const std::vector<uint8_t>& file);
// The party icons by species (1..maxSpecies, eggIcon() the egg's), each 32 x 32 ARGB as the DS companion draws them (the
// icon's middle 32 columns, its 30 rows 2 down); empty where there's none. False when the cart's archive can't be read.
bool load_icons(const std::filesystem::path& cart, const Gen6Layout& layout, std::vector<std::vector<uint32_t>>& out);

// Gen 6's types by number (NORMAL 0 .. FAIRY 17) and its chart: percent (0, 50, 100, 200) of a move of type atk on def.
int gen6_type_percent(int atk, int def);
// A Gen 6 type as the DS companion numbers its types (Fairy in the ??? slot, 9; Fire 10 .. Dark 17).
int gen6_to_ds_type(int t);

// What the companion takes from the cart: names by id, each species' two types and each move's type and power (Gen 6
// numbers), each zone's line in the place names.
struct Gen6Tables {
  std::vector<std::string> species, moves, items, places;
  std::vector<std::array<uint8_t, 2>> speciesTypes;
  std::vector<std::array<uint8_t, 3>> moveMeta;  // type, power, category (0 status, 1 physical, 2 special)
  std::vector<uint16_t> zonePlaces;
  bool ok() const { return !species.empty() && !moves.empty() && !items.empty(); }
};
// The cart's tables in the save's language (MyStatus' byte); false when the cart can't be read that far.
bool load_tables(const std::filesystem::path& cart, const Gen6Layout& layout, int language, Gen6Tables& out);

// ---- the running game's memory (Gen6Reader) ----

struct Gen6Pocket {
  uint32_t offset, capacity;
  int pocket;  // the companion's: 0 items, 1 key items, 2 TMs / HMs, 3 medicine, 4 berries
};
struct Gen6Config {
  uint32_t party, partyStride, partyStatsAt, myStatus, bag, zone;
  std::vector<Gen6Pocket> pockets;
  uint32_t languageAt = 0x2D, nameAt = 0x48;
  bool bagGen7 = false;  // u32 entries: the item the low 10 bits, the count the next 10 (Gen 6: u16 item, u16 count)
};
// The game's config and cart layout for a title id (X / Y, X / Y Legacy, Omega Ruby / Alpha Sapphire, Sun / Moon, Ultra Sun / Ultra Moon); nullptr for
// a game the companion can't read yet.
const Gen6Config* gen6_config(uint64_t titleId);
const Gen6Layout* gen6_layout(uint64_t titleId);

constexpr size_t PK6_STORED = 0xE8, PK6_PARTY = 0x104;
// A PK6 / PK7 (the same record; party stats included) decrypted and unshuffled; false when its checksum is off.
bool pk6_decrypt(const uint8_t* raw, uint8_t* out);
// SAVE EDITOR's way back: a decrypted record (PK6_PARTY bytes when PARTY, else PK6_STORED) with its checksum set,
// shuffled and encrypted again, into RAW (the same size). pk6_decrypt reads it back as PLAIN.
void pk6_encrypt(const uint8_t* plain, uint8_t* raw, bool party);

// What SAVE EDITOR takes from the cart besides the names: each personal record whole (forms after the species), each
// move's PP and the ability names, in the save's language.
struct Gen6SaveTables {
  std::vector<std::vector<uint8_t>> personal;
  std::vector<uint8_t> movePp;
  std::vector<std::string> abilities;
  // What the moves come from, a file each by species (forms after them), and the program's code (its TM table). Empty
  // where the cart's couldn't be read: the editor then says so and lists what it can.
  std::vector<std::vector<uint8_t>> levelUp, eggs, evolutions;
  std::vector<uint8_t> code;
};
bool load_save_tables(const std::filesystem::path& cart, const Gen6Layout& layout, int language, Gen6SaveTables& out);

struct Gen6Mon {
  uint32_t encryptionConstant = 0, pid = 0, exp = 0, status = 0;
  int species = 0, form = 0, heldItem = 0, ability = 0, nature = 0, friendship = 0;
  bool female = false, genderless = false, egg = false, shiny = false;
  std::string nickname;
  std::array<int, 4> moves{}, pp{};
  int level = 0, hp = 0, maxHp = 0;
  std::array<int, 6> stats{}, ivs{}, evs{};  // HP, Attack, Defense, Speed, Sp. Atk, Sp. Def
};
// A decrypted PK6 (pk6_decrypt) decoded; false for an empty slot.
bool pk6_decode(const uint8_t* plain, Gen6Mon& out);

struct Gen6Item {
  int id, count, pocket;
};
struct Gen6Sample {
  bool valid = false;
  std::vector<Gen6Mon> party;
  std::vector<Gen6Item> bag;
  std::string trainer;
  int language = 2, zone = -1;
};
using ReadMemory = std::function<bool(uint32_t addr, void* out, uint32_t size)>;
// The party, bag, trainer and zone from the game's memory; valid stays false when the reads fail.
Gen6Sample gen6_read(const Gen6Config& c, const ReadMemory& read);

}  // namespace n3ds
