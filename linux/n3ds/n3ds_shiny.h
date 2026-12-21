// SHINY ODDS in the 3DS games on Azahar (X / Y, Omega Ruby / Alpha Sapphire, Sun / Moon, Ultra Sun / Ultra Moon and
// hacks built on them). Their code makes a new Pokemon's personality in a loop that rolls again while it isn't shiny,
// as many times as a count it's handed (1, more with the Shiny Charm, a chain or the Masuda method). The instruction
// that loads that count (ldrb r0, [r4, #0x23], just before the loop's add r5, r5, #1 / cmp r0, r5 / bgt) is found
// in the running code and swapped for mov r0, #<rolls>, the way pk3DS's shiny rate editor patches a code.bin (see
// docs/CREDITS.md). Only the game's memory changes, never its files, and only Pokemon made from then on: one caught
// before stays as it was. Pure functions here, the frontend reads and writes the game's memory. GPL-3.0.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace n3ds::shiny {

// Where the game's code starts in its memory (every 3DS program's .text).
constexpr uint32_t CODE_BASE = 0x00100000;
// The loop's tail; the count's load is the 4 bytes before it.
constexpr uint8_t LOOP[12] = {0x01, 0x50, 0x85, 0xE2, 0x05, 0x00, 0x50, 0xE1, 0xDE, 0xFF, 0xFF, 0xCA};
// ldrb r0, [r4, #0x23]: the count the game hands in.
constexpr uint8_t LOAD[4] = {0x23, 0x00, 0xD4, 0xE5};
// The base odds of each roll in these games: 16 in 65536.
constexpr int BASE_ODDS = 4096;
// The most rolls a pick asks for (1 in 128 is 32).
constexpr int MAX_ROLLS = 255;

// The count's load in [code] (n bytes): its offset, or -1 where the loop isn't there.
inline long find_load(const uint8_t* code, size_t n) {
  if (n < sizeof LOOP + 4) return -1;
  for (size_t i = 4; i + sizeof LOOP <= n; i++)
    if (code[i] == LOOP[0] && !std::memcmp(code + i, LOOP, sizeof LOOP)) return long(i - 4);
  return -1;
}

// The rolls that make a new Pokemon shiny about 1 in [odds] (1 - (4095/4096)^rolls = 1/odds); 0 when the game's own
// single roll is as good (odds 0, or 4096 and up).
inline int rolls_for(int odds) {
  if (odds <= 1) return odds == 1 ? MAX_ROLLS : 0;
  if (odds >= BASE_ODDS) return 0;
  const double r = std::log(1.0 - 1.0 / odds) / std::log(double(BASE_ODDS - 1) / BASE_ODDS);
  const int n = int(std::lround(r));
  return n < 2 ? 0 : n > MAX_ROLLS ? MAX_ROLLS : n;
}

// mov r0, #value (ARM, an 8-bit immediate; every count up to 255 fits).
inline void mov_r0(int value, uint8_t out[4]) {
  out[0] = uint8_t(value < 0 ? 0 : value > 255 ? 255 : value);
  out[1] = 0x00, out[2] = 0xA0, out[3] = 0xE3;
}

// What the 4 bytes at the load do now: -1 the game's own count (the load as shipped), a count a hack or an earlier
// patch fixed (mov r0, #n with a plain 8-bit immediate), or -2 for anything else (left alone).
inline int fixed_rolls(const uint8_t b[4]) {
  if (!std::memcmp(b, LOAD, 4)) return -1;
  if (b[1] == 0x00 && b[2] == 0xA0 && b[3] == 0xE3) return b[0];
  return -2;
}

// The 4 bytes the load should hold for [rolls] (0 = the game's own) when the game came with [shipped]: the shipped
// ones unless the pick rolls more than they do.
inline void wanted(const uint8_t shipped[4], int rolls, uint8_t out[4]) {
  const int own = fixed_rolls(shipped);
  if (own == -2 || rolls <= 0 || (own >= 0 && rolls <= own)) std::memcpy(out, shipped, 4);
  else mov_r0(rolls, out);
}

}  // namespace n3ds::shiny
