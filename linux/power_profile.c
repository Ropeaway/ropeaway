/* POWER PROFILES: see power_profile.h. GPL-3.0, see ../NOTICE. */
#include "power_profile.h"

#include <stddef.h>

int power_profile_pick(int setting, struct power_signals s) {
  switch (setting) {
  case PD_POWER_PLUGGED:
    return PD_PROFILE_PLUGGED;
  case PD_POWER_BATTERY:
    return PD_PROFILE_BATTERY;
  case PD_POWER_DOCKED:
    return PD_PROFILE_DOCKED;
  default: // AUTO: a TV wins (a handheld on a dock runs off the mains or its battery alike), then the battery
    return s.docked ? PD_PROFILE_DOCKED : s.onBattery ? PD_PROFILE_BATTERY : PD_PROFILE_PLUGGED;
  }
}

const char *power_watch_step(struct power_watch *w, int setting, int profile) {
  static const char *const TOASTS[PD_PROFILES] = {"POWER: PLUGGED IN", "POWER: ON BATTERY", "POWER: DOCKED"};
  int was = w->last;
  w->last = profile;
  if (was < 0 || was == profile || setting != PD_POWER_AUTO || profile < 0 || profile >= PD_PROFILES)
    return NULL;
  return TOASTS[profile];
}

int power_ff_frames(const struct pd_power_values *v, int frames) {
  int most = v->ffLimit / 100;
  return most > 0 && frames > most ? most : frames;
}

int power_ff_percent(const struct pd_power_values *v, int ffSpeed) {
  if (v->ffLimit <= 0)
    return ffSpeed;
  return ffSpeed <= 0 || ffSpeed > v->ffLimit ? v->ffLimit : ffSpeed;
}

int power_ds_resolution(const struct pd_power_values *v, int asked) {
  return v->dsLimit > 0 && asked > v->dsLimit ? v->dsLimit : asked;
}

int power_shader(const struct pd_power_values *v, int shader) {
  // linux/shader.h: OFF 0, SHARP 1, xBRZ 2, PRESET 3 (pd_shader_names' order).
  return v->simpleShaders && (shader == 2 || shader == PD_SHADER_PRESET) ? 1 : shader;
}
