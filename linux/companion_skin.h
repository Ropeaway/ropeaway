/* GPL-3.0, see ../NOTICE. The companion in the APP THEME's look: STICKER, HANDHELD and NIGHT TRAIL's colours (the UI
 * kit's, uk_look_for) made into the core's windows (pd_style.h's pd_skin), so the panels over or beside a game, their
 * SETTINGS and their questions match the app's own pages: rounded cards, the theme's rims, picked row, accent and page.
 * THEME at THE LOOK'S wears it (pd_look_apply); a THEME the player picks, and Game Boy games' own windows, still win. */
#ifndef POCKET_COMPANION_SKIN_H
#define POCKET_COMPANION_SKIN_H
#include <stdbool.h>

struct pd_skin;
/* The skin for an APP THEME (app_theme.h), light and dark; NULL for a theme that isn't one of the three new looks. */
const struct pd_skin *companion_skin(int appTheme);
/* The theme's font (UK_FACE_*) the companion's letters are drawn in while the skin is on and FONT TYPE is PIXEL. */
int companion_skin_face(int appTheme);
#endif
