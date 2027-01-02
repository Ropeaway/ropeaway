// SETTINGS: what the companion knows about the game, then the options - and
// the black-out overlays they open: a pick-list for a multi-choice setting
// (the app's OptionSelector: never a row cycling through more than two
// values) and a YES / NO confirm (OptionConfirm).
#include <stdio.h>
#include <string.h>

#include "pd_layout_pick.h"
#include "pd_layout_scope.h"
#include "pd_tr.h"
#include "pd_ui_internal.h"
#include "pd_cheats.h"
#include "pd_new.h"
#include "pd_settings.h"

#define TITLE_H 24
#define LIST_Y (CONTENT_Y + TITLE_H + 4)

static const char* const SCREEN_NAMES[PD_SCREEN_MODES] = { "PIXEL 1x", "SHARP 1.25x", "SHARP 1.5x", "STRETCH" };
static const char* const ASPECT_NAMES[PD_ASPECTS] = { "ORIGINAL", "EXPAND", "ZOOM OUT" };
const char* const PD_GAME_SPEEDS[PD_GAME_SPEED_COUNT] = { "1x", "1.15x", "1.25x", "1.5x", "1.75x", "2x", "2.5x", "3x", "4x", "0.5x", "0.25x" };
// A speed in percent as the lists write it: 2x, 1.5x, 1.75x.
void pd_speed_label(char* out, size_t n, int pct) {
    if (pct % 10) snprintf(out, n, "%d.%02dx", pct / 100, pct % 100);
    else if (pct % 100) snprintf(out, n, "%d.%dx", pct / 100, pct % 100 / 10);
    else snprintf(out, n, "%dx", pct / 100);
}
const char* const PD_SHINY_LABELS[PD_SHINY_CHOICES] = { "NORMAL", "1 IN 4096", "1 IN 1024", "1 IN 512", "1 IN 128",
    "1 IN 64", "1 IN 32", "1 IN 16", "1 IN 8", "1 IN 4", "1 IN 1" };
const char* const PD_SCENE_SPEEDS[PD_SCENE_SPEED_COUNT] = { "SAME", "1x", "1.5x", "2x", "3x", "4x" };
static const char* const SCENE_NAMES[PD_SCENE_COUNT] = { "BATTLE SPEED", "TEXT SPEED", "MENU SPEED", "BIKE SPEED", "SURF SPEED" };
static const char* const VOLUMES[5] = { "20%", "40%", "60%", "80%", "100%" };
const int PD_QUICK_ORDER[PD_QUICK_ACTIONS + 1] = {
    // The app's order (QuickMenuSettings.kt's QuickAction): FLASH after FLY, ROD after BIKE.
    PD_QUICK_PC, PD_QUICK_HEAL, PD_QUICK_FLY, PD_QUICK_FLASH, PD_QUICK_REPEL, PD_QUICK_BIKE, PD_QUICK_ROD, PD_QUICK_WILD, PD_QUICK_SAVE_STATE,
    PD_QUICK_LOAD_STATE, PD_QUICK_REWIND, PD_QUICK_FF, PD_QUICK_SLOW, PD_QUICK_MUTE, PD_QUICK_SCREENSHOT, PD_QUICK_HUD, PD_QUICK_COMPANION, PD_QUICK_PARTY,
    PD_QUICK_BAG, PD_QUICK_MAP, PD_QUICK_GUIDE, PD_QUICK_ACTIONS,
};
const char* const PD_QUICK_NAMES[PD_QUICK_ACTIONS] = {
    "PC", "FLY", "REPEL", "BIKE", "WILD ENCOUNTERS", "SAVE STATE", "LOAD STATE", "FF", "COMPANION", "HUD", "REWIND",
    "SLOW", "SCREENSHOT", "PARTY", "BAG", "MAP", "GUIDE", "MUTE", "FLASH", "ROD",
    "HEAL",
};

const char* pd_aspect_name(int aspect) {
    return aspect >= 0 && aspect < PD_ASPECTS ? ASPECT_NAMES[aspect] : "";
}

static const char* const VIEW_NAMES[PD_COMPANION_VIEWS] = {
    "BATTLE WINGS", "GAME ONLY", "SIDE PANEL", "WINGS", "GLASS DRAWER", "STEP BACK", "FULL SCREEN",
};
// COMPANION VIEW as its row shows it: at the level LAYOUT FOR names, or the setting itself with no levels.
int pd_ui_view_shown(const struct pd_ui* ui) {
    return ui->layoutScopes ? pd_layout_value_at(ui->layoutScopes, PD_LAYOUT_VIEW, ui->layoutScopes->editing, NULL)
                            : ui->settings->companionView;
}

// A COMPANION VIEW picked (or let go of, PD_LAYOUT_FOLLOWS) at LAYOUT FOR's level; the setting is then the one in use.
void pd_ui_view_pick(struct pd_ui* ui, int view) {
    struct pd_layout_scopes* ls = ui->layoutScopes;
    if (!ls) {
        if (view >= 0 && view < PD_COMPANION_VIEWS) ui->settings->companionView = view;
        return;
    }
    pd_layout_set(ls, PD_LAYOUT_VIEW, ls->editing, view);
    ui->settings->companionView = pd_layout_in_use(ls, PD_LAYOUT_VIEW, NULL);
}

const char* pd_companion_view_name(int view) {
    return view >= 0 && view < PD_COMPANION_VIEWS ? VIEW_NAMES[view] : VIEW_NAMES[0];
}

const int pd_views_listed[PD_VIEWS_LISTED] = {PD_VIEW_BATTLE_WINGS, PD_VIEW_WINDOW, PD_VIEW_WINGS, PD_VIEW_FULL_SCREEN};

bool pd_companion_view_listed(int view) {
    for (int i = 0; i < PD_VIEWS_LISTED; i++)
        if (pd_views_listed[i] == view) return true;
    return false;
}

int pd_companion_view_next(int view) {
    for (int i = 0; i < PD_VIEWS_LISTED; i++)
        if (pd_views_listed[i] == view) return pd_views_listed[(i + 1) % PD_VIEWS_LISTED];
    return PD_VIEW_WINDOW; // a moved-away view: the plain one
}

static const char* const OPENS_NAMES[PD_OPENS_AS] = {
    "SIDE PANEL, RIGHT", "SIDE PANEL, LEFT", "OVERLAY", "FULL SCREEN", "SECOND SCREEN",
};

const char* pd_opens_as_name(int opens) { return opens >= 0 && opens < PD_OPENS_AS ? OPENS_NAMES[opens] : "AUTO"; }

void pd_opens_move(int* view, int* opens, bool* glass) {
    int to = -1;
    switch (*view) {
    case PD_VIEW_WINDOW: to = PD_OPENS_OVERLAY; break;
    case PD_VIEW_SIDE_PANEL: to = PD_OPENS_SIDE_RIGHT; break;
    case PD_VIEW_GLASS_DRAWER: to = PD_OPENS_SIDE_RIGHT; *glass = true; break;
    case PD_VIEW_STEP_BACK: to = PD_OPENS_SIDE_RIGHT; break;
    default: return;
    }
    *view = PD_VIEW_WINDOW;
    if (*opens == PD_OPENS_AUTO) *opens = to;
}

static const int HUD_OF_DETAIL[PD_OW_DETAIL_COUNT] = {
    [PD_OWD_PARTY] = PD_HUD_PARTY, [PD_OWD_MINIMAP] = PD_HUD_MAP, [PD_OWD_REPEL] = PD_HUD_REPEL,
    [PD_OWD_WILD] = PD_HUD_WILD,   [PD_OWD_BAG] = PD_HUD_BAG,     [PD_OWD_PC] = PD_HUD_PC,
    [PD_OWD_MONEY] = PD_HUD_MONEY, [PD_OWD_CARD] = PD_HUD_CARD,
    // NEXT LEADER, WEAK TO and DEX are wing cards only: no HUD part.
    [PD_OWD_LEADER] = -1,          [PD_OWD_WEAK] = -1,            [PD_OWD_DEX] = -1,
};

int pd_hud_part_of_detail(int d) { return d >= 0 && d < PD_OW_DETAIL_COUNT ? HUD_OF_DETAIL[d] : -1; }

int pd_ow_detail_of_hud_part(int part) {
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++)
        if (HUD_OF_DETAIL[d] == part) return d;
    return -1;
}

void pd_overworld_move(struct pd_settings* s) {
    s->overworld = s->companionView == PD_VIEW_WINGS ? PD_OW_WINGS : s->hud ? PD_OW_DETAILS : PD_OW_GAME_ONLY;
    int details = 0;
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++) {
        int part = HUD_OF_DETAIL[d];
        // MONEY and TRAINER CARD weren't HUD parts: they start off.
        if (part >= 0 && part != PD_HUD_MONEY && part != PD_HUD_CARD && !(s->hudHidden >> part & 1)) details |= 1 << d;
    }
    s->owDetails = details | PD_OW_DETAILS_NEW;
    s->owSides = 0;
}

void pd_auto_move(struct pd_settings* s) {
    if (s->autoMoved) return;
    if (s->overworld == PD_OW_DETAILS) s->overworld = PD_LAYOUT_FOLLOWS;
    if (s->battle == PD_BT_WINGS) s->battle = PD_LAYOUT_FOLLOWS;
    s->autoMoved = true;
}

void pd_ow_to_hud(struct pd_settings* s) {
    int ow = pd_overworld_in_use(s->overworld, true); // AUTO's pick when it follows AUTO
    s->hud = ow == PD_OW_DETAILS || ow == PD_OW_BOTH;
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++) {
        if (HUD_OF_DETAIL[d] < 0) continue;
        int bit = 1 << HUD_OF_DETAIL[d];
        s->hudHidden = s->owDetails >> d & 1 ? s->hudHidden & ~bit : s->hudHidden | bit;
    }
}

void pd_ow_from_hud(struct pd_settings* s) {
    int ow = pd_overworld_in_use(s->overworld, true); // a look that follows AUTO keeps following it unless the switch moved
    bool details = ow == PD_OW_DETAILS || ow == PD_OW_BOTH;
    if (s->hud && !details) s->overworld = PD_OW_DETAILS;
    if (!s->hud && details) s->overworld = PD_OW_GAME_ONLY;
    int d0 = 0;
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++)
        if (HUD_OF_DETAIL[d] < 0) d0 |= s->owDetails & 1 << d; // a wing card only: as it was
        else if (!(s->hudHidden >> HUD_OF_DETAIL[d] & 1)) d0 |= 1 << d;
    s->owDetails = d0;
}

const char* pd_screen_mode_name(int mode) {
    return mode >= 0 && mode < PD_SCREEN_MODES ? SCREEN_NAMES[mode] : "";
}

// The list's visible band (rows outside it are drawn clipped and take no taps) and its rows' height last time
// (the scroll is clamped to it before drawing, so a D-pad's step past the end never draws an empty list).
static int listTop, listBottom, lastTotal = -1;

int pd_ui_list_step(int selected, int count, int step) {
    if (count <= 0) return -1;
    int next = selected + step;
    return next < 0 ? 0 : next >= count ? count - 1 : next;
}

static void settings_nav_row(struct pd_ui* ui, int id, int y) {
    if (!ui->shoulderTabs || ui->settingsNavCount >= PD_UI_MAX_HITS) return;
    int i = ui->settingsNavCount++;
    ui->settingsNav[i].id = id;
    ui->settingsNav[i].top = y;
    ui->settingsNav[i].h = ROW_H;
    if (ui->settingsNavId < 0) ui->settingsNavId = id;
}

int ui_settings_follow(int scroll, int y, int h, int height) {
    // At the first setting keep the game's context (place, money and host) visible.
    return y <= 0 ? 0 : ui_scroll_to(scroll, y, h, height);
}

static void settings_outline(struct pd_canvas* c, int x, int y, int w, int h) {
    pd_fill(c, x, y, w, 2, PD_VALUE);
    pd_fill(c, x, y+h-2, w, 2, PD_VALUE);
    pd_fill(c, x, y, 2, h, PD_VALUE);
    pd_fill(c, x+w-2, y, 2, h, PD_VALUE);
}

// A row by its hit id: the cursor's place on a handheld, the stylus' hit, the outline round the D-pad's row.
static void row_hit(struct pd_ui* ui, struct pd_canvas* c, int x, int y, int w, int id) {
    if (ui->shoulderTabs) {
        int top = y + ui->settingsScroll - listTop;
        settings_nav_row(ui, id, ui->settingsNavCount == 0 ? 0 : top);
    }
    // A scroll hit: a tap is the row, a drag on it still scrolls the list.
    if (y >= listTop && y + ROW_H <= listBottom) {
        ui_add_scroll_hit(ui, x - 4, y, w + 8, ROW_H, id);
        if (ui->shoulderTabs && ui->overlay == PD_OVERLAY_NONE && ui->settingsNavId == id)
            settings_outline(c, x - 4, y, w + 8, ROW_H);
    }
}

static void setting(struct pd_ui* ui, struct pd_canvas* c, int x, int* y, int w, enum setting_row row,
                    const char* label, const char* value) {
    ui_row(c, x, *y, w, label, value, ui->pressedId == HIT_SETTING + (int) row);
    row_hit(ui, c, x, *y, w, HIT_SETTING + (int) row);
    *y += ROW_H;
}

// A row shown, not tappable (LOAD STATE with none yet, ASPECT N/A).
static void muted_row(struct pd_canvas* c, int x, int* y, int w, const char* label, const char* value) {
    label = pd_tr(label);
    value = pd_tr(value);
    pd_text(c, x, pd_text_y(*y, ROW_H), label, PD_MUTED, PD_MUTED_SHADOW);
    int vx = x + w * 42 / 100, past = x + pd_text_width(label) + 8;
    pd_text(c, vx < past ? past : vx, pd_text_y(*y, ROW_H), value, PD_MUTED, PD_MUTED_SHADOW);
    *y += ROW_H;
}

// An N/A row with why under it, greyed and a little in: the player sees what holds the setting back in this game
// instead of a bare N/A. The words are the Android app's too (NaReasons.kt): keep the two in step.
#define REASON_H 16
static void na_row(struct pd_canvas* c, int x, int* y, int w, const char* label, const char* why) {
    muted_row(c, x, y, w, label, "N/A");
    if (!why || !*why) return;
    pd_text_fit(c, x + 8, pd_text_y(*y, REASON_H), w - 8, pd_tr(why), PD_MUTED, PD_MUTED_SHADOW);
    *y += REASON_H;
}

#define WHY_FOLLOWER "NEEDS A GAME WITH FOLLOWING POKéMON TOO"
#define WHY_PLAYER_LOOK "NEEDS FIRERED, LEAFGREEN, RUBY, SAPPHIRE OR EMERALD TOO"
#define WHY_RIVAL_LOOK "PICK A PLAYER LOOK FIRST"
// MAKEOVER's PLAYER LOOK, RIVAL LOOK, TEXT LOOK and FOLLOWER (IF NO SPRITE under it while it's on: N/A until sprites are kept).
static void makeover_rows(struct pd_ui* ui, struct pd_canvas* c, int x, int* y, int w, const struct pd_host_info* host) {
    const struct pd_settings* st = ui->settings;
    // PLAYER LOOK: another game's hero for the player, a tap for the next (N/A until another game's heroes are kept);
    // RIVAL LOOK under it in a game with a rival of the other gender.
    if (host->hasPlayerLook) {
        int py = *y;
        int n = st->playerLook;
        if (host->playerLookCount <= 0) na_row(c, x, y, w, "PLAYER LOOK", WHY_PLAYER_LOOK);
        else setting(ui, c, x, y, w, SETTING_PLAYER_LOOK, "PLAYER LOOK",
                     n > 0 && n <= host->playerLookCount && host->playerLookNames[n - 1] ? host->playerLookNames[n - 1] : "OFF");
        if (host->newWide >> (PD_NEW_PLAYER_LOOK - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, x, py, "PLAYER LOOK");
        if (host->hasRivalLook && host->playerLookCount > 0) {
            if (n > 0 && n <= host->playerLookCount) setting(ui, c, x, y, w, SETTING_RIVAL_LOOK, "RIVAL LOOK", st->rivalLook ? "ON" : "OFF");
            else na_row(c, x, y, w, "RIVAL LOOK", WHY_RIVAL_LOOK);
        }
    }
    // TEXT LOOK: another game's box and letters, a flip (one other look to have).
    if (host->hasTextLook) {
        int ty = *y;
        setting(ui, c, x, y, w, SETTING_TEXT_LOOK, "TEXT LOOK", st->textLook && host->textLookName ? host->textLookName : "OFF");
        if (host->newWide >> (PD_NEW_TEXT_LOOK - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, x, ty, "TEXT LOOK");
    }
    if (!host->hasFollower) return;
    if (!host->followerReady) {
        na_row(c, x, y, w, "FOLLOWER", WHY_FOLLOWER);
        return;
    }
    int ry = *y;
    setting(ui, c, x, y, w, SETTING_FOLLOWER, "FOLLOWER", st->follower ? "ON" : "OFF");
    if (host->newWide >> (PD_NEW_FOLLOWER - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, x, ry, "FOLLOWER");
    if (st->follower) setting(ui, c, x, y, w, SETTING_FOLLOWER_HIGHEST, "IF NO SPRITE", st->followerHighest ? "HIGHEST LEVEL" : "NONE");
}
#define WHY_DAY_NIGHT "THIS GAME HAS ITS OWN DAY AND NIGHT"
#define WHY_WILD "THIS GAME'S WILD SWITCH ISN'T FOUND"
#define WHY_FIELD "YOUR STEPS AREN'T READ IN THIS GAME"
#define WHY_TEXT "ITS TEXT CODE ISN'T FOUND IN THE ROM"
#define WHY_TMS "ITS TM CODE ISN'T FOUND IN THE ROM"
#define WHY_SKIP_ANIMS "ONLY FIRERED, LEAFGREEN, EMERALD, RUBY, SAPPHIRE"
#define WHY_TRADE_EVOS "ONLY FIRERED, LEAFGREEN AND EMERALD"
#define WHY_QUICK_HATCH "ONLY EMERALD"
#define WHY_WILD_PIN "THIS GAME'S WILD TABLES AREN'T READ"
#define WHY_SHINY "NOT CHECKED IN THIS GAME YET"
#define WHY_NUZLOCKE "ONLY GBA GAMES THE COMPANION READS"
#define WHY_CHEATS "NO CHEATS FOR THIS GAME"
#define WHY_ASPECT "THIS GAME'S SCREEN CAN'T WIDEN YET"
#define WHY_SCENE "THIS SCENE ISN'T READ IN THIS GAME"

// COMPANION OPENS AS as its row shows it, picked, and in use (see pd_ui_internal.h).
int pd_ui_opens_shown(const struct pd_ui* ui) {
    return ui->layoutScopes ? pd_layout_value_at(ui->layoutScopes, PD_LAYOUT_OPENS, ui->layoutScopes->editing, NULL)
                            : ui->settings->opensAs;
}

void pd_ui_opens_pick(struct pd_ui* ui, int opens) {
    struct pd_layout_scopes* ls = ui->layoutScopes;
    if (!ls) {
        if (opens >= PD_OPENS_AUTO && opens < PD_OPENS_AS) ui->settings->opensAs = opens;
        return;
    }
    pd_layout_set(ls, PD_LAYOUT_OPENS, ls->editing, opens);
    ui->settings->opensAs = pd_layout_in_use(ls, PD_LAYOUT_OPENS, NULL);
}

int pd_ui_opens_count(const struct pd_ui* ui) { return ui->opensSecond ? PD_OPENS_AS : PD_OPENS_SECOND_SCREEN; }

int pd_ui_opens_in_use(const struct pd_ui* ui) {
    int v = ui->layoutScopes ? pd_layout_in_use(ui->layoutScopes, PD_LAYOUT_OPENS, NULL) : ui->settings->opensAs;
    if (v < 0 || v >= PD_OPENS_AS) v = ui->opensAuto;
    if (v == PD_OPENS_SECOND_SCREEN && !ui->opensSecond) v = PD_OPENS_SIDE_RIGHT; // no second display now
    return v >= 0 && v < PD_OPENS_AS ? v : PD_OPENS_SIDE_RIGHT;
}

static int* ow_field(struct pd_settings* s, int key) {
    switch (key) {
    case PD_LAYOUT_OVERWORLD: return &s->overworld;
    case PD_LAYOUT_OW_DETAILS: return &s->owDetails;
    case PD_LAYOUT_BATTLE: return &s->battle;
    case PD_LAYOUT_BT_DETAILS: return &s->btDetails;
    case PD_LAYOUT_BT_SIDES: return &s->btSides;
    case PD_LAYOUT_BT_CARDS: return &s->btCards;
    default: return &s->owSides;
    }
}

int pd_ui_ow_shown(const struct pd_ui* ui, int key) {
    if (ui->layoutScopes) return pd_layout_value_at(ui->layoutScopes, key, ui->layoutScopes->editing, NULL);
    return *ow_field(ui->settings, key);
}

void pd_ui_ow_pick(struct pd_ui* ui, int key, int v) {
    struct pd_layout_scopes* ls = ui->layoutScopes;
    if (ls) {
        pd_layout_set(ls, key, ls->editing, v);
        *ow_field(ui->settings, key) = pd_layout_in_use(ls, key, NULL);
    } else if (pd_layout_valid(key, v)) {
        *ow_field(ui->settings, key) = v;
    }
    pd_ow_to_hud(ui->settings);
}

static void toggle_page(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* const* labels,
                        const bool* on, const bool* muted, int n, const char* note, const char* const* values,
                        int* firstRow);

// OVERWORLD's DETAILS page: the eight details, then BALANCE ALL AUTOMATICALLY while one is kept on a side.
enum { OW_ROW_SET = PD_OW_DETAIL_COUNT, OW_ROW_BALANCE };

void ui_ow_details_act(struct pd_ui* ui, int i) {
    int details = pd_ui_ow_shown(ui, PD_LAYOUT_OW_DETAILS), sides = pd_ui_ow_shown(ui, PD_LAYOUT_OW_SIDES);
    if (i >= 0 && i < PD_OW_DETAIL_COUNT) pd_ui_ow_pick(ui, PD_LAYOUT_OW_DETAILS, details ^ 1 << i);
    else if (i == OW_ROW_SET) { // QUICK SET: the next ready-made list, every detail back on automatic
        pd_ui_ow_pick(ui, PD_LAYOUT_OW_DETAILS, pd_ow_set_details((pd_ow_set_of(details) + 1) % PD_OW_SETS));
        pd_ui_ow_pick(ui, PD_LAYOUT_OW_SIDES, pd_ow_balance_all());
    }
    else if (i == OW_ROW_BALANCE && pd_ow_any_pinned(details, sides)) pd_ui_ow_pick(ui, PD_LAYOUT_OW_SIDES, pd_ow_balance_all());
    else return;
    ui->action = PD_ACTION_SETTINGS_CHANGED;
}

bool ui_ow_details_move(struct pd_ui* ui, int i, int dir) {
    int details = pd_ui_ow_shown(ui, PD_LAYOUT_OW_DETAILS);
    if (i < 0 || i >= PD_OW_DETAIL_COUNT || !(details >> i & 1) || !dir) return false;
    int sides = pd_ui_ow_shown(ui, PD_LAYOUT_OW_SIDES);
    pd_ui_ow_pick(ui, PD_LAYOUT_OW_SIDES, pd_ow_move(sides, i, dir < 0 ? PD_OW_LEFT : PD_OW_RIGHT));
    ui->action = PD_ACTION_SETTINGS_CHANGED;
    return true;
}

static void ow_details_page(struct pd_ui* ui, struct pd_canvas* c) {
    enum { N = PD_OW_DETAIL_COUNT + 2 };
    int details = pd_ui_ow_shown(ui, PD_LAYOUT_OW_DETAILS), sides = pd_ui_ow_shown(ui, PD_LAYOUT_OW_SIDES);
    struct pd_ow_split split;
    pd_ow_split(details, sides, &split);
    const char* labels[N];
    const char* values[N];
    bool on[N];
    static char kept[PD_OW_DETAIL_COUNT][40];
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++) {
        labels[d] = pd_ow_detail_name(d);
        on[d] = details >> d & 1;
        const char* wing = split.side[d] == PD_OW_LEFT ? "LEFT" : "RIGHT";
        if (!on[d]) values[d] = "OFF";
        else if (pd_ow_side_of(sides, d) != PD_OW_AUTO) {
            snprintf(kept[d], sizeof kept[d], "%s, %s", pd_tr(wing), pd_tr("KEPT"));
            values[d] = kept[d];
        } else values[d] = wing;
    }
    int n = PD_OW_DETAIL_COUNT;
    labels[n] = "QUICK SET";
    values[n] = pd_ow_set_name(pd_ow_set_of(details));
    on[n++] = true;
    if (pd_ow_any_pinned(details, sides)) {
        labels[n] = "BALANCE ALL AUTOMATICALLY";
        values[n] = "";
        on[n++] = true;
    }
    toggle_page(ui, c, "OVERWORLD DETAILS", labels, on, NULL, n, "LEFT / RIGHT on a detail keeps it on that wing.", values,
                NULL);
}

// BATTLE WINGS' DETAILS page: the six details, then BALANCE ALL AUTOMATICALLY while one is kept on a side.
enum { BT_ROW_BALANCE = PD_BT_DETAIL_COUNT };

void ui_bt_details_act(struct pd_ui* ui, int i) {
    int details = pd_ui_ow_shown(ui, PD_LAYOUT_BT_DETAILS), sides = pd_ui_ow_shown(ui, PD_LAYOUT_BT_SIDES);
    if (i >= 0 && i < PD_BT_DETAIL_COUNT) pd_ui_ow_pick(ui, PD_LAYOUT_BT_DETAILS, details ^ 1 << i);
    else if (i == BT_ROW_BALANCE && pd_bt_any_pinned(details, sides)) pd_ui_ow_pick(ui, PD_LAYOUT_BT_SIDES, pd_ow_balance_all());
    else return;
    ui->action = PD_ACTION_SETTINGS_CHANGED;
}

bool ui_bt_details_move(struct pd_ui* ui, int i, int dir) {
    int details = pd_ui_ow_shown(ui, PD_LAYOUT_BT_DETAILS);
    if (i < 0 || i >= PD_BT_DETAIL_COUNT || !(details >> i & 1) || !dir) return false;
    int sides = pd_ui_ow_shown(ui, PD_LAYOUT_BT_SIDES);
    pd_ui_ow_pick(ui, PD_LAYOUT_BT_SIDES, pd_ow_move(sides, i, dir < 0 ? PD_OW_LEFT : PD_OW_RIGHT));
    ui->action = PD_ACTION_SETTINGS_CHANGED;
    return true;
}

static void bt_details_page(struct pd_ui* ui, struct pd_canvas* c) {
    enum { N = PD_BT_DETAIL_COUNT + 1 };
    int details = pd_ui_ow_shown(ui, PD_LAYOUT_BT_DETAILS), sides = pd_ui_ow_shown(ui, PD_LAYOUT_BT_SIDES);
    struct pd_ow_split split;
    pd_bt_split(details, sides, &split);
    const char* labels[N];
    const char* values[N];
    bool on[N];
    static char kept[PD_BT_DETAIL_COUNT][40];
    for (int d = 0; d < PD_BT_DETAIL_COUNT; d++) {
        labels[d] = pd_bt_detail_name(d);
        on[d] = details >> d & 1;
        const char* wing = split.side[d] == PD_OW_LEFT ? "LEFT" : "RIGHT";
        if (!on[d]) values[d] = "OFF";
        else if (pd_ow_side_of(sides, d) != PD_OW_AUTO) {
            snprintf(kept[d], sizeof kept[d], "%s, %s", pd_tr(wing), pd_tr("KEPT"));
            values[d] = kept[d];
        } else values[d] = wing;
    }
    int n = PD_BT_DETAIL_COUNT;
    if (pd_bt_any_pinned(details, sides)) {
        labels[n] = "BALANCE ALL AUTOMATICALLY";
        values[n] = "";
        on[n++] = true;
    }
    toggle_page(ui, c, "BATTLE DETAILS", labels, on, NULL, n, "LEFT / RIGHT on a detail keeps it on that wing.", values,
                NULL);
}

// FULL SCREEN CARDS' places: a row a card, its place beside it; A steps it on to the next place (a card there takes
// its old one), then PUT THE CARDS BACK while one has moved.
enum { BT_ROW_CARDS_BACK = PD_BT_CARD_COUNT };

void ui_bt_cards_act(struct pd_ui* ui, int i) {
    int cards = pd_ui_ow_shown(ui, PD_LAYOUT_BT_CARDS);
    if (i >= 0 && i < PD_BT_CARD_COUNT)
        pd_ui_ow_pick(ui, PD_LAYOUT_BT_CARDS, pd_bt_put_card(cards, i, pd_bt_next_slot(pd_bt_card_slot(cards, i))));
    else if (i == BT_ROW_CARDS_BACK && pd_bt_cards_moved(cards)) pd_ui_ow_pick(ui, PD_LAYOUT_BT_CARDS, 0);
    else return;
    ui->action = PD_ACTION_SETTINGS_CHANGED;
}

static void bt_cards_page(struct pd_ui* ui, struct pd_canvas* c) {
    enum { N = PD_BT_CARD_COUNT + 1 };
    int cards = pd_ui_ow_shown(ui, PD_LAYOUT_BT_CARDS);
    const char* labels[N];
    const char* values[N];
    bool on[N];
    for (int k = 0; k < PD_BT_CARD_COUNT; k++) {
        labels[k] = pd_bt_card_name(k);
        values[k] = pd_bt_slot_name(pd_bt_card_slot(cards, k));
        on[k] = true;
    }
    int n = PD_BT_CARD_COUNT;
    if (pd_bt_cards_moved(cards)) {
        labels[n] = "PUT THE CARDS BACK";
        values[n] = "";
        on[n++] = true;
    }
    toggle_page(ui, c, "CARD PLACES", labels, on, NULL, n, "A card moved onto another's place swaps with it.", values,
                NULL);
}

// A scoped setting's look by its name ("" for none).
static const char* look_name(int key, int v) {
    if (key == PD_LAYOUT_VIEW) return pd_companion_view_name(v);
    if (key == PD_LAYOUT_OVERWORLD) return pd_overworld_name(v);
    if (key == PD_LAYOUT_BATTLE) return pd_battle_name(v);
    return pd_opens_as_name(v);
}

// A scoped setting's value as its row names it: AUTO's with what AUTO picks ("AUTO: WINGS").
static const char* scoped_name(int key, int v, int opensAuto, char* buf, int size) {
    if (!pd_layout_auto_above(key) || pd_layout_valid(key, v)) return pd_tr(look_name(key, v));
    int pick = key == PD_LAYOUT_OPENS ? opensAuto : pd_layout_auto(key);
    snprintf(buf, (size_t) size, "%s: %s", pd_tr("AUTO"), pd_tr(look_name(key, pick)));
    return buf;
}

// ASPECT's row, then FOLLOW AUTO AGAIN while the player's own pick is in use (hosts with aspectAuto): AUTO: <pick>
// while it follows AUTO, which the host keeps in settings.aspect.
static void aspect_rows(struct pd_ui* ui, struct pd_canvas* c, int ix, int* yp, int iw, const struct pd_host_info* host,
                        const struct pd_settings* st) {
    char buf[80];
    const bool follows = host->aspectAuto && !st->aspectPicked;
    ui->autoAspect = host->autoAspect;
    if (follows) snprintf(buf, sizeof buf, "%s: %s", pd_tr("AUTO"), pd_tr(pd_aspect_name(st->aspect)));
    int ry = *yp;
    setting(ui, c, ix, yp, iw, SETTING_ASPECT, "ASPECT", follows ? buf : pd_aspect_name(st->aspect));
    if (host->aspectAuto && (host->newWide >> (PD_NEW_AUTO_SCREENS - PD_NEW_FIRST_WIDE) & 1))
        ui_new_badge(c, ix, ry, "ASPECT");
    if (host->aspectAuto && st->aspectPicked) setting(ui, c, ix, yp, iw, SETTING_ASPECT_FOLLOW, "FOLLOW AUTO AGAIN", "");
}

// AUTO LAYOUT: what the AUTO layout goes by (the host's word for the screen), while a layout row in use follows AUTO.
static void auto_layout_row(struct pd_ui* ui, struct pd_canvas* c, int ix, int* yp, int iw,
                            const struct pd_host_info* host, const struct pd_settings* st) {
    (void) ui;
    if (!host->autoDevice || !*host->autoDevice) return;
    struct pd_layout_scopes* ls = host->layoutScopes;
    bool follows = false;
    const int keys[3] = {PD_LAYOUT_OPENS, PD_LAYOUT_OVERWORLD, PD_LAYOUT_BATTLE};
    const int own[3] = {st->opensAs, st->overworld, st->battle};
    for (int i = 0; i < 3; i++) {
        if (keys[i] == PD_LAYOUT_OPENS && !host->hasOpensAs) continue;
        if (keys[i] != PD_LAYOUT_OPENS && !host->hasOverworld) continue;
        int v = ls ? pd_layout_in_use(ls, keys[i], NULL) : own[i];
        if (!pd_layout_valid(keys[i], v)) follows = true;
    }
    if (!follows) return;
    int ry = *yp;
    muted_row(c, ix, yp, iw, "AUTO LAYOUT", host->autoDevice);
    if (host->newWide >> (PD_NEW_AUTO_LAYOUT - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "AUTO LAYOUT");
}

/* A scoped setting's rows at LAYOUT FOR's level: the value there, SET AT (where it comes from: the level itself, one
 * above it it follows, or AUTO), IN USE when a more specific level has its own, and FOLLOW ... AGAIN while the level
 * has its own (Global too, for a key that can follow AUTO). */
static void scoped_rows(struct pd_ui* ui, struct pd_canvas* c, int ix, int* yp, int iw, struct pd_layout_scopes* ls,
                        int key, const char* label, enum setting_row valueRow, enum setting_row followRow,
                        int opensAuto) {
    char from[40], buf[160], name[80];
    int at = PD_LEVEL_GLOBAL, used = PD_LEVEL_GLOBAL;
    int v = pd_layout_value_at(ls, key, ls->editing, &at);
    setting(ui, c, ix, yp, iw, valueRow, label, scoped_name(key, v, opensAuto, name, sizeof name));
    muted_row(c, ix, yp, iw, "SET AT", pd_layout_level_name(ls, at, from, sizeof from));
    int inUse = pd_layout_in_use(ls, key, &used);
    if (used > ls->editing) {
        snprintf(buf, sizeof buf, "%s: %s", pd_layout_level_name(ls, used, from, sizeof from),
                 scoped_name(key, inUse, opensAuto, name, sizeof name));
        muted_row(c, ix, yp, iw, "IN USE", buf);
    }
    if (pd_layout_own(ls, key, ls->editing) && (ls->editing != PD_LEVEL_GLOBAL || pd_layout_auto_above(key))) {
        pd_layout_level_name(ls, pd_layout_above(ls, ls->editing), from, sizeof from);
        snprintf(buf, sizeof buf, "FOLLOW %s AGAIN", from);
        setting(ui, c, ix, yp, iw, followRow, buf, "");
    }
}

/* COMPANION VIEW's rows, then COMPANION OPENS AS' (hosts with hasOpensAs) and PANEL LOOK with a side panel in use.
 * With the host's levels (pd_layout_scope.h): LAYOUT FOR first, the level the rows below change. */
static void companion_view_rows(struct pd_ui* ui, struct pd_canvas* c, int ix, int* yp, int iw,
                                const struct pd_host_info* host, const struct pd_settings* st) {
    struct pd_layout_scopes* ls = host->layoutScopes;
    char name[80];
    ui->opensAuto = host->opensAuto >= 0 && host->opensAuto < PD_OPENS_AS ? host->opensAuto : PD_OPENS_SIDE_RIGHT;
    ui->opensSecond = host->opensSecond;
    if (!ls) {
        setting(ui, c, ix, yp, iw, SETTING_VIEW, "COMPANION VIEW", pd_companion_view_name(st->companionView));
        auto_layout_row(ui, c, ix, yp, iw, host, st);
        if (host->hasOpensAs) {
            int ry = *yp;
            setting(ui, c, ix, yp, iw, SETTING_OPENS_AS, "COMPANION OPENS AS",
                    scoped_name(PD_LAYOUT_OPENS, st->opensAs, ui->opensAuto, name, sizeof name));
            if (host->newWide >> (PD_NEW_OPENS_AS - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "COMPANION OPENS AS");
        }
    } else {
        if (!pd_layout_level_there(ls, ls->editing)) ls->editing = PD_LEVEL_GLOBAL;
        char level[40];
        int ry = *yp;
        setting(ui, c, ix, yp, iw, SETTING_LAYOUT_FOR, "LAYOUT FOR", pd_layout_level_name(ls, ls->editing, level, sizeof level));
        if (host->newWide >> (PD_NEW_LAYOUT_SCOPES - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "LAYOUT FOR");
        auto_layout_row(ui, c, ix, yp, iw, host, st);
        // OVERWORLD and BATTLE took COMPANION VIEW's place; a PC fan game still goes by it (FULL SCREEN's wide view).
        if (!host->hasOverworld || ls->profileId == PD_LPROFILE_FAN)
            scoped_rows(ui, c, ix, yp, iw, ls, PD_LAYOUT_VIEW, "COMPANION VIEW", SETTING_VIEW, SETTING_LAYOUT_FOLLOW, 0);
        if (host->hasOpensAs) {
            ry = *yp;
            scoped_rows(ui, c, ix, yp, iw, ls, PD_LAYOUT_OPENS, "COMPANION OPENS AS", SETTING_OPENS_AS,
                        SETTING_OPENS_FOLLOW, ui->opensAuto);
            if (host->newWide >> (PD_NEW_OPENS_AS - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "COMPANION OPENS AS");
        }
    }
    if (host->hasOpensAs) {
        int in = pd_ui_opens_in_use(ui);
        if (in == PD_OPENS_SIDE_RIGHT || in == PD_OPENS_SIDE_LEFT)
            setting(ui, c, ix, yp, iw, SETTING_PANEL_LOOK, "PANEL LOOK", st->panelGlass ? "GLASS" : "SOLID");
    }
    if (host->hasOverworld) {
        ui->owTwoScreens = host->owTwoScreens;
        int ry = *yp;
        if (ls)
            scoped_rows(ui, c, ix, yp, iw, ls, PD_LAYOUT_OVERWORLD, "OVERWORLD", SETTING_OVERWORLD, SETTING_OW_FOLLOW, 0);
        else
            setting(ui, c, ix, yp, iw, SETTING_OVERWORLD, "OVERWORLD",
                    scoped_name(PD_LAYOUT_OVERWORLD, st->overworld, 0, name, sizeof name));
        if (host->newWide >> (PD_NEW_OVERWORLD - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "OVERWORLD");
        int details = pd_ui_ow_shown(ui, PD_LAYOUT_OW_DETAILS), on = 0;
        for (int d = 0; d < PD_OW_DETAIL_COUNT; d++) on += details >> d & 1;
        char value[24];
        snprintf(value, sizeof value, "%d %s", on, pd_tr("ON"));
        setting(ui, c, ix, yp, iw, SETTING_OW_DETAILS, "DETAILS", value);
        ry = *yp;
        if (ls)
            scoped_rows(ui, c, ix, yp, iw, ls, PD_LAYOUT_BATTLE, "BATTLE", SETTING_BATTLE, SETTING_BT_FOLLOW, 0);
        else
            setting(ui, c, ix, yp, iw, SETTING_BATTLE, "BATTLE",
                    scoped_name(PD_LAYOUT_BATTLE, st->battle, 0, name, sizeof name));
        if (host->newWide >> (PD_NEW_BATTLE - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "BATTLE");
        int look = pd_layout_resolved(PD_LAYOUT_BATTLE, pd_ui_ow_shown(ui, PD_LAYOUT_BATTLE)); // AUTO's pick too
        if (look == PD_BT_WINGS) {
            int bd = pd_ui_ow_shown(ui, PD_LAYOUT_BT_DETAILS), bon = 0;
            for (int d = 0; d < PD_BT_DETAIL_COUNT; d++) bon += bd >> d & 1;
            snprintf(value, sizeof value, "%d %s", bon, pd_tr("ON"));
            setting(ui, c, ix, yp, iw, SETTING_BT_DETAILS, "BATTLE DETAILS", value);
        } else if (look == PD_BT_CARDS) {
            setting(ui, c, ix, yp, iw, SETTING_BT_CARDS, "CARD PLACES",
                    pd_bt_cards_moved(pd_ui_ow_shown(ui, PD_LAYOUT_BT_CARDS)) ? "MOVED" : "AS THEY START");
        }
    }
}

/* ZOOM under ASPECT (off ORIGINAL): the host's zoom step as a percent, its pick-list on a tap. The steps are kept in
 * UI for the pick-list. */
static void zoom_row(struct pd_ui* ui, struct pd_canvas* c, int x, int* y, int w, const struct pd_host_info* host,
                     const struct pd_settings* st) {
    ui->zoomCount = host->zoomCount < PD_ZOOM_MAX ? host->zoomCount : PD_ZOOM_MAX;
    ui->zoomLevel = host->zoomLevel >= 0 && host->zoomLevel < ui->zoomCount ? host->zoomLevel : 0;
    for (int i = 0; i < ui->zoomCount; i++) ui->zoomPercent[i] = host->zoomPercent[i];
    if (st->aspect == PD_ASPECT_ORIGINAL || ui->zoomCount < 2) return;
    char value[8];
    snprintf(value, sizeof value, "%d%%", ui->zoomPercent[ui->zoomLevel]);
    setting(ui, c, x, y, w, SETTING_ZOOM, "ZOOM", value);
}

static void group(struct pd_canvas* c, int x, int* y, const char* title) {
    title = pd_tr(title);
    *y += 3;
    // Gen 1's value colour is the rows' black: its titles are a black band (groupTitleFill).
    if (pd_cur->groupTitleFill != PD_NO_SHADOW) pd_fill(c, x - 4, *y + 1, pd_text_width(title) + 8, ROW_H - 2, pd_cur->groupTitleFill);
    pd_text(c, x, pd_text_y(*y, ROW_H), title, pd_cur->groupTitleText, pd_cur->groupTitleShadow);
    *y += ROW_H;
}

// A row that opens a page of its own: the app's chevron at its right end.
static void page_row(struct pd_ui* ui, struct pd_canvas* c, int x, int* y, int w, enum setting_row row, const char* label) {
    int ry = *y;
    setting(ui, c, x, y, w, row, label, NULL);
    pd_triangle(c, x + w - 8, ry + 5, 4, PD_RIGHT, PD_VALUE);
}

static const char* on_off(bool on) { return on ? "ON" : "OFF"; }

// CHEATS' rows: the label cut to its room, the value at the row's right end.
static void cheat_row(struct pd_ui* ui, struct pd_canvas* c, int x, int* y, int w, int id, const char* label,
                      const char* value, bool muted) {
    bool sel = ui->pressedId == id;
    if (sel) pd_fill(c, x - 4, *y, w + 8, ROW_H, PD_ROW_SELECTED);
    int ty = pd_text_y(*y, ROW_H), vw = value ? pd_text_width(value) : 0;
    uint32_t text = muted ? PD_MUTED : PD_LABEL, shadow = muted ? PD_MUTED_SHADOW : PD_LABEL_SHADOW;
    pd_text_fit(c, x, ty, w - vw - (value ? 10 : 0), label, text, shadow);
    if (value) pd_text(c, x + w - vw, ty, value, muted ? PD_MUTED : PD_VALUE, muted ? PD_MUTED_SHADOW : PD_VALUE_SHADOW);
    row_hit(ui, c, x, *y, w, id);
    *y += ROW_H;
}

// CHEATS (CompanionSettingsScreen's cheatRows): the master switch, BUILT IN where the game has them, the player's
// codes each ON / OFF (REMOVE while removing), then ADD FROM CLIPBOARD, IMPORT FILE and REMOVE / DONE (REMOVE ALL over
// DONE).
static void cheats_page(struct pd_ui* ui, struct pd_canvas* c, int ix, int* yp, int iw) {
    struct pd_cheats* ch = ui->cheats;
    const bool master = ui->settings->cheats;
    int y = *yp;
    cheat_row(ui, c, ix, &y, iw, HIT_SETTING + SETTING_CHEATS, "CHEATS", on_off(master), false);
    if (ch->builtInOffered) {
        group(c, ix, &y, "BUILT IN");
        for (int k = 0; k < PD_BUILTIN_KINDS; k++)
            if (ch->builtInOffered & (1u << k))
                cheat_row(ui, c, ix, &y, iw, HIT_SETTING + SETTING_CHEAT_BUILTIN + k, pd_builtin_name(k),
                          on_off(ch->builtIn & (1u << k)), !master);
        group(c, ix, &y, "YOUR CODES");
    }
    if (!ch->count) muted_row(c, ix, &y, iw, "NO CHEATS FOR THIS GAME", "");
    for (int i = 0; i < ch->count && i < 4000; i++)
        cheat_row(ui, c, ix, &y, iw, HIT_CHEAT_ROW + i, ch->list[i].name,
                  ui->cheatRemoving ? "REMOVE" : on_off(ch->list[i].enabled), !master && !ui->cheatRemoving);
    pd_fill(c, ix, y + 1, iw, 1, PD_DIVIDER);
    y += 4;
    page_row(ui, c, ix, &y, iw, SETTING_CHEAT_PASTE, "ADD FROM CLIPBOARD");
    page_row(ui, c, ix, &y, iw, SETTING_CHEAT_IMPORT, "IMPORT FILE");
    if (ch->count && ui->cheatRemoving) {
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_CHEAT_REMOVE_ALL, "REMOVE ALL", NULL);
        if (ui->newWide >> (PD_NEW_CHEATS_CLEAR - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "REMOVE ALL");
    }
    if (ch->count) setting(ui, c, ix, &y, iw, SETTING_CHEAT_REMOVE, ui->cheatRemoving ? "DONE" : "REMOVE", NULL);
    const char* note = ui->cheatNote && *ui->cheatNote ? ui->cheatNote
                     : ch->ds ? "Action Replay DS codes. Copy a code, then ADD FROM CLIPBOARD."
                              : "GameShark, Action Replay and CodeBreaker codes. Copy one, then ADD FROM CLIPBOARD.";
    y += 2;
    y += pd_text_wrap(c, ix, y, iw, 15, 3, note, PD_MUTED, PD_MUTED_SHADOW) * 15 + 4;
    *yp = y;
}

bool ui_cheats_act(struct pd_ui* ui, int id) {
    if (ui->overlay == PD_OVERLAY_CHEAT_FILES) {
        if (id >= HIT_OPTION && id < HIT_OPTION + ui->cheatFileCount) {
            ui->cheatImport = id - HIT_OPTION;
            ui->action = PD_ACTION_CHEAT_IMPORT;
            ui->overlay = PD_OVERLAY_NONE;
        } else if (id == HIT_NO || id == HIT_SCRIM) {
            ui->overlay = PD_OVERLAY_NONE;
        }
        return true;
    }
    if (ui->overlay == PD_OVERLAY_CHEATS_CLEAR) {
        if (id == HIT_YES) {
            ui->cheatRemoving = false;
            ui->action = PD_ACTION_CHEATS_CLEAR;
        }
        if (id == HIT_YES || id == HIT_NO || id == HIT_SCRIM) ui->overlay = PD_OVERLAY_NONE;
        return true;
    }
    struct pd_cheats* ch = ui->cheats;
    if (!ch || ui->overlay != PD_OVERLAY_NONE || ui->tab != PD_TAB_SETTINGS) return false;
    if (id == HIT_SETTING + SETTING_PAGE_CHEATS) {
        ui->settingsPage = PAGE_CHEATS;
        ui->settingsNavId = -1;
        ui->settingsScroll = 0;
        ui->focusId = -1;
        ui->cheatRemoving = false;
        ui->cheatNote = NULL;
        return true;
    }
    if (ui->settingsPage != PAGE_CHEATS) return false;
    if (id >= HIT_CHEAT_ROW && id < HIT_CHEAT_ROW + ch->count) {
        int i = id - HIT_CHEAT_ROW;
        if (ui->cheatRemoving) {
            pd_cheats_remove(ch, i);
            if (!ch->count) ui->cheatRemoving = false;
        } else {
            ch->list[i].enabled = !ch->list[i].enabled;
        }
        ui->action = PD_ACTION_CHEATS_CHANGED;
        return true;
    }
    if (id >= HIT_SETTING + SETTING_CHEAT_BUILTIN && id <= HIT_SETTING + SETTING_CHEAT_BUILTIN_END) {
        ch->builtIn ^= 1u << (id - HIT_SETTING - SETTING_CHEAT_BUILTIN);
        ui->action = PD_ACTION_CHEATS_CHANGED;
        return true;
    }
    if (id == HIT_SETTING + SETTING_CHEAT_PASTE) {
        ui->action = PD_ACTION_CHEAT_PASTE;
        return true;
    }
    if (id == HIT_SETTING + SETTING_CHEAT_IMPORT) {
        // The host lists the cheats folder (ui->cheatFiles) and opens the pick, or says why it can't.
        ui->cheatImport = -1;
        ui->action = PD_ACTION_CHEAT_IMPORT;
        return true;
    }
    if (id == HIT_SETTING + SETTING_CHEAT_REMOVE_ALL) {
        if (ui->cheatRemoving && ch->count) ui->overlay = PD_OVERLAY_CHEATS_CLEAR;
        return true;
    }
    if (id == HIT_SETTING + SETTING_CHEAT_REMOVE) {
        ui->cheatRemoving = !ui->cheatRemoving && ch->count > 0;
        return true;
    }
    return false;
}

// HOME TAB (CompanionSettingsScreen's homeTabRows): CARDS, each SHOWN / HIDDEN, then which tabs are its shortcuts, at
// most PD_HOME_MAX_SHORTCUTS, each tab this game has ON / OFF in the bar's order.
static void home_tab_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, int ix, int* yp, int iw) {
    static const char* const CARDS[3] = {"PARTY", "MAP", "TRAINER"};
    const struct pd_settings* st = ui->settings;
    int y = *yp, picks = PD_HOME_SHORTCUTS(st);
    group(c, ix, &y, "CARDS");
    for (int k = 0; k < 3; k++)
        cheat_row(ui, c, ix, &y, iw, HIT_SETTING + SETTING_HOME_CARD + k, CARDS[k], st->homeHidden >> k & 1 ? "HIDDEN" : "SHOWN", false);
    group(c, ix, &y, "SHORTCUTS");
    for (int i = 0; i < UI_BAR_CHOICES; i++) {
        enum pd_tab t = UI_BAR_CHOICE[i];
        if (t == PD_TAB_HOME || !ui_tab_available(ui, g, t)) continue;
        cheat_row(ui, c, ix, &y, iw, HIT_SETTING + SETTING_HOME_SHORTCUT + i, ui_tab_label(t), on_off(picks >> t & 1), false);
    }
    y += 2;
    y += pd_text_wrap(c, ix, y, iw, 15, 3, "Up to 6 shortcuts sit along HOME's bottom, in the tab bar's order.", PD_MUTED,
                      PD_MUTED_SHADOW) * 15 + 4;
    *yp = y;
}

bool ui_home_tab_act(struct pd_ui* ui, int id) {
    if (ui->overlay != PD_OVERLAY_NONE || ui->tab != PD_TAB_SETTINGS || !ui->settings) return false;
    struct pd_settings* st = ui->settings;
    if (id == HIT_SETTING + SETTING_PAGE_HOME_TAB) {
        ui->settingsPage = PAGE_HOME_TAB;
        ui->settingsNavId = -1;
        ui->settingsScroll = 0;
        ui->focusId = -1;
        return true;
    }
    if (ui->settingsPage != PAGE_HOME_TAB) return false;
    if (id >= HIT_SETTING + SETTING_HOME_CARD && id <= HIT_SETTING + SETTING_HOME_CARD_END) {
        st->homeHidden ^= 1 << (id - HIT_SETTING - SETTING_HOME_CARD);
        ui->action = PD_ACTION_SETTINGS_CHANGED;
        return true;
    }
    if (id >= HIT_SETTING + SETTING_HOME_SHORTCUT && id <= HIT_SETTING + SETTING_HOME_SHORTCUT_END) {
        int i = id - HIT_SETTING - SETTING_HOME_SHORTCUT;
        if (i >= UI_BAR_CHOICES || UI_BAR_CHOICE[i] == PD_TAB_HOME) return true;
        int picks = PD_HOME_SHORTCUTS(st), bit = 1 << UI_BAR_CHOICE[i], on = 0;
        for (int k = 0; k < UI_BAR_CHOICES; k++) on += picks >> UI_BAR_CHOICE[k] & 1;
        if (!(picks & bit) && on >= PD_HOME_MAX_SHORTCUTS) return true; // six already: one goes off first
        st->homeShortcuts = (picks ^ bit) | PD_HOME_SHORTCUTS_SET;
        ui->action = PD_ACTION_SETTINGS_CHANGED;
        return true;
    }
    return false;
}

// SECOND SCREEN (hosts with hasSecondScreen): ON / OFF, and while it serves the address to open on a phone, its QR
// code (dark modules on white, with the quiet zone round it) and the host's line (how many phones watch).
static void second_screen_rows(struct pd_ui* ui, struct pd_canvas* c, int ix, int* yp, int iw,
                               const struct pd_host_info* host, const struct pd_settings* st) {
    int y = *yp, ry = y, nav = ui->settingsNavCount;
    {
        setting(ui, c, ix, &y, iw, SETTING_SECOND_SCREEN, "SECOND SCREEN", on_off(st->secondScreen));
        if (host->newTags >> PD_NEW_SECOND_SCREEN & 1) ui_new_badge(c, ix, ry, "SECOND SCREEN");
    }
    if (!st->secondScreen) {
        *yp = y;
        return;
    }
    const char* url = host->secondScreenUrl;
    if (url && *url) {
        y += pd_text_wrap(c, ix, y + 2, iw, 15, 2, pd_tr("Open this on a phone or tablet on the same network:"),
                          PD_MUTED, PD_MUTED_SHADOW) * 15 + 4;
        // The address on one line where it fits, else broken after the port.
        if (pd_text_width(url) <= iw) {
            pd_text(c, ix, y, url, PD_VALUE, PD_VALUE_SHADOW);
            y += 15;
        } else {
            const char* cut = url;
            for (int slashes = 0; *cut && slashes < 3; cut++) slashes += *cut == '/';
            char head[64];
            snprintf(head, sizeof head, "%.*s", (int) (cut - url), url);
            pd_text_fit(c, ix, y, iw, head, PD_VALUE, PD_VALUE_SHADOW);
            pd_text_fit(c, ix, y + 15, iw, cut, PD_VALUE, PD_VALUE_SHADOW);
            y += 30;
        }
        int n = host->secondScreenQr ? host->secondScreenQrSize : 0;
        if (n > 0) {
            int quiet = 4, full = n + 2 * quiet, px = (iw * 3 / 5) / full;
            if (px > 5) px = 5;
            // Small enough that the row, the address, the code and the note fit the list together.
            int room = ui->settingsNavHeight - (y + 6 - ry) - 30 - ROW_H;
            if (room > 0 && full * px > room) px = room / full;
            if (px < 2) px = 2;
            int side = full * px, qx = ix + (iw - side) / 2, qy = y + 6;
            pd_fill(c, qx, qy, side, side, 0xFFFFFF);
            for (int my = 0; my < n; my++)
                for (int mx = 0; mx < n; mx++)
                    if (host->secondScreenQr[my * n + mx])
                        pd_fill(c, qx + (quiet + mx) * px, qy + (quiet + my) * px, px, px, 0x000000);
            y = qy + side + 6;
        }
    }
    if (host->secondScreenNote && *host->secondScreenNote) {
        pd_text_fit(c, ix, y + 2, iw, pd_tr(host->secondScreenNote), PD_MUTED, PD_MUTED_SHADOW);
        y += 19;
    }
    // The D-pad on SECOND SCREEN scrolls the address and the code into view with it.
    if (ui->settingsNavCount > nav) ui->settingsNav[nav].h = y - ry;
    *yp = y + 2;
}

// fullSettings (the Linux / Windows host): the app's companion SETTINGS, group by group in its order, the rows it has
// and this host's own in the group they fit; sub-pages for the set-once ones.
static void full_rows(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                      const struct pd_host_info* host, int ix, int* yp, int iw) {
    struct pd_settings* st = ui->settings;
    char buf[40];
    int y = *yp;
    static const char* const BUTTONS[PD_BUTTONS] = {"X", "Y", "L2", "R2", "NONE"};
    static const char* const ORIENT[PD_ORIENTATIONS] = {"LANDSCAPE", "PORTRAIT", "LANDSCAPE FLIPPED", "PORTRAIT FLIPPED"};
    switch (ui->settingsPage) {
    case PAGE_SPEED:
        if (host->hasSceneSpeeds) {
            group(c, ix, &y, "SCENE SPEEDS");
            for (int k = 0; k < PD_SCENE_COUNT; k++) {
                if (host->sceneKnown[k]) setting(ui, c, ix, &y, iw, SETTING_SCENE + k, SCENE_NAMES[k], PD_SCENE_SPEEDS[st->sceneSpeed[k]]);
                else na_row(c, ix, &y, iw, SCENE_NAMES[k], WHY_SCENE);
            }
            group(c, ix, &y, "FAST-FORWARD");
        }
        if (host->hasFfMode) setting(ui, c, ix, &y, iw, SETTING_FF_MODE, "FF MODE", st->ffNormal ? "NORMAL" : "SMART");
        if (host->hasFfMusic) {
            ui->steadyOffered = host->hasSteady;
            setting(ui, c, ix, &y, iw, SETTING_FF_MUSIC, "FF MUSIC",
                    !st->ffAudio ? "OFF" : st->ffSteady && host->hasSteady ? "STEADY" : "SPED-UP");
        }
        if (host->hasSlow) { // the SLOW HOLD / SLOW TOGGLE hotkeys' pace, and TURBO A / B's
            group(c, ix, &y, "SLOW AND TURBO");
            int ry = y;
            pd_speed_label(buf, sizeof(buf), st->slowSpeed > 0 ? st->slowSpeed : 50);
            setting(ui, c, ix, &y, iw, SETTING_SLOW_SPEED, "SLOW SPEED", buf);
            if (host->newTags & (1u << PD_NEW_SLOW_MOTION)) ui_new_badge(c, ix, ry, "SLOW SPEED");
            snprintf(buf, sizeof(buf), "%d A SECOND", st->turboRate > 0 ? st->turboRate : 15);
            setting(ui, c, ix, &y, iw, SETTING_TURBO_RATE, "TURBO RATE", buf);
        }
        *yp = y;
        return;
    case PAGE_DISPLAY:
        if (!host->hideScreenMode) setting(ui, c, ix, &y, iw, SETTING_SCREEN, "SCREEN", pd_screen_mode_name(st->screenMode));
        if (host->hasShaders) {
            int sy = y;
            setting(ui, c, ix, &y, iw, SETTING_SHADER, "SHADER", pd_shader_names[st->shader]);
            if (host->newTags & (1u << PD_NEW_SHADER_PRESET)) ui_new_badge(c, ix, sy, "SHADER");
            if (st->shader == PD_SHADER_PRESET && host->presetName)
                setting(ui, c, ix, &y, iw, SETTING_PRESET, "PRESET", *host->presetName ? host->presetName : "PICK ONE");
            setting(ui, c, ix, &y, iw, SETTING_COLORS, "COLORS", pd_colors_names[st->colors]);
        }
        if (host->hasDisplayFilter) {
            setting(ui, c, ix, &y, iw, SETTING_FILTER, "FILTER", pd_filter_names[st->filter]);
            if (st->filter == PD_FILTER_LCD || st->filter == PD_FILTER_LCD_PAPER)
                setting(ui, c, ix, &y, iw, SETTING_GRID, "GRID", pd_grid_names[st->grid]);
            int uy = y;
            setting(ui, c, ix, &y, iw, SETTING_UNLIT, "UNLIT SCREEN", st->unlitScreen ? "ON" : "OFF");
            if (host->newWide >> (PD_NEW_UNLIT_SCREEN - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, uy, "UNLIT SCREEN");
        }
        if (host->hasGameLook) {
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_GAME_LOOK, "LOOK", host->gameLook ? "THIS GAME" : "USUAL");
            if (host->newTags & (1u << PD_NEW_GAME_LOOK)) ui_new_badge(c, ix, ry, "LOOK");
        }
        if (host->hasShaders) setting(ui, c, ix, &y, iw, SETTING_DIM, "DIM COMPANION", on_off(st->dimCompanion));
        if (host->hasFullscreen) setting(ui, c, ix, &y, iw, SETTING_FULLSCREEN, "FULLSCREEN", on_off(st->fullscreen == 1));
        if (host->hasOrientation)
            setting(ui, c, ix, &y, iw, SETTING_ORIENTATION, "ORIENTATION",
                    ORIENT[st->orientation >= 0 && st->orientation < PD_ORIENTATIONS ? st->orientation : 0]);
        if (host->hasGameTouch)
            setting(ui, c, ix, &y, iw, SETTING_GAME_TOUCH, "GAME TOUCH",
                    st->gameTouch == PD_GAME_TOUCH_OFF ? "OFF" : "DS SCREEN ONLY");
        *yp = y;
        return;
    case PAGE_BUTTONS:
        setting(ui, c, ix, &y, iw, SETTING_BUTTON_LAYOUT, "BUTTON LAYOUT", st->buttonLayout == PD_LAYOUT_XBOX ? "XBOX" : "NINTENDO");
        *yp = y;
        return;
    case PAGE_HOTKEYS:
        setting(ui, c, ix, &y, iw, SETTING_QUICK_BTN, "QUICK MENU", BUTTONS[st->quickBtn]);
        setting(ui, c, ix, &y, iw, SETTING_COMPANION_BTN, "COMPANION", BUTTONS[st->companionBtn]);
        if (host->hasHud) setting(ui, c, ix, &y, iw, SETTING_HUD_BTN, "HUD CURSOR", BUTTONS[st->hudBtn]);
        *yp = y;
        return;
    case PAGE_QUICK:
        setting(ui, c, ix, &y, iw, SETTING_QUICK_MENU, "STYLE", st->quickGrid ? "GRID" : "RING");
        if (host->hasQuickWheel) { // OPEN, and which tiles show
            bool fresh = host->newTags >> PD_NEW_QUICK_WHEEL & 1;
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_QUICK_OPEN, "OPEN", st->quickHold ? "HOLD" : "PRESS");
            if (fresh) ui_new_badge(c, ix, ry, "OPEN");
            ry = y;
            page_row(ui, c, ix, &y, iw, SETTING_PAGE_QUICK_ACTIONS, "ACTIONS");
            if (fresh) ui_new_badge(c, ix, ry, "ACTIONS");
            y += 2;
            y += pd_text_wrap(c, ix, y, iw, 15, 3,
                              pd_tr(st->quickHold ? "Hold the button, point the stick and let go to use a tile. Let go with the stick in the middle to close it."
                                                  : "Press the button to open the menu, and again to close it."),
                              PD_MUTED, PD_MUTED_SHADOW) * 15 + 4;
        }
        *yp = y;
        return;
    case PAGE_QUICK_ACTIONS: // each tile this host has, ON / OFF, in the ring's order
        for (int k = 0; k < PD_QUICK_ACTIONS; k++) {
            int a = PD_QUICK_ORDER[k];
            if (!(host->quickOffered >> a & 1)) continue;
            int ry = y;
            cheat_row(ui, c, ix, &y, iw, HIT_SETTING + SETTING_QUICK_ACTION + a, pd_tr(PD_QUICK_NAMES[a]),
                      pd_tr(on_off(pd_quick_shown(st->quickHidden, a))), false);
            if (a == PD_QUICK_MUTE && host->newTags >> PD_NEW_MUTE_BUTTON & 1) ui_new_badge(c, ix, ry, PD_QUICK_NAMES[a]);
            if ((a == PD_QUICK_FLASH || a == PD_QUICK_ROD) && host->newWide >> (PD_NEW_QUICK_FLASH_ROD - PD_NEW_FIRST_WIDE) & 1)
                ui_new_badge(c, ix, ry, PD_QUICK_NAMES[a]);
            if (a == PD_QUICK_HEAL && host->newWide >> (PD_NEW_HEAL - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, PD_QUICK_NAMES[a]);
        }
        y += 2;
        y += pd_text_wrap(c, ix, y, iw, 15, 3, pd_tr("A tile shows only in games where it works."), PD_MUTED, PD_MUTED_SHADOW) * 15 + 4;
        *yp = y;
        return;
    case PAGE_CHEATS:
        if (ui->cheats) cheats_page(ui, c, ix, &y, iw);
        *yp = y;
        return;
    case PAGE_HOME_TAB:
        home_tab_page(ui, c, g, ix, &y, iw);
        *yp = y;
        return;
    case PAGE_POWER: // a group a profile, its four rows stepping in place
        for (int p = 0; p < PD_PROFILES; p++) {
            group(c, ix, &y, pd_power_profile_name(p));
            for (int f = 0; f < PD_POWER_FIELDS; f++) {
                pd_power_value_label(&st->power[p], f, buf, sizeof(buf));
                setting(ui, c, ix, &y, iw, SETTING_POWER_VALUE + p * PD_POWER_FIELDS + f, pd_power_field_name(f), buf);
            }
        }
        *yp = y;
        return;
    default:
        break;
    }
    if (s->valid) {
        const char* place = pd_mapsec_name(g, s->mapsec);
        ui_row(c, ix, y, iw, "PLACE", *place ? place : "-", false);
        y += ROW_H;
        pd_ui_format_money(s->money, buf, sizeof(buf));
        ui_row(c, ix, y, iw, "MONEY", buf, false);
        y += ROW_H;
    }
    for (int i = 0; i < host->count && i < PD_UI_HOST_LINES; i++) {
        ui_row(c, ix, y, iw, host->labels[i], host->values[i], false);
        y += ROW_H;
    }
    pd_fill(c, ix, y + 1, iw, 1, PD_DIVIDER);
    y += 4;

    // MAKEOVER: fresh looks for the game, at the top as in the app; only in a game one of them works in.
    if (host->hasDayNight || host->hasFollower || host->hasTextLook || host->hasPlayerLook) {
        group(c, ix, &y, "MAKEOVER");
        makeover_rows(ui, c, ix, &y, iw, host);
        if (!host->hasDayNight) {
        } else if (host->dayNightFits) setting(ui, c, ix, &y, iw, SETTING_DAY_NIGHT, "DAY AND NIGHT", on_off(st->dayNight));
        else na_row(c, ix, &y, iw, "DAY AND NIGHT", WHY_DAY_NIGHT);
    }

    group(c, ix, &y, "FF / SPEED");
    setting(ui, c, ix, &y, iw, SETTING_FF_TOGGLE, "FF", on_off(host->ffOn));
    if (st->ffSpeed) pd_speed_label(buf, sizeof(buf), st->ffSpeed);
    else snprintf(buf, sizeof(buf), "MAX");
    setting(ui, c, ix, &y, iw, SETTING_FF, "FF SPEED", buf);
    if (host->hasGameSpeed) setting(ui, c, ix, &y, iw, SETTING_GAME_SPEED, "GAME SPEED", PD_GAME_SPEEDS[st->gameSpeed]);
    if (host->hasRewind) setting(ui, c, ix, &y, iw, SETTING_REWIND, "REWIND", on_off(st->rewind));
    if (host->hasFfMode || host->hasFfMusic || host->hasSceneSpeeds) page_row(ui, c, ix, &y, iw, SETTING_PAGE_SPEED, "SPEED OPTIONS");

    if (host->hasSound) {
        group(c, ix, &y, "SOUND");
        snprintf(buf, sizeof(buf), "%d%%", st->gameVolume);
        setting(ui, c, ix, &y, iw, SETTING_VOLUME, "GAME VOLUME", buf);
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_MUTE, "MUTE GAME", on_off(st->gameMuted));
        if (host->newTags >> PD_NEW_MUTE_BUTTON & 1) ui_new_badge(c, ix, ry, "MUTE GAME");
        if (host->hasClickSound) {
            int cy = y;
            setting(ui, c, ix, &y, iw, SETTING_CLICK_SOUND, "CLICK SOUND", on_off(st->clickSound));
            if (host->newWide >> (PD_NEW_CLICK_SOUND - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, cy, "CLICK SOUND");
        }
    }

    group(c, ix, &y, "GAMEPLAY");
    if (host->wildSupported) setting(ui, c, ix, &y, iw, SETTING_WILD, "WILD ENCOUNTERS", on_off(!st->wildOff));
    else na_row(c, ix, &y, iw, "WILD ENCOUNTERS", WHY_WILD);
    if (host->fieldSupported) {
        if (host->hasAutoRun) setting(ui, c, ix, &y, iw, SETTING_AUTO_RUN, "AUTO-RUN", on_off(st->autoRun));
        setting(ui, c, ix, &y, iw, SETTING_RUN_INDOORS, "RUN INDOORS", on_off(st->runIndoors));
    } else {
        if (host->hasAutoRun) na_row(c, ix, &y, iw, "AUTO-RUN", WHY_FIELD);
        na_row(c, ix, &y, iw, "RUN INDOORS", WHY_FIELD);
    }
    if (host->hasRomTweaks) {
        if (host->instantTextFits) setting(ui, c, ix, &y, iw, SETTING_INSTANT_TEXT, "INSTANT TEXT", on_off(st->instantText));
        else na_row(c, ix, &y, iw, "INSTANT TEXT", WHY_TEXT);
        if (host->reusableTmsBuiltIn) muted_row(c, ix, &y, iw, "REUSABLE TMS", "ON");
        else if (host->reusableTmsFits) setting(ui, c, ix, &y, iw, SETTING_REUSABLE_TMS, "REUSABLE TMS", on_off(st->reusableTms));
        else na_row(c, ix, &y, iw, "REUSABLE TMS", WHY_TMS);
    }
    if (host->hasSkipAnims) {
        int ry = y;
        if (host->skipAnimsFits)
            setting(ui, c, ix, &y, iw, SETTING_SKIP_ANIMS, "SKIP ANIMATIONS", on_off(st->skipBattleAnims));
        else na_row(c, ix, &y, iw, "SKIP ANIMATIONS", WHY_SKIP_ANIMS);
        if (host->newTags & (1u << PD_NEW_SKIP_ANIMS)) ui_new_badge(c, ix, ry, "SKIP ANIMATIONS");
    }
    if (host->hasTradeEvos) {
        if (host->tradeEvoFits) setting(ui, c, ix, &y, iw, SETTING_TRADE_EVOS, "TRADE EVOS", on_off(st->tradeEvolutions));
        else na_row(c, ix, &y, iw, "TRADE EVOS", WHY_TRADE_EVOS);
    }
    if (host->hasQuickHatch) {
        int ry = y;
        if (host->quickHatchFits) setting(ui, c, ix, &y, iw, SETTING_QUICK_HATCH, "QUICK HATCH", on_off(st->quickHatch));
        else na_row(c, ix, &y, iw, "QUICK HATCH", WHY_QUICK_HATCH);
        if (host->newTags & (1u << PD_NEW_QUICK_HATCH)) ui_new_badge(c, ix, ry, "QUICK HATCH");
    }
    if (ui->levelUp && host->levelUpFits) { // only in a game whose records it knows
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_LEVEL_UP, "LEVEL UP ALL", "");
        if (host->newTags & (1u << PD_NEW_LEVEL_UP)) ui_new_badge(c, ix, ry, "LEVEL UP ALL");
    }
    if (host->hasWildPin) {
        int ry = y;
        if (host->wildPinFits) setting(ui, c, ix, &y, iw, SETTING_WILD_PIN, "WILD PIN", on_off(!st->wildPinOff));
        else na_row(c, ix, &y, iw, "WILD PIN", WHY_WILD_PIN);
        if (host->newTags & (1u << PD_NEW_WILD_PIN)) ui_new_badge(c, ix, ry, "WILD PIN");
    }
    if (host->hasUncaughtAlert) { // a line when a wild one the Pokedex hasn't caught shows up (pd_uncaught.h)
        int ry = y;
        if (host->uncaughtAlertFits)
            setting(ui, c, ix, &y, iw, SETTING_UNCAUGHT_ALERT, "UNCAUGHT ALERT", on_off(st->uncaughtAlert));
        else muted_row(c, ix, &y, iw, "UNCAUGHT ALERT", "N/A");
        if (host->newWide >> (PD_NEW_UNCAUGHT_ALERT - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "UNCAUGHT ALERT");
    }
    if (host->hasShinyOdds) {
        if (host->shinyOddsFits) setting(ui, c, ix, &y, iw, SETTING_SHINY_ODDS, "SHINY ODDS", PD_SHINY_LABELS[st->shinyOdds]);
        else na_row(c, ix, &y, iw, "SHINY ODDS", WHY_SHINY);
    }
    if (ui->nuzlocke) {
        if (ui_nuzlocke_supported(ui)) setting(ui, c, ix, &y, iw, SETTING_NUZLOCKE, "NUZLOCKE", on_off(ui_nuzlocke_on(ui)));
        else na_row(c, ix, &y, iw, "NUZLOCKE", WHY_NUZLOCKE);
    }
    if (host->hasSafetyNet) { // a state kept by itself before a boss, a legendary or a shiny (STATES lists them)
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_SAFETY_NET, "SAFETY NET",
                on_off(pd_settings_safety_net(st->safetyNet, host->safetyNetNuzlocke)));
        if (host->newTags & (1ull << PD_NEW_SAFETY_NET)) ui_new_badge(c, ix, ry, "SAFETY NET");
    }
    if (host->hasAutosave) { // a state after each big moment, offered at the start when the save is behind it
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_AUTOSAVE, "AUTOSAVE", on_off(st->autosave));
        if (host->newTags & (1ull << PD_NEW_AUTOSAVE)) ui_new_badge(c, ix, ry, "AUTOSAVE");
    }
    setting(ui, c, ix, &y, iw, SETTING_LEVEL_CAP, "LEVEL CAP", on_off(st->levelCap));
    if (host->hasCheats && ui->cheats) {
        // OFF, or how many of this game's cheats are on (BUILT IN too); its page on a tap.
        int on = pd_cheats_enabled_count(ui->cheats);
        for (int k = 0; k < PD_BUILTIN_KINDS; k++) on += (ui->cheats->builtIn & ui->cheats->builtInOffered) >> k & 1;
        if (st->cheats) snprintf(buf, sizeof(buf), "%d ON", on);
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_PAGE_CHEATS, "CHEATS", st->cheats ? buf : "OFF");
        pd_triangle(c, ix + iw - 8, ry + 5, 4, PD_RIGHT, PD_VALUE);
        if (host->newTags & (1u << PD_NEW_CHEATS)) ui_new_badge(c, ix, ry, "CHEATS");
    } else if (host->hasCheats) {
        setting(ui, c, ix, &y, iw, SETTING_CHEATS, "CHEATS", on_off(st->cheats));
    }

    group(c, ix, &y, "SCREEN");
    ui->pixelOff = host->expandGame && st->aspect != PD_ASPECT_ORIGINAL;
    if (host->hasExpand) {
        if (host->expandGame) {
            aspect_rows(ui, c, ix, &y, iw, host, st);
            zoom_row(ui, c, ix, &y, iw, host, st);
            if (st->aspect == PD_ASPECT_ZOOM_OUT)
                setting(ui, c, ix, &y, iw, SETTING_AUTO_ZOOM, "AUTO ZOOM IN", on_off(st->autoZoom));
            if (st->aspect != PD_ASPECT_ORIGINAL && host->hasSideMenu) { // the START menu at the screen's edge
                int ry = y;
                setting(ui, c, ix, &y, iw, SETTING_SIDE_MENU, "MENU ON THE SIDE", on_off(st->sideMenu));
                if (host->newWide >> (PD_NEW_SIDE_MENU - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "MENU ON THE SIDE");
            }
            if (host->hasLookAround && st->aspect != PD_ASPECT_ORIGINAL)
                setting(ui, c, ix, &y, iw, SETTING_LOOK_AROUND, "LOOK AROUND", on_off(st->lookAround));
        } else {
            na_row(c, ix, &y, iw, "ASPECT", WHY_ASPECT);
        }
    }
    if (host->hasHud) setting(ui, c, ix, &y, iw, SETTING_HUD, "HUD", on_off(st->hud));
    if (host->hasBattleButtons) {
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_BUTTONS, "BATTLE BUTTONS", on_off(!st->battleButtonsOff));
        if (host->newTags & (1u << PD_NEW_BATTLE_BUTTONS)) ui_new_badge(c, ix, ry, "BATTLE BUTTONS");
    }
    page_row(ui, c, ix, &y, iw, SETTING_PAGE_DISPLAY, "DISPLAY OPTIONS");
    if (host->hasCompanionView) companion_view_rows(ui, c, ix, &y, iw, host, st);
    const char* themeName = st->theme == PD_THEME_FOLLOWS_LOOK || !pd_theme_find(st->theme) ? "THE LOOK'S" : pd_theme_find(st->theme)->label;
    if (host->hasView) {
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_APP_VIEW, "VIEW", st->viewModern ? "MODERN" : "RETRO");
        if (host->newTags & (1u << PD_NEW_VIEW)) ui_new_badge(c, ix, ry, "VIEW");
    }
    if (host->hasMyLook) {
        // MY LOOK's pictures are added in the game list's SETTINGS; here, which of them shows.
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_SIDE_BARS, "SIDE BARS", pd_side_bars_name(st->sideBars));
        if (host->newTags & (1u << PD_NEW_MY_LOOK)) ui_new_badge(c, ix, ry, "SIDE BARS");
        if (host->lookPictures & (1u << PD_LOOK_SLOT_APP | 1u << PD_LOOK_SLOT_COMPANION))
            setting(ui, c, ix, &y, iw, SETTING_COMPANION_BG, "COMPANION BACKGROUND", pd_look_bg_name(st->companionBackground));
    }
    setting(ui, c, ix, &y, iw, SETTING_THEME, "THEME", themeName);
    setting(ui, c, ix, &y, iw, SETTING_DARK, "DARK MODE", st->darkAuto ? "AUTO" : on_off(st->darkMode));
    if (host->hasPerf) setting(ui, c, ix, &y, iw, SETTING_PERF, "FPS / CPU", on_off(st->showPerf));

    group(c, ix, &y, "COMPANION");
    setting(ui, c, ix, &y, iw, SETTING_BATTLE_INFO, "BATTLE INFO", on_off(st->battleInfo));
    setting(ui, c, ix, &y, iw, SETTING_HINTS, "BATTLE HINTS", on_off(!st->hideHints));
    setting(ui, c, ix, &y, iw, SETTING_BATTLE_VIEW, "BATTLE VIEW", st->battleViewInfo ? "INFO" : "BUTTONS");
    setting(ui, c, ix, &y, iw, SETTING_ONE_TAP, "ONE-TAP MOVES", on_off(st->oneTapMoves));
    {
        int by = y;
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_STYLE, "BATTLE STYLE", st->battleStyle == PD_BATTLE_STYLE_GEN5 ? "GEN 5" : "GEN 4");
        if (host->newWide >> (PD_NEW_BATTLE_STYLE - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, by, "BATTLE STYLE");
    }
    setting(ui, c, ix, &y, iw, SETTING_FOE_IVS, "FOE IVS", on_off(st->foeIvs));
    setting(ui, c, ix, &y, iw, SETTING_BATTLE_FOCUS, "BATTLE FOCUS", on_off(st->battleFocus));
    if (pd_spoil) {
        int ry = y;
        setting(ui, c, ix, &y, iw, SETTING_SPOILERS, "SPOILERS", pd_spoil_hiding() ? "HIDE" : "SHOW");
        if (host->newTags & (1u << PD_NEW_SPOILERS)) ui_new_badge(c, ix, ry, "SPOILERS");
    }
    snprintf(buf, sizeof(buf), pd_tr("%d TABS"), ui_bar_count(ui));
    setting(ui, c, ix, &y, iw, SETTING_TAB_BAR, "TAB BAR", buf);
    {
        int ry = y, hidden = st->homeHidden, shown = 0;
        for (int k = 0; k < 3; k++) shown += !(hidden >> k & 1);
        snprintf(buf, sizeof(buf), "%d %s", shown, pd_tr("CARDS"));
        setting(ui, c, ix, &y, iw, SETTING_PAGE_HOME_TAB, "HOME TAB", buf);
        if (host->newTags & (1u << PD_NEW_HOME)) ui_new_badge(c, ix, ry, "HOME TAB");
    }
    if (host->hasSecondScreen) second_screen_rows(ui, c, ix, &y, iw, host, st);

    if (host->hasButtonLayout || host->hasButtonRows || host->hasQuickMenu || host->hasRumble) {
        group(c, ix, &y, "CONTROLS");
        if (host->hasButtonLayout) page_row(ui, c, ix, &y, iw, SETTING_PAGE_BUTTONS, "GAME BUTTONS");
        if (host->hasButtonRows) page_row(ui, c, ix, &y, iw, SETTING_PAGE_HOTKEYS, "HOTKEYS");
        if (host->hasQuickMenu) {
            int ry = y;
            page_row(ui, c, ix, &y, iw, SETTING_PAGE_QUICK, "QUICK MENU");
            if (host->hasQuickWheel && host->newTags >> PD_NEW_QUICK_WHEEL & 1) ui_new_badge(c, ix, ry, "QUICK MENU");
        }
        if (host->hasRumble) setting(ui, c, ix, &y, iw, SETTING_RUMBLE, "RUMBLE", on_off(st->rumble));
    }
    if (host->hasUpdateCheck || host->hasResume || host->hasPerGame || host->hasPower || host->hasLanguage || host->hasTips) {
        group(c, ix, &y, "APP");
        if (host->hasTips) {
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_TIPS, "TIPS", on_off(st->tips));
            if (host->newTags & (1u << PD_NEW_TIPS)) ui_new_badge(c, ix, ry, "TIPS");
        }
        if (host->hasPower) { // POWER PROFILE, and its profiles' values on EDIT PROFILES
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_POWER, "POWER PROFILE",
                    pd_power_setting_label(st->powerProfile, host->powerActive));
            if (host->newTags & (1ull << PD_NEW_POWER_PROFILES)) ui_new_badge(c, ix, ry, "POWER PROFILE");
            page_row(ui, c, ix, &y, iw, SETTING_PAGE_POWER, "EDIT PROFILES");
        }
        if (host->hasPerGame)
            setting(ui, c, ix, &y, iw, SETTING_PER_GAME, "THIS GAME ONLY", on_off(host->perGame));
        if (host->hasResume) {
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_RESUME, "RESUME GAMES",
                    !st->resumeGames ? "OFF" : st->resumeInstant ? "INSTANT" : "ASK");
            if ((host->newTags & (1u << PD_NEW_SWITCH_GAME)) || (host->newWide >> (PD_NEW_RESUME_3DS - PD_NEW_FIRST_WIDE) & 1))
                ui_new_badge(c, ix, ry, "RESUME GAMES");
        }
        if (host->hasRecap) {
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_RECAP, "RECAP ON START", on_off(st->recapOnStart));
            if (host->newTags & (1u << PD_NEW_RECAP)) ui_new_badge(c, ix, ry, "RECAP ON START");
        }
        if (host->hasUpdateCheck)
            setting(ui, c, ix, &y, iw, SETTING_UPDATES, "CHECK FOR UPDATES", on_off(st->updateCheck));
        // The app's APP group: LANGUAGE last. Its value is the language's own name (AUTO says which it picked).
        if (host->hasLanguage) {
            char lang[40];
            int ry = y;
            setting(ui, c, ix, &y, iw, SETTING_LANGUAGE, "LANGUAGE", pd_lang_label(st->language, lang, sizeof lang));
            if (host->newTags & (1u << PD_NEW_LANGUAGE)) ui_new_badge(c, ix, ry, "LANGUAGE");
        }
    }

    // CLOSE GAME / RESTART GAME are pinned under the list (game_buttons), not its last line.
    *yp = y;
}

// The pinned foot's height: a line, then CLOSE GAME / RESTART GAME, always in view under the scrolling list.
#define GAME_BUTTONS_H 31

// CLOSE GAME / RESTART GAME in the foot [ui_settings_tab] keeps under the list, so they never need a scroll to find.
static void game_buttons(struct pd_ui* ui, struct pd_canvas* c, int ix, int iw, int top) {
    pd_fill(c, ix, top + 2, iw, 1, PD_DIVIDER);
    int bw = (iw - 6) / 2, by = top + 7;
    ui_button(ui, c, ix, by, bw, 22, "CLOSE GAME", HIT_SETTING + SETTING_LEAVE);
    ui_button(ui, c, ix + bw + 6, by, bw, 22, "RESTART GAME", HIT_SETTING + SETTING_RESTART);
}

void ui_settings_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                     const struct pd_host_info* host) {
    ui->settingsNavCount = 0;
    ui->layoutHost = host ? host->layouts : NULL;
    ui->layoutHostCount = host ? host->layoutCount : 0;
    ui->layoutScopes = host ? host->layoutScopes : NULL;
    ui->opensHost = host ? host->opensLayouts : NULL;
    ui->opensHostCount = host ? host->opensLayoutCount : 0;
    ui->owHost = host ? host->owLayouts : NULL;
    ui->owHostCount = host ? host->owLayoutCount : 0;
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, CONTENT_Y, w, TITLE_H, PD_TITLE_FILL);
    int ty = pd_text_y(CONTENT_Y, TITLE_H);
    static const char* const PAGE_TITLES[] = {"SETTINGS", "SPEED OPTIONS", "DISPLAY OPTIONS", "GAME BUTTONS", "HOTKEYS",
                                              "QUICK MENU", "CHEATS", "HOME TAB", "EDIT PROFILES", "ACTIONS"};
    const bool full = host && host->fullSettings;
    if (!full || !host->androidMenus || ui->settingsPage < 0 || ui->settingsPage > PAGE_LAST ||
        (ui->settingsPage == PAGE_CHEATS && !ui->cheats)) ui->settingsPage = PAGE_HOME;
    const char* pageTitle = ui->optionSource ? ui->optionSource->title : PAGE_TITLES[ui->settingsPage];
    pd_text(c, x + f + 6, ty, pd_tr(pageTitle), PD_TITLE_TEXT, PD_TITLE_SHADOW);
    int right = x + w - f - 6;
    // The TRAINER CARD opens from here (the list below is full): a grey chip at
    // the title window's right, white while pressed, like the tab bar's.
    if (ui->settingsPage != PAGE_HOME) {
        // A sub-page: its title alone (BACK returns to SETTINGS).
    } else if (host && host->batteryPct >= 0 && host->fullSettings) {
        char pct[16];
        snprintf(pct, sizeof(pct), "%d%%", host->batteryPct);
        right -= pd_text_width(pct);
        pd_text(c, right, ty, pct, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        right -= 26;
        pd_fill(c, right + 2, ty + 6, 18, 8, PD_TITLE_TEXT);
        pd_fill(c, right + 3, ty + 7, 16, 6, PD_TITLE_FILL);
        pd_fill(c, right + 4, ty + 8, 14 * host->batteryPct / 100, 4, PD_TITLE_TEXT);
        pd_fill(c, right + 20, ty + 8, 2, 4, PD_TITLE_TEXT);
        right -= 2;
    } else if (g->cfg && g->cfg->cardStyle && g->rom) {
        const char* label = "TRAINER CARD";
        int bw = pd_text_width(label) + 12, bh = TITLE_H - 6;
        int bx = x + w - f - 2 - bw, by = CONTENT_Y + 3;
        pd_title_box(c, bx, by, bw, bh, ui->pressedId == HIT_OPEN_CARD ? PD_TITLE_FILL : PD_LIST_FILL);
        pd_text(c, bx + 6, pd_text_y(by, bh), label, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        ui_add_hit(ui, bx, by, bw, bh, HIT_OPEN_CARD);
        settings_nav_row(ui, HIT_OPEN_CARD, 0);
        if (ui->shoulderTabs && ui->overlay == PD_OVERLAY_NONE && ui->settingsNavId == HIT_OPEN_CARD)
            settings_outline(c, bx, by, bw, bh);
        right = bx - 8;
    }
    if (g->title && ui->settingsPage == PAGE_HOME) {
        int tx = x + f + 6 + pd_text_width(pd_tr("SETTINGS")) + 12;
        int tw = pd_text_width(g->title);
        if (tw > right - tx) tw = right - tx;
        pd_text_fit(c, right - tw, ty, tw, g->title, PD_TITLE_TEXT, PD_TITLE_SHADOW);
    }

    int lh = c->h - LIST_Y - MARGIN;
    int lf = pd_list_box(c, x, LIST_Y, w, lh);
    // The bar takes its column off the rows while there's more than fits.
    const int infoCount = ui->optionSource ? ui->optionSource->infoCount : 0;
    const int separator = infoCount ? 4 : 0;
    const int totalOptions = ui->optionSource ? ui->optionSource->count * ROW_H + separator : lastTotal;
    // SETTINGS' own page (not a sub-page or a pick-list): CLOSE GAME / RESTART GAME pinned in a foot under the rows.
    const bool pinned = full && !ui->optionSource && (!host->androidMenus || ui->settingsPage == PAGE_HOME);
    bool hasBar = totalOptions > lh - 2 * lf - (pinned ? GAME_BUTTONS_H : 0);
    int ix = x + lf + 4, iw = w - 2 * (lf + 4) - (hasBar ? SCROLL_BAR_W + 2 : 0);
    // The rows scroll where they don't all fit (a drag, or the D-pad past the last one shown).
    listTop = LIST_Y + lf;
    listBottom = LIST_Y + lh - lf;
    if (pinned) listBottom -= GAME_BUTTONS_H;
    ui->settingsNavHeight = listBottom - listTop;
    ui_add_scroll_hit(ui, x, listTop, w, listBottom - listTop, HIT_SETTINGS_LIST);
    if (ui->optionSource) {
        const int n = ui->optionSource->count, view = listBottom - listTop;
        const int selected = ui->optionSelected;
        if (selected >= infoCount && selected < n)
            ui->settingsScroll = ui_settings_follow(ui->settingsScroll,
                selected == infoCount ? 0 : selected * ROW_H + separator, ROW_H, view);
        ui->settingsScroll = ui_clamp_scroll(ui->settingsScroll, totalOptions, view);
        pd_clip(c, x + lf, listTop, w - 2 * lf, view);
        if (separator) pd_fill(c, ix, listTop + infoCount * ROW_H - ui->settingsScroll + 1, iw, 1, PD_DIVIDER);
        for (int i = 0; i < n; i++) {
            const int ry = listTop + i * ROW_H + (i >= infoCount ? separator : 0) - ui->settingsScroll;
            if (ry + ROW_H <= listTop || ry >= listBottom) continue;
            const struct pd_option_row* row = &ui->optionSource->rows[i];
            ui_row(c, ix, ry, iw, row->label, row->value, false);
            if (i == selected) settings_outline(c, ix - 4, ry, iw + 8, ROW_H);
        }
        pd_unclip(c);
        if (hasBar)
            ui_scroll_rail(ui,c,x+w-lf-SCROLL_BAR_W-2,listTop+2,SCROLL_BAR_W,view-4,ui->settingsScroll,totalOptions,view);
        return;
    }
    pd_clip(c, x + lf, listTop, w - 2 * lf, listBottom - listTop);
    if (lastTotal >= 0) ui->settingsScroll = ui_clamp_scroll(ui->settingsScroll, lastTotal, listBottom - listTop);
    int y = listTop - ui->settingsScroll;
    char buf[40];
    if (full && host->androidMenus) {
        full_rows(ui, c, g, s, host, ix, &y, iw);
        goto done;
    }
    if (s->valid) {
        const char* place = pd_mapsec_name(g, s->mapsec);
        ui_row(c, ix, y, iw, "PLACE", *place ? place : "-", false);
        y += ROW_H;
        pd_ui_format_money(s->money, buf, sizeof(buf));
        ui_row(c, ix, y, iw, "MONEY", buf, false);
        y += ROW_H;
    }
    for (int i = 0; host && i < host->count && i < PD_UI_HOST_LINES; i++) {
        ui_row(c, ix, y, iw, host->labels[i], host->values[i], false);
        y += ROW_H;
    }
    pd_fill(c, ix, y + 1, iw, 1, PD_DIVIDER);
    y += 4;

    struct pd_settings* st = ui->settings;
    if (full) {
        if (host->hasDayNight || host->hasFollower || host->hasTextLook || host->hasPlayerLook) {
            group(c, ix, &y, "MAKEOVER");
            makeover_rows(ui, c, ix, &y, iw, host);
            if (!host->hasDayNight) {
            } else if (host->dayNightFits) setting(ui, c, ix, &y, iw, SETTING_DAY_NIGHT, "DAY AND NIGHT", st->dayNight ? "ON" : "OFF");
            else na_row(c, ix, &y, iw, "DAY AND NIGHT", WHY_DAY_NIGHT);
        }
        group(c, ix, &y, "FF / SPEED");
        setting(ui, c, ix, &y, iw, SETTING_FF_TOGGLE, "FF", host->ffOn ? "ON" : "OFF");
    }
    if (st->ffSpeed) pd_speed_label(buf, sizeof(buf), st->ffSpeed);
    else snprintf(buf, sizeof(buf), "MAX");
    if (full || !host || !host->frontendOwnsPlayback) setting(ui, c, ix, &y, iw, SETTING_FF, full ? "FF SPEED" : "FAST-FORWARD", buf);
    if (full) {
        setting(ui, c, ix, &y, iw, SETTING_FF_MODE, "FF MODE", st->ffNormal ? "NORMAL" : "SMART");
        setting(ui, c, ix, &y, iw, SETTING_GAME_SPEED, "GAME SPEED", PD_GAME_SPEEDS[st->gameSpeed]);
        group(c, ix, &y, "SOUND");
        snprintf(buf, sizeof(buf), "%d%%", st->gameVolume);
        setting(ui, c, ix, &y, iw, SETTING_VOLUME, "GAME VOLUME", buf);
        setting(ui, c, ix, &y, iw, SETTING_MUTE, "MUTE GAME", st->gameMuted ? "ON" : "OFF");
        group(c, ix, &y, "GAMEPLAY");
        if (host->wildSupported) setting(ui, c, ix, &y, iw, SETTING_WILD, "WILD ENCOUNTERS", st->wildOff ? "OFF" : "ON");
        else na_row(c, ix, &y, iw, "WILD ENCOUNTERS", WHY_WILD);
        if (host->fieldSupported) {
            setting(ui, c, ix, &y, iw, SETTING_AUTO_RUN, "AUTO-RUN", st->autoRun ? "ON" : "OFF");
            setting(ui, c, ix, &y, iw, SETTING_RUN_INDOORS, "RUN INDOORS", st->runIndoors ? "ON" : "OFF");
        } else {
            na_row(c, ix, &y, iw, "AUTO-RUN", WHY_FIELD);
            na_row(c, ix, &y, iw, "RUN INDOORS", WHY_FIELD);
        }
        if (host->hasRomTweaks) {
            if (host->instantTextFits) setting(ui, c, ix, &y, iw, SETTING_INSTANT_TEXT, "INSTANT TEXT", st->instantText ? "ON" : "OFF");
            else na_row(c, ix, &y, iw, "INSTANT TEXT", WHY_TEXT);
            if (host->reusableTmsBuiltIn) muted_row(c, ix, &y, iw, "REUSABLE TMS", "ON");
            else if (host->reusableTmsFits) setting(ui, c, ix, &y, iw, SETTING_REUSABLE_TMS, "REUSABLE TMS", st->reusableTms ? "ON" : "OFF");
            else na_row(c, ix, &y, iw, "REUSABLE TMS", WHY_TMS);
        }
        if (host->hasTradeEvos) {
            if (host->tradeEvoFits) setting(ui, c, ix, &y, iw, SETTING_TRADE_EVOS, "TRADE EVOS", st->tradeEvolutions ? "ON" : "OFF");
            else na_row(c, ix, &y, iw, "TRADE EVOS", WHY_TRADE_EVOS);
        }
        if (host->hasQuickHatch) {
            if (host->quickHatchFits) setting(ui, c, ix, &y, iw, SETTING_QUICK_HATCH, "QUICK HATCH", st->quickHatch ? "ON" : "OFF");
            else na_row(c, ix, &y, iw, "QUICK HATCH", WHY_QUICK_HATCH);
        }
        if (ui->levelUp && host->levelUpFits) setting(ui, c, ix, &y, iw, SETTING_LEVEL_UP, "LEVEL UP ALL", "");
        if (host->hasWildPin) {
            if (host->wildPinFits) setting(ui, c, ix, &y, iw, SETTING_WILD_PIN, "WILD PIN", st->wildPinOff ? "OFF" : "ON");
            else na_row(c, ix, &y, iw, "WILD PIN", WHY_WILD_PIN);
        }
        if (host->hasUncaughtAlert) {
            if (host->uncaughtAlertFits)
                setting(ui, c, ix, &y, iw, SETTING_UNCAUGHT_ALERT, "UNCAUGHT ALERT", st->uncaughtAlert ? "ON" : "OFF");
            else muted_row(c, ix, &y, iw, "UNCAUGHT ALERT", "N/A");
        }
        if (host->hasShinyOdds) {
            if (host->shinyOddsFits) setting(ui, c, ix, &y, iw, SETTING_SHINY_ODDS, "SHINY ODDS", PD_SHINY_LABELS[st->shinyOdds]);
            else na_row(c, ix, &y, iw, "SHINY ODDS", WHY_SHINY);
        }
        if (ui->nuzlocke) {
            if (ui_nuzlocke_supported(ui)) setting(ui, c, ix, &y, iw, SETTING_NUZLOCKE, "NUZLOCKE", ui_nuzlocke_on(ui) ? "ON" : "OFF");
            else na_row(c, ix, &y, iw, "NUZLOCKE", WHY_NUZLOCKE);
        }
        setting(ui, c, ix, &y, iw, SETTING_LEVEL_CAP, "LEVEL CAP", st->levelCap ? "ON" : "OFF");
        if (host->hasCheats) setting(ui, c, ix, &y, iw, SETTING_CHEATS, "CHEATS", st->cheats ? "ON" : "OFF");
        else na_row(c, ix, &y, iw, "CHEATS", WHY_CHEATS);
        group(c, ix, &y, "SCREEN");
    }
    // PIXEL 1x is ORIGINAL's: EXPAND that wide can't keep up, so there it reads as the next size (pd_session_screen).
    ui->pixelOff = host && host->expandGame && st->aspect != PD_ASPECT_ORIGINAL;
    if (!host || !host->hideScreenMode)
        setting(ui, c, ix, &y, iw, SETTING_SCREEN, "SCREEN",
                pd_screen_mode_name(ui->pixelOff && st->screenMode == PD_SCREEN_PIXEL ? PD_SCREEN_SHARP_125 : st->screenMode));
    if (host && host->hasExpand) {
        if (host->expandGame) {
            aspect_rows(ui, c, ix, &y, iw, host, st);
            zoom_row(ui, c, ix, &y, iw, host, st);
            // Two values: flips in place (the app's rule for pick-lists is more than two). Only
            // ZOOM OUT has anything to step back from.
            if (st->aspect == PD_ASPECT_ZOOM_OUT)
                setting(ui, c, ix, &y, iw, SETTING_AUTO_ZOOM, "AUTO ZOOM IN", st->autoZoom ? "ON" : "OFF");
            if (st->aspect != PD_ASPECT_ORIGINAL && host->hasSideMenu) {
                int ry = y;
                setting(ui, c, ix, &y, iw, SETTING_SIDE_MENU, "MENU ON THE SIDE", st->sideMenu ? "ON" : "OFF");
                if (host->newWide >> (PD_NEW_SIDE_MENU - PD_NEW_FIRST_WIDE) & 1) ui_new_badge(c, ix, ry, "MENU ON THE SIDE");
            }
            if (host->hasLookAround && st->aspect != PD_ASPECT_ORIGINAL)
                setting(ui, c, ix, &y, iw, SETTING_LOOK_AROUND, "LOOK AROUND", st->lookAround ? "ON" : "OFF");
        } else {
            // This game's overworld can't be rebuilt: shown, not tappable.
            na_row(c, ix, &y, iw, "ASPECT", WHY_ASPECT);
        }
    }
    if (host && host->hasCompanionView) companion_view_rows(ui, c, ix, &y, iw, host, st);
    if (host && host->hasHud) setting(ui, c, ix, &y, iw, SETTING_HUD, "HUD", st->hud ? "ON" : "OFF");
    if (host && host->hasBattleButtons)
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_BUTTONS, "BATTLE BUTTONS", st->battleButtonsOff ? "OFF" : "ON");
    if (host && host->hasPerf) setting(ui, c, ix, &y, iw, SETTING_PERF, "FPS / CPU", st->showPerf ? "ON" : "OFF");
    if (host && host->hasUpdateCheck)
        setting(ui, c, ix, &y, iw, SETTING_UPDATES, "CHECK FOR UPDATES", st->updateCheck ? "ON" : "OFF");
    if (host && host->hasShaders) {
        // Stepped on a tap so each shows on the game at once (the app's SHADERS rows do the same).
        setting(ui, c, ix, &y, iw, SETTING_SHADER, "SHADER", pd_shader_names[st->shader]);
        setting(ui, c, ix, &y, iw, SETTING_COLORS, "COLORS", pd_colors_names[st->colors]);
        setting(ui, c, ix, &y, iw, SETTING_DIM, "DIM COMPANION", st->dimCompanion ? "ON" : "OFF");
    }
    if (host && host->hasFullscreen)
        setting(ui, c, ix, &y, iw, SETTING_FULLSCREEN, "FULLSCREEN", st->fullscreen == 1 ? "ON" : "OFF");
    if (host && host->hasOrientation) {
        static const char* const names[PD_ORIENTATIONS] = {"LANDSCAPE", "PORTRAIT", "LANDSCAPE FLIPPED",
                                                           "PORTRAIT FLIPPED"};
        setting(ui, c, ix, &y, iw, SETTING_ORIENTATION, "ORIENTATION",
                names[st->orientation >= 0 && st->orientation < PD_ORIENTATIONS ? st->orientation : 0]);
    }
    if (host && host->hasGameTouch)
        setting(ui, c, ix, &y, iw, SETTING_GAME_TOUCH, "GAME TOUCH",
                st->gameTouch == PD_GAME_TOUCH_OFF ? "OFF" : "DS SCREEN ONLY");
    if (host && host->hasButtonLayout)
        setting(ui, c, ix, &y, iw, SETTING_BUTTON_LAYOUT, "BUTTON LAYOUT",
                st->buttonLayout == PD_LAYOUT_XBOX ? "XBOX" : "NINTENDO");
    if (host && host->hasSavesBeside)
        setting(ui, c, ix, &y, iw, SETTING_SAVES_BESIDE, "SAVES BESIDE GAMES", st->savesBeside ? "ON" : "OFF");
    if (host && host->hasDisplayFilter)
        setting(ui, c, ix, &y, iw, SETTING_FILTER, "FILTER", pd_filter_names[st->filter]);
    if (host && host->hasQuickMenu)
        setting(ui, c, ix, &y, iw, SETTING_QUICK_MENU, "QUICK MENU", st->quickGrid ? "GRID" : "RING");
    if (host && host->hasButtonRows) {
        static const char* const NAMES[PD_BUTTONS] = {"X", "Y", "L2", "R2", "NONE"};
        setting(ui, c, ix, &y, iw, SETTING_QUICK_BTN, "QUICK MENU BUTTON", NAMES[st->quickBtn]);
        setting(ui, c, ix, &y, iw, SETTING_COMPANION_BTN, "COMPANION BUTTON", NAMES[st->companionBtn]);
        if (host->hasHud) setting(ui, c, ix, &y, iw, SETTING_HUD_BTN, "HUD CURSOR BUTTON", NAMES[st->hudBtn]);
    }
    if (full) {
        setting(ui, c, ix, &y, iw, SETTING_DARK, "DARK MODE", st->darkAuto ? "AUTO" : st->darkMode ? "ON" : "OFF");
        const char* themeName = st->theme == PD_THEME_FOLLOWS_LOOK || !pd_theme_find(st->theme) ? "THE LOOK'S" : pd_theme_find(st->theme)->label;
        setting(ui, c, ix, &y, iw, SETTING_THEME, "THEME", themeName);
        group(c, ix, &y, "COMPANION");
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_INFO, "BATTLE INFO", st->battleInfo ? "ON" : "OFF");
        setting(ui, c, ix, &y, iw, SETTING_HINTS, "BATTLE HINTS", st->hideHints ? "OFF" : "ON");
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_VIEW, "BATTLE VIEW", st->battleViewInfo ? "INFO" : "BUTTONS");
        setting(ui, c, ix, &y, iw, SETTING_ONE_TAP, "ONE-TAP MOVES", st->oneTapMoves ? "ON" : "OFF");
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_STYLE, "BATTLE STYLE", st->battleStyle == PD_BATTLE_STYLE_GEN5 ? "GEN 5" : "GEN 4");
        setting(ui, c, ix, &y, iw, SETTING_FOE_IVS, "FOE IVS", st->foeIvs ? "ON" : "OFF");
        setting(ui, c, ix, &y, iw, SETTING_BATTLE_FOCUS, "BATTLE FOCUS", st->battleFocus ? "ON" : "OFF");
        if (pd_spoil) setting(ui, c, ix, &y, iw, SETTING_SPOILERS, "SPOILERS", pd_spoil_hiding() ? "HIDE" : "SHOW");
    }
    snprintf(buf, sizeof(buf), pd_tr("%d TABS"), ui_bar_count(ui));
    setting(ui, c, ix, &y, iw, SETTING_TAB_BAR, "TAB BAR", buf);
    if (full) {
        // CLOSE GAME / RESTART GAME: pinned under the list (game_buttons).
    } else if (!host || !host->frontendOwnsPlayback) {
        setting(ui, c, ix, &y, iw, SETTING_SAVE_STATE, "SAVE STATE", NULL);
        if (host && host->hasState) {
            setting(ui, c, ix, &y, iw, SETTING_LOAD_STATE, "LOAD STATE", host->stateWhen);
        } else {
            // Nothing to load: shown, not tappable.
            muted_row(c, ix, &y, iw, "LOAD STATE", "none yet");
        }
        setting(ui, c, ix, &y, iw, SETTING_LEAVE, "LEAVE GAME", NULL);
    }
done:
    pd_unclip(c);
    if (pinned) game_buttons(ui, c, ix, iw, listBottom);
    int total = y + ui->settingsScroll - listTop, view = listBottom - listTop;
    lastTotal = total;
    ui->settingsScroll = ui_clamp_scroll(ui->settingsScroll, total, view);
    if (total > view) {
        // Its own column: a thumb to drag, or a tap on the rail to jump there.
        int bx = x + w - lf - SCROLL_BAR_W - 2;
        ui_scroll_rail(ui, c, bx, listTop + 2, SCROLL_BAR_W, view - 4, ui->settingsScroll, total, view);
    }
}

// --- overlays ---

static void title_window(struct pd_canvas* c, int y, const char* title) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int f = pd_title_box(c, x, y, w, TITLE_H, PD_TITLE_FILL);
    pd_text(c, x + f + 6, pd_text_y(y, TITLE_H), pd_tr(title), PD_TITLE_TEXT, PD_TITLE_SHADOW);
}

static int pick_list(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* const* options, int n,
                     int current) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int y = CONTENT_Y + 8;
    title_window(c, y, title);
    y += TITLE_H + 4;
    // A long list (GAME SPEED's) closes its rows up to fit the screen.
    int rh = ROW_H, room = c->h - y - 2 * 7 - 4 - MARGIN;
    if (n * rh > room) rh = room / n < 14 ? 14 : room / n;
    int lf = pd_list_box(c, x, y, w, n * rh + 2 * 7 + 4);
    int ix = x + lf + 4, iw = w - 2 * (lf + 4);
    int ry = y + lf + 2;
    ui->startId = HIT_OPTION + current; // the D-pad starts on the current choice
    for (int i = 0; i < n; i++) {
        bool on = i == current || ui->pressedId == HIT_OPTION + i;
        if (on) pd_fill(c, ix - 4, ry, iw + 8, rh, PD_ROW_SELECTED);
        pd_text(c, ix + 10, pd_text_y(ry, rh), pd_tr(options[i]), on ? PD_VALUE : PD_LABEL,
                on ? PD_VALUE_SHADOW : PD_LABEL_SHADOW);
        if (i == current) pd_triangle(c, ix, ry + rh / 2 - 5, 5, PD_RIGHT, PD_VALUE);
        ui_add_hit(ui, ix - 4, ry, iw + 8, rh, HIT_OPTION + i);
        ry += rh;
    }
    return y + n * rh + 2 * 7 + 4;
}

// A page of ON / OFF rows (TAB BAR's, HUD's), each flipped by A / a tap, or a plain list (MORE's: values NULL);
// a grey note under them. B / a tap beside it closes it.
static void toggle_page(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* const* labels,
                        const bool* on, const bool* muted, int n, const char* note, const char* const* values,
                        int* firstRow) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int y = CONTENT_Y + 4;
    title_window(c, y, title);
    y += TITLE_H + 4;
    int lf = pd_list_box(c, x, y, w, n * ROW_H + 2 * 7 + 4 + (note ? 16 : 0));
    int ix = x + lf + 4, iw = w - 2 * (lf + 4);
    int ry = y + lf + 2;
    if (firstRow) firstRow[0] = ix, firstRow[1] = ry;
    if (ui->startId < 0) ui->startId = HIT_OPTION;
    for (int i = 0; i < n; i++) {
        bool sel = ui->pressedId == HIT_OPTION + i;
        if (on) {
            // A value of its own (HUD's LAYOUT / LOOK / SIZE), else ON / OFF.
            const char* v = values && values[i] ? values[i] : on[i] ? "ON" : "OFF";
            ui_row(c, ix, ry, iw, labels[i], v, sel);
            if (muted && muted[i]) {
                // Its value while the whole thing is off: shown, greyed.
                pd_fill(c, ix + iw * 42 / 100, ry + 1, iw - iw * 42 / 100, ROW_H - 2, sel ? PD_ROW_SELECTED : PD_LIST_FILL);
                pd_text(c, ix + iw * 42 / 100, pd_text_y(ry, ROW_H), v, PD_MUTED, PD_MUTED_SHADOW);
            }
        } else {
            if (sel) pd_fill(c, ix - 4, ry, iw + 8, ROW_H, PD_ROW_SELECTED);
            pd_text(c, ix + 10, pd_text_y(ry, ROW_H), labels[i], sel ? PD_VALUE : PD_LABEL,
                    sel ? PD_VALUE_SHADOW : PD_LABEL_SHADOW);
        }
        ui_add_hit(ui, ix - 4, ry, iw + 8, ROW_H, HIT_OPTION + i);
        ry += ROW_H;
    }
    if (note) pd_text_fit(c, ix, ry + 2, iw, note, PD_MUTED, PD_MUTED_SHADOW);
}

static void tab_bar_page(struct pd_ui* ui, struct pd_canvas* c) {
    const char* labels[UI_BAR_CHOICES];
    bool on[UI_BAR_CHOICES];
    enum pd_tab tabs[UI_BAR_CHOICES];
    const int n = ui_configurable_tabs(ui, tabs);
    for (int i = 0; i < n; i++) {
        labels[i] = ui_tab_label(tabs[i]);
        on[i] = (ui->settings->tabBar >> tabs[i]) & 1;
    }
    toggle_page(ui, c, "TAB BAR", labels, on, NULL, n, "At most 5 on the bar; the rest open from MORE.", NULL, NULL);
}

// The HUD page's parts in order: SHINY HUNT's count left off where the host keeps no hunts (the 3DS).
int ui_hud_parts(const struct pd_ui* ui, int* out) {
    int n = 0;
    for (int p = 0; p < PD_HUD_PARTS; p++)
        if (p != PD_HUD_HUNT || ui_hunt_available(ui)) out[n++] = p;
    return n;
}

// FieldHud.kt's fieldHudRows: the switch, LAYOUT / LOOK / SIZE (a press cycles them), then which parts show.
static void hud_page(struct pd_ui* ui, struct pd_canvas* c) {
    enum { N = 4 + PD_HUD_PARTS };
    int parts[PD_HUD_PARTS], np = ui_hud_parts(ui, parts);
    const struct pd_settings* s = ui->settings;
    const char* labels[N] = { "HUD", "LAYOUT", "LOOK", "SIZE" };
    const char* values[N] = { NULL, pd_hud_layout_name(s->hudLayout), pd_hud_look_name(s->hudLook),
                              pd_hud_size_name(s->hudSize) };
    bool on[N] = { s->hud, true, true, true }, muted[N] = { false, !s->hud, !s->hud, !s->hud };
    int n = 4 + np, hunt = -1, repel = -1, heal = -1;
    for (int i = 0; i < np; i++) {
        labels[4 + i] = pd_hud_part_name(parts[i]);
        on[4 + i] = !((s->hudHidden >> parts[i]) & 1);
        muted[4 + i] = !s->hud;
        if (parts[i] == PD_HUD_HUNT) hunt = 4 + i;
        if (parts[i] == PD_HUD_REPEL) repel = 4 + i;
        if (parts[i] == PD_HUD_HEAL) heal = 4 + i;
    }
    int row[2];
    toggle_page(ui, c, "HUD", labels, on, muted, n, "Shown over the overworld, off in menus and battles.", values, row);
    if (hunt >= 0 && (ui->newTags & (1u << PD_NEW_SHINY_HUNT)))
        ui_new_badge(c, row[0], row[1] + hunt * ROW_H, labels[hunt]);
    // REPEL STEPS now asks to use another when it runs out (linux/repel_ask.h).
    if (repel >= 0 && (ui->newWide >> (PD_NEW_REPEL_ASK - PD_NEW_FIRST_WIDE) & 1))
        ui_new_badge(c, row[0], row[1] + repel * ROW_H, labels[repel]);
    if (heal >= 0 && (ui->newWide >> (PD_NEW_HEAL - PD_NEW_FIRST_WIDE) & 1))
        ui_new_badge(c, row[0], row[1] + heal * ROW_H, labels[heal]);
}

// MoreScreen: every tab this game has off the bar as an app tile, a line, and the way to SETTINGS' page for it.
void ui_more_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g) {
    enum pd_tab more[UI_BAR_CHOICES];
    int n = ui_more_tabs(ui, g, more);
    int x = MARGIN, w = c->w - 2 * MARGIN;
    title_window(c, CONTENT_Y, "MORE");
    int y = CONTENT_Y + TITLE_H + 3, h = c->h - y - 2;
    int f = pd_list_box(c, x, y, w, h);
    int ix = x + f + 4, iy = y + f + 4, iw = w - 2 * (f + 4);
    int tile = 52, gap = 6;
    for (int i = 0; i < n; i++) {
        int tx = ix + (i % 5) * (tile + gap), ty = iy + (i / 5) * (tile + gap);
        pd_title_box(c, tx, ty, tile, tile, ui->pressedId == HIT_OPTION + i ? PD_LIST_FILL : 0xF0F0F0);
        const struct pd_art* art = ui_tab_art(more[i]);
        if (art) ui_art(c, art, tx + (tile - 32) / 2, ty + 4, 2);
        const char* label = ui_tab_label(more[i]);
        pd_text(c, tx + (tile - pd_text_width(label)) / 2, ty + tile - 16, label, PD_TITLE_TEXT, PD_TITLE_SHADOW);
        if ((more[i] == PD_TAB_HUNT && (ui->newTags & (1u << PD_NEW_SHINY_HUNT))) ||
            (more[i] == PD_TAB_ACHIEVEMENTS && (ui->newTags & (1u << PD_NEW_ACHIEVEMENTS))) ||
            (more[i] == PD_TAB_MISSIONS && (ui->newTags & (1u << PD_NEW_MISSIONS))) ||
            (more[i] == PD_TAB_FAME && (ui->newTags & (1u << PD_NEW_FAME))) ||
            (more[i] == PD_TAB_JOURNEY && (ui->newTags & (1u << PD_NEW_JOURNEY))) ||
            (more[i] == PD_TAB_CHALLENGES && (ui->newTags & (1u << PD_NEW_CHALLENGES)))) {
            // NEW on the tile's top right corner.
            int bw = pd_text_width("NEW") + 8;
            pd_round_rect(c, tx + tile - bw + 2, ty - 3, bw, 14, 3, PD_NEW_BADGE);
            pd_text(c, tx + tile - bw + 6, ty - 5, "NEW", PD_BADGE_TEXT, PD_NO_SHADOW);
        }
        ui_add_hit(ui, tx, ty, tile, tile, HIT_OPTION + i);
    }
    int by = y + h - f - 23;
    pd_text_wrap(c, ix, by - 33, iw, 15, 2, "Tabs that aren't on the tab bar are here. Pick the bar's tabs in TAB BAR.",
                 PD_LABEL, PD_LABEL_SHADOW);
    ui_button(ui, c, x + w - f - 86, by, 80, 20, "TAB BAR", HIT_MORE_TAB_BAR);
}

static void confirm(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* text, const char* yes) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int y = CONTENT_Y + 8;
    title_window(c, y, title);
    y += TITLE_H + 4;
    int h = 3 * 16 + 2 * 7 + 6;
    int lf = pd_list_box(c, x, y, w, h);
    pd_text_wrap(c, x + lf + 6, y + lf + 2, w - 2 * (lf + 6), 16, 3, pd_tr(text), PD_LABEL, PD_LABEL_SHADOW);
    y += h + 6;
    int bw = 96;
    ui->startId = HIT_NO; // cancel first
    ui_button(ui, c, c->w / 2 - bw - 6, y, bw, 24, yes, HIT_YES);
    ui_button(ui, c, c->w / 2 + 6, y, bw, 24, "CANCEL", HIT_NO);
}

// confirm with its own second button, for a question with two answers.
static void ask(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* text, const char* yes,
                const char* no) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int y = CONTENT_Y + 8;
    title_window(c, y, title);
    y += TITLE_H + 4;
    int h = 3 * 16 + 2 * 7 + 6;
    int lf = pd_list_box(c, x, y, w, h);
    pd_text_wrap(c, x + lf + 6, y + lf + 2, w - 2 * (lf + 6), 16, 3, text, PD_LABEL, PD_LABEL_SHADOW);
    y += h + 6;
    int bw = (w - 12) / 2;
    if (bw > 140) bw = 140;
    ui->startId = HIT_NO;
    ui_button(ui, c, c->w / 2 - bw - 6, y, bw, 24, yes, HIT_YES);
    ui_button(ui, c, c->w / 2 + 6, y, bw, 24, no, HIT_NO);
}

int ui_pick_list(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* const* options, int n, int current) {
    return pick_list(ui, c, title, options, n, current < 0 ? 0 : current);
}
void ui_confirm(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* text, const char* yes) {
    confirm(ui, c, title, text, yes);
}

void ui_message_ok(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* text, const char* ok) {
    int x = MARGIN, w = c->w - 2 * MARGIN;
    int y = CONTENT_Y + 8;
    title_window(c, y, title);
    y += TITLE_H + 4;
    int h = 3 * 16 + 2 * 7 + 6;
    int lf = pd_list_box(c, x, y, w, h);
    pd_text_wrap(c, x + lf + 6, y + lf + 2, w - 2 * (lf + 6), 16, 3, text, PD_LABEL, PD_LABEL_SHADOW);
    y += h + 6;
    int bw = 96;
    ui->startId = HIT_YES;
    ui_button(ui, c, (c->w - bw) / 2, y, bw, 24, ok, HIT_YES);
}

void ui_overlay(struct pd_ui* ui, struct pd_canvas* c) {
    if (ui->overlay == PD_OVERLAY_NONE) return;
    pd_dim(c, 0xE6);
    // Swallows taps beside the windows (they close the overlay).
    ui_add_hit(ui, 0, 0, c->w, c->h, HIT_SCRIM);
    static const char* const FF[PD_FF_CHOICES] = { "1.5x", "1.75x", "2x", "3x", "4x", "5x", "6x", "8x", "10x", "MAX" };
    switch (ui->overlay) {
    case PD_OVERLAY_PICK_SCREEN:
    {
        int skip = ui->pixelOff ? 1 : 0, mode = ui->settings->screenMode - skip;
        pick_list(ui, c, "SCREEN", SCREEN_NAMES + skip, PD_SCREEN_MODES - skip, mode < 0 ? 0 : mode);
        break;
    }
    case PD_OVERLAY_PICK_ASPECT:
        pick_list(ui, c, "ASPECT", ASPECT_NAMES, PD_ASPECTS, ui->settings->aspect);
        break;
    case PD_OVERLAY_PICK_FF:
        pick_list(ui, c, "FAST-FORWARD", FF, PD_FF_CHOICES, pd_ff_index(ui->settings->ffSpeed));
        break;
    case PD_OVERLAY_PICK_SPEED:
        pick_list(ui, c, "GAME SPEED", PD_GAME_SPEEDS, PD_GAME_SPEED_COUNT, ui->settings->gameSpeed);
        break;
    case PD_OVERLAY_PICK_ZOOM: {
        static char text[PD_ZOOM_MAX][8];
        static const char* names[PD_ZOOM_MAX];
        int n = ui->zoomCount < PD_ZOOM_MAX ? ui->zoomCount : PD_ZOOM_MAX;
        for (int i = 0; i < n; i++) {
            snprintf(text[i], sizeof text[i], "%d%%", ui->zoomPercent[i]);
            names[i] = text[i];
        }
        pick_list(ui, c, "ZOOM", names, n, ui->zoomLevel);
        break;
    }
    case PD_OVERLAY_NUZ_PICK:
    case PD_OVERLAY_NUZ_CONFIRM:
        ui_nuzlocke_overlay(ui, c);
        break;
    case PD_OVERLAY_HUNT_PICK:
    case PD_OVERLAY_HUNT_CONFIRM:
        ui_hunt_overlay(ui, c);
        break;
    case PD_OVERLAY_ACH_FILTER:
        ui_achievements_overlay(ui, c);
        break;
    case PD_OVERLAY_MIS_FILTER:
        ui_missions_overlay(ui, c);
        break;
    case PD_OVERLAY_PICK_LANGUAGE: {
        // AUTO, then each language in its own words (never translated: a player lost in a language finds theirs).
        static char autoName[40];
        static const char* names[1 + PD_LANGS];
        names[0] = pd_lang_label(PD_LANG_AUTO, autoName, sizeof autoName);
        for (int i = 0; i < PD_LANGS; i++) names[1 + i] = pd_lang_name(i);
        int lang = ui->settings->language;
        pick_list(ui, c, "LANGUAGE", names, 1 + PD_LANGS, lang >= 0 && lang < PD_LANGS ? 1 + lang : 0);
        break;
    }
    case PD_OVERLAY_PICK_SHINY:
        pick_list(ui, c, "SHINY ODDS", PD_SHINY_LABELS, PD_SHINY_CHOICES, ui->settings->shinyOdds);
        break;
    case PD_OVERLAY_PICK_SCENE:
        pick_list(ui, c, SCENE_NAMES[ui->sceneRow], PD_SCENE_SPEEDS, PD_SCENE_SPEED_COUNT, ui->settings->sceneSpeed[ui->sceneRow]);
        break;
    case PD_OVERLAY_PICK_BOX:
        ui_boxes_overlay(ui, c);
        break;
    case PD_OVERLAY_PICK_THEME: {
        // Limited-time themes are offered only around their holidays on the app: not here yet.
        static const char* names[16];
        int n = 0, current = 0;
        names[n++] = "THE LOOK'S"; // PD_THEME_FOLLOWS_LOOK: the APP THEME's own colours
        for (int i = 0; i < pd_theme_total() && n < 16; i++) {
            const struct pd_theme* t = pd_theme_at(i);
            if (t->seasonal) continue;
            if (t->id == ui->settings->theme) current = n;
            names[n++] = t->label;
        }
        pick_list(ui, c, "THEME", names, n, current);
        break;
    }
    case PD_OVERLAY_PICK_VIEW: {
        // The listed views only (pd_views_listed): option I is view pd_views_listed[I].
        static const char* names[PD_VIEWS_LISTED];
        int shown = 0;
        for (int i = 0; i < PD_VIEWS_LISTED; i++) {
            names[i] = pd_companion_view_name(pd_views_listed[i]);
            if (pd_views_listed[i] == pd_ui_view_shown(ui)) shown = i;
        }
        pick_list(ui, c, "COMPANION VIEW", names, PD_VIEWS_LISTED, shown);
        break;
    }
    case PD_OVERLAY_PICK_OPENS: {
        static const char* names[PD_OPENS_AS];
        int n = pd_ui_opens_count(ui), v = pd_ui_opens_shown(ui);
        for (int i = 0; i < n; i++) names[i] = pd_opens_as_name(i);
        pick_list(ui, c, "COMPANION OPENS AS", names, n, v >= 0 && v < n ? v : -1);
        break;
    }
    case PD_OVERLAY_PICK_OVERWORLD: {
        static const char* names[PD_OVERWORLDS];
        int n = ui->owTwoScreens ? PD_OVERWORLDS : PD_OW_BOTH, v = pd_ui_ow_shown(ui, PD_LAYOUT_OVERWORLD);
        for (int i = 0; i < n; i++) names[i] = pd_overworld_name(i);
        pick_list(ui, c, "OVERWORLD", names, n, v >= 0 && v < n ? v : -1);
        break;
    }
    case PD_OVERLAY_OW_DETAILS:
        ow_details_page(ui, c);
        break;
    case PD_OVERLAY_PICK_BATTLE: {
        static const char* names[PD_BATTLES];
        int v = pd_ui_ow_shown(ui, PD_LAYOUT_BATTLE);
        for (int i = 0; i < PD_BATTLES; i++) names[i] = pd_battle_name(i);
        pick_list(ui, c, "BATTLE", names, PD_BATTLES, v >= 0 && v < PD_BATTLES ? v : -1);
        break;
    }
    case PD_OVERLAY_BT_DETAILS:
        bt_details_page(ui, c);
        break;
    case PD_OVERLAY_BT_CARDS:
        bt_cards_page(ui, c);
        break;
    case PD_OVERLAY_OVERWORLD: {
        int n = ui->owTwoScreens ? PD_OVERWORLDS : PD_OW_BOTH;
        if (ui->owHost && ui->owHostCount >= n) {
            static int tiles[PD_LAYOUT_OPTIONS][4];
            int sel = ui->pressedId >= HIT_OPTION && ui->pressedId < HIT_OPTION + n ? ui->pressedId - HIT_OPTION : -1;
            int shown = pd_ui_ow_shown(ui, PD_LAYOUT_OVERWORLD);
            if (shown < 0 || shown >= n) shown = pd_overworld_in_use(shown, ui->owTwoScreens); // AUTO's pick
            int focus = ui->focusId >= HIT_OPTION && ui->focusId < HIT_OPTION + n ? ui->focusId - HIT_OPTION : shown;
            pd_layout_picker_draw(c, "OVERWORLD", ui->owHost, n, shown, focus, sel, &ui->layoutScroll, tiles);
            ui->startId = HIT_OPTION + shown;
            for (int i = 0; i < n; i++)
                if (tiles[i][2]) ui_add_hit(ui, tiles[i][0], tiles[i][1], tiles[i][2], tiles[i][3], HIT_OPTION + i);
        }
        break;
    }
    case PD_OVERLAY_LAYOUT:
    case PD_OVERLAY_OPENS: {
        bool opens = ui->overlay == PD_OVERLAY_OPENS;
        const struct pd_layout_option* options = opens ? ui->opensHost : ui->layoutHost;
        int count = opens ? pd_ui_opens_count(ui) : ui->layoutHostCount;
        if (options && count > 0) {
            static int tiles[PD_LAYOUT_OPTIONS][4];
            int n = count > PD_LAYOUT_OPTIONS ? PD_LAYOUT_OPTIONS : count;
            int sel = ui->pressedId >= HIT_OPTION && ui->pressedId < HIT_OPTION + n ? ui->pressedId - HIT_OPTION : -1;
            int shown = 0;
            if (opens) shown = pd_ui_opens_shown(ui) >= 0 ? pd_ui_opens_shown(ui) : -1; // AUTO: no tile marked
            else
                for (int i = 0; i < n && i < PD_VIEWS_LISTED; i++)
                    if (pd_views_listed[i] == pd_ui_view_shown(ui)) shown = i;
            int focus = ui->focusId >= HIT_OPTION && ui->focusId < HIT_OPTION + n ? ui->focusId - HIT_OPTION
                        : shown >= 0                                                ? shown
                                                                                    : 0;
            pd_layout_picker_draw(c, opens ? "COMPANION OPENS AS" : "COMPANION VIEW", options, n, shown, focus, sel,
                                  &ui->layoutScroll, tiles);
            ui->startId = HIT_OPTION + (shown >= 0 ? shown : 0);
            for (int i = 0; i < n; i++)
                if (tiles[i][2]) ui_add_hit(ui, tiles[i][0], tiles[i][1], tiles[i][2], tiles[i][3], HIT_OPTION + i);
        }
        break;
    }
    case PD_OVERLAY_PICK_VOLUME:
        pick_list(ui, c, "GAME VOLUME", VOLUMES, 5, ui->settings->gameVolume / 20 - 1);
        break;
    case PD_OVERLAY_TAB_BAR:
        tab_bar_page(ui, c);
        break;
    case PD_OVERLAY_HUD:
        hud_page(ui, c);
        break;
    case PD_OVERLAY_CHEAT_FILES:
        // The files in the cheats folder, by name: none marked.
        pick_list(ui, c, "IMPORT FILE", ui->cheatFiles, ui->cheatFileCount, -1);
        ui->startId = HIT_OPTION;
        break;
    case PD_OVERLAY_CHEATS_CLEAR: {
        char text[256];
        snprintf(text, sizeof text,
                 pd_tr(ui->cheats && ui->cheats->builtInOffered
                           ? "Every code for this game (%d) is removed. The BUILT IN cheats stay as they are."
                           : "Every code for this game (%d) is removed. This can't be undone."),
                 ui->cheats ? ui->cheats->count : 0);
        confirm(ui, c, "REMOVE ALL CHEATS?", text, "REMOVE ALL");
        break;
    }
    case PD_OVERLAY_CONFIRM_SAVE:
        confirm(ui, c, "SAVE STATE",
                "Save a state of the game as it is now? It replaces the last one. The save file isn't touched.",
                "SAVE");
        break;
    case PD_OVERLAY_CONFIRM_LOAD:
    case PD_OVERLAY_CONFIRM_SAFETY:
        confirm(ui, c, "LOAD STATE",
                "Go back to the saved state? Play since then is lost; the save file isn't touched.", "LOAD");
        break;
    case PD_OVERLAY_CONFIRM_LEAVE:
        confirm(ui, c, "CLOSE GAME",
                "Back to the game list? What the game saved stays saved; anything since is lost.", "CLOSE");
        break;
    case PD_OVERLAY_CONFIRM_RESTART:
        confirm(ui, c, "RESTART GAME", "Start the game again from its save? Anything since the last save is lost.", "RESTART");
        break;
    case PD_OVERLAY_CONFIRM_HATCH:
        confirm(ui, c, "QUICK HATCH", "This Egg hatches the next time you take a step on the field.", "HATCH");
        break;
    case PD_OVERLAY_LEVEL_UP:
        ui_level_up_overlay(ui, c);
        break;
    case PD_OVERLAY_SPOILERS:
        ask(ui, c, "PLAY WITHOUT SPOILERS?",
            "The companion can keep to what your game has shown you, with the rest as ???. Change it any time in "
            "SETTINGS, SPOILERS.",
            "NO SPOILERS", "SHOW EVERYTHING");
        break;
    default:
        break;
    }
}

void pd_ui_options_view(struct pd_ui* ui,struct pd_canvas* c,const struct pd_game* g,const struct pd_snapshot* s){
    ui->hitCount=0;pd_backdrop(c);ui_settings_tab(ui,c,g,s,NULL);
}

// The DS companion's BAG USE (a D-pad host's party picker): a row per Pokémon, its HP and status at the right, faded
// where the item does nothing; then APPLY TO ALL and CANCEL as plain rows.
void pd_ui_item_rows_view(struct pd_canvas* c, const char* title, const char* const* left, const char* const* right,
                          const bool* muted, int n, int selected) {
    if (n < 1 || n > 10) return;
    pd_dim(c, 230);
    int x = MARGIN, w = c->w - 2 * MARGIN, y = CONTENT_Y + 8;
    title_window(c, y, title);
    y += TITLE_H + 4;
    int rh = ROW_H, room = c->h - y - 2 * 7 - 4 - MARGIN;
    if (n * rh > room) rh = room / n < 14 ? 14 : room / n;
    int lf = pd_list_box(c, x, y, w, n * rh + 2 * 7 + 4);
    int ix = x + lf + 4, iw = w - 2 * (lf + 4), ry = y + lf + 2;
    for (int i = 0; i < n; i++, ry += rh) {
        bool on = i == selected, dim = muted && muted[i];
        if (on) pd_fill(c, ix - 4, ry, iw + 8, rh, PD_ROW_SELECTED);
        uint32_t ink = dim ? PD_MUTED : on ? PD_VALUE : PD_LABEL, shade = dim ? PD_MUTED_SHADOW : on ? PD_VALUE_SHADOW : PD_LABEL_SHADOW;
        int rw = right && right[i] ? pd_text_width(right[i]) : 0;
        pd_text_fit(c, ix + 10, pd_text_y(ry, rh), iw - 20 - rw, pd_tr(left[i]), ink, shade);
        if (rw) pd_text_right(c, ix + iw - 4, pd_text_y(ry, rh), right[i], ink, shade);
        if (on) pd_triangle(c, ix, ry + rh / 2 - 5, 5, PD_RIGHT, PD_VALUE);
    }
}

// A question over the screen and its buttons in a row (APPLY TO ALL's "uses n, one each on ..."), the D-pad's on [selected].
void pd_ui_message_view(struct pd_canvas* c, const char* text, const char* const* buttons, int n, int selected) {
    pd_dim(c, 0xA0);
    int x = MARGIN + 16, w = c->w - 2 * MARGIN - 32, h = 4 * 16 + 14, y = (c->h - h - 34) / 2;
    int lf = pd_list_box(c, x, y, w, h);
    pd_text_wrap(c, x + lf + 6, y + lf + 4, w - 2 * (lf + 6), 16, 4, text, PD_LABEL, PD_LABEL_SHADOW);
    int bw = 96, gap = 12, bx = c->w / 2 - (n * bw + (n - 1) * gap) / 2, by = y + h + 6;
    for (int i = 0; i < n; i++, bx += bw + gap) {
        int f = pd_title_box(c, bx, by, bw, 24, i == selected ? PD_ROW_SELECTED : PD_TITLE_FILL);
        (void) f;
        const char* t = pd_tr(buttons[i]);
        pd_text(c, bx + (bw - pd_text_width(t)) / 2, pd_text_y(by, 24), t, i == selected ? PD_VALUE : PD_TITLE_TEXT,
                i == selected ? PD_VALUE_SHADOW : PD_TITLE_SHADOW);
    }
}

void pd_ui_choices_view(struct pd_canvas* c,const char* title,const char* const* choices,int count,int selected){
    if(count<1 || count>8)return;
    struct pd_ui ui={0};ui.pressedId=-1;
    pd_dim(c,230);
    pick_list(&ui,c,title,choices,count,selected);
}
