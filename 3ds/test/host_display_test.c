/* Optional host scaling capability; default 3DS UI stays unchanged. */
#include "../core/pd_dex.h"
#include "../core/pd_gb.h"
#include "../core/pd_machines.h"
#include "../core/pd_tables.h"
#include "../core/pd_settings.h"
#include "../core/pd_ui_internal.h"
#include "../core/pd_screen_rows.h"
#include "../core/pd_layout_scope.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t pixels[512*384];
static bool has(const struct pd_ui* ui,int id) {
    for(int i=0;i<ui->hitCount;i++)if(ui->hits[i].id==id)return true;
    return false;
}
static const struct pd_host_info noHost={0};
static void tap(struct pd_ui* ui,int id) {
    for(int i=0;i<ui->hitCount;i++)if(ui->hits[i].id==id) {
        struct pd_hit h=ui->hits[i];pd_ui_touch(ui,h.x+1,h.y+1,true);pd_ui_touch(ui,h.x+1,h.y+1,false);return;
    }
    assert(!"no such hit");
}
static void test_dex_machine_tables(void) {
    static const uint8_t bulbasaur[] = {0x20, 0x07, 0x35, 0x84, 0x08, 0x1E, 0xE4, 0};
    uint8_t rom[256] = {0x08, 0x01, 0x51, 0x01, 0x60, 0x01, 0x5b, 0x01};
    rom[100] = 15; // HM01 CUT
    rom[10] = 92;  // TM06 TOXIC
    memcpy(rom + 136, bulbasaur, sizeof bulbasaur);
    struct pd_config cfg = {.dexTmhmMoves=0x08000000, .dexTmhm=0x08000080};
    struct pd_game game = {.rom=rom, .romSize=sizeof rom, .cfg=&cfg};
    struct pd_machine_move machines[58];
    assert(pd_machine_moves(&game, 1, machines, 58) == 19);
    assert(machines[0].number == 6 && !machines[0].hm && machines[0].move == 92);
    assert(machines[15].number == 1 && machines[15].hm && machines[15].move == 15);
    rom[100] = 0;
    assert(pd_machine_moves(&game, 1, machines, 58) == -1);

    const struct pd_dex_x layout = {.stride=8, .levelUpOff=0, .teachableOff=4};
    cfg.expansion = &layout;
    cfg.speciesInfo = 0x08000090;
    const uint8_t ptrs[] = {0xA0, 0, 0, 8, 0xB0, 0, 0, 8};
    const uint8_t level[] = {33, 0, 1, 0, 0xff, 0xff, 0, 0};
    const uint8_t teach[] = {15, 0, 15, 0, 92, 0, 0xff, 0xff};
    memcpy(rom + 0x98, ptrs, sizeof ptrs);
    memcpy(rom + 0xA0, level, sizeof level);
    memcpy(rom + 0xB0, teach, sizeof teach);
    struct pd_level_move learn[2];
    assert(pd_dex_level_moves(&game, 1, learn, 2) == 1);
    assert(learn[0].move == 33 && learn[0].level == 1);
    assert(pd_machine_moves(&game, 1, machines, 58) == 2);
    assert(machines[0].move == 15 && machines[0].number == 0 && machines[1].move == 92);
}

static void test_dex_evolutions(void) {
    uint8_t rom[160] = {[40]=4, [42]=16, [44]=2, [80]=4, [82]=32, [84]=3};
    struct pd_config cfg = {.dexEvolutions=0x08000000, .speciesCount=4};
    struct pd_game game = {.rom=rom, .romSize=sizeof rom, .cfg=&cfg, .guide=PD_GUIDE_EMERALD};
    struct pd_dex_evolution links[4];
    assert(pd_dex_evolutions(&game, 2, links, 4) == 2);
    assert(links[0].from == 1 && links[0].to == 2 && links[0].parameter == 16);
    assert(links[1].from == 2 && links[1].to == 3 && links[1].parameter == 32);
    game.guide = PD_GUIDE_EMERALD_LEGACY;
    assert(pd_dex_evolutions(&game, 2, links, 4) == -1);
    game.guide = PD_GUIDE_EMERALD;
    rom[42] = 15;
    assert(pd_dex_evolutions(&game, 2, links, 4) == -1);
}

static void test_crystal_guide(void) {
    struct pd_settings settings = {0};
    struct pd_ui ui;
    pd_ui_init(&ui, &settings);
    ui.tab = PD_TAB_GUIDE;
    ui.guideController = true;
    const struct pd_config cfg = {.gb=&pd_gb_crystal};
    const struct pd_game game = {.cfg=&cfg, .kind=PD_GAME_GB, .guide=PD_GUIDE_GB_CRYSTAL};
    const struct pd_snapshot snap = {.valid=true, .flagsOk=true};
    struct pd_canvas canvas;
    pd_canvas_init(&canvas, 341, 256, pixels);
    pd_ui_draw(&ui, &canvas, &game, &snap, &noHost);
    assert(ui.overlay == PD_OVERLAY_GUIDE_NOTICE);
    pd_ui_guide_control(&ui, 1, 0, true);
    assert(ui.overlay == PD_OVERLAY_NONE && settings.guideNotice);
    pd_ui_guide_control(&ui, 0, 1, false);
    assert(ui.guidePage == 0 && ui.guidePageFocus == 1);
    pd_ui_guide_control(&ui, 0, 0, true);
    assert(ui.guidePage == 1 && ui.guideRowFocus == -1);
    pd_ui_draw(&ui, &canvas, &game, &snap, &noHost);
    assert(has(&ui, HIT_GUIDE_ROW));
    pd_ui_guide_control(&ui, 1, 0, false);
    pd_ui_guide_control(&ui, 0, 0, true);
    assert(ui.guideOpen == 0 && ui.guideLevel == 1);
    assert(pd_ui_back(&ui) && ui.guideOpen == -1);
    // The default touch host still uses the same guide page and row hit targets.
    ui.guideController = false;
    pd_ui_draw(&ui, &canvas, &game, &snap, &noHost);
    tap(&ui, HIT_GUIDE_PAGE);
    assert(ui.guidePage == 0);
}

static const char* test_pocket_name(void* ctx, int pocket) {
    (void) ctx;
    const char* names[] = {"ALL", "KEY", "ITEMS", "BALLS"};
    return names[pocket];
}

static const char* test_bag_name(void* ctx, int item) {
    (void) ctx;
    const char* names[] = {"", "Antidote", "Potion", "X Attack"};
    return names[item];
}

static bool test_bag_item(void* ctx, int row, int* pocket, struct pd_item* out, bool* quantity) {
    *out = ((const struct pd_item*)ctx)[row];
    *pocket = row == 2 ? 3 : 2;
    *quantity = true;
    return true;
}

static void test_handheld_navigation(void) {
    struct pd_settings settings;
    pd_settings_defaults(&settings);
    struct pd_ui ui;
    pd_ui_init(&ui, &settings);
    ui.shoulderTabs = true;
    ui.tab = PD_TAB_SETTINGS;
    struct pd_game game = {0};
    struct pd_snapshot snap = {.valid=true};
    struct pd_host_info host = {
        .batteryPct=-1, .hideScreenMode=true, .frontendOwnsPlayback=true,
        .hasExpand=true, .expandGame=true, .hasHud=true, .hasQuickMenu=true, .hasButtonRows=true,
    };
    struct pd_canvas canvas;
    pd_canvas_init(&canvas, 240, 180, pixels);
    pd_ui_draw(&ui, &canvas, &game, &snap, &host);
    assert(ui.settingsNavId == HIT_SETTING + SETTING_ASPECT);
    assert(pd_ui_settings_control(&ui, 1, false));
    assert(ui.settingsNavId == HIT_SETTING + SETTING_HUD);
    assert(pd_ui_settings_control(&ui, 20, false));
    assert(ui.settingsNavId == HIT_SETTING + SETTING_TAB_BAR && ui.settingsScroll > 0);
    pd_ui_draw(&ui, &canvas, &game, &snap, &host);
    assert(has(&ui, ui.settingsNavId));
    assert(pd_ui_settings_control(&ui, 0, true) && ui.overlay == PD_OVERLAY_TAB_BAR);
    assert(pd_ui_back(&ui));
    assert(pd_ui_settings_control(&ui, -20, false) && ui.settingsScroll == 0);

    int button = -1;
    assert(pd_ui_map_control(&button, 2, 1, 0, false, false, false) == PD_MAP_MOVE);
    assert(pd_ui_map_control(&button, 2, 0, 0, false, true, false) == PD_MAP_IDLE && button == 0);
    assert(pd_ui_map_control(&button, 2, 1, 0, false, false, false) == PD_MAP_IDLE && button == 1);
    assert(pd_ui_map_control(&button, 2, 0, 0, true, false, false) == PD_MAP_CHOOSE);
    assert(pd_ui_map_control(&button, 2, 0, -1, false, false, false) == PD_MAP_IDLE && button == -1);
    assert(pd_ui_map_control(&button, 2, 0, 0, false, false, true) == PD_MAP_OPEN_PLACES);
}

// SCREEN rows per game type (pd_screen_rows.h): the table as the display audit has it, and the desktop's GB / GBA
// companion drawing SETTINGS > DISPLAY from it (FILTER there, GAME TOUCH only in a DS game).
static void test_screen_rows(void) {
    static const char* const want[PD_SCREEN_KINDS] = {
        [PD_SCREEN_GBA] = "filter grid brightness wing_room",
        [PD_SCREEN_GB] = "filter grid brightness wing_room",
        [PD_SCREEN_NDS] = "game_touch ds_layout touch_grows wing_room",
        [PD_SCREEN_N3DS] = "n3ds_layout touch_grows wing_room",
        [PD_SCREEN_NATIVE_3DS] = "n3ds_layout touch_grows wing_room",
        [PD_SCREEN_FAN] = "",
    };
    for (int kind = 0; kind < PD_SCREEN_KINDS; kind++) {
        char rows[200] = "";
        for (int row = 0; row < PD_SCREEN_ROWS; row++)
            if (pd_screen_row_shown(row, kind))
                snprintf(rows + strlen(rows), sizeof rows - strlen(rows), "%s%s", *rows ? " " : "", pd_screen_row_ids[row]);
        if (strcmp(rows, want[kind])) fprintf(stderr, "%s: %s, want %s\n", pd_screen_kind_ids[kind], rows, want[kind]);
        assert(!strcmp(rows, want[kind]));
    }
    assert(!pd_screen_row_shown(-1, PD_SCREEN_GBA) && !pd_screen_row_shown(PD_SROW_FILTER, PD_SCREEN_KINDS));
    struct pd_settings settings;
    pd_settings_defaults(&settings);
    struct pd_ui ui;
    pd_ui_init(&ui, &settings);
    struct pd_snapshot snap = {0};
    struct pd_game game = {0};
    struct pd_canvas c;
    pd_canvas_init(&c, 512, 384, pixels);
    for (int kind = 0; kind < PD_SCREEN_KINDS; kind++) {
        struct pd_host_info host = {.hideScreenMode = true, .fullSettings = true, .androidMenus = true, .hasOrientation = true,
                                    .hasDisplayFilter = pd_screen_row_shown(PD_SROW_FILTER, kind),
                                    .hasGameTouch = pd_screen_row_shown(PD_SROW_GAME_TOUCH, kind), .batteryPct = -1};
        ui.tab = PD_TAB_SETTINGS;
        ui.settingsPage = PAGE_DISPLAY;
        pd_ui_draw(&ui, &c, &game, &snap, &host);
        assert(has(&ui, HIT_SETTING + SETTING_ORIENTATION));
        assert(has(&ui, HIT_SETTING + SETTING_FILTER) == (kind == PD_SCREEN_GBA || kind == PD_SCREEN_GB));
        assert(has(&ui, HIT_SETTING + SETTING_GAME_TOUCH) == (kind == PD_SCREEN_NDS));
    }
}
// OVERWORLD (pd_overworld.h): the ids both apps share, the wings' balance (the mockup's splitWings, checked against it
// over every set of details and every pin), the pins, the scope keys, the one-time move from the HUD and the HUD page.
static void test_overworld(void) {
    static const char* const looks[PD_OVERWORLDS] = {"game_only", "details", "wings", "both"};
    static const char* const ids[PD_OW_DETAIL_COUNT] = {"party", "minimap", "repel", "wild", "bag", "pc", "money", "card"};
    static const int weights[PD_OW_DETAIL_COUNT] = {5, 3, 1, 2, 1, 1, 1, 1};
    for (int i = 0; i < PD_OVERWORLDS; i++) assert(!strcmp(pd_overworld_id(i), looks[i]));
    for (int d = 0; d < PD_OW_DETAIL_COUNT; d++) assert(!strcmp(pd_ow_detail_id(d), ids[d]) && pd_ow_weight(d) == weights[d]);
    assert(!strcmp(pd_overworld_name(PD_OW_DETAILS), "SINGLE SCREEN WITH DETAILS") && !strcmp(pd_ow_detail_name(PD_OWD_CARD), "TRAINER CARD"));
    assert(PD_OW_DEFAULT == PD_OW_DETAILS && !pd_overworld_offered(PD_OW_BOTH, false) && pd_overworld_offered(PD_OW_BOTH, true));
    assert(pd_overworld_in_use(PD_OW_BOTH, false) == PD_OW_DETAILS && pd_overworld_in_use(PD_OW_WINGS, false) == PD_OW_WINGS);
    // Each detail's wing section: the party is drawn on its own, TRAINER CARD as the badges and the play time.
    {
        int secs[2];
        assert(pd_ow_detail_sections(PD_OWD_PARTY, secs) == 0);
        assert(pd_ow_detail_sections(PD_OWD_MINIMAP, secs) == 1 && secs[0] == PD_WS_MAP);
        assert(pd_ow_detail_sections(PD_OWD_REPEL, secs) == 1 && secs[0] == PD_WS_REPEL);
        assert(pd_ow_detail_sections(PD_OWD_WILD, secs) == 1 && secs[0] == PD_WS_HERE);
        assert(pd_ow_detail_sections(PD_OWD_BAG, secs) == 1 && secs[0] == PD_WS_QUICK_BAG);
        assert(pd_ow_detail_sections(PD_OWD_PC, secs) == 1 && secs[0] == PD_WS_PC_BOX);
        assert(pd_ow_detail_sections(PD_OWD_MONEY, secs) == 1 && secs[0] == PD_WS_MONEY);
        assert(pd_ow_detail_sections(PD_OWD_CARD, secs) == 2 && secs[0] == PD_WS_BADGES && secs[1] == PD_WS_PLAY_TIME);
        assert(!strcmp(pd_wing_section_names[PD_WS_REPEL], "REPEL STEPS") && !strcmp(pd_wing_section_names[PD_WS_PC_BOX], "PC BOX"));
    }

    // Party, minimap and repel: the party alone on the left, the rest on the right.
    struct pd_ow_split sp;
    int three = 1 << PD_OWD_PARTY | 1 << PD_OWD_MINIMAP | 1 << PD_OWD_REPEL;
    pd_ow_split(three, 0, &sp);
    assert(sp.nLeft == 1 && sp.left[0] == PD_OWD_PARTY && sp.nRight == 2 && sp.right[0] == PD_OWD_MINIMAP && sp.right[1] == PD_OWD_REPEL);
    assert(sp.weightLeft == 5 && sp.weightRight == 4 && sp.side[PD_OWD_BAG] == PD_OW_AUTO);
    // The party kept on the right: the others go left, smallest first, until the sides are as even as they get.
    int sides = pd_ow_move(0, PD_OWD_PARTY, PD_OW_RIGHT);
    pd_ow_split(three, sides, &sp);
    assert(sp.side[PD_OWD_PARTY] == PD_OW_RIGHT && sp.side[PD_OWD_MINIMAP] == PD_OW_LEFT && sp.side[PD_OWD_REPEL] == PD_OW_LEFT);
    assert(sp.weightLeft == 4 && sp.weightRight == 5 && pd_ow_any_pinned(three, sides) && !pd_ow_any_pinned(1 << PD_OWD_BAG, sides));
    // The default six: the party, REPEL STEPS and PC BOX left, the minimap, WILD HERE and BAG right (7 and 6).
    pd_ow_split(PD_OW_DETAILS_DEFAULT, 0, &sp);
    assert(sp.side[PD_OWD_PARTY] == PD_OW_LEFT && sp.side[PD_OWD_REPEL] == PD_OW_LEFT && sp.side[PD_OWD_PC] == PD_OW_LEFT);
    assert(sp.side[PD_OWD_MINIMAP] == PD_OW_RIGHT && sp.side[PD_OWD_WILD] == PD_OW_RIGHT && sp.side[PD_OWD_BAG] == PD_OW_RIGHT);
    assert(sp.weightLeft == 7 && sp.weightRight == 6);
    // Pinning one doesn't reshuffle the rest: BAG kept left moves only what evens the sides.
    pd_ow_split(PD_OW_DETAILS_DEFAULT, pd_ow_move(0, PD_OWD_BAG, PD_OW_LEFT), &sp);
    assert(sp.side[PD_OWD_BAG] == PD_OW_LEFT && sp.side[PD_OWD_PARTY] == PD_OW_LEFT && sp.side[PD_OWD_MINIMAP] == PD_OW_RIGHT);
    assert(sp.weightLeft - sp.weightRight <= 1 && sp.weightRight - sp.weightLeft <= 1);
    // Nothing shown: empty wings. BALANCE ALL AUTOMATICALLY lets go of every pin.
    pd_ow_split(0, sides, &sp);
    assert(sp.nLeft == 0 && sp.nRight == 0 && sp.weightLeft == 0);
    assert(pd_ow_balance_all() == 0 && pd_ow_side_of(sides, PD_OWD_PARTY) == PD_OW_RIGHT && pd_ow_side_of(sides, PD_OWD_BAG) == PD_OW_AUTO);
    assert(pd_ow_side_of(pd_ow_with_side(sides, PD_OWD_PARTY, PD_OW_AUTO), PD_OWD_PARTY) == PD_OW_AUTO);

    // The scope keys: OVERWORLD per Global, console profile and game, with its details and pins.
    assert(!strcmp(pd_layout_key_id(PD_LAYOUT_OVERWORLD), "overworld") && !strcmp(pd_layout_key_id(PD_LAYOUT_OW_DETAILS), "details"));
    assert(!strcmp(pd_layout_key_id(PD_LAYOUT_OW_SIDES), "sides") && pd_layout_auto_above(PD_LAYOUT_OVERWORLD));
    assert(pd_layout_valid(PD_LAYOUT_OVERWORLD, PD_OW_BOTH) && !pd_layout_valid(PD_LAYOUT_OVERWORLD, PD_OVERWORLDS));
    assert(pd_layout_valid(PD_LAYOUT_OW_DETAILS, PD_OW_DETAILS_ALL) && !pd_layout_valid(PD_LAYOUT_OW_DETAILS, PD_OW_DETAILS_ALL + 1));
    struct pd_layout_scopes ls;
    int global[PD_LAYOUT_KEYS] = {[PD_LAYOUT_OVERWORLD] = PD_OW_DETAILS, [PD_LAYOUT_OW_DETAILS] = three};
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    pd_layout_set(&ls, PD_LAYOUT_OVERWORLD, PD_LEVEL_GAME, PD_OW_WINGS);
    pd_layout_set(&ls, PD_LAYOUT_OW_SIDES, PD_LEVEL_PROFILE, sides);
    int from = -1;
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OVERWORLD, &from) == PD_OW_WINGS && from == PD_LEVEL_GAME);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OW_SIDES, &from) == sides && from == PD_LEVEL_PROFILE);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OW_DETAILS, &from) == three && from == PD_LEVEL_GLOBAL);

    // The one-time move: COMPANION VIEW's WINGS, else the HUD's switch; the details from the HUD's parts.
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.overworld == PD_LAYOUT_FOLLOWS && st.owDetails == PD_OW_DETAILS_DEFAULT && st.owSides == 0);
    st.companionView = PD_VIEW_WINGS;
    pd_overworld_move(&st);
    assert(st.overworld == PD_OW_WINGS && st.owDetails == PD_OW_DETAILS_DEFAULT);
    st.companionView = PD_VIEW_WINDOW;
    st.hud = false;
    st.hudHidden = 1 << PD_HUD_PC | 1 << PD_HUD_BALLS;
    pd_overworld_move(&st);
    assert(st.overworld == PD_OW_GAME_ONLY && st.owDetails == (PD_OW_DETAILS_DEFAULT & ~(1 << PD_OWD_PC)));
    // The HUD follows OVERWORLD (BALLS, not a detail, keeps its own switch) ...
    st.overworld = PD_OW_DETAILS;
    st.owDetails = 1 << PD_OWD_MONEY;
    pd_ow_to_hud(&st);
    assert(st.hud && !(st.hudHidden >> PD_HUD_MONEY & 1) && st.hudHidden >> PD_HUD_PARTY & 1 && st.hudHidden >> PD_HUD_BALLS & 1);
    st.overworld = PD_OW_WINGS;
    pd_ow_to_hud(&st);
    assert(!st.hud);
    // ... and the HUD page's switch changes it.
    st.hud = true;
    pd_ow_from_hud(&st);
    assert(st.overworld == PD_OW_DETAILS && st.owDetails == 1 << PD_OWD_MONEY);
    st.hud = false;
    pd_ow_from_hud(&st);
    assert(st.overworld == PD_OW_GAME_ONLY);

    // A file from before OVERWORLD moves once; one written since keeps its own.
    const char* ini = "pd_overworld_test.ini";
    FILE* f = fopen(ini, "w");
    assert(f);
    fputs("hud=1\nhudhide=16\nview=1\n", f); // PC hidden
    fclose(f);
    pd_settings_defaults(&st);
    pd_settings_load(&st, ini);
    // (its SINGLE SCREEN WITH DETAILS, the old default, then follows AUTO: pd_auto_move)
    assert(st.owMoved && st.overworld == PD_LAYOUT_FOLLOWS && !(st.owDetails >> PD_OWD_PC & 1) && st.owDetails >> PD_OWD_BAG & 1);
    assert(st.autoMoved && st.hud);
    st.overworld = PD_OW_WINGS;
    st.owSides = sides;
    pd_settings_save(&st, ini);
    pd_settings_defaults(&st);
    pd_settings_load(&st, ini);
    assert(st.overworld == PD_OW_WINGS && st.owSides == sides && !st.hud);
    remove(ini);

    // The DETAILS page, with no levels: a tap turns a detail off, LEFT keeps one on the left, BALANCE ALL lets go.
    struct pd_ui ui;
    pd_settings_defaults(&st);
    pd_ui_init(&ui, &st);
    ui_ow_details_act(&ui, PD_OWD_PC);
    assert(!(st.owDetails >> PD_OWD_PC & 1) && st.hudHidden >> PD_HUD_PC & 1);
    assert(!ui_ow_details_move(&ui, PD_OWD_MONEY, -1)); // off: nothing to move
    assert(ui_ow_details_move(&ui, PD_OWD_MINIMAP, -1) && pd_ow_side_of(st.owSides, PD_OWD_MINIMAP) == PD_OW_LEFT);
    ui_ow_details_act(&ui, PD_OW_DETAIL_COUNT);
    assert(st.owSides == 0);
}
// The AUTO layout's picks (pd_layout_set_auto): OVERWORLD and BATTLE follow AUTO until one is picked, as COMPANION OPENS
// AS does; the looks in use, R3 and the HUD go by AUTO's pick; the old defaults move to AUTO once.
static void test_auto_follow(void) {
    // Before the host says: the defaults from before AUTO.
    assert(pd_layout_auto(PD_LAYOUT_OPENS) == PD_OPENS_SIDE_RIGHT && pd_layout_auto(PD_LAYOUT_OVERWORLD) == PD_OW_DETAILS);
    assert(pd_layout_auto(PD_LAYOUT_BATTLE) == PD_BT_WINGS && pd_layout_auto(PD_LAYOUT_VIEW) == 0);
    assert(pd_layout_auto_above(PD_LAYOUT_BATTLE) && !pd_layout_auto_above(PD_LAYOUT_OW_DETAILS));
    pd_layout_set_auto(PD_LAYOUT_OVERWORLD, PD_OW_WINGS);
    pd_layout_set_auto(PD_LAYOUT_BATTLE, PD_BT_CARDS);
    pd_layout_set_auto(PD_LAYOUT_BATTLE, PD_BATTLES); // not a look: kept as it was
    pd_layout_set_auto(PD_LAYOUT_VIEW, 3);            // not a key that follows AUTO
    assert(pd_layout_auto(PD_LAYOUT_OVERWORLD) == PD_OW_WINGS && pd_layout_auto(PD_LAYOUT_BATTLE) == PD_BT_CARDS);
    assert(pd_layout_auto(PD_LAYOUT_VIEW) == 0);
    assert(pd_layout_resolved(PD_LAYOUT_OVERWORLD, PD_LAYOUT_FOLLOWS) == PD_OW_WINGS);
    assert(pd_layout_resolved(PD_LAYOUT_OVERWORLD, PD_OW_GAME_ONLY) == PD_OW_GAME_ONLY);
    // The looks in use, and R3's tap from the one shown.
    assert(pd_overworld_in_use(PD_LAYOUT_FOLLOWS, false) == PD_OW_WINGS && pd_battle_in_use(PD_LAYOUT_FOLLOWS, false) == PD_BT_CARDS);
    assert(pd_r3_tap_overworld(PD_LAYOUT_FOLLOWS) == PD_OW_DETAILS && pd_r3_tap_battle(PD_LAYOUT_FOLLOWS) == PD_BT_WINGS);
    pd_layout_set_auto(PD_LAYOUT_OVERWORLD, PD_OW_BOTH);
    assert(pd_overworld_in_use(PD_LAYOUT_FOLLOWS, false) == PD_OW_DETAILS && pd_overworld_in_use(PD_LAYOUT_FOLLOWS, true) == PD_OW_BOTH);
    pd_layout_set_auto(PD_LAYOUT_OVERWORLD, PD_OW_WINGS);

    // The levels: Global follows AUTO until it has a look of its own, and a game's own look beats AUTO.
    struct pd_layout_scopes ls;
    int global[PD_LAYOUT_KEYS] = {[PD_LAYOUT_OVERWORLD] = PD_LAYOUT_FOLLOWS, [PD_LAYOUT_BATTLE] = PD_LAYOUT_FOLLOWS};
    pd_layout_begin(&ls, global, PD_LPROFILE_GB, true);
    int from = -2;
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OVERWORLD, &from) == PD_LAYOUT_FOLLOWS && from == PD_LEVEL_AUTO);
    assert(!pd_layout_own(&ls, PD_LAYOUT_BATTLE, PD_LEVEL_GLOBAL));
    pd_layout_set(&ls, PD_LAYOUT_BATTLE, PD_LEVEL_PROFILE, PD_BT_SAME);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_BATTLE, &from) == PD_BT_SAME && from == PD_LEVEL_PROFILE);
    assert(pd_layout_above(&ls, PD_LEVEL_GLOBAL) == PD_LEVEL_AUTO);
    pd_layout_set(&ls, PD_LAYOUT_OVERWORLD, PD_LEVEL_GLOBAL, PD_OW_GAME_ONLY);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OVERWORLD, &from) == PD_OW_GAME_ONLY && from == PD_LEVEL_GLOBAL);
    pd_layout_set(&ls, PD_LAYOUT_OVERWORLD, PD_LEVEL_GLOBAL, PD_LAYOUT_FOLLOWS); // FOLLOW AUTO AGAIN
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OVERWORLD, &from) == PD_LAYOUT_FOLLOWS && from == PD_LEVEL_AUTO);

    // The HUD goes by AUTO's pick, and its switch left alone leaves OVERWORLD following AUTO.
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.autoMoved && st.overworld == PD_LAYOUT_FOLLOWS && st.battle == PD_LAYOUT_FOLLOWS);
    pd_ow_to_hud(&st);
    assert(!st.hud); // AUTO's WINGS
    pd_ow_from_hud(&st);
    assert(st.overworld == PD_LAYOUT_FOLLOWS);
    st.hud = true; // the switch turned on: a pick of its own
    pd_ow_from_hud(&st);
    assert(st.overworld == PD_OW_DETAILS);

    // The one-time move: a file from before AUTO had the old defaults as looks; they follow AUTO now, any other look
    // stays. A file written since keeps even SINGLE SCREEN WITH DETAILS, picked after.
    const char* ini = "pd_auto_test.ini";
    FILE* f = fopen(ini, "w");
    assert(f);
    fprintf(f, "opensmoved=1\nowmoved=1\nbtmoved=1\noverworld=%d\nbattle=%d\n", PD_OW_DETAILS, PD_BT_WINGS);
    fclose(f);
    pd_settings_load(&st, ini);
    assert(st.autoMoved && st.overworld == PD_LAYOUT_FOLLOWS && st.battle == PD_LAYOUT_FOLLOWS);
    f = fopen(ini, "w");
    assert(f);
    fprintf(f, "opensmoved=1\nowmoved=1\nbtmoved=1\noverworld=%d\nbattle=%d\n", PD_OW_WINGS, PD_BT_SAME);
    fclose(f);
    pd_settings_load(&st, ini);
    assert(st.overworld == PD_OW_WINGS && st.battle == PD_BT_SAME);
    st.overworld = PD_OW_DETAILS;
    st.battle = PD_LAYOUT_FOLLOWS;
    pd_settings_save(&st, ini);
    pd_settings_load(&st, ini);
    assert(st.overworld == PD_OW_DETAILS && st.battle == PD_LAYOUT_FOLLOWS);
    remove(ini);

    pd_layout_set_auto(PD_LAYOUT_OVERWORLD, PD_OW_DETAILS); // as before, for the tests after
    pd_layout_set_auto(PD_LAYOUT_BATTLE, PD_BT_WINGS);
}

// ASPECT follows AUTO on the desktop (pd_settings_expand_default) until it's picked: the one-time move takes only an
// EXPAND picked before AUTO (the old default), the row reads AUTO: <pick>, FOLLOW AUTO AGAIN lets go of a pick.
static void test_auto_aspect(void) {
    const bool wasDefault = pd_settings_expand_default;
    pd_settings_expand_default = true;
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.screensMoved && !st.aspectPicked && st.aspect == PD_ASPECT_EXPAND);
    const char* ini = "pd_auto_aspect_test.ini";
    static const struct { const char* text; bool picked; int aspect; } files[] = {
        {"aspect=1\naspectpicked=1\n", false, PD_ASPECT_EXPAND},                 // the old default: AUTO now
        {"aspect=0\naspectpicked=1\n", true, PD_ASPECT_ORIGINAL},                // any other pick stays
        {"aspect=2\naspectpicked=1\n", true, PD_ASPECT_ZOOM_OUT},
        {"aspect=1\naspectpicked=1\nscreensmoved=1\n", true, PD_ASPECT_EXPAND}, // picked since AUTO came
        {"aspect=0\naspectpicked=0\n", false, PD_ASPECT_EXPAND},                 // never picked: AUTO as before
    };
    for (unsigned i = 0; i < sizeof files / sizeof files[0]; i++) {
        FILE* f = fopen(ini, "w");
        assert(f);
        fputs(files[i].text, f);
        fclose(f);
        pd_settings_load(&st, ini);
        assert(st.screensMoved && st.aspectPicked == files[i].picked && st.aspect == files[i].aspect);
        pd_settings_save(&st, ini); // written since: the move doesn't come again
        pd_settings_load(&st, ini);
        assert(st.screensMoved && st.aspectPicked == files[i].picked && st.aspect == files[i].aspect);
    }
    remove(ini);

    // The rows: AUTO: <pick> while it follows (no FOLLOW AUTO AGAIN), the pick and FOLLOW AUTO AGAIN once picked; a
    // tap on it gives the host's AUTO pick back.
    pd_settings_defaults(&st);
    st.aspect = PD_ASPECT_ORIGINAL; // the host keeps AUTO's pick here: upright, ORIGINAL
    struct pd_ui ui;
    pd_ui_init(&ui, &st);
    ui.tab = PD_TAB_SETTINGS;
    struct pd_snapshot snap = {0};
    struct pd_game game = {0};
    struct pd_canvas c;
    pd_canvas_init(&c, 512, 384, pixels);
    struct pd_host_info host = {.hasExpand = true, .expandGame = true, .aspectAuto = true, .autoAspect = PD_ASPECT_EXPAND,
                                .batteryPct = -1};
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_ASPECT) && !has(&ui, HIT_SETTING + SETTING_ASPECT_FOLLOW));
    st.aspect = PD_ASPECT_ZOOM_OUT;
    st.aspectPicked = true;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_ASPECT_FOLLOW));
    tap(&ui, HIT_SETTING + SETTING_ASPECT_FOLLOW);
    assert(!st.aspectPicked && st.aspect == PD_ASPECT_EXPAND);
    // A host without AUTO's ASPECT (the 3DS) has neither.
    host.aspectAuto = false;
    st.aspectPicked = true;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_ASPECT) && !has(&ui, HIT_SETTING + SETTING_ASPECT_FOLLOW));
    pd_settings_expand_default = wasDefault;
}

// BATTLE (pd_battle.h): its looks and ids, BATTLE WINGS' details balanced by weight and kept on a side, FULL SCREEN
// CARDS' places (four cards in six, a drop on a taken place swaps), the one-time move from COMPANION VIEW, R3's tap
// and hold, and the settings pages.
static void test_battle(void) {
    static const char* const looks[PD_BATTLES] = {"wings", "cards", "same"};
    static const char* const ids[PD_BT_DETAIL_COUNT] = {"foe", "moves", "side", "party_hp", "caught", "field"};
    static const int weights[PD_BT_DETAIL_COUNT] = {3, 3, 2, 1, 1, 1};
    static const char* const cardIds[PD_BT_CARD_COUNT] = {"foe", "side", "commands", "moves"};
    static const char* const slotIds[PD_BT_SLOT_COUNT] = {"top_left", "top_middle", "top_right", "bottom_left",
                                                          "bottom_middle", "bottom_right"};
    for (int i = 0; i < PD_BATTLES; i++) assert(!strcmp(pd_battle_id(i), looks[i]));
    for (int d = 0; d < PD_BT_DETAIL_COUNT; d++) assert(!strcmp(pd_bt_detail_id(d), ids[d]) && pd_bt_weight(d) == weights[d]);
    for (int k = 0; k < PD_BT_CARD_COUNT; k++) assert(!strcmp(pd_bt_card_id(k), cardIds[k]));
    for (int k = 0; k < PD_BT_SLOT_COUNT; k++) assert(!strcmp(pd_bt_slot_id(k), slotIds[k]));
    assert(!strcmp(pd_battle_name(PD_BT_CARDS), "FULL SCREEN CARDS") && PD_BT_DEFAULT == PD_BT_WINGS);
    // NDS: BATTLE WINGS only while one screen shows; two screens give the cards.
    assert(pd_battle_in_use(PD_BT_WINGS, false) == PD_BT_WINGS && pd_battle_in_use(PD_BT_WINGS, true) == PD_BT_CARDS);
    assert(pd_battle_in_use(PD_BT_SAME, true) == PD_BT_SAME && pd_battle_in_use(PD_BT_CARDS, false) == PD_BT_CARDS);

    // The defaults: all six; the party, your side and SPEED on the left, the foe, your moves and CAUGHT on the right.
    struct pd_ow_split split;
    pd_bt_split(PD_BT_DETAILS_DEFAULT, 0, &split);
    assert(PD_BT_DETAILS_DEFAULT == PD_BT_DETAILS_ALL);
    assert(split.nLeft == 3 && split.nRight == 3 && split.weightLeft == 8 && split.weightRight == 8);
    assert(split.side[PD_BTD_PARTY_HP] == PD_OW_LEFT && split.side[PD_BTD_SIDE] == PD_OW_LEFT &&
           split.side[PD_BTD_FIELD] == PD_OW_LEFT);
    assert(split.side[PD_BTD_FOE] == PD_OW_RIGHT && split.side[PD_BTD_MOVES] == PD_OW_RIGHT &&
           split.side[PD_BTD_CAUGHT] == PD_OW_RIGHT);
    // A detail kept on the left stays there whatever the balance says; BALANCE ALL lets go.
    int sides = pd_ow_move(0, PD_BTD_MOVES, PD_OW_LEFT);
    pd_bt_split(PD_BT_DETAILS_ALL, sides, &split);
    assert(split.side[PD_BTD_MOVES] == PD_OW_LEFT && pd_bt_any_pinned(PD_BT_DETAILS_ALL, sides));
    assert(!pd_bt_any_pinned(PD_BT_DETAILS_ALL & ~(1 << PD_BTD_MOVES), sides));

    // Card places: 0 is the defaults (foe top left, your side top right, commands bottom left, moves bottom right).
    assert(pd_bt_card_slot(0, PD_BTC_FOE) == PD_BTS_TOP_LEFT && pd_bt_card_slot(0, PD_BTC_SIDE) == PD_BTS_TOP_RIGHT);
    assert(pd_bt_card_slot(0, PD_BTC_COMMANDS) == PD_BTS_BOTTOM_LEFT && pd_bt_card_slot(0, PD_BTC_MOVES) == PD_BTS_BOTTOM_RIGHT);
    assert(pd_bt_card_at(0, PD_BTS_TOP_MIDDLE) == -1 && pd_bt_card_at(0, PD_BTS_TOP_RIGHT) == PD_BTC_SIDE);
    assert(!pd_bt_cards_moved(0) && !pd_bt_cards_moved(pd_bt_cards_default()));
    // To an empty place: it moves, the rest stay.
    int c = pd_bt_put_card(0, PD_BTC_FOE, PD_BTS_TOP_MIDDLE);
    assert(pd_bt_card_slot(c, PD_BTC_FOE) == PD_BTS_TOP_MIDDLE && pd_bt_card_at(c, PD_BTS_TOP_LEFT) == -1 && pd_bt_cards_moved(c));
    assert(pd_bt_card_slot(c, PD_BTC_SIDE) == PD_BTS_TOP_RIGHT);
    // Onto a taken place: the two swap.
    c = pd_bt_put_card(c, PD_BTC_FOE, PD_BTS_BOTTOM_RIGHT);
    assert(pd_bt_card_slot(c, PD_BTC_FOE) == PD_BTS_BOTTOM_RIGHT && pd_bt_card_slot(c, PD_BTC_MOVES) == PD_BTS_TOP_MIDDLE);
    // A bad drop or a broken packing changes nothing / reads as the defaults.
    assert(pd_bt_put_card(c, PD_BTC_FOE, -1) == c && pd_bt_put_card(c, PD_BTC_FOE, PD_BT_SLOT_COUNT) == c);
    int broken = 0; // two cards in one place
    for (int k = 0; k < PD_BT_CARD_COUNT; k++) broken |= (PD_BTS_TOP_LEFT + 1) << (3 * k);
    assert(pd_bt_card_slot(broken, PD_BTC_SIDE) == PD_BTS_TOP_RIGHT);
    // Moving a card back where it started gives the defaults again.
    c = pd_bt_put_card(pd_bt_put_card(0, PD_BTC_SIDE, PD_BTS_TOP_MIDDLE), PD_BTC_SIDE, PD_BTS_TOP_RIGHT);
    assert(!pd_bt_cards_moved(c));
    // Every packing lies in the scope key's range.
    assert(pd_bt_put_card(0, PD_BTC_MOVES, PD_BTS_BOTTOM_MIDDLE) < PD_BT_CARDS_COUNT);

    // The one-time move: FULL SCREEN to the cards, BATTLE WINGS and WINGS to the wings, the rest SAME AS OVERWORLD.
    assert(pd_battle_move(PD_VIEW_FULL_SCREEN) == PD_BT_CARDS && pd_battle_move(PD_VIEW_BATTLE_WINGS) == PD_BT_WINGS);
    assert(pd_battle_move(PD_VIEW_WINGS) == PD_BT_WINGS && pd_battle_move(PD_VIEW_WINDOW) == PD_BT_SAME);
    assert(pd_battle_move(PD_VIEW_GLASS_DRAWER) == PD_BT_SAME && pd_battle_move(PD_VIEW_STEP_BACK) == PD_BT_SAME);
    assert(pd_battle_move(PD_VIEW_SIDE_PANEL) == PD_BT_SAME);

    // R3: let go short of the hold a tap, held to it a hold (whether or not it's let go), nothing while still short.
    assert(pd_r3_press(100, false) == PD_R3_TAP && pd_r3_press(PD_R3_HOLD_MS - 1, false) == PD_R3_TAP);
    assert(pd_r3_press(100, true) == PD_R3_NOTHING && pd_r3_press(PD_R3_HOLD_MS, true) == PD_R3_HOLD);
    assert(pd_r3_press(PD_R3_HOLD_MS + 500, false) == PD_R3_HOLD);
    assert(pd_r3_tap_battle(PD_BT_WINGS) == PD_BT_CARDS && pd_r3_tap_battle(PD_BT_CARDS) == PD_BT_WINGS);
    assert(pd_r3_tap_battle(PD_BT_SAME) == PD_BT_WINGS);
    assert(pd_r3_tap_overworld(PD_OW_WINGS) == PD_OW_DETAILS && pd_r3_tap_overworld(PD_OW_DETAILS) == PD_OW_WINGS);
    assert(pd_r3_tap_overworld(PD_OW_GAME_ONLY) == PD_OW_WINGS && pd_r3_tap_overworld(PD_OW_BOTH) == PD_OW_WINGS);

    // Settings: the defaults, a file from before BATTLE moves once, one written since keeps its own.
    struct pd_settings st;
    pd_settings_defaults(&st);
    assert(st.battle == PD_LAYOUT_FOLLOWS && st.btDetails == PD_BT_DETAILS_DEFAULT && st.btSides == 0 && st.btCards == 0);
    const char* ini = "pd_battle_test.ini";
    FILE* f = fopen(ini, "w");
    assert(f);
    fprintf(f, "view=%d\n", PD_VIEW_FULL_SCREEN);
    fclose(f);
    pd_settings_load(&st, ini);
    assert(st.btMoved && st.battle == PD_BT_CARDS);
    st.battle = PD_BT_SAME;
    st.btSides = sides;
    st.btCards = pd_bt_put_card(0, PD_BTC_FOE, PD_BTS_TOP_MIDDLE);
    st.btDetails = 1 << PD_BTD_FOE; // one detail: saved as btdetails2, it comes back as it was
    pd_settings_save(&st, ini);
    pd_settings_defaults(&st);
    pd_settings_load(&st, ini);
    assert(st.battle == PD_BT_SAME && st.btSides == sides && st.btDetails == 1 << PD_BTD_FOE);
    assert(pd_bt_card_slot(st.btCards, PD_BTC_FOE) == PD_BTS_TOP_MIDDLE);
    // A list from before YOUR SIDE and SPEED were on (btdetails) gets them once.
    f = fopen(ini, "w");
    assert(f);
    fprintf(f, "btmoved=1\nbtdetails=%d\n", 1 << PD_BTD_FOE);
    fclose(f);
    pd_settings_defaults(&st);
    pd_settings_load(&st, ini);
    assert(st.btDetails == (1 << PD_BTD_FOE | PD_BT_DETAILS_NEW));
    remove(ini);
    // The scope keys the Android app shares.
    assert(!strcmp(pd_layout_key_id(PD_LAYOUT_BATTLE), "battle") && !strcmp(pd_layout_key_id(PD_LAYOUT_BT_CARDS), "cards"));
    assert(!strcmp(pd_layout_key_id(PD_LAYOUT_BT_DETAILS), "battle_details") &&
           !strcmp(pd_layout_key_id(PD_LAYOUT_BT_SIDES), "battle_sides"));

    // The pages, with no levels: a tap turns a detail on, LEFT keeps one there, BALANCE ALL lets go; A steps a card on
    // and PUT THE CARDS BACK puts them back.
    struct pd_ui ui;
    pd_settings_defaults(&st);
    pd_ui_init(&ui, &st);
    ui_bt_details_act(&ui, PD_BTD_FIELD); // on at first: a tap turns it off
    assert(!(st.btDetails >> PD_BTD_FIELD & 1));
    ui_bt_details_act(&ui, PD_BTD_SIDE);
    assert(!ui_bt_details_move(&ui, PD_BTD_SIDE, -1)); // off: nothing to move
    assert(ui_bt_details_move(&ui, PD_BTD_FOE, 1) && pd_ow_side_of(st.btSides, PD_BTD_FOE) == PD_OW_RIGHT);
    ui_bt_details_act(&ui, PD_BT_DETAIL_COUNT);
    assert(st.btSides == 0);
    ui_bt_cards_act(&ui, PD_BTC_FOE);
    assert(pd_bt_card_slot(st.btCards, PD_BTC_FOE) == PD_BTS_TOP_MIDDLE);
    ui_bt_cards_act(&ui, PD_BTC_FOE); // onto your side's place: they swap
    assert(pd_bt_card_slot(st.btCards, PD_BTC_FOE) == PD_BTS_TOP_RIGHT && pd_bt_card_slot(st.btCards, PD_BTC_SIDE) == PD_BTS_TOP_MIDDLE);
    ui_bt_cards_act(&ui, PD_BT_CARD_COUNT);
    assert(!pd_bt_cards_moved(st.btCards));
}
// LAYOUT FOR (pd_layout_scope.h): the most specific level with a value wins, a level follows the one above until it
// has its own and can follow it again, THIS GAME ONLY's COMPANION VIEW moves in once, and the rows change the levels.
static void test_layout_scopes(void) {
    // The ids the Android app shares (companion/LayoutScopes.kt reads them from the header and from here).
    static const char* const ids[PD_LPROFILES] = {"gba", "gb", "nds", "3ds", "fan"};
    for (int p = 0; p < PD_LPROFILES; p++) assert(!strcmp(pd_layout_profile_id(p), ids[p]));
    assert(!strcmp(pd_layout_profile_name(PD_LPROFILE_GB), "GB/GBC") && !strcmp(pd_layout_profile_name(PD_LPROFILE_FAN), "FAN RPG"));
    assert(!strcmp(pd_layout_level_id(PD_LEVEL_GAME), "game") && !strcmp(pd_layout_key_id(PD_LAYOUT_VIEW), "view"));
    assert(pd_layout_profile_of_kind(PD_SCREEN_N3DS) == PD_LPROFILE_3DS && pd_layout_profile_of_kind(PD_SCREEN_NATIVE_3DS) == PD_LPROFILE_3DS);
    assert(pd_layout_profile_of_kind(PD_SCREEN_FAN) == PD_LPROFILE_FAN && pd_layout_profile_of_kind(PD_SCREEN_KINDS) == -1);

    // Resolution: Global, then the profile, then the game.
    struct pd_layout_scopes ls;
    int global[PD_LAYOUT_KEYS] = {[PD_LAYOUT_VIEW] = PD_VIEW_BATTLE_WINGS};
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    int from = -1;
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, &from) == PD_VIEW_BATTLE_WINGS && from == PD_LEVEL_GLOBAL);
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE, PD_VIEW_WINGS);
    assert(ls.profileDirty && !ls.gameDirty);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, &from) == PD_VIEW_WINGS && from == PD_LEVEL_PROFILE);
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME, PD_VIEW_FULL_SCREEN);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, &from) == PD_VIEW_FULL_SCREEN && from == PD_LEVEL_GAME);
    // Each level as its row shows it: Global's own, the profile's own, the game's own.
    assert(pd_layout_value_at(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GLOBAL, &from) == PD_VIEW_BATTLE_WINGS && from == PD_LEVEL_GLOBAL);
    assert(pd_layout_value_at(&ls, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE, &from) == PD_VIEW_WINGS && from == PD_LEVEL_PROFILE);
    // Global changing doesn't reach past a level with its own.
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GLOBAL, PD_VIEW_WINDOW);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, NULL) == PD_VIEW_FULL_SCREEN);
    // The game follows its profile again, then the profile Global.
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME, PD_LAYOUT_FOLLOWS);
    assert(!pd_layout_own(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME));
    assert(pd_layout_value_at(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME, &from) == PD_VIEW_WINGS && from == PD_LEVEL_PROFILE);
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE, PD_LAYOUT_FOLLOWS);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, &from) == PD_VIEW_WINDOW && from == PD_LEVEL_GLOBAL);
    // A bad value isn't kept: Global keeps its own, a profile follows.
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GLOBAL, PD_COMPANION_VIEWS);
    assert(ls.global[PD_LAYOUT_VIEW] == PD_VIEW_WINDOW);
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE, 99);
    assert(!pd_layout_own(&ls, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE));

    // LAYOUT FOR's levels: all three in a game, Global and the profile in the library's profile pick, Global alone.
    char name[40];
    ls.editing = PD_LEVEL_GLOBAL;
    assert(pd_layout_next_level(&ls) == PD_LEVEL_PROFILE);
    ls.editing = PD_LEVEL_PROFILE;
    assert(pd_layout_next_level(&ls) == PD_LEVEL_GAME);
    ls.editing = PD_LEVEL_GAME;
    assert(pd_layout_next_level(&ls) == PD_LEVEL_GLOBAL);
    assert(!strcmp(pd_layout_level_name(&ls, PD_LEVEL_PROFILE, name, sizeof name), "GBA PROFILE"));
    assert(!strcmp(pd_layout_level_name(&ls, PD_LEVEL_GAME, name, sizeof name), "THIS GAME"));
    pd_layout_begin(&ls, global, PD_LPROFILE_NDS, false);
    assert(!pd_layout_level_there(&ls, PD_LEVEL_GAME) && pd_layout_next_level(&ls) == PD_LEVEL_PROFILE);
    ls.editing = PD_LEVEL_PROFILE;
    assert(pd_layout_next_level(&ls) == PD_LEVEL_GLOBAL);
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME, PD_VIEW_WINGS); // no game: nothing to set
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, NULL) == PD_VIEW_BATTLE_WINGS);
    pd_layout_begin(&ls, global, -1, false);
    assert(pd_layout_next_level(&ls) == PD_LEVEL_GLOBAL);
    assert(!strcmp(pd_layout_level_name(&ls, PD_LEVEL_GLOBAL, name, sizeof name), "GLOBAL"));

    // The one-time move: THIS GAME ONLY's own view and opening become the game's, once; ones the levels above give stay
    // theirs. A view that's an opening now comes in as GAME ONLY.
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    assert(pd_layout_move_in(&ls, PD_VIEW_FULL_SCREEN, PD_OPENS_SIDE_LEFT) && ls.game.moved && ls.gameDirty);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, &from) == PD_VIEW_FULL_SCREEN && from == PD_LEVEL_GAME);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OPENS, &from) == PD_OPENS_SIDE_LEFT && from == PD_LEVEL_GAME);
    assert(!pd_layout_move_in(&ls, PD_VIEW_WINGS, PD_OPENS_OVERLAY) && pd_layout_in_use(&ls, PD_LAYOUT_VIEW, NULL) == PD_VIEW_FULL_SCREEN);
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    assert(pd_layout_move_in(&ls, PD_VIEW_BATTLE_WINGS, PD_OPENS_AUTO) && ls.game.moved); // as Global: nothing of its own
    assert(!pd_layout_own(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME) && !pd_layout_own(&ls, PD_LAYOUT_OPENS, PD_LEVEL_GAME));
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    assert(pd_layout_move_in(&ls, PD_VIEW_STEP_BACK, PD_OPENS_AUTO));
    assert(pd_layout_in_use(&ls, PD_LAYOUT_VIEW, NULL) == PD_VIEW_WINDOW);
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    assert(!pd_layout_move_in(&ls, -1, PD_OPENS_AUTO) && !ls.game.moved); // no THIS GAME ONLY file
    // LAYOUT FOR starts where the view in use comes from, so a change shows at once.
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_PROFILE, PD_VIEW_WINGS);
    assert(pd_layout_start_level(&ls) == PD_LEVEL_PROFILE);

    // A level's file: written, read back, a bad line skipped; with nothing of its own it goes.
    const char* path = "pd-layout-scope-test.ini";
    struct pd_layout_layer layer, back;
    pd_layout_layer_clear(&layer);
    layer.v[PD_LAYOUT_VIEW] = PD_VIEW_WINGS;
    layer.v[PD_LAYOUT_OPENS] = PD_OPENS_FULL_SCREEN;
    layer.moved = true;
    assert(pd_layout_layer_save(path, &layer));
    assert(pd_layout_layer_load(path, &back) && back.v[PD_LAYOUT_VIEW] == PD_VIEW_WINGS && back.moved);
    assert(back.v[PD_LAYOUT_OPENS] == PD_OPENS_FULL_SCREEN);
    layer.v[PD_LAYOUT_OPENS] = PD_LAYOUT_FOLLOWS;
    layer.v[PD_LAYOUT_VIEW] = PD_VIEW_GLASS_DRAWER; // an old view in a level's file: GAME ONLY
    assert(pd_layout_layer_save(path, &layer));
    assert(pd_layout_layer_load(path, &back) && back.v[PD_LAYOUT_VIEW] == PD_VIEW_WINDOW);
    FILE* f = fopen(path, "w");
    fputs("view=42\nopens=9\nmoved=0\nother=1\n", f);
    fclose(f);
    assert(pd_layout_layer_load(path, &back) && back.v[PD_LAYOUT_VIEW] == PD_LAYOUT_FOLLOWS && !back.moved);
    assert(pd_layout_layer_empty(&back));
    assert(pd_layout_layer_save(path, &back) && !fopen(path, "r"));
    assert(!pd_layout_layer_load(path, &back) && pd_layout_layer_empty(&back));
    layer.v[PD_LAYOUT_VIEW] = PD_LAYOUT_FOLLOWS; // moved alone still keeps its file: the move isn't made again
    assert(pd_layout_layer_save(path, &layer) && pd_layout_layer_load(path, &back) && back.moved);
    remove(path);

    // The rows: LAYOUT FOR steps the level, COMPANION VIEW's pick goes to that level, FOLLOW lets it go again.
    static uint32_t tall[512 * 3000];
    struct pd_settings settings;
    pd_settings_defaults(&settings);
    struct pd_ui ui;
    pd_ui_init(&ui, &settings);
    struct pd_snapshot snap = {0};
    struct pd_game game = {0};
    struct pd_canvas c;
    pd_canvas_init(&c, 512, 3000, tall);
    pd_layout_begin(&ls, global, PD_LPROFILE_GBA, true);
    settings.companionView = pd_layout_in_use(&ls, PD_LAYOUT_VIEW, NULL);
    struct pd_host_info host = {.hideScreenMode = true, .fullSettings = true, .androidMenus = true, .hasCompanionView = true,
                                .batteryPct = -1};
    ui.tab = PD_TAB_SETTINGS;
    ui.settingsPage = PAGE_HOME;
    pd_ui_draw(&ui, &c, &game, &snap, &host); // no levels: COMPANION VIEW alone, as before
    assert(has(&ui, HIT_SETTING + SETTING_VIEW) && !has(&ui, HIT_SETTING + SETTING_LAYOUT_FOR));
    host.layoutScopes = &ls;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_LAYOUT_FOR) && !has(&ui, HIT_SETTING + SETTING_LAYOUT_FOLLOW));
    tap(&ui, HIT_SETTING + SETTING_LAYOUT_FOR);
    tap(&ui, HIT_SETTING + SETTING_LAYOUT_FOR);
    assert(ls.editing == PD_LEVEL_GAME);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_SETTING + SETTING_VIEW);
    assert(ui.overlay == PD_OVERLAY_PICK_VIEW);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_OPTION + 2); // the listed views: BATTLE WINGS, GAME ONLY, WINGS, FULL SCREEN
    assert(ui.overlay == PD_OVERLAY_NONE && pd_ui_take_action(&ui) == PD_ACTION_SETTINGS_CHANGED);
    assert(pd_layout_own(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME) && ls.game.v[PD_LAYOUT_VIEW] == PD_VIEW_WINGS);
    assert(ls.global[PD_LAYOUT_VIEW] == PD_VIEW_BATTLE_WINGS && settings.companionView == PD_VIEW_WINGS);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_LAYOUT_FOLLOW));
    tap(&ui, HIT_SETTING + SETTING_LAYOUT_FOLLOW);
    assert(pd_ui_take_action(&ui) == PD_ACTION_SETTINGS_CHANGED);
    assert(!pd_layout_own(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME) && settings.companionView == PD_VIEW_BATTLE_WINGS);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(!has(&ui, HIT_SETTING + SETTING_LAYOUT_FOLLOW));
    // Changing Global while this game has its own: the game keeps its view (the IN USE row says so).
    pd_layout_set(&ls, PD_LAYOUT_VIEW, PD_LEVEL_GAME, PD_VIEW_FULL_SCREEN);
    settings.companionView = pd_layout_in_use(&ls, PD_LAYOUT_VIEW, NULL);
    ls.editing = PD_LEVEL_GLOBAL;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_SETTING + SETTING_VIEW);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_OPTION + 1);
    pd_ui_take_action(&ui);
    assert(ls.global[PD_LAYOUT_VIEW] == PD_VIEW_WINDOW && settings.companionView == PD_VIEW_FULL_SCREEN);

    // COMPANION OPENS AS: AUTO above Global (the host's pick), FOLLOW AUTO AGAIN, a pick at the level edited, SECOND
    // SCREEN offered only with a second display, PANEL LOOK only for a side panel.
    assert(!strcmp(pd_layout_key_id(PD_LAYOUT_OPENS), "opens") && pd_layout_auto_above(PD_LAYOUT_OPENS));
    assert(!pd_layout_auto_above(PD_LAYOUT_VIEW));
    int globalOpens[PD_LAYOUT_KEYS] = {[PD_LAYOUT_VIEW] = PD_VIEW_BATTLE_WINGS, [PD_LAYOUT_OPENS] = PD_OPENS_AUTO};
    pd_layout_begin(&ls, globalOpens, PD_LPROFILE_GBA, true);
    assert(pd_layout_in_use(&ls, PD_LAYOUT_OPENS, &from) == PD_LAYOUT_FOLLOWS && from == PD_LEVEL_AUTO);
    assert(!pd_layout_own(&ls, PD_LAYOUT_OPENS, PD_LEVEL_GLOBAL) && pd_layout_above(&ls, PD_LEVEL_GLOBAL) == PD_LEVEL_AUTO);
    assert(pd_layout_above(&ls, PD_LEVEL_GAME) == PD_LEVEL_PROFILE && pd_layout_above(&ls, PD_LEVEL_PROFILE) == PD_LEVEL_GLOBAL);
    assert(!strcmp(pd_layout_level_name(&ls, PD_LEVEL_AUTO, name, sizeof name), "AUTO"));
    settings.opensAs = PD_OPENS_AUTO;
    settings.companionView = PD_VIEW_WINDOW;
    host.hasOpensAs = true;
    host.opensAuto = PD_OPENS_OVERLAY;
    ls.editing = PD_LEVEL_GLOBAL;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_OPENS_AS) && !has(&ui, HIT_SETTING + SETTING_OPENS_FOLLOW));
    assert(!has(&ui, HIT_SETTING + SETTING_PANEL_LOOK)); // AUTO's OVERLAY: no panel
    tap(&ui, HIT_SETTING + SETTING_OPENS_AS);
    assert(ui.overlay == PD_OVERLAY_PICK_OPENS && pd_ui_opens_count(&ui) == PD_OPENS_SECOND_SCREEN);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_OPTION + PD_OPENS_FULL_SCREEN) && !has(&ui, HIT_OPTION + PD_OPENS_SECOND_SCREEN));
    tap(&ui, HIT_OPTION + PD_OPENS_SIDE_LEFT);
    assert(ui.overlay == PD_OVERLAY_NONE && pd_ui_take_action(&ui) == PD_ACTION_SETTINGS_CHANGED);
    assert(ls.global[PD_LAYOUT_OPENS] == PD_OPENS_SIDE_LEFT && settings.opensAs == PD_OPENS_SIDE_LEFT);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(has(&ui, HIT_SETTING + SETTING_OPENS_FOLLOW) && has(&ui, HIT_SETTING + SETTING_PANEL_LOOK));
    tap(&ui, HIT_SETTING + SETTING_PANEL_LOOK);
    assert(settings.panelGlass && pd_ui_take_action(&ui) == PD_ACTION_SETTINGS_CHANGED);
    tap(&ui, HIT_SETTING + SETTING_OPENS_FOLLOW); // FOLLOW AUTO AGAIN
    assert(pd_ui_take_action(&ui) == PD_ACTION_SETTINGS_CHANGED);
    assert(!pd_layout_own(&ls, PD_LAYOUT_OPENS, PD_LEVEL_GLOBAL) && pd_ui_opens_in_use(&ui) == PD_OPENS_OVERLAY);
    // The game's own, over AUTO; SECOND SCREEN once a second display is found, SIDE PANEL, RIGHT without one.
    ls.editing = PD_LEVEL_GAME;
    host.opensSecond = true;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_SETTING + SETTING_OPENS_AS);
    assert(pd_ui_opens_count(&ui) == PD_OPENS_AS);
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    tap(&ui, HIT_OPTION + PD_OPENS_SECOND_SCREEN);
    pd_ui_take_action(&ui);
    assert(ls.game.v[PD_LAYOUT_OPENS] == PD_OPENS_SECOND_SCREEN && pd_ui_opens_in_use(&ui) == PD_OPENS_SECOND_SCREEN);
    host.opensSecond = false;
    pd_ui_draw(&ui, &c, &game, &snap, &host);
    assert(pd_ui_opens_in_use(&ui) == PD_OPENS_SIDE_RIGHT);
    host.hasOpensAs = false;
    host.layoutScopes = NULL;

    // The one-time move of an old COMPANION VIEW (settings.ini's view=, read once).
    int v = PD_VIEW_GLASS_DRAWER, o = PD_OPENS_AUTO;
    bool glass = false;
    pd_opens_move(&v, &o, &glass);
    assert(v == PD_VIEW_WINDOW && o == PD_OPENS_SIDE_RIGHT && glass);
    v = PD_VIEW_WINDOW, o = PD_OPENS_AUTO, glass = false;
    pd_opens_move(&v, &o, &glass);
    assert(v == PD_VIEW_WINDOW && o == PD_OPENS_OVERLAY && !glass);
    v = PD_VIEW_SIDE_PANEL, o = PD_OPENS_FULL_SCREEN; // an opening picked already stays
    pd_opens_move(&v, &o, &glass);
    assert(v == PD_VIEW_WINDOW && o == PD_OPENS_FULL_SCREEN);
    v = PD_VIEW_STEP_BACK, o = PD_OPENS_AUTO;
    pd_opens_move(&v, &o, &glass);
    assert(v == PD_VIEW_WINDOW && o == PD_OPENS_SIDE_RIGHT);
    v = PD_VIEW_WINGS, o = PD_OPENS_AUTO;
    pd_opens_move(&v, &o, &glass);
    assert(v == PD_VIEW_WINGS && o == PD_OPENS_AUTO);
    const char* ini = "pd-opens-move-test.ini";
    f = fopen(ini, "w");
    fputs("view=4\n", f); // GLASS DRAWER, before COMPANION OPENS AS
    fclose(f);
    struct pd_settings moved;
    pd_settings_load(&moved, ini);
    assert(moved.companionView == PD_VIEW_WINDOW && moved.opensAs == PD_OPENS_SIDE_RIGHT && moved.panelGlass);
    assert(moved.opensMoved);
    pd_settings_save(&moved, ini);
    moved.companionView = PD_VIEW_STEP_BACK; // written back after the move: not moved again
    pd_settings_load(&moved, ini);
    assert(moved.companionView == PD_VIEW_WINDOW && moved.opensAs == PD_OPENS_SIDE_RIGHT);
    remove(ini);
    assert(!strcmp(pd_opens_as_name(PD_OPENS_SIDE_RIGHT), "SIDE PANEL, RIGHT") && !strcmp(pd_opens_as_name(-1), "AUTO"));
    assert(pd_companion_view_next(PD_VIEW_FULL_SCREEN) == PD_VIEW_BATTLE_WINGS);
    assert(pd_companion_view_next(PD_VIEW_GLASS_DRAWER) == PD_VIEW_WINDOW);
}
int main(void) {
    test_screen_rows();
    test_layout_scopes();
    test_overworld();
    test_battle();
    test_auto_follow();
    test_auto_aspect();
    test_handheld_navigation();
    test_crystal_guide();
    test_dex_evolutions();
    test_dex_machine_tables();
    struct pd_settings settings={.ffSpeed=200};struct pd_ui ui;
    pd_ui_init(&ui,&settings);ui.tab=PD_TAB_SETTINGS;
    struct pd_snapshot snap={0};struct pd_game game={0};
    struct pd_host_info host={.hasState=true};struct pd_canvas c;
    for(int size=0;size<2;size++) {
        pd_canvas_init(&c,size?512:320,size?384:240,pixels);
        pd_ui_draw(&ui,&c,&game,&snap,NULL);assert(has(&ui,HIT_SETTING+SETTING_SCREEN));
        pd_ui_draw(&ui,&c,&game,&snap,&host);assert(has(&ui,HIT_SETTING+SETTING_SCREEN));
        host.hideScreenMode=true;pd_ui_draw(&ui,&c,&game,&snap,&host);
        assert(!has(&ui,HIT_SETTING+SETTING_SCREEN));
        for(int row=SETTING_FF;row<=SETTING_LEAVE;row++)assert(has(&ui,HIT_SETTING+row));
        for(int i=0;i<ui.hitCount;i++)if(ui.hits[i].id==HIT_SETTING+SETTING_FF) {
            struct pd_hit h=ui.hits[i];pd_ui_touch(&ui,h.x+1,h.y+1,true);pd_ui_touch(&ui,h.x+1,h.y+1,false);break;
        }
        assert(ui.overlay==PD_OVERLAY_PICK_FF);assert(pd_ui_back(&ui));host.hideScreenMode=false;
    }
    // EXPAND hosts: ASPECT opens a pick-list; AUTO ZOOM IN shows once it isn't
    // ORIGINAL and flips in place; a game EXPAND can't do shows ASPECT untappable.
    pd_canvas_init(&c,512,384,pixels);
    struct pd_host_info wide={.hideScreenMode=true,.hasExpand=true,.expandGame=true};
    pd_settings_defaults(&settings);ui.overlay=PD_OVERLAY_NONE;
    pd_ui_draw(&ui,&c,&game,&snap,NULL);assert(!has(&ui,HIT_SETTING+SETTING_ASPECT));
    pd_ui_draw(&ui,&c,&game,&snap,&wide);
    assert(has(&ui,HIT_SETTING+SETTING_ASPECT) && !has(&ui,HIT_SETTING+SETTING_AUTO_ZOOM));
    tap(&ui,HIT_SETTING+SETTING_ASPECT);assert(ui.overlay==PD_OVERLAY_PICK_ASPECT);
    pd_ui_draw(&ui,&c,&game,&snap,&wide);tap(&ui,HIT_OPTION+PD_ASPECT_ZOOM_OUT);
    assert(ui.overlay==PD_OVERLAY_NONE && settings.aspect==PD_ASPECT_ZOOM_OUT);
    assert(pd_ui_take_action(&ui)==PD_ACTION_SETTINGS_CHANGED);
    pd_ui_draw(&ui,&c,&game,&snap,&wide);assert(has(&ui,HIT_SETTING+SETTING_AUTO_ZOOM) && settings.autoZoom);
    tap(&ui,HIT_SETTING+SETTING_AUTO_ZOOM);assert(!settings.autoZoom);
    assert(pd_ui_take_action(&ui)==PD_ACTION_SETTINGS_CHANGED);
    wide.expandGame=false;pd_ui_draw(&ui,&c,&game,&snap,&wide);
    assert(!has(&ui,HIT_SETTING+SETTING_ASPECT) && !has(&ui,HIT_SETTING+SETTING_AUTO_ZOOM));
    // Saved and read back; a file from before (no aspect / autozoom keys) keeps the defaults.
    const char* path="/tmp/pd-host-display-settings.ini";
    assert(pd_settings_save(&settings,path));
    struct pd_settings back;assert(pd_settings_load(&back,path));
    assert(back.aspect==PD_ASPECT_ZOOM_OUT && !back.autoZoom && back.ffSpeed==settings.ffSpeed);
    FILE* old=fopen(path,"w");fputs("screen=1\nff=3\nguide=0\n",old);fclose(old);
    assert(pd_settings_load(&back,path) && back.aspect==PD_ASPECT_ORIGINAL && back.autoZoom && back.ffSpeed==300);
    remove(path);
    // PARTY at a Linux canvas size: Android's slot, edge to edge, three columns past 2:1 (426x240's tab).
    // The selected look (orange outline) follows the host's D-pad focus, else slot 0; empty slots are
    // faint and take no taps.
    static uint32_t partyPx[426*240];
    pd_canvas_init(&c,426,240,partyPx);
    struct pd_snapshot party={.valid=true,.partyCount=3};
    for(int i=0;i<3;i++){party.party[i].species=1+i;party.party[i].level=5;party.party[i].hp=10;party.party[i].maxHp=20;}
    // A FireRed rev 1 header: a supported game (no ROM bytes, so no icons).
    uint8_t header[0xC0]={0};memcpy(header+0xAC,"BPRE",4);header[0xBC]=1;
    struct pd_game fr;pd_game_detect(&fr,header,0x1000000);assert(fr.cfg);
    {
        // The BAG's TM / HM pocket (pd_machines.h): retail's machines (TM01 is item 289), Emerald's the same, and
        // Unbound's own 120 TMs and HMs, with its learnsets.
        struct pd_machine m;
        assert(pd_machine(&fr,289+23,&m) && m.move==85 && !m.hm && !strcmp(m.label,"TM24"));
        assert(pd_machine(&fr,339,&m) && m.hm && m.move==15 && !strcmp(m.label,"HM01"));
        assert(!pd_machine(&fr,347,&m) && !pd_machine(&fr,288,&m) && !pd_machine(&fr,376,&m));
        uint8_t eh[0xC0]={0};memcpy(eh+0xAC,"BPEE",4);
        struct pd_game em;pd_game_detect(&em,eh,0x1000000);assert(em.cfg);
        assert(pd_machine(&em,289+23,&m) && m.move==85 && pd_machine(&em,345,&m) && m.hm && m.move==127 && pd_machine(&em,346,&m) && m.move==291);
        struct pd_game un=fr;un.guide=PD_GUIDE_UNBOUND;
        assert(pd_machine(&un,289+23,&m) && m.move==85 && !strcmp(m.label,"TM24"));
        assert(pd_machine(&un,445,&m) && !m.hm && !strcmp(m.label,"TM120"));
        assert(pd_machine(&un,346,&m) && m.hm && !strcmp(m.label,"HM08") && m.move==392);
        assert(pd_machine_fits(&un,25,289+23,85)==1 && pd_machine_fits(&un,129,289+23,85)==0);
        // Radical Red's own table: its TM01 and HM05 aren't Unbound's.
        struct pd_game rr=fr;rr.guide=PD_GUIDE_RADICAL_RED;
        assert(pd_machine(&rr,289,&m) && m.move==365 && !strcmp(m.label,"TM01"));
        assert(pd_machine(&rr,343,&m) && m.hm && m.move==148 && !strcmp(m.label,"HM05"));
        assert(pd_machine(&un,343,&m) && m.move==291);
        assert(pd_machine(&rr,445,&m) && !strcmp(m.label,"TM120") && pd_machine(&rr,346,&m) && m.move==392);
        assert(pd_machine_fits(&rr,25,289+23,85)==1 && pd_machine_fits(&rr,129,289+23,85)==0);
        struct pd_move_facts f={13,95,PD_MOVE_SPECIAL,100,15};char line[96];
        pd_machine_facts_line(&f,"ELECTRIC",line,sizeof line);
        assert(!strcmp(line,"ELECTRIC  SPECIAL  PWR 95  ACC 100  PP 15"));
    }
    ui.tab=PD_TAB_PARTY;ui.summarySlot=-1;ui.focusId=-1;
    pd_ui_draw(&ui,&c,&fr,&party,&noHost);
    struct pd_hit cell[3];int slots=0;
    for(int i=0;i<ui.hitCount;i++)if(ui.hits[i].id>=HIT_SLOT&&ui.hits[i].id<HIT_SLOT+3)cell[ui.hits[i].id-HIT_SLOT]=ui.hits[i],slots++;
    assert(slots==3 && cell[1].y==cell[0].y && cell[2].y==cell[0].y && cell[1].x>cell[0].x && cell[2].x>cell[1].x);
    assert(cell[2].x+cell[2].w-cell[0].x>426*9/10); // edge to edge (less the Poke Ball overhang)
    // Slot i's frame top edge (a slot's hit is its frame).
    #define FRAME_TOP(i) partyPx[cell[i].y*426+cell[i].x+20]
    assert(FRAME_TOP(0)==0xFF7331 && FRAME_TOP(2)==0x4A4A63);
    ui.focusId=HIT_SLOT+2;pd_ui_draw(&ui,&c,&fr,&party,&noHost);
    assert(FRAME_TOP(0)==0x4A4A63 && FRAME_TOP(2)==0xFF7331);
    // The empty row's outlines are blended into the backdrop, never drawn solid.
    int solid=0;
    for(int y=cell[0].y+cell[0].h;y<240;y++)for(int x=0;x<426;x++)solid+=partyPx[y*426+x]==0x4A4A63;
    assert(solid==0);
    // The handheld shoulders include More, with disabled cards off the bar.
    settings.tabBar = (1 << PD_TAB_PARTY) | (1 << PD_TAB_BAG);
    pd_ui_init(&ui,&settings);
    ui.shoulderTabs = ui.handheldParty = true;
    pd_ui_draw(&ui,&c,&fr,&party,&noHost);
    assert(!has(&ui,HIT_TAB + PD_TAB_MAP) && has(&ui,HIT_MORE));
    pd_ui_next_tab(&ui,1);
    assert(ui.tab == PD_TAB_BAG && ui.overlay == PD_OVERLAY_NONE);
    pd_ui_next_tab(&ui,1);
    assert(ui.overlay == PD_OVERLAY_MORE && pd_ui_tab_menu_count(&ui) >= 1);
    pd_ui_next_tab(&ui,1);
    assert(ui.tab == PD_TAB_SETTINGS && ui.overlay == PD_OVERLAY_NONE);
    pd_ui_next_tab(&ui,-1);
    assert(ui.overlay == PD_OVERLAY_MORE);
    pd_ui_tab_menu_choose(&ui,0);
    assert(ui.moreOpened && ui.overlay == PD_OVERLAY_NONE);
    pd_ui_next_tab(&ui,-1);
    assert(ui.tab == PD_TAB_BAG && !ui.moreOpened);

    // A and Select act on the open Pokémon regardless of the last cursor hit.
    ui.tab = PD_TAB_PARTY;
    ui.summarySlot = 0;
    ui.focusId = HIT_TAB + PD_TAB_MAP;
    party.party[0].stats.valid = party.party[1].stats.valid = true;
    pd_ui_party_summary_control(&ui,&party,0,0,true,false);
    assert(ui.tab == PD_TAB_PARTY && ui.summaryStats);
    ui.summaryCanLearn = true;
    ui.summaryLearnLast = 5;
    pd_ui_party_summary_control(&ui,&party,0,0,false,true);
    assert(ui.summaryLearn && !ui.summaryStats);
    pd_ui_party_summary_control(&ui,&party,1,0,false,false);
    assert(ui.summaryLearnRow == 1);
    pd_ui_party_summary_control(&ui,&party,0,1,false,false);
    assert(ui.summarySlot == 1 && ui.summaryLearnRow == 0);
    pd_ui_party_summary_control(&ui,&party,0,0,true,false);
    assert(!ui.summaryLearn && !ui.summaryStats);
    settings.tabBar = PD_TAB_BAR_DEFAULT;
    // In handheld battles, only the Party chip changes, even with focus enabled.
    pd_ui_init(&ui,&settings);
    ui.shoulderTabs = true;
    pd_ui_draw(&ui,&c,&fr,&party,&noHost);
    bool chipsBefore[PD_TAB_COUNT];
    for (int i=0;i<PD_TAB_COUNT;i++) chipsBefore[i]=has(&ui,HIT_TAB+i);
    const bool moreBefore=has(&ui,HIT_MORE);
    ui.keyFocus = ui.battleOnBar = true;
    ui.tab = PD_TAB_BATTLE;
    pd_ui_draw(&ui,&c,&fr,&party,&noHost);
    assert(!has(&ui,HIT_SHOULDER_L) && !has(&ui,HIT_SHOULDER_R));
    assert(has(&ui,HIT_TAB+PD_TAB_BATTLE) && !has(&ui,HIT_TAB+PD_TAB_PARTY));
    for (int i=0;i<PD_TAB_COUNT;i++)
        if (i!=PD_TAB_BATTLE && i!=PD_TAB_PARTY) assert(chipsBefore[i]==has(&ui,HIT_TAB+i));
    assert(moreBefore==has(&ui,HIT_MORE));

    // The open Bag tab runs on into the list (one shape, like the app's bag): no backdrop left between the two frames.
    struct pd_game bagGame=fr;
    party.bagOk=true;
    for(int gb=0;gb<2;gb++){
        if(gb)bagGame.kind=PD_GAME_GB;
        pd_ui_init(&ui,&settings);
        ui.tab=PD_TAB_BAG;
        pd_backdrop(&c);
        const int panelX=MARGIN+c.w*27/100-3;
        const int y=CONTENT_Y+11;
        uint32_t gap[4];
        memcpy(gap,partyPx+y*c.w+panelX-4,sizeof gap);
        pd_ui_bag_view(&ui,&c,&bagGame,&party);
        assert(memcmp(gap,partyPx+y*c.w+panelX-4,sizeof gap));
        assert(has(&ui,HIT_BAG_TAB) && has(&ui,HIT_BAG_LIST));
    }
    // The DS inventory uses the shared Bag sort and hides empty pockets.
    struct pd_item bagItems[] = {{2, 8}, {1, 1}, {3, 12}};
    const struct pd_bag_source bagSource = {
        .ctx=bagItems, .tabs=4, .count=3, .pocketName=test_pocket_name,
        .item=test_bag_item, .name=test_bag_name,
    };
    pd_ui_init(&ui,&settings);
    ui.shoulderTabs = true;
    ui.bagSource = &bagSource;
    ui.bagDetails = true;
    ui.bagPocket = 1; // empty, with occupied pockets 2 and 3
    pd_ui_bag_view(&ui,&c,&fr,&party);
    assert(ui.bagPocket == 0 && ui.bagTabCount == 3 && ui.bagPocketMask == 13);
    // Its tabs are keyed by its own pocket ids, so a tap opens that pocket.
    assert(has(&ui,HIT_BAG_TAB) && has(&ui,HIT_BAG_TAB+2) && has(&ui,HIT_BAG_TAB+3) && !has(&ui,HIT_BAG_TAB+1));
    assert(has(&ui,HIT_BAG_SORT));
    {
        // The D-pad's walk down the pocket tab bar stops at its ends, and its cursor is drawn on the tab it is on.
        const int keys[] = {0, 2, 3};
        assert(pd_ui_bag_tab_step(keys, 3, 0, 1) == 2 && pd_ui_bag_tab_step(keys, 3, 2, 1) == 3);
        assert(pd_ui_bag_tab_step(keys, 3, 3, 1) == 3 && pd_ui_bag_tab_step(keys, 3, 0, -1) == 0);
        assert(pd_ui_bag_tab_step(keys, 3, 3, -1) == 2 && pd_ui_bag_tab_step(keys, 3, 2, 0) == 2);
        static uint32_t plain[426 * 240];
        const size_t bytes = sizeof plain;
        assert((size_t) c.w * c.h * sizeof(uint32_t) == bytes);
        ui.bagTabs = false;
        pd_ui_bag_view(&ui,&c,&fr,&party);
        memcpy(plain, partyPx, bytes);
        ui.bagTabs = true;
        ui.bagTabKey = 2;
        pd_ui_bag_view(&ui,&c,&fr,&party);
        assert(memcmp(plain, partyPx, bytes) != 0);
        ui.bagTabs = false;
        pd_ui_bag_view(&ui,&c,&fr,&party);
        assert(!memcmp(plain, partyPx, bytes));
    }
    const int first[] = {2, 1, 3, 2};
    for (int i=0;i<4;i++) {
        ui.bagDetails = true;
        ui.bagSelected = 0;
        pd_ui_bag_view(&ui,&c,&fr,&party);
        assert(ui.bagItemShown == first[i]);
        pd_ui_bag_cycle_sort(&ui);
    }
    struct pd_bag_source empty = bagSource;
    empty.count = 0;
    ui.bagSource = &empty;
    const int seam = MARGIN + c.w * 27 / 100 - 4, seamY = CONTENT_Y + 11;
    pd_backdrop(&c);
    uint32_t handheldGap[4];
    memcpy(handheldGap, partyPx + seamY * c.w + seam, sizeof handheldGap);
    pd_ui_bag_view(&ui,&c,&fr,&party);
    assert(!memcmp(handheldGap, partyPx + seamY * c.w + seam, sizeof handheldGap));
    assert(ui.bagTabCount == 1 && ui.bagPocketMask == 1 && !has(&ui,HIT_BAG_TAB+1));
    // Native GBA pockets also use the common sorting and keep cartridge order in Default.
    ui.bagSource = NULL;
    party.bag[PD_POCKET_BALLS].count = 3;
    memcpy(party.bag[PD_POCKET_BALLS].items,bagItems,sizeof bagItems);
    ui.bagSort = 0;
    const int gbaFirst[] = {2, 3, 3, 2}; // Ultra Ball, Great Ball, Great Ball, Ultra Ball
    for (int i=0;i<4;i++) {
        ui.bagSelected = 0;
        pd_ui_bag_view(&ui,&c,&fr,&party);
        assert(ui.bagTabCount == 2 && ui.bagItemShown == gbaFirst[i]);
        pd_ui_bag_cycle_sort(&ui);
    }
    puts("PASS default/null host, optional scaling row, remaining settings and FF interaction, EXPAND rows, party grid");
}
