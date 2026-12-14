// SPDX-License-Identifier: GPL-3.0-or-later
// POWER PROFILES (power_profile.c, pd_settings.c): AUTO's pick for every mix of signals, the profiles held by hand,
// --docked / --handheld through DOCKED, each profile's defaults and what they hold back, the toast when AUTO switches,
// BATTERY SAVER's old value read once, EDIT PROFILES' steps and words, and the settings file both ways.
#include "docked.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "power_profile.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_auto_pick(void) {
  // Every mix: DOCKED over BATTERY over PLUGGED.
  for (int docked = 0; docked < 2; docked++)
    for (int battery = 0; battery < 2; battery++) {
      int p = power_profile_pick(PD_POWER_AUTO, (struct power_signals){docked, battery});
      int want = docked ? PD_PROFILE_DOCKED : battery ? PD_PROFILE_BATTERY : PD_PROFILE_PLUGGED;
      assert(p == want);
    }
  // A value off the end is AUTO.
  assert(power_profile_pick(-1, (struct power_signals){false, true}) == PD_PROFILE_BATTERY);
  assert(power_profile_pick(PD_POWER_SETTINGS, (struct power_signals){true, true}) == PD_PROFILE_DOCKED);
}

static void test_forced(void) {
  // A profile held by hand holds whatever the signals say.
  for (int docked = 0; docked < 2; docked++)
    for (int battery = 0; battery < 2; battery++) {
      struct power_signals s = {docked, battery};
      assert(power_profile_pick(PD_POWER_PLUGGED, s) == PD_PROFILE_PLUGGED);
      assert(power_profile_pick(PD_POWER_BATTERY, s) == PD_PROFILE_BATTERY);
      assert(power_profile_pick(PD_POWER_DOCKED, s) == PD_PROFILE_DOCKED);
    }
}

static void test_docked_flag(void) {
  // --docked wins over DOCKED's OFF and a handheld screen, and so over the battery in AUTO.
  struct pocket_dock_signals handheld = {false, false};
  bool docked = pocket_docked_resolve(POCKET_DOCKED_OFF, 1, handheld);
  assert(power_profile_pick(PD_POWER_AUTO, (struct power_signals){docked, true}) == PD_PROFILE_DOCKED);
  // --handheld wins over a TV with a controller: on battery that's BATTERY, plugged in PLUGGED.
  struct pocket_dock_signals tv = {true, true};
  docked = pocket_docked_resolve(POCKET_DOCKED_ON, 0, tv);
  assert(power_profile_pick(PD_POWER_AUTO, (struct power_signals){docked, true}) == PD_PROFILE_BATTERY);
  assert(power_profile_pick(PD_POWER_AUTO, (struct power_signals){docked, false}) == PD_PROFILE_PLUGGED);
  // DOCKED's AUTO on a TV with a controller, no flag.
  docked = pocket_docked_resolve(POCKET_DOCKED_AUTO, -1, tv);
  assert(power_profile_pick(PD_POWER_AUTO, (struct power_signals){docked, true}) == PD_PROFILE_DOCKED);
  // A held profile isn't moved by --docked.
  assert(power_profile_pick(PD_POWER_BATTERY, (struct power_signals){true, false}) == PD_PROFILE_BATTERY);
}

static void test_defaults(void) {
  struct pd_settings s;
  pd_settings_defaults(&s);
  assert(s.powerProfile == PD_POWER_AUTO);
  // PLUGGED: nothing held back.
  const struct pd_power_values *p = &s.power[PD_PROFILE_PLUGGED];
  assert(p->ffLimit == 0 && p->dsLimit == 0 && !p->simpleShaders && !p->halfRedraw);
  assert(power_ff_frames(p, 10) == 10 && power_ff_percent(p, 0) == 0 && power_ff_percent(p, 1000) == 1000);
  assert(power_ds_resolution(p, 8) == 8 && power_shader(p, 2) == 2 && power_shader(p, 3) == 3);
  // BATTERY: BATTERY SAVER's savings. Fast forward at most 3x (MAX too), xBRZ and PRESET as SHARP, half the redraws,
  // DS resolution at most 2x.
  const struct pd_power_values *b = &s.power[PD_PROFILE_BATTERY];
  assert(b->ffLimit == 300 && b->dsLimit == 2 && b->simpleShaders && b->halfRedraw);
  assert(power_ff_frames(b, 10) == 3 && power_ff_frames(b, 3) == 3 && power_ff_frames(b, 2) == 2);
  assert(power_ff_frames(b, 1) == 1);
  assert(power_ff_percent(b, 0) == 300 && power_ff_percent(b, 1000) == 300 && power_ff_percent(b, 200) == 200);
  assert(power_ff_percent(b, 150) == 150);
  assert(power_ds_resolution(b, 8) == 2 && power_ds_resolution(b, 2) == 2 && power_ds_resolution(b, 1) == 1);
  assert(power_shader(b, 0) == 0 && power_shader(b, 1) == 1 && power_shader(b, 2) == 1 && power_shader(b, 3) == 1);
  // DOCKED: full quality, fast forward at most 4x.
  const struct pd_power_values *d = &s.power[PD_PROFILE_DOCKED];
  assert(d->ffLimit == 400 && d->dsLimit == 0 && !d->simpleShaders && !d->halfRedraw);
  assert(power_ff_frames(d, 10) == 4 && power_ff_percent(d, 0) == 400 && power_ff_percent(d, 300) == 300);
  assert(power_ds_resolution(d, 8) == 8 && power_shader(d, 2) == 2);
  // pd_power_defaults gives the same.
  for (int k = 0; k < PD_PROFILES; k++) {
    struct pd_power_values v;
    pd_power_defaults(k, &v);
    assert(!memcmp(&v, &s.power[k], sizeof v));
  }
}

static void test_toast(void) {
  struct power_watch w = {-1};
  // The first look says nothing; the same profile again says nothing.
  assert(!power_watch_step(&w, PD_POWER_AUTO, PD_PROFILE_PLUGGED));
  assert(!power_watch_step(&w, PD_POWER_AUTO, PD_PROFILE_PLUGGED));
  // Unplugging, docking, plugging in: each named.
  assert(!strcmp(power_watch_step(&w, PD_POWER_AUTO, PD_PROFILE_BATTERY), "POWER: ON BATTERY"));
  assert(!strcmp(power_watch_step(&w, PD_POWER_AUTO, PD_PROFILE_DOCKED), "POWER: DOCKED"));
  assert(!strcmp(power_watch_step(&w, PD_POWER_AUTO, PD_PROFILE_PLUGGED), "POWER: PLUGGED IN"));
  // A profile picked by hand is no switch of AUTO's.
  assert(!power_watch_step(&w, PD_POWER_BATTERY, PD_PROFILE_BATTERY));
  assert(!power_watch_step(&w, PD_POWER_BATTERY, PD_PROFILE_BATTERY));
}

static void test_words(void) {
  assert(!strcmp(pd_power_setting_label(PD_POWER_AUTO, PD_PROFILE_BATTERY), "AUTO, ON BATTERY"));
  assert(!strcmp(pd_power_setting_label(PD_POWER_AUTO, PD_PROFILE_PLUGGED), "AUTO, PLUGGED IN"));
  assert(!strcmp(pd_power_setting_label(PD_POWER_AUTO, PD_PROFILE_DOCKED), "AUTO, DOCKED"));
  assert(!strcmp(pd_power_setting_label(PD_POWER_PLUGGED, PD_PROFILE_BATTERY), "PLUGGED"));
  assert(!strcmp(pd_power_setting_label(PD_POWER_BATTERY, PD_PROFILE_PLUGGED), "BATTERY"));
  assert(!strcmp(pd_power_setting_label(PD_POWER_DOCKED, PD_PROFILE_PLUGGED), "DOCKED"));
  assert(!strcmp(pd_power_field_name(PD_POWER_DS_LIMIT), "DS RESOLUTION LIMIT"));
  // EDIT PROFILES' rows step round their choices, with their words.
  struct pd_power_values v = {0};
  char buf[24];
  static const char *const FF[] = {"NO LIMIT", "2x", "3x", "4x", "6x", "NO LIMIT"};
  for (int i = 0; i < 6; i++) {
    pd_power_value_label(&v, PD_POWER_FF_LIMIT, buf, sizeof buf);
    assert(!strcmp(buf, FF[i]));
    pd_power_step(&v, PD_POWER_FF_LIMIT);
  }
  static const char *const DS[] = {"NO LIMIT", "ORIGINAL", "2x", "4x", "NO LIMIT"};
  for (int i = 0; i < 5; i++) {
    pd_power_value_label(&v, PD_POWER_DS_LIMIT, buf, sizeof buf);
    assert(!strcmp(buf, DS[i]));
    pd_power_step(&v, PD_POWER_DS_LIMIT);
  }
  pd_power_value_label(&v, PD_POWER_SHADERS, buf, sizeof buf);
  assert(!strcmp(buf, "FULL"));
  pd_power_step(&v, PD_POWER_SHADERS);
  pd_power_value_label(&v, PD_POWER_SHADERS, buf, sizeof buf);
  assert(!strcmp(buf, "SIMPLE") && v.simpleShaders);
  pd_power_value_label(&v, PD_POWER_REDRAW, buf, sizeof buf);
  assert(!strcmp(buf, "FULL"));
  pd_power_step(&v, PD_POWER_REDRAW);
  pd_power_value_label(&v, PD_POWER_REDRAW, buf, sizeof buf);
  assert(!strcmp(buf, "HALF") && v.halfRedraw);
  // DS RESOLUTION LIMIT's ORIGINAL holds the 3D at 1x.
  v.dsLimit = 1;
  assert(power_ds_resolution(&v, 4) == 1);
}

static void write_file(const char *path, const char *text) {
  FILE *f = fopen(path, "w");
  assert(f);
  fputs(text, f);
  fclose(f);
}

static void test_migration(void) {
  const char *path = "test_power_profile.ini";
  struct pd_settings s;
  // BATTERY SAVER's AUTO / ON / OFF become AUTO / BATTERY / PLUGGED.
  static const int WANT[PD_SAVER_COUNT] = {PD_POWER_AUTO, PD_POWER_BATTERY, PD_POWER_PLUGGED};
  for (int v = 0; v < PD_SAVER_COUNT; v++) {
    char text[64];
    snprintf(text, sizeof text, "rumble=1\nbatterysaver=%d\n", v);
    write_file(path, text);
    assert(pd_settings_load(&s, path));
    assert(s.powerProfile == WANT[v]);
    assert(pd_power_from_saver(v) == WANT[v]);
    // Once: saved, the new key is there and wins over the old one written beside it.
    assert(pd_settings_save(&s, path));
    struct pd_settings back;
    assert(pd_settings_load(&back, path) && back.powerProfile == WANT[v]);
  }
  // An unreadable old value, and none at all: AUTO.
  write_file(path, "batterysaver=7\n");
  assert(pd_settings_load(&s, path) && s.powerProfile == PD_POWER_AUTO);
  write_file(path, "rumble=1\n");
  assert(pd_settings_load(&s, path) && s.powerProfile == PD_POWER_AUTO);
  // The new key wins over the old one, in either order.
  write_file(path, "batterysaver=1\npowerprofile=3\n");
  assert(pd_settings_load(&s, path) && s.powerProfile == PD_POWER_DOCKED);
  write_file(path, "powerprofile=2\nbatterysaver=2\n");
  assert(pd_settings_load(&s, path) && s.powerProfile == PD_POWER_BATTERY);
  // An older build still finds the closest BATTERY SAVER in the file.
  s.powerProfile = PD_POWER_BATTERY;
  assert(pd_settings_save(&s, path));
  FILE *f = fopen(path, "r");
  char line[200];
  bool old = false;
  while (fgets(line, sizeof line, f))
    old |= !strcmp(line, "batterysaver=1\n");
  fclose(f);
  assert(old);
  assert(pd_power_to_saver(PD_POWER_AUTO) == PD_SAVER_AUTO && pd_power_to_saver(PD_POWER_PLUGGED) == PD_SAVER_OFF);
  assert(pd_power_to_saver(PD_POWER_DOCKED) == PD_SAVER_OFF && pd_power_to_saver(PD_POWER_BATTERY) == PD_SAVER_ON);
  remove(path);
}

static void test_round_trip(void) {
  const char *path = "test_power_profile.ini";
  struct pd_settings s, back;
  pd_settings_defaults(&s);
  s.powerProfile = PD_POWER_DOCKED;
  s.power[PD_PROFILE_PLUGGED] = (struct pd_power_values){600, 4, true, false};
  s.power[PD_PROFILE_BATTERY] = (struct pd_power_values){200, 1, false, true};
  s.power[PD_PROFILE_DOCKED] = (struct pd_power_values){0, 0, true, true};
  assert(pd_settings_save(&s, path));
  assert(pd_settings_load(&back, path));
  assert(back.powerProfile == PD_POWER_DOCKED);
  assert(!memcmp(back.power, s.power, sizeof s.power));
  // Each setting.
  for (int v = 0; v < PD_POWER_SETTINGS; v++) {
    s.powerProfile = v;
    assert(pd_settings_save(&s, path) && pd_settings_load(&back, path) && back.powerProfile == v);
  }
  // A value off the lists keeps that one's default; a short line keeps them all.
  write_file(path, "powerbattery=500,3,1,0\npowerdocked=300\npowerplugged=200,2,1,1\npowerprofile=9\n");
  assert(pd_settings_load(&back, path));
  assert(back.power[PD_PROFILE_BATTERY].ffLimit == 300 && back.power[PD_PROFILE_BATTERY].dsLimit == 2);
  assert(back.power[PD_PROFILE_BATTERY].simpleShaders && !back.power[PD_PROFILE_BATTERY].halfRedraw);
  assert(back.power[PD_PROFILE_DOCKED].ffLimit == 400);
  assert(back.power[PD_PROFILE_PLUGGED].ffLimit == 200 && back.power[PD_PROFILE_PLUGGED].dsLimit == 2);
  assert(back.power[PD_PROFILE_PLUGGED].simpleShaders && back.power[PD_PROFILE_PLUGGED].halfRedraw);
  assert(back.powerProfile == PD_POWER_AUTO);
  remove(path);
}

int main(void) {
  test_auto_pick();
  test_forced();
  test_docked_flag();
  test_defaults();
  test_toast();
  test_words();
  test_migration();
  test_round_trip();
  puts("PASS power profiles: AUTO's pick, held profiles, --docked, defaults, toasts, migration, settings round trip");
  return 0;
}
