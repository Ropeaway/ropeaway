// The player's settings in a small text file (key=value lines), read at start
// and written on each change. Unknown keys and bad values fall back to the
// defaults, so an old or hand-edited file never breaks a start.
#ifndef PD_SETTINGS_H
#define PD_SETTINGS_H

#include <stdbool.h>

#include "pd_ui.h"

// The desktop host's ASPECT default: EXPAND (so AUTO ZOOM IN works from the start) where the app's is ORIGINAL. Set
// before any load; a settings file's ORIGINAL then counts only if the player picked it (aspectpicked=1).
extern bool pd_settings_expand_default;
// false on a host whose companion has no HOME tab (the DS shell): a TAB BAR saved before HOME is kept as it was.
extern bool pd_settings_has_home;
// DARK MODE's default where the file doesn't say (the desktop host: on).
extern bool pd_settings_dark_default;
// DARK MODE AUTO: the host's look at the system's theme (1 dark, 0 light, -1 can't tell). NULL (the 3DS): no AUTO.
extern int (*pd_settings_system_dark)(void);
// With AUTO on, darkMode takes the system's choice; true when that changed it.
bool pd_settings_follow_system(struct pd_settings* s);
// SAVE BACKUPS' choices (Android's KEEP PER GAME); 10 to begin with.
#define PD_BACKUP_KEEP_COUNT 6
extern const int PD_BACKUP_KEEPS[PD_BACKUP_KEEP_COUNT];
void pd_settings_defaults(struct pd_settings* s);
// POWER PROFILES: a profile's values out of the box (PLUGGED none held back; BATTERY fast forward at most 3x, DS 3D at
// most 2x, SIMPLE shaders, HALF redraws; DOCKED fast forward at most 4x).
void pd_power_defaults(int profile, struct pd_power_values* v);
// BATTERY SAVER's old value (enum pd_battery_saver) as POWER PROFILE (AUTO, ON BATTERY, OFF PLUGGED) and back.
int pd_power_from_saver(int saver);
int pd_power_to_saver(int power);
// A TAB BAR pick saved before HOME existed: HOME first, the pick after it in the bar's order, the last past the bar's
// five dropped (it opens from MORE).
int pd_settings_with_home(int tabBar);
// Missing file = defaults (and false).
bool pd_settings_load(struct pd_settings* s, const char* path);
bool pd_settings_save(const struct pd_settings* s, const char* path);
// SAFETY NET's ON / OFF from settings.safetyNet: not chosen yet (-1), ON, but OFF in a game with NUZLOCKE on.
bool pd_settings_safety_net(int safetyNet, bool nuzlocke);

#endif
