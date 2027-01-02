// GPL-3.0. Live Gen 4/5 reader adapted from the Android companion.
#pragma once
#include <cstddef>
#include <cstdint>
#include <array>
#include <vector>
#include <string>

// Kalos: the 3DS's Gen 6 and 7 games (X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon), read by the 3DS host (linux/n3ds/gen6.h) into a
// DsCompanion, their names, types and moves from their cart (ds_set_kalos). PARTY and BAG.
enum class DsGame { Unsupported, Platinum, Johto, Black, White, Black2, White2, Kalos };
bool ds_unova(DsGame game);
bool ds_unova_sequel(DsGame game);
DsGame ds_companion_game(const char* sha1);
// Maps the digest of a known decrypted dump to the digest of the retail dump it
// is the same ROM as, so every digest check downstream sees one id per game.
const char* ds_canonical_sha1(const char* sha1);
int ds_egg_icon(DsGame game);
// Platinum (USA) by its header (CPUE): rev 1, as the Android app tells it (any dump of it, trimmed, decrypted or
// re-signed, and Renegade Platinum, which keeps the retail RAM layout), and rev 0, whose save, party, field and battle
// structs sit where rev 1's do (checked on a rev 0 save and a battle state: party, bag, map, battle phases).
bool ds_platinum_cart(const uint8_t* rom,size_t size);
// Renegade Platinum (v1.2.0 / v1.3.0 / Classic): overlay 16 points its type chart into overlay 21 (RenegadePlatinum.kt).
bool ds_renegade_platinum(const uint8_t* rom,size_t size);
// Origin HeartGold (v4.0.3, English 1.0.0): a Japanese HeartGold's header (IPKJ rev 0), told apart by SaveData_Get's
// pool word in its ARM9 (OriginHeartGold.kt). It runs as DsGame::Johto on its own save offsets and, once ds_set_origin
// hands them over, its own tables read from the cart (ds_read_origin, map_art.h).
bool ds_origin_cart(const uint8_t* rom,size_t size);
constexpr int dsOriginLastNational=1025, dsOriginLastSpecies=1440, dsOriginEgg=1441;
struct DsOrigin {
  std::vector<std::string> species,moves,items;      // the cart's names by id (species to 1025)
  std::vector<std::array<uint8_t,2>> speciesTypes;   // by species / form id, 1..1440 (Fairy is type 9)
  std::vector<std::array<uint8_t,2>> moveMeta;       // by move id: type, power
  std::vector<uint8_t> moveKinds;                    // by move id: PD_MOVE_PHYSICAL / SPECIAL / STATUS, 255 unknown
  std::array<uint8_t,18*18> chart{};                 // attacker by defender, in quarters (4 = 1x)
  std::vector<std::array<uint16_t,3>> forms;         // species, its form's own species id, form
  std::vector<std::array<uint16_t,3>> formIcons;     // Boundless Black 2: a form's own species id, its party icon, its palette
  std::array<int,138> machines{};                    // TM01..TM92, HM01..HM08, TM93..TM130
  std::vector<uint8_t> iconPalettes;                 // Renegade Platinum, HeartFelt Gold: each species' icon palette (empty: the game's own)
  int lastSpecies=dsOriginLastSpecies;               // the highest species id a party record may hold
  std::vector<uint16_t> mapWild;                     // the hacks GUIDE reads: each map header's (Gen 5: zone's) encounter set
  std::vector<std::vector<uint8_t>> wildSets;        // its encounter sets: HeartGold's 196-byte, Platinum's 424-byte or
                                                     // Gen 5's 0xE8-byte records (four of them when the seasons change)
  std::vector<std::vector<uint8_t>> trainers,trainerParties;  // trdata / trpoke, by trainer id
  struct FieldItem {uint16_t map,item,flag;uint8_t qty;bool hidden;};
  std::vector<FieldItem> fieldItems;                 // item balls and hidden items (Gen 5: item balls), by map / zone
  std::vector<std::array<uint16_t,4>> evolutions;    // GUIDE's TIPS: the cart's evolutions { from, to, method, param }
  std::vector<std::string> places;                   // Boundless Black 2: the cart's place names
  std::vector<uint16_t> zonePlaces;                  // Boundless Black 2: each zone's place (a line of places)
  // Boundless Black 2's DEX and Town Map (ds_read_boundless): each species id's National Dex number (retail's own to 649,
  // the added ones' from its code's table, 0 for the egg and retail's forms); its Town Map's places, Black 2's
  // { zone, place, x, y, kind, arrival flag, shown by } as pd_ds_data::sequelMapPoints, and each zone's place among
  // them (-1 none); where its code keeps its own Pokédex ("B2DEXEXT" at dexHeader, nine bit sets of dexSetBytes from
  // dexData, bit n species id n) and its flags past the save's ({ first, last, address }), in RAM.
  std::vector<uint16_t> national;
  std::vector<std::array<int,7>> townPlaces;
  std::vector<int16_t> townZones;
  uint32_t dexHeader=0,dexData=0;
  std::vector<std::array<uint32_t,3>> flagBanks;
  int formSpecies(int species,int form) const;       // a form's own id (species when form 0 or unknown)
  int baseSpecies(int id) const;                     // the National Dex species of a form id
};
// The running Origin HeartGold's tables, or nullptr (any other game). The data outlives the companion.
void ds_set_origin(const DsOrigin* data);
const DsOrigin* ds_origin();
// The running Renegade Platinum's tables (RenegadePlatinum.kt: names, types, moves, Fairy's chart, TMs, icon palettes
// from its cart), or nullptr. Platinum's reader and RAM layout stay as they are.
void ds_set_renegade(const DsOrigin* data);
const DsOrigin* ds_renegade();
// Diamond / Pearl (USA rev 5, ADAE / APAE): Platinum's reader on their own save (upstream's GEN4_DIAMOND_US: sSaveDataPtr
// 0x021C59C8, the body 0x214 in; trainer 0x64, party 0x90, bag 0x624, Location 0x1238). PARTY, BAG and the trainer's
// facts, the place from their own map headers; no DEX, GUIDE, Town Map or battle reads yet, as on Android.
// Sacred Gold / Storm Silver (Drayano's v1.05, ds_sacred_cart: HeartGold / SoulSilver USA's header, ARM9 packed again
// to 0xBA148 bytes, the file name table at 0xE6A00): HeartGold's reader and RAM, their names, types and moves from the
// cart (ds_read_sacred, map_art.h). Their GUIDE comes from the cart too: the wild sets, the trainers, the item balls and
// the map headers in the unpacked ARM9.
void ds_set_sacred(const DsOrigin* data);
const DsOrigin* ds_sacred();
bool ds_sacred_cart(const uint8_t* rom,size_t size);
// Blaze Black 2 / Volt White 2 Redux 1.4.1 (ds_redux_cart: retail's header, overlay 167 loaded 0x180 lower to hold an
// 18 x 18 type chart with Fairy): Black 2's reader and RAM, their names, types, moves and chart from the cart
// (ds_read_redux, map_art.h). Their GUIDE comes from the cart too: Black 2's zones, wild sets, trainers and item balls.
void ds_set_redux(const DsOrigin* data);
const DsOrigin* ds_redux();
int ds_redux_cart(const uint8_t* rom,size_t size);  // 0 no, 1 Blaze Black 2, 2 Volt White 2
// Moon Black 2 (ds_moon_black2_cart): Black 2's reader and RAM with its own names, types, moves, evolutions and GUIDE
// read the way the Redux builds' are (ds_read_redux without their chart: it keeps Gen 5's 17 types).
bool ds_moon_black2_cart(const uint8_t* rom,size_t size);
void ds_set_moon_black2(bool on);
bool ds_moon_black2();
// Blaze Black / Volt White (ds_unova_hack_cart): Black's reader and RAM, their types and moves from the cart (ds_read_unova_hack),
// Blaze Black's GUIDE is read from its cart too (redux_guide in Black's files); Volt White's isn't (no cart of it was checked),
// so it has none: its wild creatures and trainers are its own.
bool ds_unova_hack_cart(const uint8_t* rom,size_t size);
void ds_set_unova_hack(const DsOrigin* data);
const DsOrigin* ds_unova_hack();
// Boundless Black 2 (IMWE rev 0, its builds told apart by their ARM9's place, size and CRC32: ds_boundless_build):
// Black 2's reader and RAM with species ids to 1085, its names, types, moves, Gen 6's chart and places from the cart
// (ds_read_boundless, map_art.h). PARTY, BAG, a National DEX of 1025 (retail's species from the save's Pokédex, the
// ones it added from its code's own block), its Town Map (one picture 512 wide, Unova and the region it added) and a
// GUIDE read from the cart as the Redux builds' is. No field reads.
constexpr int dsBoundlessLastSpecies=1085,dsBoundlessFirstNew=710,dsBoundlessLastNational=1025;
// Its forms (regional ones, Rotom's, Deoxys's...) with a personal record of their own have that record's number as their id:
// retail's 651..709, the ones it added 1222..1546. No species has those, and a form's name is its species'.
constexpr int dsBoundlessFirstNewForm=1222,dsBoundlessLastForm=1546;
// One build (PokeDaisy's BoundlessBlack2.Build): the header's ARM9 offset and size, its CRC32 from crcFrom on, where the
// unpacked ARM9 keeps the 18 x 18 chart and the added species' National Dex words, and how far its code's buffers sit
// past v1.0's.
struct DsBoundlessBuild {
  const char* version;
  uint32_t arm9Offset,arm9Size,crc,crcFrom,chart,newSpecies,ramShift;
};
void ds_set_boundless(const DsOrigin* data);
const DsOrigin* ds_boundless();
// 0 none, else 1 + the build's index in ds_boundless_builds().
int ds_boundless_build(const uint8_t* rom,size_t size);
const DsBoundlessBuild* ds_boundless_builds(size_t* count);
// The running 3DS game's tables (DsGame::Kalos) and its name for the companion's title, or nullptr.
// eggIcon: the icons' slot for an egg (722 in Gen 6, 808 in Gen 7).
void ds_set_kalos(const DsOrigin* data,const char* title=nullptr,int eggIcon=722);
const DsOrigin* ds_kalos();
const char* ds_kalos_title();
// The games whose bag has Gen 5's five pockets (items, key items, TMs / HMs, medicine, berries).
bool ds_five_pockets(DsGame game);
void ds_set_diamond(int which);  // 0 off, 1 Diamond, 2 Pearl
int ds_diamond();
bool ds_diamond_cart(const uint8_t* rom,size_t size);
// HeartFelt Gold (an hg-engine build of HeartGold USA: IPKE rev 0, its ARM9 grown to 0x111EF8 bytes). It runs as
// DsGame::Johto on its own save offsets (a bigger bag shifts everything after it by 496 bytes) and, once
// ds_set_heartfelt hands them over, its own tables (ds_read_heartfelt, map_art.h). Species ids run to 1534: the
// National Dex to 493, 494 the Egg, then Gen 5 on at national + 50.
bool ds_heartfelt_cart(const uint8_t* rom,size_t size);
constexpr int dsHeartfeltLastSpecies=1534;
constexpr int dsHeartfeltLastNationalId=1075;  // national 1025 (Gen 5 on sit at national + 50; forms after)
void ds_set_heartfelt(const DsOrigin* data);
// A language port (gamedata/nds/ports.toml, pk_nds_ports_gen.h): the cart's own SaveData / SaveControl pointer and its
// FieldSystem / GameSystem pointer, in place of the US cart's. 0, 0 = the US cart's (the default).
void ds_set_port(uint32_t saveData,uint32_t fieldSystem);
const DsOrigin* ds_heartfelt();
// What the cart is, by its header, for messages: "Platinum (USA) rev 0", "Black 2 (USA / Europe)"...
std::string ds_cart_label(const uint8_t* rom,size_t size);
struct DsMon {
  int species=0, level=0, hp=0, maxHp=0, heldItem=0;
  uint32_t personality=0, experience=0, status=0;
  bool egg=false;
  int gender=0, nature=0, friendship=0;
  // Live max HP, Attack, Defense, Speed, Sp. Atk, Sp. Def, in cartridge order.
  std::array<int,6> stats{},ivs{},evs{};
  std::array<int,4> moves{}, pp{};
  std::string nickname;
};
struct DsItem { int id, count, pocket; };
// A HeartGold / SoulSilver Berry Pot (SAVE_MISC_DATA's berry_pots, pret/pokeheartgold include/save_misc_data.h).
struct DsBerryPot {
  int item=0;     // the berry's item id, 0 = empty
  int stage=0;    // 1 planted, 2 sprouted, 3 growing, 4 blooming, 5 berries
  int minutes=0;  // left in this stage (at the berries: until they fall)
  int moisture=0; // 0 dry .. 100
};
struct DsCompanion {
  DsGame game=DsGame::Platinum;
  bool valid=false, dexValid=false, nationalDex=false;
  bool gameCleared=false;  // Diamond / Pearl: TrainerInfo's gameCleared (their champion's done mark)
  std::vector<uint8_t> dexSeen, dexCaught;
  std::vector<uint8_t> eventFlags;
  int seenCount=0, caughtCount=0;
  int mapX=-1,mapY=-1,mapSkin=0,mapUnlock=0,playerGender=0;
  uint64_t arrivals=0;
  int repelSteps=0, money=0, badges=0, map=0;
  int playHours=-1, playMinutes=-1;  // the save's play time (after TrainerInfo and the coins: hours u16, minutes; checked headless), -1 = not read
  std::string trainer;
  uint32_t trainerId=0;  // TID | SID << 16 (SHINY ODDS: a wild foe is made out to it)
  uint32_t partyAddr=0;  // the save's Party { capacity, count, records } in main RAM
  std::vector<DsMon> party;
  std::vector<DsItem> bag;
  bool hasPots=false; // HG / SS: the Berry Pots key item is in the bag
  DsBerryPot pots[4];
};
bool ds_event_flag(const DsCompanion&,unsigned flag);
// The game's time of day for an hour of the DS clock: HG / SS MORNING 4-9, DAY 10-19, NIGHT 20-3; Platinum adds
// EVENING 17-19. Black / White and their sequels go by season, so nothing there.
const char* ds_day_period(DsGame game,int hour);
// "GROWING, 3H 20M" and the like for a pot, "" when it's empty.
std::string ds_berry_pot_text(const DsBerryPot& pot);
int ds_unova_month(const uint8_t* ram,size_t size,DsGame game);
bool ds_decode_mon(const uint8_t* raw, size_t size, DsMon& mon, DsGame game=DsGame::Platinum);
DsCompanion ds_read_companion(const uint8_t* ram, size_t size,DsGame game=DsGame::Platinum);
const char* ds_species(int id,DsGame game=DsGame::Platinum);
// The species a form's own id stands for (DsOrigin::baseSpecies); any other id itself. What a Pokédex goes by.
int ds_base_species(int id,DsGame game);
const char* ds_move(int id,DsGame game=DsGame::Platinum);
const char* ds_item(int id,DsGame game=DsGame::Platinum);
const char* ds_place(int id,DsGame game=DsGame::Platinum);

const char* ds_nature(int id);
const char* ds_status(const DsMon& mon);

// The running game's moves are its retail cart's (no hack's own move table): the BAG's TM facts (pd_ds_move_facts).
bool ds_retail_moves(DsGame game);
int ds_move_type(int id,DsGame game=DsGame::Platinum);
int ds_move_power(int id,DsGame game=DsGame::Platinum);
// The move's kind for the damage ranges: PD_MOVE_PHYSICAL, SPECIAL or STATUS (pd_tables.h), -1 unknown (a hack whose
// cart's kinds weren't read, Origin HeartGold's).
int ds_move_kind(int id,DsGame game=DsGame::Platinum);
int ds_species_type(int id,int slot,DsGame game=DsGame::Platinum);

// USE of a healing item from the BAG on a party Pokémon (Platinum, HeartGold / SoulSilver): the Android app's
// Gen4ItemUse.kt. The record's blocks and party fields are written back encrypted where the game held them so (the
// SAVE EDITOR's encode), read back, then one comes off the bag; only with the field free (the caller's check).
// movePp: each move's base PP, from the cart (ds_gen4_move_pp).
enum class DsHealVerdict { Ok, NoEffect, Egg };
struct DsHealTargets {
  bool ok=false;       // the party read right
  int count=0;         // party members
  DsHealVerdict verdict[6]{};
  bool moves[6][4]{};  // a one-move PP item: which moves it helps
  uint32_t pid[6]{};
  int need=0;          // how many it helps
};
enum class DsHealResult { Used, NoEffect, NoneLeft, PartyChanged, NotAvailable, WriteFailed };
bool ds_heals(int item);
bool ds_heal_picks_move(int item);
bool ds_heal_supported(DsGame game);
int ds_bag_quantity(const DsCompanion& s,int item);
DsHealTargets ds_heal_targets(const uint8_t* ram,size_t size,DsGame game,int item,const std::vector<uint8_t>& movePp);
DsHealResult ds_heal_use(const uint8_t* ram,size_t size,DsGame game,int item,int slot,uint32_t pid,int move,
                         const std::vector<uint8_t>& movePp,void (*write8)(uint32_t,uint8_t));
// HEAL (PokeDaisy 1.7.3's ds_heal_party): every party member's HP, PP and status as the nurse gives them back, in the
// running game's own party (Gen 4 and 5). Every record is opened and worked out before any is written, and read back
// after; an Egg is left alone. Only with the field free (the caller's check). The save isn't touched.
enum class DsPartyHeal { Done, NotAvailable, WriteFailed };
DsPartyHeal ds_heal_party(const uint8_t* ram,size_t size,DsGame game,const std::vector<uint8_t>& movePp,
                          void (*write8)(uint32_t,uint8_t));
// The cart's base PP for each move in Gen 4 and 5 (Gen 5's table is a/0/2/1, byte 5); empty when it can't be read.
std::vector<uint8_t> ds_move_pp(const uint8_t* rom,size_t romSize,DsGame game);
// The cart's base PP for each move (its waza table, byte 6 of each record); empty when it can't be read.
std::vector<uint8_t> ds_gen4_move_pp(const uint8_t* rom,size_t romSize,DsGame game);
enum class DsRepelResult { Used, NotAvailable, StillActive, NoneLeft };
DsRepelResult ds_use_repel(const uint8_t* ram,size_t size,DsGame game,int item,
                         void (*write8)(uint32_t,uint8_t));
