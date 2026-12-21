// SHINY ODDS in the 3DS games (n3ds_shiny.h): the roll count's load found in a piece of code laid out as the games
// have it, the rolls each pick asks for, and the bytes put there: the game's own back at NORMAL, a hack's fixed count
// kept when it's already as good, and code that isn't the shipped load left alone. GPL-3.0.
#include "n3ds_shiny.h"

#include <cassert>
#include <cstdio>
#include <vector>

using namespace n3ds::shiny;

int main() {
  // Some code, the load and the loop's tail at 0x1234, more code.
  std::vector<uint8_t> code(0x4000, 0x00);
  for (size_t i = 0; i < code.size(); i++) code[i] = uint8_t(i * 37 + 11);
  const size_t at = 0x1234;
  std::memcpy(&code[at], LOAD, 4);
  std::memcpy(&code[at + 4], LOOP, sizeof LOOP);
  assert(find_load(code.data(), code.size()) == long(at));
  // The loop alone at the very start (no room for the load before it) isn't it; no loop at all, nothing.
  std::vector<uint8_t> none(code.begin(), code.begin() + 0x1000);
  assert(find_load(none.data(), none.size()) == -1);
  assert(find_load(LOOP, sizeof LOOP) == -1);

  // 1 - (4095/4096)^rolls = 1/odds.
  assert(rolls_for(0) == 0);
  assert(rolls_for(8192) == 0 && rolls_for(4096) == 0);
  assert(rolls_for(1024) == 4);
  assert(rolls_for(512) == 8);
  assert(rolls_for(128) == 32);
  for (int odds : {1024, 512, 128}) {
    const double got = 1.0 - std::pow(4095.0 / 4096.0, rolls_for(odds));
    assert(std::fabs(1.0 / got - odds) / odds < 0.02);
  }

  uint8_t b[4], w[4];
  mov_r0(32, b);
  assert(b[0] == 32 && b[1] == 0 && b[2] == 0xA0 && b[3] == 0xE3);
  assert(fixed_rolls(LOAD) == -1 && fixed_rolls(b) == 32);
  const uint8_t other[4] = {0x23, 0x10, 0xD4, 0xE5};
  assert(fixed_rolls(other) == -2);

  // The game's own load: NORMAL keeps it, a pick puts its count there.
  wanted(LOAD, 0, w);
  assert(!std::memcmp(w, LOAD, 4));
  wanted(LOAD, 8, w);
  assert(fixed_rolls(w) == 8);
  // A hack that fixed 12 rolls of its own: 8 changes nothing, 32 is more.
  uint8_t hack[4];
  mov_r0(12, hack);
  wanted(hack, 8, w);
  assert(fixed_rolls(w) == 12);
  wanted(hack, 32, w);
  assert(fixed_rolls(w) == 32);
  wanted(hack, 0, w);
  assert(fixed_rolls(w) == 12);
  // Anything else stays.
  wanted(other, 32, w);
  assert(!std::memcmp(w, other, 4));
  std::puts("n3ds shiny: ok");
  return 0;
}
