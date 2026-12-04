// SPDX-License-Identifier: GPL-3.0-or-later
// HOME (3ds/core/pd_home.c, pd_ui_home.c): the app's HomeLayoutTest over every companion size the desktop draws, the
// tab bar picked before HOME existed, and SETTINGS > HOME TAB's values kept in settings.ini.
#include "pd_home.h"
#include "pd_settings.h"
#include "pd_ui.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const struct pd_home_text TEXT = { 16, 16 };

static bool inside(struct pd_home_box b, float w, float h) {
    return b.x >= -0.01f && b.y >= -0.01f && b.x + b.w <= w + 0.01f && b.y + b.h <= h + 0.01f;
}
static bool overlaps(struct pd_home_box a, struct pd_home_box b) {
    return a.w > 0 && b.w > 0 && a.x < b.x + b.w - 0.01f && b.x < a.x + a.w - 0.01f && a.y < b.y + b.h - 0.01f &&
           b.y < a.y + a.h - 0.01f;
}

// Every placed box inside the room, none over another, every card either placed or dropped, nothing cut.
static void check(float w, float h, int cards, int shortcuts, bool picture) {
    struct pd_home_layout l;
    pd_home_layout(w, h, false, cards, shortcuts, TEXT, picture, &l);
    struct pd_home_box boxes[6];
    int n = 0;
    if (l.party.w > 0) boxes[n++] = l.party;
    if (l.map.w > 0) boxes[n++] = l.map;
    if (l.shortcuts.w > 0) boxes[n++] = l.shortcuts;
    for (int i = 0; i < l.cardCount; i++) boxes[n++] = l.cards[i].box;
    for (int i = 0; i < n; i++) {
        assert(inside(boxes[i], w, h));
        assert(boxes[i].h > 0);
        for (int k = i + 1; k < n; k++) assert(!overlaps(boxes[i], boxes[k]));
    }
    // A small card is as tall as its form, never squeezed (TALL's pairs share their row's height).
    for (int i = 0; i < l.cardCount; i++) {
        float need = pd_home_card_height(l.cards[i].card, l.cards[i].form, TEXT);
        assert(l.shape == PD_HOME_TALL ? l.cards[i].box.h >= need : l.cards[i].box.h == need);
    }
    // PARTY always has its place when it's on; the map too, with a picture.
    assert(!(cards & PD_HOME_CARD_PARTY) == !(l.party.w > 0));
    if ((cards & PD_HOME_CARD_MAP) && picture) assert(l.map.w > 0 && l.map.h > 0);
    int small = (cards & PD_HOME_CARD_TRAINER) | (!picture ? cards & PD_HOME_CARD_MAP : 0), placed = 0;
    for (int i = 0; i < l.cardCount; i++) placed |= l.cards[i].card;
    assert((placed | l.dropped) == small && !(placed & l.dropped));
    assert(l.shortcutCount <= shortcuts && l.shortcutCount <= PD_HOME_MAX_SHORTCUTS);
    // The party's slots: a named slot only where one fits.
    if (l.party.w > 0 && !l.partyMini) assert(pd_home_slot_height_in(l.party, l.partyColumns) >= pd_home_slot_height(TEXT) - 4);
}

static void test_every_size(void) {
    // The companion's canvas (the whole scale that leaves it at least 320 x 240, up to the panel's 640 x 480 and the
    // wide and tall views), less the tab bar and HOME's status bar.
    for (int w = 312; w <= 1016; w += 8)
        for (int h = 150; h <= 740; h += 10)
            for (int cards = 0; cards <= PD_HOME_CARDS_ALL; cards++)
                for (int s = 0; s <= PD_HOME_MAX_SHORTCUTS; s += 3) {
                    check((float) w, (float) h, cards, s, true);
                    check((float) w, (float) h, cards, s, false);
                }
}

static void test_shapes(void) {
    struct pd_home_layout l;
    // 320 x 240's room: COMPACT, the six one under the other beside the map, the shortcuts icons alone.
    pd_home_layout(312, 182, false, PD_HOME_CARDS_ALL, 5, TEXT, true, &l);
    assert(l.shape == PD_HOME_COMPACT && l.partyColumns == 1 && l.partyMini && !l.shortcutLabels);
    assert(l.party.x == 0 && l.map.x > l.party.w);
    // 480 x 360's: STANDARD, party left in two named columns, map top right, TRAINER under it as a box.
    pd_home_layout(472, 302, false, PD_HOME_CARDS_ALL, 5, TEXT, true, &l);
    assert(l.shape == PD_HOME_STANDARD && l.partyColumns == 2 && !l.partyMini && l.shortcutLabels);
    assert(l.cardCount == 1 && l.cards[0].card == PD_HOME_CARD_TRAINER && l.cards[0].form == PD_HOME_BOX);
    assert(l.map.y < l.cards[0].box.y && l.map.x > l.party.x);
    // A wide room: party | map | cards.
    pd_home_layout(1016, 400, false, PD_HOME_CARDS_ALL, 6, TEXT, true, &l);
    assert(l.shape == PD_HOME_WIDE && l.party.x < l.map.x && l.map.x < l.cards[0].box.x);
    // A tall one: the map across the top, the party under it.
    pd_home_layout(352, 520, false, PD_HOME_CARDS_ALL, 6, TEXT, true, &l);
    assert(l.shape == PD_HOME_TALL && l.map.y < l.party.y && l.map.w == 352);
    // Without a map picture, MAP is a line among the small cards.
    pd_home_layout(472, 302, false, PD_HOME_CARDS_ALL, 5, TEXT, false, &l);
    assert(l.map.w == 0 && l.cardCount == 2 && l.cards[0].card == PD_HOME_CARD_MAP && l.cards[0].form == PD_HOME_LINE);
    // PARTY alone takes the whole width; no cards at all leave only the shortcuts.
    pd_home_layout(472, 302, false, PD_HOME_CARD_PARTY, 5, TEXT, true, &l);
    assert(l.party.w == 472 && l.partyColumns == 3);
    pd_home_layout(472, 302, false, 0, 5, TEXT, true, &l);
    assert(l.party.w == 0 && l.map.w == 0 && l.cardCount == 0 && l.shortcutCount == 5);
    // The shortcuts share the whole width, however many.
    pd_home_layout(472, 302, false, PD_HOME_CARDS_ALL, 2, TEXT, true, &l);
    assert(l.shortcutCount == 2 && l.shortcutTileW * 2 + PD_HOME_GAP == 472);
}

static void test_tab_bar_gets_home(void) {
    // The old default: HOME first, GUIDE (its last) goes under MORE.
    int old = 1 << PD_TAB_PARTY | 1 << PD_TAB_DEX | 1 << PD_TAB_MAP | 1 << PD_TAB_BAG | 1 << PD_TAB_GUIDE;
    assert(pd_settings_with_home(old) == PD_TAB_BAR_DEFAULT);
    // A shorter pick keeps every tab.
    int two = 1 << PD_TAB_MAP | 1 << PD_TAB_CARD;
    assert(pd_settings_with_home(two) == (two | 1 << PD_TAB_HOME));
}

static void test_settings_file(void) {
    const char* path = "pd-home-test.ini";
    // A settings.ini from before HOME: HOME is put first, once.
    FILE* f = fopen(path, "w");
    assert(f);
    fprintf(f, "tabs=%d\n", 1 << PD_TAB_PARTY | 1 << PD_TAB_DEX | 1 << PD_TAB_MAP | 1 << PD_TAB_BAG | 1 << PD_TAB_GUIDE);
    fclose(f);
    struct pd_settings s;
    pd_settings_load(&s, path);
    assert(s.tabBar == PD_TAB_BAR_DEFAULT && s.homeHidden == 0 && PD_HOME_SHORTCUTS(&s) == PD_HOME_SHORTCUTS_DEFAULT);
    // Taken off the bar since, HOME stays off; HOME TAB's picks come back as they were.
    s.tabBar &= ~(1 << PD_TAB_HOME);
    s.homeHidden = PD_HOME_CARD_MAP;
    s.homeShortcuts = PD_HOME_SHORTCUTS_SET | 1 << PD_TAB_STATES;
    assert(pd_settings_save(&s, path));
    struct pd_settings again;
    pd_settings_load(&again, path);
    assert(!(again.tabBar & (1 << PD_TAB_HOME)) && again.homeHidden == PD_HOME_CARD_MAP);
    assert(PD_HOME_SHORTCUTS(&again) == 1 << PD_TAB_STATES);
    // No pick at all: none of them.
    again.homeShortcuts = PD_HOME_SHORTCUTS_SET;
    assert(PD_HOME_SHORTCUTS(&again) == 0);
    remove(path);
}

int main(void) {
    test_every_size();
    test_shapes();
    test_tab_bar_gets_home();
    test_settings_file();
    puts("home: ok");
    return 0;
}
