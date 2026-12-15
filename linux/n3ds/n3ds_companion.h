// GPL-3.0. The 3DS games' companion over the game (COMPANION, a HOTKEYS action, or C): the DS companion's shell
// (linux/libretro-ds/companion_ui.h) with PARTY and BAG, filled from the running game's memory (gen6.h) and named from
// the player's own cart. Built when the host has the DS companion too (POCKET_MELONDS or POCKET_DSPERATE); without it,
// create() gives nothing and the 3DS games play without one.
#pragma once
#include <SDL.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "gen6.h"

namespace n3ds {

class Companion {
 public:
  virtual ~Companion() = default;
  // The game stands still while the companion shows: it reads the party, bag and trainer once, as it opens.
  virtual void open(const ReadMemory& read) = 0;
  // The 3DS buttons pressed since the last frame (n3ds_core.h's bits); true closes the companion.
  virtual bool control(uint32_t pressed) = 0;
  // Over the whole renderer, at the host's UI SIZE.
  virtual void draw(SDL_Renderer* renderer, int outW, int outH) = 0;
  // The wing layouts (TOUCH IN WING, WINGS): the party and trainer read again while the game runs (between two frames,
  // every second or so), and a panel drawn into its wing: which 0 the party, 1 the trainer's facts.
  virtual void refresh(const ReadMemory& read) = 0;
  virtual void drawWing(SDL_Renderer* renderer, const SDL_Rect& box, int which, int outH) = 0;
  // AUTOSAVE (../autosave.h): what the game holds now, read again (the party, the trainer, the zone and its place).
  struct Facts {
    bool valid = false;
    int zone = -1, topLevel = 0;
    std::string trainer, place;
    std::vector<std::string> party;  // "NAME\tLV 31", an egg as "EGG"
    std::vector<int> species;        // the party's, in order (0 an egg)
  };
  virtual Facts facts(const ReadMemory& read) = 0;
};

// The companion for this cart, or nullptr: a game it can't read yet, or a host without the DS companion.
std::unique_ptr<Companion> create_companion(uint64_t titleId, const std::filesystem::path& cart, const std::string& dataDir);

}  // namespace n3ds
