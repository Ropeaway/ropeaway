// CLICK SOUND (click_sound.c): the game's own click when its render core has made it, another game's until then,
// silence with none; mixed into the game's sound at GAME VOLUME, or handed out alone while the game is held.
#include "click_sound.h"
#include "ff_music.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <utime.h>

static void wav(const char *path, int16_t level, int frames) {
  FILE *f = fopen(path, "wb");
  assert(f);
  uint8_t h[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0};
  uint32_t data = (uint32_t)frames * 4, riff = 36 + data, rate = FFM_RATE, bytes = FFM_RATE * 4;
  memcpy(h + 4, &riff, 4);
  memcpy(h + 24, &rate, 4);
  memcpy(h + 28, &bytes, 4);
  h[32] = 4;
  h[34] = 16;
  memcpy(h + 36, "data", 4);
  memcpy(h + 40, &data, 4);
  fwrite(h, 1, 44, f);
  for (int i = 0; i < frames * 2; i++)
    fwrite(&level, 2, 1, f);
  fclose(f);
}

int main(void) {
  char root[600], dir[700], path[800];
  snprintf(root, sizeof root, "%s/pd-click-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(root));
  snprintf(dir, sizeof dir, "%s/sfx", root);
  pocket_mkdir(dir);
  int16_t out[2 * 64];

  // None rendered yet: silence.
  click_sound_game(root, 0x1234abcd);
  assert(!click_sound_play(256) && !*click_sound_file());

  // Another game's, borrowed: the newest of two.
  snprintf(path, sizeof path, "%s/00000001-select.wav", dir);
  wav(path, 100, 50);
  struct utimbuf old = {1000, 1000};
  utime(path, &old);
  snprintf(path, sizeof path, "%s/00000002-select.wav", dir);
  wav(path, 200, 50);
  assert(click_sound_play(256) && strstr(click_sound_file(), "00000002-select.wav"));

  // Mixed into the game's sound at GAME VOLUME, and over once it's played.
  memset(out, 0, sizeof out);
  out[0] = 10;
  assert(click_sound_play(128));
  click_sound_mix(out, 64);
  assert(out[0] == 110 && out[1] == 100 && out[99] == 100 && out[100] == 0);
  memset(out, 0, sizeof out);
  click_sound_mix(out, 64); // all 50 played already
  assert(out[0] == 0);

  // This game's own, once its core has made it: taken over the borrowed one at the next press.
  snprintf(path, sizeof path, "%s/1234abcd-select.wav", dir);
  wav(path, 300, 40);
  assert(click_sound_play(256) && strstr(click_sound_file(), "1234abcd-select.wav"));
  // Alone, while the game's sound is held: all of it, once.
  int16_t alone[2 * 100];
  assert(click_sound_take(alone, 100) == 40 && alone[0] == 300 && click_sound_take(alone, 100) == 0);

  // Muted (GAME VOLUME 0): nothing.
  assert(!click_sound_play(0));
  // A Game Boy game (no CRC of its own): borrows.
  click_sound_game(root, 0);
  assert(click_sound_play(256) && strstr(click_sound_file(), "-select.wav"));
  puts("click sound ok");
  return 0;
}
