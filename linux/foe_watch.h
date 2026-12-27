/* Whether a battle's foe is on screen, for the foe's tag in BATTLE BOXES (battle_box.h): read from what the game itself
 * draws, so the tag comes once the foe and its HP box are fully there and goes as either leaves (a faint, a catch, a
 * switch, the bag and party screens, the fade out of the battle).
 *
 * GBA: the hardware's sprite list (OAM). The foe's HP box is two 64x32 sprites side by side at the top left, sliding in
 * from the left edge; the foe is a 64x64 sprite on the right. Game Boy: the tile map. The foe's HP bar is on its third
 * row by the left edge, the foe's picture at its top right. No game's own address is needed on a GBA, so hacks work the
 * same. A game that draws its battle another way is told by its menu opening with no such box seen: then the tag shows
 * only while the menu is open. The Android app's FoeWatch.kt is the same. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_FOE_WATCH_H
#define POCKET_FOE_WATCH_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../3ds/core/pd_snapshot.h"

struct foe_watch {
  bool known;   // the box has been seen whole this battle: the game draws it where we look
  int settled;  // reads in a row the box has been in place
  int away;     // reads in a row the foe's own sprite has been missing under its box
  int menu;     // reads in a row the battle menu has been open
  int x, y;     // where the box was last read
  int light;    // its brightest colour once in place: well under it, the screen is fading
};
#define FOE_WATCH_GBA 0xFFFFFFFFu // TILE_MAP of a GBA game
/* One read, each drawn frame of a battle; true while the tag may show. TILE_MAP: FOE_WATCH_GBA, or a Game Boy game's
 * wTileMap (0 not known). MENU: the game waits on its action or move menu. */
bool foe_watch_step(struct foe_watch *w, pd_read_fn read, void *ctx, uint32_t tile_map, bool menu);
#endif
