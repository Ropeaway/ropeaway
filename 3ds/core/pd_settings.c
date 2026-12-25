#include "pd_settings.h"
#include "pd_layout_scope.h"
#include "pd_tr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

const char* const pd_shader_names[PD_SHADERS] = {"OFF", "SHARP", "xBRZ", "PRESET"};
const char* const pd_colors_names[PD_COLORS] = {"ORIGINAL", "HANDHELD", "OLED", "BACKLIT", "VBA"};
const char* const pd_filter_names[PD_FILTERS] = {"OFF", "LCD", "LCD PAPER", "SCANLINES", "CRT", "SUBPIXEL"};
const char* const pd_grid_names[PD_GRIDS] = {"SOFT", "MEDIUM", "STRONG"};
bool pd_settings_expand_default = false;
bool pd_settings_has_home = true;
bool pd_settings_dark_default = false;
const int PD_BACKUP_KEEPS[PD_BACKUP_KEEP_COUNT] = {1, 3, 5, 10, 20, 50};
const int PD_FF_LIMITS[PD_FF_LIMIT_CHOICES] = {0, 200, 300, 400, 600};
const int PD_DS_LIMITS[PD_DS_LIMIT_CHOICES] = {0, 1, 2, 4};

void pd_power_defaults(int profile, struct pd_power_values* v) {
    memset(v, 0, sizeof(*v)); // PLUGGED: nothing held back
    if (profile == PD_PROFILE_BATTERY) {
        // BATTERY SAVER's savings: fast forward at most 3x, xBRZ and PRESET as SHARP, half the redraws, DS 3D at 2x.
        v->ffLimit = 300;
        v->dsLimit = 2;
        v->simpleShaders = true;
        v->halfRedraw = true;
    } else if (profile == PD_PROFILE_DOCKED) {
        v->ffLimit = 400; // the TV keeps its full looks; fast forward at most 4x
    }
}

const char* pd_power_profile_name(int profile) {
    static const char* const NAMES[PD_PROFILES] = {"PLUGGED", "BATTERY", "DOCKED"};
    return NAMES[profile >= 0 && profile < PD_PROFILES ? profile : 0];
}

const char* pd_power_field_name(int field) {
    static const char* const NAMES[PD_POWER_FIELDS] = {"FF LIMIT", "DS RESOLUTION LIMIT", "SHADERS", "REDRAW"};
    return NAMES[field >= 0 && field < PD_POWER_FIELDS ? field : 0];
}

void pd_power_value_label(const struct pd_power_values* v, int field, char* out, size_t n) {
    if (field == PD_POWER_FF_LIMIT || field == PD_POWER_DS_LIMIT) {
        int x = field == PD_POWER_FF_LIMIT ? v->ffLimit / 100 : v->dsLimit;
        if (!x) snprintf(out, n, "NO LIMIT");
        else if (field == PD_POWER_DS_LIMIT && x == 1) snprintf(out, n, "ORIGINAL");
        else snprintf(out, n, "%dx", x);
    } else if (field == PD_POWER_SHADERS) {
        snprintf(out, n, "%s", v->simpleShaders ? "SIMPLE" : "FULL");
    } else {
        snprintf(out, n, "%s", v->halfRedraw ? "HALF" : "FULL");
    }
}

static int next_of(const int* list, int count, int v) {
    for (int i = 0; i < count; i++)
        if (list[i] == v) return list[(i + 1) % count];
    return list[0];
}

void pd_power_step(struct pd_power_values* v, int field) {
    if (field == PD_POWER_FF_LIMIT) v->ffLimit = next_of(PD_FF_LIMITS, PD_FF_LIMIT_CHOICES, v->ffLimit);
    else if (field == PD_POWER_DS_LIMIT) v->dsLimit = next_of(PD_DS_LIMITS, PD_DS_LIMIT_CHOICES, v->dsLimit);
    else if (field == PD_POWER_SHADERS) v->simpleShaders = !v->simpleShaders;
    else if (field == PD_POWER_REDRAW) v->halfRedraw = !v->halfRedraw;
}

const char* pd_power_setting_label(int setting, int active) {
    static const char* const AUTO[PD_PROFILES] = {"AUTO, PLUGGED IN", "AUTO, ON BATTERY", "AUTO, DOCKED"};
    if (setting == PD_POWER_PLUGGED) return pd_power_profile_name(PD_PROFILE_PLUGGED);
    if (setting == PD_POWER_BATTERY) return pd_power_profile_name(PD_PROFILE_BATTERY);
    if (setting == PD_POWER_DOCKED) return pd_power_profile_name(PD_PROFILE_DOCKED);
    return AUTO[active >= 0 && active < PD_PROFILES ? active : 0];
}

// What an older build reads from batterysaver= (written still, so going back keeps the closest saving).
int pd_power_to_saver(int power) {
    return power == PD_POWER_BATTERY ? PD_SAVER_ON : power == PD_POWER_AUTO ? PD_SAVER_AUTO : PD_SAVER_OFF;
}

int pd_power_from_saver(int saver) {
    return saver == PD_SAVER_ON ? PD_POWER_BATTERY : saver == PD_SAVER_OFF ? PD_POWER_PLUGGED : PD_POWER_AUTO;
}
int (*pd_settings_system_dark)(void) = NULL;

bool pd_settings_follow_system(struct pd_settings* s) {
    if (!s->darkAuto || !pd_settings_system_dark) return false;
    int dark = pd_settings_system_dark();
    if (dark < 0 || (dark != 0) == s->darkMode) return false;
    s->darkMode = dark != 0;
    return true;
}

/* The desktop host's defaults on the sticks and triggers, the Android app's too (the owner's, 2026-12-15): L3 the
 * companion, R3 DISPLAY LAYOUT (the next companion view, DS LAYOUT or 3DS layout), L2 ZOOM TOGGLE (a DS or 3DS game
 * keeps its own L2: the touch screen), R2 FF TOGGLE. Zoom and FF speed are SELECT + the D-pad (hotkeys.ini). */
static void pd_hotkeys_sticks(unsigned char* hk) {
    hk[PD_HOTKEY_L3] = PD_HOTKEY_DO_COMPANION;
    hk[PD_HOTKEY_R3] = PD_HOTKEY_DO_DISPLAY_LAYOUT;
    hk[PD_HOTKEY_L2] = PD_HOTKEY_DO_ZOOM_TOGGLE;
    hk[PD_HOTKEY_R2] = PD_HOTKEY_DO_FF;
}

void pd_settings_defaults(struct pd_settings* s) {
    // Everything not set below starts at 0 / off (SHINY ODDS NORMAL, SCENE SPEEDS SAME, INSTANT TEXT, REUSABLE TMS, DAY
    // AND NIGHT off...): a host's settings live on its stack, so nothing may be left as it was.
    memset(s, 0, sizeof(*s));
    s->screenMode = PD_SCREEN_SHARP;
    s->appTheme = 4; // APP THEME: STICKER (linux/app_theme.h's APP_THEME_STICKER), Ropeaway's own look
    s->ffSpeed = PD_FF_DEFAULT;
    s->guideNotice = 0;
    s->aspect = pd_settings_expand_default ? PD_ASPECT_EXPAND : PD_ASPECT_ORIGINAL;
    s->aspectPicked = false;
    s->autoZoom = true;
    s->lookAround = true;
    s->sideMenu = true;
    s->clickSound = true;
    s->follower = false;
    s->followerHighest = true;
    s->rivalLook = true;
    s->wildOff = false;
    s->tabBar = PD_TAB_BAR_DEFAULT;
    s->hud = true;
    s->hudHidden = 0;
    s->hudLayout = PD_HUD_CORNERS;
    s->hudLook = PD_HUD_GLASS;
    s->hudSize = PD_HUD_NORMAL;
    s->scaling = PD_SCALE_INTEGER;
    s->ffAudio = true;
    s->ffSteady = true;
    s->rewind = false;
    s->runIndoors = false;
    s->levelCap = false;
    s->resumeGames = true;
    s->safetyNet = -1; // SAFETY NET: not chosen, so ON (OFF in a game with NUZLOCKE on)
    s->autosave = true;
    s->tips = true;
    s->resumeInstant = false;
    s->slowSpeed = 50;
    s->turboRate = 15;
    s->buttonPrompts = 0;
    s->recapOnStart = true;
    s->secondScreen = false;
    s->rumble = false;
    s->powerProfile = PD_POWER_AUTO;
    for (int p = 0; p < PD_PROFILES; p++) pd_power_defaults(p, &s->power[p]);
    s->quickGrid = false;
    s->quickHold = false;
    s->quickHidden = PD_QUICK_HIDDEN_DEFAULT;
    s->lcdFilter = false;
    s->filter = PD_FILTER_OFF;
    s->grid = 1;
    s->quickBtn = PD_BTN_Y;
    s->companionBtn = PD_BTN_X;
    s->hudBtn = PD_BTN_NONE;
    s->hideHints = false;
    s->oneTapMoves = false;
    s->foeIvs = false;
    s->battleInfo = true;
    s->battleViewInfo = false;
    s->battleFocus = false;
    s->gameSpeed = 0;
    s->gameVolume = 100;
    s->backupKeep = 10;
    s->gameMuted = false;
    s->autoRun = false;
    s->darkMode = pd_settings_dark_default;
    s->ffNormal = false;
    s->cheats = false;
    s->theme = 0; // PD_THEME_FOLLOWS_LOOK: the APP THEME's own colours (pd_theme_worn)
    s->viewModern = false;
    s->appBackground = s->companionBackground = s->sideBars = 0;
    s->companionView = PD_VIEW_BATTLE_WINGS;
    s->panelLocked = false;
    s->opensAs = PD_OPENS_AUTO;
    s->panelGlass = false;
    s->opensMoved = true; // nothing to move without a file
    s->overworld = PD_LAYOUT_FOLLOWS; // AUTO's pick (pd_layout_auto)
    s->owDetails = PD_OW_DETAILS_DEFAULT;
    s->owSides = 0;
    s->owMoved = true;
    s->battle = PD_LAYOUT_FOLLOWS;
    s->btDetails = PD_BT_DETAILS_DEFAULT;
    s->btSides = 0;
    s->btCards = 0;
    s->btMoved = true;
    s->autoMoved = true;
    s->screensMoved = true;
    s->updateCheck = true;
    s->language = PD_LANG_AUTO;
    s->shader = 0;
    s->shaderPreset[0] = 0;
    s->font[0] = 0;
    s->overlay[0] = 0;
    s->colors = 0;
    s->dimCompanion = false;
    s->reduceMotion = false;
    s->boxartAuto = true;
    s->savesBeside = true;
    s->fullscreen = -1;
    s->buttonLayout = PD_LAYOUT_NINTENDO;
    for (int i = 0; i < PD_HOTKEY_BUTTONS; i++) s->hotkeys[i] = 0;
    pd_hotkeys_sticks(s->hotkeys);
    s->hotkeysRev = PD_HOTKEYS_REV;
    s->orientation = PD_ORIENT_LANDSCAPE;
    s->gameTouch = PD_GAME_TOUCH_DS_SCREEN;
    s->background = -1;
    s->brightness = 110;
    s->bezelStyle = -1;
    s->wingLook = 1;
    s->uiSize = 1;
    s->wingRoom = 3; // AUTO
    s->stretch = false;
    s->docked = 0; // AUTO
    s->uiSizeDocked = 2; // LARGE: read from the couch
    s->menuScale = 100;
    s->tvSafe = 0;
    s->discord = 1; // GAME: the game's name and time, nothing about the save
    s->challenges = true;
    s->dataPacks = true;
    // linux/bezel.h's BEZEL_DEFAULT_SLOTS: LOCATION, CLOCK AND BATTERY, NEXT BOSS AND CAP, BADGES, PLAY TIME,
    // REPEL OR MONEY.
    static const int BEZEL_SLOTS[6] = {1, 2, 12, 6, 7, 10};
    for (int i = 0; i < 6; i++) s->bezelSlots[i] = BEZEL_SLOTS[i];
    s->barCount[0] = s->barCount[1] = s->barCount[2] = s->barCount[3] = -1;
    s->wingCount = -1;
    s->battleWingCount = -1;
    s->partyTypes = true;
}

// "a,b,c" into list (each 0 ... max - 1, the rest skipped); the count, -1 for an unreadable list.
static int int_list(const char* p, int* list, int cap, int max) {
    int n = 0;
    while (*p && n < cap) {
        if (*p < '0' || *p > '9') return -1;
        int v = atoi(p);
        bool dup = false;
        for (int k = 0; k < n; k++) dup |= list[k] == v;
        if (v < max && !dup) list[n++] = v;
        while (*p && *p != ',') p++;
        if (*p == ',') p++;
    }
    return n;
}

const int PD_SLOW_SPEEDS[PD_SLOW_CHOICES] = {75, 50, 25};
const int PD_TURBO_RATES[PD_TURBO_CHOICES] = {8, 15, 30};
const int PD_GAME_SPEED_PCT[PD_GAME_SPEED_COUNT] = {100, 115, 125, 150, 175, 200, 250, 300, 400, 50, 25};

int pd_game_speed_index(int pct) {
    for (int i = 0; i < PD_GAME_SPEED_COUNT; i++)
        if (PD_GAME_SPEED_PCT[i] == pct) return i;
    return 0;
}

const int PD_FF_SPEEDS[PD_FF_CHOICES] = {150, 175, 200, 300, 400, 500, 600, 800, 1000, 0};

int pd_ff_index(int speed) {
    for (int i = 0; i < PD_FF_CHOICES; i++)
        if (PD_FF_SPEEDS[i] == speed) return i;
    return 0;
}

static bool int_in(const char* v, int lo, int hi, int* out) {
    char* end;
    long n = strtol(v, &end, 10);
    if (end == v || n < lo || n > hi) return false;
    *out = (int) n;
    return true;
}

int pd_settings_with_home(int tabBar) {
    // The bar's order (pd_ui.c's UI_BAR_CHOICE): HOME, then the old pick, cut to the bar's five (the last goes under MORE).
    static const int ORDER[] = { PD_TAB_HOME, PD_TAB_PARTY, PD_TAB_DEX, PD_TAB_MAP, PD_TAB_BAG, PD_TAB_BOXES,
                                 PD_TAB_GUIDE, PD_TAB_NUZLOCKE, PD_TAB_HUNT, PD_TAB_MISSIONS, PD_TAB_CARD, PD_TAB_STATES,
                                 PD_TAB_ACHIEVEMENTS, PD_TAB_FAME, PD_TAB_JOURNEY,
                                 PD_TAB_CHALLENGES };
    int out = 1 << PD_TAB_HOME, n = 1;
    for (int i = 1; i < (int) (sizeof(ORDER) / sizeof(ORDER[0])) && n < PD_MAX_BAR_TABS; i++)
        if (tabBar >> ORDER[i] & 1) {
            out |= 1 << ORDER[i];
            n++;
        }
    return out;
}

bool pd_settings_load(struct pd_settings* s, const char* path) {
    pd_settings_defaults(s);
    FILE* f = fopen(path, "r");
    if (!f) return false;
    char line[320];
    bool filterSeen = false, tabsSeen = false, homeSeen = false, powerSeen = false;
    bool sawHotkeys = false;
    s->hotkeysRev = 0; // a file without hotkeysrev is from before it
    s->opensMoved = false; // a file without opensmoved is from before COMPANION OPENS AS
    s->owMoved = false;    // ... and one without owmoved from before OVERWORLD
    s->btMoved = false;    // ... and one without btmoved from before BATTLE
    s->autoMoved = false;  // ... and one without automoved from before the AUTO layout
    s->screensMoved = false; // ... and one without screensmoved from before ASPECT's AUTO
    int saver = -1;
    while (fgets(line, sizeof(line), f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        const char* key = line;
        const char* value = eq + 1;
        if (!strcmp(key, "screen")) int_in(value, 0, PD_SCREEN_MODES - 1, &s->screenMode);
        else if (!strcmp(key, "ff")) {
            // Before the 1.5x and 1.75x steps: whole times (2 = 2x), 0 MAX.
            int n;
            if (int_in(value, 0, 10, &n) && PD_FF_SPEEDS[pd_ff_index(n * 100)] == n * 100) s->ffSpeed = n * 100;
        } else if (!strcmp(key, "ffpct")) {
            int n;
            if (int_in(value, 0, 1000, &n) && PD_FF_SPEEDS[pd_ff_index(n)] == n) s->ffSpeed = n;
        }
        else if (!strcmp(key, "guide")) int_in(value, 0, 0x7FFFFFFF, &s->guideNotice);
        else if (!strcmp(key, "dark")) s->darkMode = atoi(value) != 0;
        else if (!strcmp(key, "darkauto")) s->darkAuto = atoi(value) != 0;
        else if (!strcmp(key, "ffnormal")) s->ffNormal = atoi(value) != 0;
        else if (!strcmp(key, "cheats")) s->cheats = atoi(value) != 0;
        else if (!strcmp(key, "theme")) int_in(value, 0, 99999, &s->theme);
        else if (!strcmp(key, "appview")) s->viewModern = atoi(value) != 0;
        else if (!strcmp(key, "appbg")) int_in(value, 0, PD_LOOK_BG_PICTURE, &s->appBackground);
        else if (!strcmp(key, "companionbg")) int_in(value, 0, PD_LOOK_BGS - 1, &s->companionBackground);
        else if (!strcmp(key, "sidebars")) int_in(value, 0, PD_SIDE_BARS_COUNT - 1, &s->sideBars);
        else if (!strcmp(key, "lang")) {
            char code[8];
            snprintf(code, sizeof code, "%s", value);
            code[strcspn(code, "\r\n")] = 0;
            s->language = pd_lang_of_code(code);
        }
        else if (!strcmp(key, "batterysaver")) int_in(value, 0, PD_SAVER_COUNT - 1, &saver); // POWER PROFILE's, once
        else if (!strcmp(key, "powerprofile")) powerSeen = int_in(value, 0, PD_POWER_SETTINGS - 1, &s->powerProfile);
        else if (!strcmp(key, "powerplugged") || !strcmp(key, "powerbattery") || !strcmp(key, "powerdocked")) {
            // FF LIMIT, DS RESOLUTION LIMIT, SHADERS (1 SIMPLE), REDRAW (1 HALF); a value off the lists keeps its default.
            struct pd_power_values* v = &s->power[key[5] == 'p' ? PD_PROFILE_PLUGGED : key[5] == 'b' ? PD_PROFILE_BATTERY
                                                                                                       : PD_PROFILE_DOCKED];
            int f[4], n = 0;
            const char* p = value;
            while (n < 4) {
                char* end;
                long x = strtol(p, &end, 10);
                if (end == p) break;
                f[n++] = (int) x;
                if (*end != ',') break;
                p = end + 1;
            }
            if (n == 4) {
                for (int i = 0; i < PD_FF_LIMIT_CHOICES; i++)
                    if (PD_FF_LIMITS[i] == f[0]) v->ffLimit = f[0];
                for (int i = 0; i < PD_DS_LIMIT_CHOICES; i++)
                    if (PD_DS_LIMITS[i] == f[1]) v->dsLimit = f[1];
                if (f[2] == 0 || f[2] == 1) v->simpleShaders = f[2];
                if (f[3] == 0 || f[3] == 1) v->halfRedraw = f[3];
            }
        }
        else if (!strcmp(key, "aspect")) int_in(value, 0, PD_ASPECTS - 1, &s->aspect);
        else if (!strcmp(key, "view")) int_in(value, 0, PD_COMPANION_VIEWS - 1, &s->companionView);
        else if (!strcmp(key, "panellock")) s->panelLocked = atoi(value) != 0;
        else if (!strcmp(key, "opens")) int_in(value, PD_OPENS_AUTO, PD_OPENS_AS - 1, &s->opensAs);
        else if (!strcmp(key, "panelglass")) s->panelGlass = atoi(value) != 0;
        else if (!strcmp(key, "opensmoved")) s->opensMoved = atoi(value) != 0;
        else if (!strcmp(key, "overworld")) int_in(value, PD_LAYOUT_FOLLOWS, PD_OVERWORLDS - 1, &s->overworld);
        else if (!strcmp(key, "owdetails2")) int_in(value, 0, PD_OW_DETAILS_ALL, &s->owDetails);
        else if (!strcmp(key, "owdetails")) { // a list from before NEXT LEADER and WEAK TO: those turned on once
            int_in(value, 0, PD_OW_DETAILS_ALL, &s->owDetails);
            s->owDetails |= PD_OW_DETAILS_NEW;
        }
        else if (!strcmp(key, "owsides")) int_in(value, 0, PD_OW_SIDES_COUNT - 1, &s->owSides);
        else if (!strcmp(key, "owmoved")) s->owMoved = atoi(value) != 0;
        else if (!strcmp(key, "battle")) int_in(value, PD_LAYOUT_FOLLOWS, PD_BATTLES - 1, &s->battle);
        else if (!strcmp(key, "battlestyle")) int_in(value, 0, PD_BATTLE_STYLES - 1, &s->battleStyle);
        else if (!strcmp(key, "btdetails2")) int_in(value, 0, PD_BT_DETAILS_ALL, &s->btDetails);
        else if (!strcmp(key, "btdetails")) { // a list from before YOUR SIDE and SPEED were on: those turned on once
            int_in(value, 0, PD_BT_DETAILS_ALL, &s->btDetails);
            s->btDetails |= PD_BT_DETAILS_NEW;
        }
        else if (!strcmp(key, "btsides")) int_in(value, 0, PD_BT_SIDES_COUNT - 1, &s->btSides);
        else if (!strcmp(key, "btcards")) int_in(value, 0, PD_BT_CARDS_COUNT - 1, &s->btCards);
        else if (!strcmp(key, "btmoved")) s->btMoved = atoi(value) != 0;
        else if (!strcmp(key, "automoved")) s->autoMoved = atoi(value) != 0;
        else if (!strcmp(key, "screensmoved")) s->screensMoved = atoi(value) != 0;
        else if (!strcmp(key, "autozoom")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->autoZoom = on;
        } else if (!strcmp(key, "perf")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->showPerf = on;
        } else if (!strcmp(key, "wildoff")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->wildOff = on;
        } else if (!strcmp(key, "tabs")) {
            int bits;
            if (int_in(value, 1, (1 << PD_TAB_COUNT) - 1, &bits)) {
                s->tabBar = bits;
                tabsSeen = true;
            }
        } else if (!strcmp(key, "tabshome")) {
            homeSeen = true;
        } else if (!strcmp(key, "homehidden")) {
            int_in(value, 0, PD_HOME_CARDS_ALL, &s->homeHidden);
        } else if (!strcmp(key, "homeshortcuts")) {
            int_in(value, 0, (1 << PD_TAB_COUNT) - 1, &s->homeShortcuts);
        } else if (!strcmp(key, "hud")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->hud = on;
        } else if (!strcmp(key, "lcd")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->lcdFilter = on;
        } else if (!strcmp(key, "filter")) {
            filterSeen = int_in(value, 0, PD_FILTERS - 1, &s->filter);
        } else if (!strcmp(key, "grid")) {
            int_in(value, 0, PD_GRIDS - 1, &s->grid);
        } else if (!strcmp(key, "quickgrid")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->quickGrid = on;
        } else if (!strcmp(key, "quickhold")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->quickHold = on;
        } else if (!strcmp(key, "quickhide")) {
            int_in(value, 0, (1 << PD_QUICK_ACTIONS) - 1, &s->quickHidden);
        } else if (!strcmp(key, "hudhide")) {
            int bits;
            if (int_in(value, 0, (1 << PD_HUD_PARTS) - 1, &bits)) s->hudHidden = bits;
        } else if (!strcmp(key, "hudlayout")) int_in(value, 0, PD_HUD_LAYOUTS - 1, &s->hudLayout);
        else if (!strcmp(key, "hudlook")) int_in(value, 0, PD_HUD_LOOKS - 1, &s->hudLook);
        else if (!strcmp(key, "hudsize")) int_in(value, 0, PD_HUD_SIZES - 1, &s->hudSize);
        else if (!strcmp(key, "scaling")) int_in(value, 0, PD_SCALINGS - 1, &s->scaling);
        else if (!strcmp(key, "quickbtn")) int_in(value, 0, PD_BTN_L2 + 1, &s->quickBtn);
        else if (!strcmp(key, "companionbtn")) int_in(value, 0, PD_BTN_L2 + 1, &s->companionBtn);
        else if (!strcmp(key, "hudbtn")) int_in(value, 0, PD_BUTTONS - 1, &s->hudBtn);
        else if (!strcmp(key, "speed")) {
            // Before the small steps: an index into 1x, 1.5x, 2x, 3x, 4x, 0.5x, 0.25x.
            static const int OLD_PCT[] = {100, 150, 200, 300, 400, 50, 25};
            int n;
            if (int_in(value, 0, 6, &n)) s->gameSpeed = pd_game_speed_index(OLD_PCT[n]);
        } else if (!strcmp(key, "gamespeed")) {
            int n;
            if (int_in(value, 1, 1000, &n) && PD_GAME_SPEED_PCT[pd_game_speed_index(n)] == n) s->gameSpeed = pd_game_speed_index(n);
        }
        else if (!strcmp(key, "shinyodds")) int_in(value, 0, PD_SHINY_CHOICES - 1, &s->shinyOdds);
        else if (!strcmp(key, "battlespeed")) int_in(value, 0, PD_SCENE_SPEED_COUNT - 1, &s->sceneSpeed[PD_SCENE_BATTLE]);
        else if (!strcmp(key, "textspeed")) int_in(value, 0, PD_SCENE_SPEED_COUNT - 1, &s->sceneSpeed[PD_SCENE_TEXT]);
        else if (!strcmp(key, "menuspeed")) int_in(value, 0, PD_SCENE_SPEED_COUNT - 1, &s->sceneSpeed[PD_SCENE_MENU]);
        else if (!strcmp(key, "bikespeed")) int_in(value, 0, PD_SCENE_SPEED_COUNT - 1, &s->sceneSpeed[PD_SCENE_BIKE]);
        else if (!strcmp(key, "surfspeed")) int_in(value, 0, PD_SCENE_SPEED_COUNT - 1, &s->sceneSpeed[PD_SCENE_SURF]);
        else if (!strcmp(key, "volume")) int_in(value, 20, 100, &s->gameVolume);
        else if (!strcmp(key, "backupkeep")) {
            int v;
            if (int_in(value, 1, 50, &v))
                for (int i = 0; i < PD_BACKUP_KEEP_COUNT; i++)
                    if (PD_BACKUP_KEEPS[i] == v) s->backupKeep = v;
        }
        else if (!strcmp(key, "shader")) int_in(value, 0, PD_SHADERS - 1, &s->shader);
        else if (!strcmp(key, "colors")) int_in(value, 0, PD_COLORS - 1, &s->colors);
        else if (!strcmp(key, "font")) {
            // A file's name under DATA/look/fonts: never a path.
            size_t n = strcspn(value, "\r\n");
            if (n < sizeof s->font && !memchr(value, '/', n) && !memchr(value, '\\', n) && value[0] != '.') {
                memcpy(s->font, value, n);
                s->font[n] = 0;
            }
        }
        else if (!strcmp(key, "shaderpreset")) {
            size_t n = strcspn(value, "\r\n");
            if (n < sizeof s->shaderPreset) {
                memcpy(s->shaderPreset, value, n);
                s->shaderPreset[n] = 0;
            }
        }
        else if (!strcmp(key, "fullscreen")) int_in(value, -1, 1, &s->fullscreen);
        else if (!strcmp(key, "buttons")) int_in(value, 0, PD_BUTTON_LAYOUTS - 1, &s->buttonLayout);
        else if (!strcmp(key, "orientation")) int_in(value, 0, PD_ORIENTATIONS - 1, &s->orientation);
        else if (!strcmp(key, "gametouch")) int_in(value, 0, PD_GAME_TOUCHES - 1, &s->gameTouch);
        else if (!strcmp(key, "background")) int_in(value, -1, 3, &s->background);
        else if (!strcmp(key, "winglook")) int_in(value, 0, 2, &s->wingLook);
        else if (!strcmp(key, "uisize")) int_in(value, 0, 2, &s->uiSize);
        else if (!strcmp(key, "wingroom")) {
            // 1.12 / 1.13's key: BALANCED was its default, so it becomes AUTO; a choice of the other two stays.
            int r;
            if (int_in(value, 0, 2, &r) && r != 1) s->wingRoom = r;
        } else if (!strcmp(key, "wingroom2")) int_in(value, 0, 3, &s->wingRoom);
        else if (!strcmp(key, "artstyle")) int_in(value, 0, 1, &s->artStyle);
        else if (!strcmp(key, "sort")) int_in(value, 0, 4, &s->librarySort);
        else if (!strcmp(key, "systemsoff")) int_in(value, 0, 0xFFFF, &s->librarySystemsOff);
        else if (!strcmp(key, "docked")) int_in(value, 0, 2, &s->docked);
        else if (!strcmp(key, "uisizetv")) int_in(value, 0, 2, &s->uiSizeDocked);
        else if (!strcmp(key, "tvsafe")) int_in(value, 0, 2, &s->tvSafe);
        else if (!strcmp(key, "menuscale")) {
            int n;
            if (int_in(value, 90, 150, &n) && n % 10 == 0) s->menuScale = n;
        }
        else if (!strcmp(key, "apptheme")) { // APP_THEMES - 1 (linux/app_theme.h)
            int_in(value, 0, 6, &s->appTheme);
            if (s->appTheme < 4) // CLASSIC, SHOWCASE, CAROUSEL and RETRO are gone (2026-12-12): STICKER instead
                s->appTheme = 4;
        }
        else if (!strcmp(key, "libraryview")) int_in(value, 0, 3, &s->libraryView);
        else if (!strcmp(key, "shelflook")) int_in(value, 0, 1, &s->shelfLook);
        else if (!strcmp(key, "discord")) int_in(value, 0, 2, &s->discord);
        else if (!strcmp(key, "challenges")) s->challenges = atoi(value) != 0;
        else if (!strcmp(key, "crashreports")) s->crashReports = atoi(value) != 0;
        else if (!strcmp(key, "overlay")) {
            size_t n = strcspn(value, "\r\n");
            if (n < sizeof s->overlay && !memchr(value, '/', n) && !memchr(value, '\\', n) && !strstr(value, "..")) {
                memcpy(s->overlay, value, n);
                s->overlay[n] = 0;
            }
        }
        else if (!strcmp(key, "datapacks")) s->dataPacks = atoi(value) != 0;
        else if (!strcmp(key, "safetynet")) int_in(value, -1, 1, &s->safetyNet);
        else if (!strcmp(key, "autosave")) s->autosave = atoi(value) != 0;
        else if (!strcmp(key, "buttonprompts")) int_in(value, 0, 2, &s->buttonPrompts);
        else if (!strcmp(key, "slowspeed")) {
            int n;
            for (int i = 0; i < PD_SLOW_CHOICES; i++)
                if (int_in(value, 1, 100, &n) && n == PD_SLOW_SPEEDS[i]) s->slowSpeed = n;
        } else if (!strcmp(key, "turborate")) {
            int n;
            for (int i = 0; i < PD_TURBO_CHOICES; i++)
                if (int_in(value, 1, 60, &n) && n == PD_TURBO_RATES[i]) s->turboRate = n;
        }
        else if (!strcmp(key, "stretch")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->stretch = on;
        }
        else if (!strcmp(key, "brightness")) int_in(value, 80, 150, &s->brightness);
        else if (!strcmp(key, "bezel")) int_in(value, -1, 2, &s->bezelStyle);
        else if (!strcmp(key, "bezelslots")) {
            const char* p = value;
            for (int i = 0; i < 6 && *p; i++) {
                int v = atoi(p);
                if (v >= 0 && v <= 15) s->bezelSlots[i] = v;
                while (*p && *p != ',') p++;
                if (*p == ',') p++;
            }
            // The old defaults (LEAD POKEMON and NEXT BOSS below, where a filler on top said it again): the new ones.
            static const int OLD[6] = {1, 2, 5, 14, 12, 10}, NEW[6] = {1, 2, 12, 6, 7, 10};
            if (!memcmp(s->bezelSlots, OLD, sizeof(OLD))) memcpy(s->bezelSlots, NEW, sizeof(NEW));
        }
        else if (!strcmp(key, "bartop")) s->barCount[0] = int_list(value, s->barList[0], PD_BAR_LIST_MAX, 64);
        else if (!strcmp(key, "barbottom")) s->barCount[1] = int_list(value, s->barList[1], PD_BAR_LIST_MAX, 64);
        else if (!strcmp(key, "wing")) s->wingCount = int_list(value, s->wingList, PD_WING_LIST_MAX, PD_WING_SECTIONS);
    else if (!strcmp(key, "battlebartop")) s->barCount[2] = int_list(value, s->barList[2], PD_BAR_LIST_MAX, 64);
    else if (!strcmp(key, "battlebarbottom")) s->barCount[3] = int_list(value, s->barList[3], PD_BAR_LIST_MAX, 64);
    else if (!strcmp(key, "battlewing"))
        s->battleWingCount = int_list(value, s->battleWingList, PD_WING_LIST_MAX, PD_BATTLE_SECTIONS);
        else if (!strcmp(key, "partytypes")) {
            int on;
            if (int_in(value, 0, 1, &on)) s->partyTypes = on;
        }
        else if (!strcmp(key, "hotkeys")) {
            // One action a button, comma-separated; an unknown one is the button's usual use.
            const char* p = value;
            int count = 0;
            for (int i = 0; i < PD_HOTKEY_BUTTONS && *p && *p != '\n'; i++) {
                char* end;
                long n = strtol(p, &end, 10);
                if (end == p) break;
                s->hotkeys[i] = n >= 0 && n < PD_HOTKEY_ACTIONS ? (unsigned char) n : 0;
                count++;
                p = *end == ',' ? end + 1 : end;
            }
            sawHotkeys = true;
        }
        else if (!strcmp(key, "hotkeysrev")) int_in(value, 0, 1000, &s->hotkeysRev);
        else {
            int on;
            bool* b = !strcmp(key, "ffaudio") ? &s->ffAudio : !strcmp(key, "ffsteady") ? &s->ffSteady : !strcmp(key, "rewind") ? &s->rewind
                    : !strcmp(key, "runindoors") ? &s->runIndoors : !strcmp(key, "nohints") ? &s->hideHints
                    : !strcmp(key, "onetap") ? &s->oneTapMoves : !strcmp(key, "foeivs") ? &s->foeIvs : !strcmp(key, "battleinfo") ? &s->battleInfo
                    : !strcmp(key, "battleview") ? &s->battleViewInfo : !strcmp(key, "battlefocus") ? &s->battleFocus : !strcmp(key, "lookaround") ? &s->lookAround : !strcmp(key, "sidemenu") ? &s->sideMenu : !strcmp(key, "unlit") ? &s->unlitScreen : !strcmp(key, "click") ? &s->clickSound : !strcmp(key, "daynight") ? &s->dayNight : !strcmp(key, "follower") ? &s->follower : !strcmp(key, "followerhighest") ? &s->followerHighest : !strcmp(key, "rivallook") ? &s->rivalLook
                    : !strcmp(key, "mute") ? &s->gameMuted
                    : !strcmp(key, "aspectpicked") ? &s->aspectPicked : !strcmp(key, "autorun") ? &s->autoRun : !strcmp(key, "updatecheck") ? &s->updateCheck
                    : !strcmp(key, "dim") ? &s->dimCompanion : !strcmp(key, "savesbeside") ? &s->savesBeside
                    : !strcmp(key, "reducemotion") ? &s->reduceMotion : !strcmp(key, "levelcap") ? &s->levelCap : !strcmp(key, "instanttext") ? &s->instantText : !strcmp(key, "skipanims") ? &s->skipBattleAnims : !strcmp(key, "reusabletms") ? &s->reusableTms : !strcmp(key, "tradeevos") ? &s->tradeEvolutions : !strcmp(key, "quickhatch") ? &s->quickHatch : !strcmp(key, "nowildpin") ? &s->wildPinOff : !strcmp(key, "uncaughtalert") ? &s->uncaughtAlert : !strcmp(key, "resume") ? &s->resumeGames : !strcmp(key, "resumeinstant") ? &s->resumeInstant : !strcmp(key, "recaponstart") ? &s->recapOnStart : !strcmp(key, "secondscreen") ? &s->secondScreen : !strcmp(key, "rumble") ? &s->rumble : !strcmp(key, "tips") ? &s->tips : !strcmp(key, "nobattlebuttons") ? &s->battleButtonsOff : !strcmp(key, "nopchints") ? &s->hidePcHints
                    : !strcmp(key, "boxart") ? &s->boxartAuto : NULL;
            if (b && int_in(value, 0, 1, &on)) *b = on;
        }
    }
    fclose(f);
    // Hotkeys from before today's defaults: L3, R3, L2 and R2 take them once (the owner's call, the next update after
    // 2026-12-15); the player's other buttons keep theirs, and a pick made after this sticks (hotkeysrev is saved).
    if (sawHotkeys && s->hotkeysRev < 2) pd_hotkeys_sticks(s->hotkeys); // revision 3 left the sticks as they were
    // COMPANION VIEW from before COMPANION OPENS AS: its WINDOW, SIDE PANEL, GLASS DRAWER and STEP BACK move over once.
    if (!s->opensMoved) pd_opens_move(&s->companionView, &s->opensAs, &s->panelGlass);
    s->opensMoved = true;
    // ... and the HUD and COMPANION VIEW from before OVERWORLD, once; after that the HUD follows OVERWORLD.
    if (!s->owMoved) pd_overworld_move(s);
    s->owMoved = true;
    // ... and COMPANION VIEW's battle half from before BATTLE, once (pd_battle_move says where each look lands).
    if (!s->btMoved) s->battle = pd_battle_move(s->companionView);
    s->btMoved = true;
    // ... and OVERWORLD and BATTLE from before AUTO, once: the old defaults (SINGLE SCREEN WITH DETAILS, BATTLE WINGS)
    // weren't picked, so they follow AUTO now; any other look was, and stays.
    pd_auto_move(s);
    // ... and ASPECT, once: an EXPAND, the desktop's old default, follows AUTO (any other pick stays the player's).
    if (!s->screensMoved && pd_settings_expand_default && s->aspectPicked && s->aspect == PD_ASPECT_EXPAND)
        s->aspectPicked = false;
    s->screensMoved = true;
    pd_ow_to_hud(s);
    s->hotkeysRev = PD_HOTKEYS_REV;
    // A tab bar picked before HOME existed gets HOME first, once (tabshome: saved since, so a HOME taken off stays off).
    if (tabsSeen && !homeSeen && pd_settings_has_home) s->tabBar = pd_settings_with_home(s->tabBar);
    // POWER PROFILE: a file from before it has BATTERY SAVER's AUTO / ON / OFF, which become AUTO / BATTERY / PLUGGED.
    if (!powerSeen && saver >= 0) s->powerProfile = pd_power_from_saver(saver);
    // FILTER: a settings.ini from before it had kinds keeps its LCD mask as SUBPIXEL.
    if (!filterSeen && s->lcdFilter) s->filter = PD_FILTER_SUBPIXEL;
    s->lcdFilter = s->filter == PD_FILTER_SUBPIXEL;
    // An ORIGINAL the player never picked is the old default: the desktop's EXPAND replaces it.
    if (pd_settings_expand_default && !s->aspectPicked && s->aspect == PD_ASPECT_ORIGINAL) s->aspect = PD_ASPECT_EXPAND;
    if (!pd_settings_system_dark) s->darkAuto = false; // no AUTO here: the file's last darkMode stands
    pd_settings_follow_system(s);
    return true;
}

// plorpOS: through a temporary file and a rename, as plorpOS writes it, so neither reads half a file.
bool pd_settings_save(const struct pd_settings* s, const char* path) {
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    FILE* f = fopen(tmp, "w");
    if (!f) return false;
    fprintf(f, "screen=%d\nffpct=%d\nguide=%d\naspect=%d\nautozoom=%d\nwildoff=%d\ntabs=%d\nhud=%d\nhudhide=%d\nquickgrid=%d\nlcd=%d\n",
            s->screenMode, s->ffSpeed, s->guideNotice, s->aspect, s->autoZoom ? 1 : 0, s->wildOff ? 1 : 0, s->tabBar,
            s->hud ? 1 : 0, s->hudHidden, s->quickGrid ? 1 : 0, s->filter == PD_FILTER_SUBPIXEL ? 1 : 0);
    fprintf(f, "filter=%d\ngrid=%d\nunlit=%d\nclick=%d\nbattlestyle=%d\n", s->filter, s->grid, s->unlitScreen ? 1 : 0, s->clickSound ? 1 : 0, s->battleStyle);
    fprintf(f, "tabshome=1\nhomehidden=%d\nhomeshortcuts=%d\n", s->homeHidden, s->homeShortcuts);
    fprintf(f, "hudlayout=%d\nhudlook=%d\nhudsize=%d\n", s->hudLayout, s->hudLook, s->hudSize);
    fprintf(f, "view=%d\npanellock=%d\n", s->companionView, s->panelLocked ? 1 : 0);
    fprintf(f, "opens=%d\npanelglass=%d\nopensmoved=%d\n", s->opensAs, s->panelGlass ? 1 : 0, s->opensMoved ? 1 : 0);
    fprintf(f, "overworld=%d\nowdetails2=%d\nowsides=%d\nowmoved=%d\n", s->overworld, s->owDetails, s->owSides,
            s->owMoved ? 1 : 0);
    fprintf(f, "battle=%d\nbtdetails2=%d\nbtsides=%d\nbtcards=%d\nbtmoved=%d\n", s->battle, s->btDetails, s->btSides,
            s->btCards, s->btMoved ? 1 : 0);
    fprintf(f, "automoved=%d\nscreensmoved=%d\n", s->autoMoved ? 1 : 0, s->screensMoved ? 1 : 0);
    fprintf(f, "shinyodds=%d\n", s->shinyOdds);
    fprintf(f, "ffsteady=%d\n", s->ffSteady ? 1 : 0);
    fprintf(f, "scaling=%d\nffaudio=%d\nrewind=%d\nrunindoors=%d\n", s->scaling, s->ffAudio ? 1 : 0,
            s->rewind ? 1 : 0, s->runIndoors ? 1 : 0);
    fprintf(f, "battlespeed=%d\ntextspeed=%d\nmenuspeed=%d\nbikespeed=%d\nsurfspeed=%d\n", s->sceneSpeed[0], s->sceneSpeed[1],
            s->sceneSpeed[2], s->sceneSpeed[3], s->sceneSpeed[4]);
    fprintf(f, "instanttext=%d\nreusabletms=%d\ntradeevos=%d\nquickhatch=%d\n", s->instantText ? 1 : 0, s->reusableTms ? 1 : 0,
            s->tradeEvolutions ? 1 : 0, s->quickHatch ? 1 : 0);
    fprintf(f, "nowildpin=%d\n", s->wildPinOff ? 1 : 0);
    fprintf(f, "uncaughtalert=%d\n", s->uncaughtAlert ? 1 : 0);
    fprintf(f, "quickbtn=%d\ncompanionbtn=%d\nhudbtn=%d\n", s->quickBtn, s->companionBtn, s->hudBtn);
    fprintf(f, "nobattlebuttons=%d\n", s->battleButtonsOff ? 1 : 0);
    fprintf(f, "levelcap=%d\nresume=%d\nrumble=%d\nbatterysaver=%d\n", s->levelCap ? 1 : 0, s->resumeGames ? 1 : 0,
            s->rumble ? 1 : 0, pd_power_to_saver(s->powerProfile));
    fprintf(f, "nopchints=%d\n", s->hidePcHints ? 1 : 0);
    fprintf(f, "appview=%d\n", s->viewModern ? 1 : 0);
    fprintf(f, "appbg=%d\ncompanionbg=%d\nsidebars=%d\n", s->appBackground, s->companionBackground, s->sideBars);
    fprintf(f, "tips=%d\n", s->tips ? 1 : 0);
    fprintf(f, "resumeinstant=%d\n", s->resumeInstant ? 1 : 0);
    fprintf(f, "slowspeed=%d\nturborate=%d\n", s->slowSpeed, s->turboRate);
    fprintf(f, "buttonprompts=%d\n", s->buttonPrompts);
    fprintf(f, "skipanims=%d\n", s->skipBattleAnims ? 1 : 0);
    fprintf(f, "recaponstart=%d\n", s->recapOnStart ? 1 : 0);
    fprintf(f, "secondscreen=%d\n", s->secondScreen ? 1 : 0);
    fprintf(f, "backupkeep=%d\n", s->backupKeep);
    fprintf(f, "dark=%d\ndarkauto=%d\ntheme=%d\nffnormal=%d\ncheats=%d\n", s->darkMode, s->darkAuto, s->theme, s->ffNormal,
            s->cheats);
    fprintf(f, "gamespeed=%d\nvolume=%d\nnohints=%d\nonetap=%d\nmute=%d\nautorun=%d\nperf=%d\n", PD_GAME_SPEED_PCT[s->gameSpeed],
            s->gameVolume, s->hideHints, s->oneTapMoves, s->gameMuted, s->autoRun, s->showPerf ? 1 : 0);
    fprintf(f, "updatecheck=%d\nshader=%d\ncolors=%d\ndim=%d\nsavesbeside=%d\n", s->updateCheck ? 1 : 0, s->shader,
            s->colors, s->dimCompanion ? 1 : 0, s->savesBeside ? 1 : 0);
    fprintf(f, "shaderpreset=%s\n", s->shaderPreset);
    fprintf(f, "font=%s\n", s->font);
    fprintf(f, "aspectpicked=%d\nfoeivs=%d\n", s->aspectPicked ? 1 : 0, s->foeIvs ? 1 : 0);
    fprintf(f, "lang=%s\n", pd_lang_code(s->language));
    fprintf(f, "battleinfo=%d\nbattleview=%d\n", s->battleInfo ? 1 : 0, s->battleViewInfo ? 1 : 0);
    fprintf(f, "battlefocus=%d\nlookaround=%d\ndaynight=%d\nsidemenu=%d\n", s->battleFocus ? 1 : 0, s->lookAround ? 1 : 0,
            s->dayNight ? 1 : 0, s->sideMenu ? 1 : 0);
    fprintf(f, "follower=%d\nfollowerhighest=%d\n", s->follower ? 1 : 0, s->followerHighest ? 1 : 0);
    fprintf(f, "rivallook=%d\n", s->rivalLook ? 1 : 0);
    fprintf(f, "fullscreen=%d\nreducemotion=%d\nboxart=%d\nartstyle=%d\nsort=%d\n", s->fullscreen,
            s->reduceMotion ? 1 : 0, s->boxartAuto ? 1 : 0, s->artStyle, s->librarySort);
    fprintf(f, "apptheme=%d\nsystemsoff=%d\n", s->appTheme, s->librarySystemsOff);
    fprintf(f, "libraryview=%d\nshelflook=%d\n", s->libraryView, s->shelfLook);
    fprintf(f, "buttons=%d\nhotkeys=", s->buttonLayout);
    for (int i = 0; i < PD_HOTKEY_BUTTONS; i++) fprintf(f, i ? ",%d" : "%d", s->hotkeys[i]);
    fprintf(f, "\nhotkeysrev=%d", s->hotkeysRev);
    fprintf(f, "\norientation=%d\ngametouch=%d\nbackground=%d\nbrightness=%d\n", s->orientation, s->gameTouch,
            s->background, s->brightness);
    fprintf(f, "winglook=%d\nuisize=%d\nwingroom2=%d\nstretch=%d\n", s->wingLook, s->uiSize, s->wingRoom,
            s->stretch ? 1 : 0);
    fprintf(f, "docked=%d\nuisizetv=%d\ntvsafe=%d\nmenuscale=%d\n", s->docked, s->uiSizeDocked, s->tvSafe, s->menuScale);
    fprintf(f, "discord=%d\nchallenges=%d\n", s->discord, s->challenges ? 1 : 0);
    fprintf(f, "crashreports=%d\n", s->crashReports ? 1 : 0);
    fprintf(f, "overlay=%s\n", s->overlay);
    fprintf(f, "datapacks=%d\n", s->dataPacks ? 1 : 0);
    fprintf(f, "bezel=%d\nbezelslots=%d,%d,%d,%d,%d,%d\n", s->bezelStyle, s->bezelSlots[0], s->bezelSlots[1],
            s->bezelSlots[2], s->bezelSlots[3], s->bezelSlots[4], s->bezelSlots[5]);
    static const char* const LISTS[4] = {"bartop", "barbottom", "battlebartop", "battlebarbottom"};
    for (int b = 0; b < 4; b++) {
        if (s->barCount[b] < 0) continue;
        fprintf(f, "%s=", LISTS[b]);
        for (int i = 0; i < s->barCount[b] && i < PD_BAR_LIST_MAX; i++) fprintf(f, i ? ",%d" : "%d", s->barList[b][i]);
        fprintf(f, "\n");
    }
    if (s->wingCount >= 0) {
        fprintf(f, "wing=");
        for (int i = 0; i < s->wingCount && i < PD_WING_LIST_MAX; i++) fprintf(f, i ? ",%d" : "%d", s->wingList[i]);
        fprintf(f, "\n");
    }
    if (s->battleWingCount >= 0) {
        fprintf(f, "battlewing=");
        for (int i = 0; i < s->battleWingCount && i < PD_WING_LIST_MAX; i++)
            fprintf(f, i ? ",%d" : "%d", s->battleWingList[i]);
        fprintf(f, "\n");
    }
    fprintf(f, "partytypes=%d\n", s->partyTypes ? 1 : 0);
    fprintf(f, "safetynet=%d\n", s->safetyNet);
    fprintf(f, "autosave=%d\n", s->autosave ? 1 : 0);
    fprintf(f, "powerprofile=%d\n", s->powerProfile);
    static const char* const POWER_KEYS[PD_PROFILES] = {"powerplugged", "powerbattery", "powerdocked"};
    for (int p = 0; p < PD_PROFILES; p++)
        fprintf(f, "%s=%d,%d,%d,%d\n", POWER_KEYS[p], s->power[p].ffLimit, s->power[p].dsLimit,
                s->power[p].simpleShaders ? 1 : 0, s->power[p].halfRedraw ? 1 : 0);
    fprintf(f, "quickhold=%d\nquickhide=%d\n", s->quickHold ? 1 : 0, s->quickHidden);
    if (fclose(f) != 0) return false;
#ifdef _WIN32
    // rename() won't replace a file on Windows; MoveFileEx does, in one step (paths are UTF-8: the host's manifest).
    return MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(tmp, path) == 0;
#endif
}

bool pd_settings_safety_net(int safetyNet, bool nuzlocke) { return safetyNet < 0 ? !nuzlocke : safetyNet != 0; }

const char* pd_look_bg_name(int bg) {
    return bg == PD_LOOK_BG_PICTURE ? "MY PICTURE" : bg == PD_LOOK_BG_SAME_AS_APP ? "SAME AS APP" : "DEFAULT";
}

const char* pd_side_bars_name(int bars) {
    return bars == PD_SIDE_BARS_BLACK ? "BLACK" : bars == PD_SIDE_BARS_PICTURES ? "MY PICTURES" : "DEFAULT";
}

int pd_look_bg_next(int bg, unsigned pictures) {
    for (int i = 1; i <= PD_LOOK_BGS; i++) {
        int v = (bg + i) % PD_LOOK_BGS;
        if (v == PD_LOOK_BG_PICTURE && !(pictures & 1u << PD_LOOK_SLOT_COMPANION)) continue;
        if (v == PD_LOOK_BG_SAME_AS_APP && !(pictures & 1u << PD_LOOK_SLOT_APP)) continue;
        return v;
    }
    return PD_LOOK_BG_DEFAULT;
}

int pd_side_bars_next(int bars, unsigned pictures) {
    unsigned barPictures = 1u << PD_LOOK_SLOT_LEFT_BAR | 1u << PD_LOOK_SLOT_RIGHT_BAR;
    int v = (bars + 1) % PD_SIDE_BARS_COUNT;
    if (v == PD_SIDE_BARS_PICTURES && !(pictures & barPictures)) v = PD_SIDE_BARS_DEFAULT;
    return v;
}
