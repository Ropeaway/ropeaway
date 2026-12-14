/* POWER PROFILES (SETTINGS > APP > POWER PROFILE and EDIT PROFILES): three sets of savings, PLUGGED, BATTERY and DOCKED,
 * each with its own fast forward cap, DS resolution cap, shaders and redraw rate. AUTO picks one by itself: DOCKED on a TV
 * (docked.h, --docked included), else BATTERY while the machine runs on its battery, else PLUGGED; the other choices
 * hold one profile. Program wide, like the setting they replace (BATTERY SAVER: its old value is read once,
 * pd_settings.c). Pure: the pick, the toast when AUTO switches, and each value applied (test_power_profile.c).
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_POWER_PROFILE_H
#define POCKET_POWER_PROFILE_H
#include <stdbool.h>

#include "pd_ui.h"

/* What AUTO looks at. docked: DOCKED resolved (pocket_docked_resolve, the command line's --docked / --handheld first);
 * onBattery: SDL_GetPowerInfo says the battery runs the machine, or POCKET_ON_BATTERY is set (headless checks). */
struct power_signals {
  bool docked;
  bool onBattery;
};

/* The profile in use (enum pd_power_profile) for SETTING (enum pd_power_setting). */
int power_profile_pick(int setting, struct power_signals s);

/* AUTO's switches, for the toast: the profile seen last (-1 at first). Returns the toast's words when AUTO moved from
 * one profile to another ("POWER: ON BATTERY"), else NULL (the first look, a profile held by hand, no change). */
struct power_watch {
  int last;
};
const char *power_watch_step(struct power_watch *w, int setting, int profile);

/* The values applied. Fast forward's frames this refresh, at most FF LIMIT's (0 = NO LIMIT); */
int power_ff_frames(const struct pd_power_values *v, int frames);
/* FF SPEED's percent (0 = MAX) under FF LIMIT: MAX becomes the limit, a faster speed the limit; */
int power_ff_percent(const struct pd_power_values *v, int ffSpeed);
/* DS RESOLUTION's scale (1 ORIGINAL .. 8) under DS RESOLUTION LIMIT; */
int power_ds_resolution(const struct pd_power_values *v, int asked);
/* SHADER (linux/shader.h's POCKET_SHADER_*: OFF, SHARP, xBRZ, PRESET) as drawn: SIMPLE draws xBRZ and PRESET as SHARP. */
int power_shader(const struct pd_power_values *v, int shader);

#endif
