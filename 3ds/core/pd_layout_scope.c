// LAYOUT FOR: Global, a console profile or this game for the layout settings (pd_layout_scope.h).
#include "pd_layout_scope.h"

#include "pd_battle.h"
#include "pd_screen_rows.h"
#include "pd_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

static const char* const PROFILE_IDS[PD_LPROFILES] = {"gba", "gb", "nds", "3ds", "fan"};
static const char* const PROFILE_NAMES[PD_LPROFILES] = {"GBA", "GB/GBC", "NDS", "3DS", "FAN RPG"};
static const char* const LEVEL_IDS[PD_LEVELS] = {"global", "profile", "game"};
static const struct {
    const char* id;
    int count;      // values 0 ... count - 1
    bool autoAbove; // Global can follow AUTO
} KEYS[PD_LAYOUT_KEYS] = {
    [PD_LAYOUT_VIEW] = {"view", PD_COMPANION_VIEWS, false},
    [PD_LAYOUT_OPENS] = {"opens", PD_OPENS_AS, true},
    [PD_LAYOUT_OVERWORLD] = {"overworld", PD_OVERWORLDS, true},
    [PD_LAYOUT_OW_DETAILS] = {"details2", PD_OW_DETAILS_ALL + 1, false}, // "details": from before NEXT LEADER
    [PD_LAYOUT_OW_SIDES] = {"sides", PD_OW_SIDES_COUNT, false},
    [PD_LAYOUT_BATTLE] = {"battle", PD_BATTLES, true},
    [PD_LAYOUT_BT_DETAILS] = {"battle_details", PD_BT_DETAILS_ALL + 1, false},
    [PD_LAYOUT_BT_SIDES] = {"battle_sides", PD_BT_SIDES_COUNT, false},
    [PD_LAYOUT_BT_CARDS] = {"cards", PD_BT_CARDS_COUNT, false},
};

const char* pd_layout_profile_id(int p) { return p >= 0 && p < PD_LPROFILES ? PROFILE_IDS[p] : ""; }
const char* pd_layout_profile_name(int p) { return p >= 0 && p < PD_LPROFILES ? PROFILE_NAMES[p] : ""; }
const char* pd_layout_level_id(int level) { return level >= 0 && level < PD_LEVELS ? LEVEL_IDS[level] : ""; }
const char* pd_layout_key_id(int key) { return key >= 0 && key < PD_LAYOUT_KEYS ? KEYS[key].id : ""; }

int pd_layout_profile_of_kind(int kind) {
    switch (kind) {
    case PD_SCREEN_GBA: return PD_LPROFILE_GBA;
    case PD_SCREEN_GB: return PD_LPROFILE_GB;
    case PD_SCREEN_NDS: return PD_LPROFILE_NDS;
    case PD_SCREEN_N3DS:
    case PD_SCREEN_NATIVE_3DS: return PD_LPROFILE_3DS;
    case PD_SCREEN_FAN: return PD_LPROFILE_FAN;
    default: return -1;
    }
}

bool pd_layout_valid(int key, int v) { return key >= 0 && key < PD_LAYOUT_KEYS && v >= 0 && v < KEYS[key].count; }

bool pd_layout_auto_above(int key) { return key >= 0 && key < PD_LAYOUT_KEYS && KEYS[key].autoAbove; }

// AUTO's picks now (pd_layout_set_auto), the defaults from before AUTO until the host says.
static int autoPick[PD_LAYOUT_KEYS] = {[PD_LAYOUT_OPENS] = PD_OPENS_SIDE_RIGHT, [PD_LAYOUT_OVERWORLD] = PD_OW_DETAILS,
                                       [PD_LAYOUT_BATTLE] = PD_BT_WINGS};

void pd_layout_set_auto(int key, int v) {
    if (pd_layout_auto_above(key) && pd_layout_valid(key, v)) autoPick[key] = v;
}

int pd_layout_auto(int key) { return pd_layout_auto_above(key) ? autoPick[key] : 0; }

int pd_layout_resolved(int key, int v) { return pd_layout_valid(key, v) ? v : pd_layout_auto(key); }

// What a layer file holds of a key: a value it can take; COMPANION VIEW's moved-away views come in as GAME ONLY (their
// COMPANION OPENS AS is the host's one-time move).
static int layer_value(int key, int v) {
    if (key == PD_LAYOUT_VIEW && pd_layout_valid(key, v) && !pd_companion_view_listed(v)) return PD_VIEW_WINDOW;
    return pd_layout_valid(key, v) ? v : PD_LAYOUT_FOLLOWS;
}

void pd_layout_layer_clear(struct pd_layout_layer* layer) {
    for (int k = 0; k < PD_LAYOUT_KEYS; k++) layer->v[k] = PD_LAYOUT_FOLLOWS;
    layer->moved = false;
}

bool pd_layout_layer_empty(const struct pd_layout_layer* layer) {
    for (int k = 0; k < PD_LAYOUT_KEYS; k++)
        if (layer->v[k] != PD_LAYOUT_FOLLOWS) return false;
    return true;
}

void pd_layout_begin(struct pd_layout_scopes* s, const int global[PD_LAYOUT_KEYS], int profile, bool hasGame) {
    memset(s, 0, sizeof *s);
    for (int k = 0; k < PD_LAYOUT_KEYS; k++)
        s->global[k] = pd_layout_valid(k, global[k]) ? global[k] : KEYS[k].autoAbove ? PD_LAYOUT_FOLLOWS : 0;
    pd_layout_layer_clear(&s->profile);
    pd_layout_layer_clear(&s->game);
    s->profileId = profile >= 0 && profile < PD_LPROFILES ? profile : -1;
    s->hasGame = hasGame;
    s->editing = PD_LEVEL_GLOBAL;
}

bool pd_layout_level_there(const struct pd_layout_scopes* s, int level) {
    return level == PD_LEVEL_GLOBAL || (level == PD_LEVEL_PROFILE && s->profileId >= 0) || (level == PD_LEVEL_GAME && s->hasGame);
}

int pd_layout_next_level(const struct pd_layout_scopes* s) {
    for (int i = 1; i <= PD_LEVELS; i++) {
        int l = (s->editing + i) % PD_LEVELS;
        if (pd_layout_level_there(s, l)) return l;
    }
    return PD_LEVEL_GLOBAL;
}

const char* pd_layout_level_name(const struct pd_layout_scopes* s, int level, char* buf, int size) {
    if (level == PD_LEVEL_AUTO)
        snprintf(buf, (size_t) size, "AUTO");
    else if (level == PD_LEVEL_PROFILE && s->profileId >= 0)
        snprintf(buf, (size_t) size, "%s PROFILE", PROFILE_NAMES[s->profileId]);
    else
        snprintf(buf, (size_t) size, "%s", level == PD_LEVEL_GAME ? "THIS GAME" : "GLOBAL");
    return buf;
}

static const struct pd_layout_layer* layer_of(const struct pd_layout_scopes* s, int level) {
    if (!pd_layout_level_there(s, level)) return NULL;
    return level == PD_LEVEL_GAME ? &s->game : level == PD_LEVEL_PROFILE ? &s->profile : NULL;
}

bool pd_layout_own(const struct pd_layout_scopes* s, int key, int level) {
    if (key < 0 || key >= PD_LAYOUT_KEYS) return false;
    if (level == PD_LEVEL_GLOBAL) return !KEYS[key].autoAbove || pd_layout_valid(key, s->global[key]);
    const struct pd_layout_layer* l = layer_of(s, level);
    return l && pd_layout_valid(key, l->v[key]);
}

int pd_layout_value_at(const struct pd_layout_scopes* s, int key, int level, int* from) {
    if (key < 0 || key >= PD_LAYOUT_KEYS) return 0;
    for (int l = level < PD_LEVELS ? level : PD_LEVEL_GAME; l > PD_LEVEL_GLOBAL; l--)
        if (pd_layout_own(s, key, l)) {
            if (from) *from = l;
            return layer_of(s, l)->v[key];
        }
    if (from) *from = pd_layout_own(s, key, PD_LEVEL_GLOBAL) ? PD_LEVEL_GLOBAL : PD_LEVEL_AUTO;
    return s->global[key];
}

int pd_layout_in_use(const struct pd_layout_scopes* s, int key, int* from) {
    return pd_layout_value_at(s, key, PD_LEVEL_GAME, from);
}

void pd_layout_set(struct pd_layout_scopes* s, int key, int level, int v) {
    if (key < 0 || key >= PD_LAYOUT_KEYS || !pd_layout_level_there(s, level)) return;
    if (level == PD_LEVEL_GLOBAL) {
        if (pd_layout_valid(key, v) || (KEYS[key].autoAbove && v == PD_LAYOUT_FOLLOWS)) s->global[key] = v;
        return;
    }
    if (!pd_layout_valid(key, v)) v = PD_LAYOUT_FOLLOWS;
    struct pd_layout_layer* l = level == PD_LEVEL_GAME ? &s->game : &s->profile;
    if (l->v[key] == v) return;
    l->v[key] = v;
    if (level == PD_LEVEL_GAME) s->gameDirty = true;
    else s->profileDirty = true;
}

int pd_layout_start_level(const struct pd_layout_scopes* s) {
    int from = PD_LEVEL_GLOBAL;
    pd_layout_in_use(s, PD_LAYOUT_VIEW, &from);
    return from;
}

int pd_layout_above(const struct pd_layout_scopes* s, int level) {
    if (level == PD_LEVEL_GAME) return s->profileId >= 0 ? PD_LEVEL_PROFILE : PD_LEVEL_GLOBAL;
    return level == PD_LEVEL_PROFILE ? PD_LEVEL_GLOBAL : PD_LEVEL_AUTO;
}

bool pd_layout_move_in(struct pd_layout_scopes* s, int gameOnlyView, int gameOnlyOpens) {
    if (!s->hasGame || s->game.moved || !pd_layout_valid(PD_LAYOUT_VIEW, gameOnlyView)) return false;
    int view = layer_value(PD_LAYOUT_VIEW, gameOnlyView), opens = gameOnlyOpens;
    if (!pd_layout_own(s, PD_LAYOUT_VIEW, PD_LEVEL_GAME) && pd_layout_value_at(s, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE, NULL) != view)
        s->game.v[PD_LAYOUT_VIEW] = view;
    if (pd_layout_valid(PD_LAYOUT_OPENS, opens) && !pd_layout_own(s, PD_LAYOUT_OPENS, PD_LEVEL_GAME) &&
        pd_layout_value_at(s, PD_LAYOUT_OPENS, PD_LEVEL_PROFILE, NULL) != opens)
        s->game.v[PD_LAYOUT_OPENS] = opens;
    s->game.moved = true;
    s->gameDirty = true;
    return true;
}

bool pd_layout_layer_load(const char* path, struct pd_layout_layer* layer) {
    pd_layout_layer_clear(layer);
    FILE* f = path && *path ? fopen(path, "r") : NULL;
    if (!f) return false;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char* end;
        long v = strtol(eq + 1, &end, 10);
        if (end == eq + 1) continue;
        if (!strcmp(line, "moved")) {
            layer->moved = v != 0;
            continue;
        }
        // A details list from before NEXT LEADER and WEAK TO: those turned on once (saved as "details2" from now on).
        if (!strcmp(line, "details") && v >= 0) {
            layer->v[PD_LAYOUT_OW_DETAILS] = layer_value(PD_LAYOUT_OW_DETAILS, ((int) v | PD_OW_DETAILS_NEW) & PD_OW_DETAILS_ALL);
            continue;
        }
        for (int k = 0; k < PD_LAYOUT_KEYS; k++)
            if (!strcmp(line, KEYS[k].id)) layer->v[k] = layer_value(k, (int) v);
    }
    fclose(f);
    return true;
}

bool pd_layout_layer_save(const char* path, const struct pd_layout_layer* layer) {
    if (!path || !*path) return false;
    if (pd_layout_layer_empty(layer) && !layer->moved) {
        FILE* there = fopen(path, "r");
        if (!there) return true;
        fclose(there);
        return remove(path) == 0;
    }
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE* f = fopen(tmp, "w");
    if (!f) return false;
    for (int k = 0; k < PD_LAYOUT_KEYS; k++)
        if (layer->v[k] != PD_LAYOUT_FOLLOWS) fprintf(f, "%s=%d\n", KEYS[k].id, layer->v[k]);
    if (layer->moved) fprintf(f, "moved=1\n");
    if (fclose(f) != 0) {
        remove(tmp);
        return false;
    }
#ifdef _WIN32
    return MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(tmp, path) == 0;
#endif
}
