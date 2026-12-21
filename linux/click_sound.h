/* GPL-3.0, see ../NOTICE. CLICK SOUND on the desktop host (the Android app's GameClickSound.kt): the companion's
 * buttons play the running game's own menu click, SE_SELECT, which FF MUSIC's render core renders from the ROM once
 * (ff_music.c, DATA/sfx/<crc>-select.wav). Nothing is bundled: a game whose sound engine can't be driven (a Game Boy
 * game, a pokeemerald-expansion hack) borrows the newest click another game rendered, and with none there's silence. */
#ifndef POCKET_CLICK_SOUND_H
#define POCKET_CLICK_SOUND_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The click for the game with CRC (0: none of its own, borrow), its files under ROOT/sfx. Looked for again on a
 * press until one is found, so a click rendered while the game runs plays from then on. */
void click_sound_game(const char *root, uint32_t crc);
/* Starts the click, at GAIN 256ths (GAME VOLUME; 0, muted, plays nothing). True when there's one to play. */
bool click_sound_play(int gain);
/* Mixes the playing click into N stereo frames of OUT (the game's sound), moving on. */
void click_sound_mix(int16_t *out, size_t n);
/* The rest of the click as a stereo buffer of its own, when the game's sound isn't flowing (the companion paused it):
 * OUT gets up to MAX frames; returns how many. */
size_t click_sound_take(int16_t *out, size_t max);
/* Exposed for the tests: the file the game with CRC plays, "" for none. */
const char *click_sound_file(void);
#endif
