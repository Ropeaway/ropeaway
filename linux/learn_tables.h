// GPL-3.0, see ../NOTICE. What a DS or 3DS cart says its Pokemon can learn, for EDIT SAVE's moves: the level-up, TM / HM,
// tutor and egg tables of Gen 4 to 7, read from the cart's own files so a hack's changes count. Each reader checks what
// it read against facts every one of these games keeps; what doesn't check is left out and said to be missing.
// Where the tables are and how they're laid out comes from Universal Pokemon Randomizer ZX and PKHeX (docs/CREDITS.md).
#ifndef POCKET_LEARN_TABLES_H
#define POCKET_LEARN_TABLES_H
#include <cstdint>
#include <functional>
#include <vector>

#include "move_picks.h"

struct LearnTables {
  using Bytes = std::vector<uint8_t>;
  using Member = std::function<Bytes(unsigned)>; // an archive's file by number; empty when there's none

  struct Up {
    uint16_t move;
    uint8_t level;
  };
  std::vector<std::vector<Up>> up;             // by species: its level-up moves, in order
  std::vector<uint16_t> before;                // what each species evolved from, 0 for none
  std::vector<std::vector<se_learn>> machines; // by species: its TMs and HMs
  std::vector<std::vector<se_learn>> tutors;
  std::vector<std::vector<uint16_t>> eggs;
  std::vector<uint8_t> beauty;                 // the BEAUTY each evolves with at a level up, 0 when it doesn't
  std::vector<bool> forms; // a species with a form that learns its own moves
  unsigned missing = SE_MISS_TM | SE_MISS_TUTOR | SE_MISS_EGG | SE_MISS_EARLIER;
  int species = 0, moves = 0;

  // Empty tables for a game with species 1 to SPECIES and moves 1 to MOVES.
  LearnTables(int species = 0, int moves = 0);

  // The level-up moves: Gen 4's u16 a move (level << 9 | move), else {u16 move, u16 level}; both end 0xFFFF. False,
  // with nothing kept, when they don't read as learnsets.
  bool read_up(const Member &file, bool gen4);
  // The evolutions, COUNT records of STRIDE bytes ({u16 method, u16 parameter, u16 species}). BEAUTYMETHOD: the number
  // of the level up by beauty (BEAUTY_GEN4, BEAUTY_GEN5 on: a trade's was put in before it).
  static constexpr int BEAUTY_GEN4 = 15, BEAUTY_GEN5 = 16;
  bool read_evolutions(const Member &file, int count, int stride, int beautyMethod);
  // Egg moves: Gen 4's one table of {20000 + species, its moves...} runs found in DATA, or a file a species (Gen 5
  // and 6: u16 count, moves; Gen 7, FORMWORD: a u16 before the count).
  bool read_eggs_run(const Bytes &data);
  bool read_eggs_files(const Member &file, bool formWord);
  // TMs and HMs: bit I of the personal record's bytes from OFFSET is MACHINES[I].
  bool read_machines(const Member &personal, size_t offset, const std::vector<se_learn> &machines);
  // Tutor moves the same way; more than one call adds up. The caller clears SE_MISS_TUTOR once it has them all.
  void read_tutors(const Member &personal, size_t offset, const std::vector<uint16_t> &tutorMoves);
  void add_tutor(int species, int move);
  void add_egg(int species, int move);
  // A species' forms: NUMBER(species) the level-up files of its forms. Those that differ mark it.
  void read_forms(const Member &file, const std::function<std::vector<unsigned>(int)> &numbers);

  // se_ops.learn_list. HAS: whether the game has a move (its PP is known).
  int list(int species, int level, const std::function<bool(int)> &has, se_learn *out, int cap,
           unsigned *missing) const;
};

// The TM and HM moves in a program (ARM9, or a 3DS game's code) after PREFIX: the table as it stands, COUNT moves, taken
// where the entries FIRSTHM on are Cut, Fly and Surf's (FIRSTHM < 0: none to check) and every one is a move up to MOVES.
// Empty when it isn't there.
std::vector<uint16_t> machine_table(const std::vector<uint8_t> &code, const std::vector<uint8_t> &prefix, int count,
                                    int firstHm, int moves);
// Where a table of moves, one each STRIDE bytes, stands in DATA: the place at least half of KNOWN matches (a hack swaps
// some). SIZE_MAX when there's none.
size_t tutor_table(const std::vector<uint8_t> &data, const std::vector<uint16_t> &known, size_t stride);
#endif
