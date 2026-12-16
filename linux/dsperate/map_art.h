// GPL-3.0. DS map assets decoded from the owner's cartridge, as NdsArt.kt does.
#pragma once
#include <cstdint>
#include <vector>
#include "companion.h"
struct DsMapArt {
  std::vector<uint32_t> background,base;
  std::vector<std::vector<uint32_t>> blocks,heads;
  std::vector<uint32_t> cursor;
  std::vector<uint8_t> tiles,screen;
  std::vector<std::vector<uint32_t>> skins;
  int width=0,height=0,skin=-1,unlock=-1;
  uint64_t arrivals=0;
};
DsMapArt ds_map_art(const std::vector<uint8_t>& rom,DsGame game=DsGame::Platinum);
void ds_map_update(DsMapArt&,const DsCompanion&);
int ds_map_section(int x,int y);
const char* ds_map_name(int section);

// First 32x32 frame per national species; zero pixels are transparent.
std::vector<std::vector<uint32_t>> ds_party_icons(const std::vector<uint8_t>& rom,DsGame game=DsGame::Platinum);

// Dex metadata and the compressed archives. Decode art and moves only for the open entry.
struct DsDexDetails {
  std::array<uint8_t,6> stats{}; // cartridge order: HP, ATK, DEF, SPE, SPA, SPD
  uint32_t heightDm=0,weightHg=0;
  int growth=-1;
  std::string category,description;
  std::array<uint8_t,13> machineBits{};
  bool hasMachines=false;
};
struct DsDexMove { int level,move; };
struct DsDexMachine { bool hm; int number,move; };
struct DsDexPage {
  std::vector<uint32_t> sprite;
  std::vector<DsDexMove> moves;
  std::vector<DsDexMachine> machines;
  int side=0;
};
struct DsDexEvolution { int from,to,method,param; };
struct DsDexArt {
  std::vector<DsDexDetails> details;
  std::vector<int> regional; // species by displayed regional number (Gen 5 starts at zero)
  std::vector<uint8_t> pictures,learnsets;
  std::vector<uint8_t> tutors;  // Origin HeartGold: /data/tutor_moves.narc (its machines' fit rule, ds_dex_page)
  std::vector<uint8_t> machineBits;  // HeartFelt Gold: hg-engine's machine learnsets, a bit per machine, by species id
  std::vector<int> machineMoves;     // HeartFelt Gold: each machine's move, in hg-engine's machine order
  std::vector<DsDexEvolution> evolutions;
};
DsDexArt ds_dex_art(const std::vector<uint8_t>&,DsGame);
DsDexPage ds_dex_page(const DsDexArt&,DsGame,int species);
// The machines a species fits (the DEX page's list, without its picture), each game family's own.
std::vector<DsDexMachine> ds_dex_machines(const DsDexArt&,DsGame,int species);
// The machine DS item `item` is in the running game (the BAG's TM / HM pocket); move 0 = not a machine. art (may be
// null) holds HeartFelt Gold's own machine moves.
DsDexMachine ds_item_machine(const DsDexArt* art,DsGame game,int item);
// Whether species fits machine in game: 1 yes, 0 no, -1 not known (the cart's learnsets not read).
int ds_machine_fits(const DsDexArt& art,DsGame game,int species,const DsDexMachine& machine);
std::vector<DsDexMove> ds_level_moves(const DsDexArt&,DsGame,int species);
// HeartFelt Gold's level-up table: bytes a species id (164 in the 1.0.15 build, 136 in an earlier one).
int ds_heartfelt_learnset_stride(const std::vector<uint8_t>& table);
std::vector<DsDexEvolution> ds_dex_evolutions(const DsDexArt&,int species);

// Origin HeartGold's tables from its cart (OriginHeartGold.kt / NdsArt.readOrigin); species empty if it can't be read.
DsOrigin ds_read_origin(const std::vector<uint8_t>& rom);
// Renegade Platinum's tables from its cart (NdsArt.readRenegade); empty species on failure.
DsOrigin ds_read_renegade(const std::vector<uint8_t>& rom);
// HeartFelt Gold's names, types, moves, Fairy's chart and icon palettes from its cart (empty species on failure).
DsOrigin ds_read_heartfelt(const std::vector<uint8_t>& rom);
DsOrigin ds_read_sacred(const std::vector<uint8_t>& rom);
// ARM9 overlay id as the game loads it (BLZ-unpacked when the overlay table says so); throws if the cart has none.
std::vector<uint8_t> ds_overlay(const std::vector<uint8_t>& rom,unsigned id);
// The ARM9 as it runs: its packed part BLZ-unpacked, as the module parameters say.
std::vector<uint8_t> ds_arm9(const std::vector<uint8_t>& rom);
DsOrigin ds_read_boundless(const std::vector<uint8_t>& rom,int build);  // Boundless Black 2 (ds_boundless_build)
DsOrigin ds_read_redux(const std::vector<uint8_t>& rom,bool ownChart=true);  // Blaze Black 2 / Volt White 2 Redux (ds_redux_cart)  // Sacred Gold / Storm Silver (ds_sacred_cart)
DsOrigin ds_read_unova_hack(const std::vector<uint8_t>& rom);  // a Black / White hack (ds_unova_hack_cart)

std::vector<std::vector<uint32_t>> ds_hud_item_icons(const std::vector<uint8_t>& rom, DsGame game);
