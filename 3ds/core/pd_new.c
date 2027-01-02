// NEW tags: when each feature was first seen, kept beside the settings.
#include "pd_new.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* const KEYS[] = {"cheats", "home", "quickhatch", "wildpin", "shinyhunt", "spoilers", "levelupall", "docked", "sharecard", "apptheme", "missions", "dsachievements", "switchgame", "halloffame", "gamelook", "shaderpreset", "achievements", "journey", "discord", "challenges", "slowmotion", "skipanims", "savebackups", "recap", "battlecalc", "buttonprofiles", "battlebuttons", "language", "tips", "collection", "view", "mylook", "customize", "mysterydungeon", "dsresolution", "pcbook", "editorsections", "gen5saves", "saveslots", "looks", "libraryview", "hotkeycombos", "fullscreenview", "setupdoctor", "fulldex", "datapacks", "saveimport", "teamcheck", "safetynet", "showdownparty", "powerprofiles", "menuscale", "xdeltapacked", "quickwheel", "native3dswindow", "autocompanion", "secondscreen", "savesync", "n3dsonescreen", "secondscreends", "onlinelink", "autosave", "mutebutton", "defaulthotkeys", "newpokemon", "lastformsets", "n3dssaves", "gen7saves", "bagmachines", "bagapplyall", "balledit", "quickflashrod", "wingroom", "layoutfor", "opensas", "overworld", "battle", "autolayout", "autoscreens", "playstatus", "playorders", "uncaughtalert", "nuzlevelcap", "repelask", "resume3ds", "gameworks", "reportbug", "shelflook", "byconsole", "sidemenu", "cleanfont", "dscheevos", "hiddengames", "unlitscreen", "clicksound", "battlestyle", "battleboxes", "playerlook", "textlook", "follower", "wingcards", "crashreports", "overlay", "dsshinyodds", "hometabs", "buttonlook", "librarysystems", "editmoves", "conteststats", "cheatsclear", "dsedgemenu", "heal"};
// One key for each PD_NEW_* feature: a missing one is a NULL the settings file is written with.
_Static_assert(sizeof KEYS / sizeof KEYS[0] == PD_NEW_COUNT, "a PD_NEW_* feature has no key here");
// pd_new_tags hands the first 64 tags back as an unsigned long long's bits; pd_new_on reads any of them.
_Static_assert(PD_NEW_FIRST_WIDE == 64, "pd_new_tags' bits are an unsigned long long's");

const char* pd_new_key(int feature) { return feature >= 0 && feature < PD_NEW_COUNT ? KEYS[feature] : ""; }

unsigned long long pd_new_tags_at(const long long since[PD_NEW_COUNT], long long now) {
    unsigned long long on = 0;
    for (int i = 0; i < PD_NEW_COUNT && i < PD_NEW_FIRST_WIDE; i++)
        if (since[i] <= 0 || now - since[i] < (long long) PD_NEW_DAYS * 24 * 60 * 60) on |= 1ull << i;
    return on;
}

// Every feature's date from [path], the ones it hasn't dated [now] and written back.
static void read_dates(const char* path, long long now, long long since[PD_NEW_COUNT]) {
    FILE* f = fopen(path, "r");
    if (f) {
        char line[128];
        while (fgets(line, sizeof line, f)) {
            char* eq = strchr(line, '=');
            if (!eq) continue;
            *eq = 0;
            for (int i = 0; i < PD_NEW_COUNT; i++)
                if (!strcmp(line, KEYS[i])) since[i] = strtoll(eq + 1, NULL, 10);
        }
        fclose(f);
    }
    bool added = false;
    for (int i = 0; i < PD_NEW_COUNT; i++)
        if (since[i] <= 0) {
            since[i] = now;
            added = true;
        }
    if (added) {
        // Whole file again, through a temporary so a crash mid-write leaves the old one.
        char tmp[1100];
        snprintf(tmp, sizeof tmp, "%s.tmp", path);
        FILE* o = fopen(tmp, "w");
        if (o) {
            for (int i = 0; i < PD_NEW_COUNT; i++) fprintf(o, "%s=%lld\n", KEYS[i], since[i]);
            if (fclose(o) == 0) {
                remove(path);
                rename(tmp, path);
            } else {
                remove(tmp);
            }
        }
    }
}

unsigned long long pd_new_tags(const char* path, long long now) {
    long long since[PD_NEW_COUNT] = {0};
    read_dates(path, now, since);
    return pd_new_tags_at(since, now);
}

bool pd_new_on(const char* path, int feature, long long now) {
    if (feature < 0 || feature >= PD_NEW_COUNT) return false;
    long long since[PD_NEW_COUNT] = {0};
    read_dates(path, now, since);
    return now - since[feature] < (long long) PD_NEW_DAYS * 24 * 60 * 60;
}
