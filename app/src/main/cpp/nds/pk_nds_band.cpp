// See pk_nds_band.h. Pure: the screens come in as pixels, so linux/dsperate/test_android_band.cpp runs it off the device.
#include "pk_nds_band.h"
#include "pk_nds_field.h"
#include "ds_band.h"
#include "ds_start.h"

namespace {

constexpr int GEN5_SEQUEL_BATTLE = 167;   // Black 2 / White 2's battle overlay
constexpr int MARK_FRAMES = 45;           // Gen 4's touch mark with no button known: a hack's own intro
constexpr int LEARN_FRAMES = 8, TAP_FRAMES = 8;

struct Run {
    int start = PK_NDS_START_NONE, choice = -1, mark = 0, learn = 0;
    DsStartKeys keys;
    DsEdgeMenu edge;
    int tap = 0, tapX = 0, tapY = 0, look = 0;
} run;

void put(std::vector<int32_t>& out, const DsBox& b)
{
    out.insert(out.end(), {b.x, b.y, b.w, b.h});
}

void putFace(std::vector<int32_t>& out, const DsBandFace& f, int bits)
{
    out.push_back(f.piece);
    put(out, f.box);
    out.insert(out.end(), {f.w, f.h, bits, (int32_t) f.ring});
    for (uint32_t p : f.art) out.push_back((int32_t) p);
}

void putPlaces(std::vector<int32_t>& out, const DsPieceGame& game, const DsPieceLayout& lay)
{
    const DsPieceScreen& sc = game.screens[lay.screen];
    out.push_back(sc.count);
    for (int i = 0; i < sc.count; i++) {
        const DsPiece& p = sc.pieces[i];
        put(out, lay.placed[i].art);
        // A place with words of its own presses its button's middle.
        if (p.own) put(out, {p.x + p.w / 2, p.y + p.h / 2, 1, 1});
        else put(out, {p.x, p.y, p.w, p.h});
    }
}

// The game's message box as one picture: its left part, closed with its own left edge mirrored.
DsBandFace message(const DsBand& band, const uint32_t* top, double u)
{
    DsBandFace f;
    const int w = std::clamp((int) std::lround(band.message.w / u), 1, 256);
    f.w = w + DS_BAND_EDGE;
    f.h = DS_BAND_H;
    f.box = {band.message.x, band.message.y, band.messageEdge.x + band.messageEdge.w - band.message.x, band.message.h};
    f.art.resize((size_t) f.w * f.h);
    for (int y = 0; y < f.h; y++) {
        for (int x = 0; x < f.w; x++) {
            const int from = x < w ? x : f.w - 1 - x;
            f.art[(size_t) y * f.w + x] = 0xFF000000u | top[(DS_BAND_Y + y) * 256 + from];
        }
    }
    return f;
}

// HeartGold / SoulSilver's X menu and save question, each piece on a card over the world.
void overlay(const DsPieceGame& game, const PkNdsBandAsk& ask, const DsBox& top, const uint32_t* touch, std::vector<int32_t>& out)
{
    const int screen = ds_pieces_detect(game, touch);
    if (screen < 0) return;
    const DsPieceLayout lay = ds_pieces_overlay(game, screen, top, ask.windowW);
    if (!lay.shown()) return;
    putPlaces(out, game, lay);
    out.insert(out.end(), {0, 0, 0, 0, 0, 0});
    const DsPieceScreen& sc = game.screens[screen];
    out.push_back(sc.count);
    for (int i = 0; i < sc.count; i++) {
        const DsPiece& p = sc.pieces[i];
        DsBandFace f;
        f.piece = i;
        f.box = lay.placed[i].art;
        f.w = p.w;
        f.h = p.h;
        f.art.resize((size_t) p.w * p.h);
        ds_piece_art(game, p, touch, f.art.data());
        putFace(out, f, PK_NDS_BAND_CARD);
    }
}

}

PkNdsBandGame pk_nds_band_game(const PkNdsFieldGame* field, const PkNdsFieldGame* battleField, const char code[4])
{
    PkNdsBandGame g;
    if (field && field->gen == 5) {
        g.gen5 = true;
        g.sequel = field->battleOverlay == GEN5_SEQUEL_BATTLE;
    } else if (field) {
        g.battle = ds_pieces_game(code);
        g.menu = ds_pieces_overlays(code);
        g.start = ds_start_game(code);
    } else if (battleField) g.battle = &ds_pieces_diamond::GAME;
    g.names = field != nullptr;
    return g;
}

int pk_nds_band_message_end(const uint32_t* top) { return ds_band_detail::message_end(top); }

bool pk_nds_band_menu_drawn(const PkNdsBandGame& game, const uint32_t* touch)
{
    if (game.gen5) return ds_band_xmenu_gen5(game.sequel, touch, DsBox{0, 0, 256, 192}, 256).shown();
    return game.menu && ds_pieces_detect(*game.menu, touch) >= 0;
}

void pk_nds_band_make(const PkNdsBandGame& game, const PkNdsBandAsk& ask, const uint32_t* top, const uint32_t* touch,
    std::vector<int32_t>& out)
{
    out.clear();
    const DsBox box{ask.x, ask.y, ask.w, ask.h};
    if (!top || !touch || !box.shown() || ask.windowW <= 0) return;
    const double u = ask.h / 192.0;
    const DsPieceGame* pieces = nullptr;
    DsBand band;
    if (ask.what == PK_NDS_BAND_MENU && run.start == PK_NDS_START_CHOICE) {
        if (!game.start || run.choice < 0 || ds_pieces_detect(*game.start, touch) != run.choice) return;
        pieces = game.start;
        band = ds_start_band(*pieces, run.choice, touch, box, ask.windowW);
    } else if (ask.what == PK_NDS_BAND_MENU && run.start == PK_NDS_START_NAME) {
        // (The picture stands in the middle of the window, so its margins give the window's height.)
        pieces = &ds_start_name::GAME;
        band = ds_start_name_band(game.gen5, top, touch, ask.windowW, ask.h + 2 * ask.y);
    } else if (ask.what == PK_NDS_BAND_EDGE) {
        if (!game.gen5 && !game.menu) return;
        pieces = game.gen5 ? &ds_edge_unova::GAME : &ds_edge_hgss::GAME;
        band = game.gen5 ? ds_edge_unova_band(run.edge, box, ask.windowW) : ds_edge_hgss_band(touch, box, ask.windowW);
    } else if (ask.what == PK_NDS_BAND_MENU) {
        if (!game.gen5) {
            if (game.menu) overlay(*game.menu, ask, box, touch, out);
            return;
        }
        pieces = game.sequel ? &ds_band_xmenu::BLACK2_GAME : &ds_band_xmenu::BLACK_GAME;
        band = ds_band_xmenu_gen5(game.sequel, touch, box, ask.windowW);
    } else {
        const int screen = ask.what == PK_NDS_BAND_MOVES;
        if (game.gen5) {
            pieces = game.sequel ? &ds_band_black2::GAME : &ds_band_black::GAME;
            band = ds_band_gen5(game.sequel, screen, touch, top, box, ask.right);
        } else if (game.battle && ds_pieces_detect(*game.battle, touch) == screen) {
            pieces = game.battle;
            band = ds_band_gen4(*game.battle, screen, touch, box, ask.windowW, ask.chosen);
        }
    }
    if (!band.shown()) return;
    putPlaces(out, *pieces, band.lay);
    put(out, band.panel);
    out.push_back((int32_t) band.panelColor);
    out.push_back(band.panelBorder);
    out.push_back((int32_t) band.faces.size() + (band.message.shown() ? 1 : 0));
    if (band.message.shown()) putFace(out, message(band, top, u), 0);
    for (const DsBandFace& f : band.faces) {
        putFace(out, f, (f.shaded ? PK_NDS_BAND_SHADED : 0) | (f.ring ? PK_NDS_BAND_RING : 0) | (f.brackets ? PK_NDS_BAND_BRACKETS : 0));
    }
}

void pk_nds_band_reset(void) { run = Run{}; }

bool pk_nds_band_looks(const PkNdsBandGame& game, const PkNdsBandFrame& now)
{
    return game.names && !now.battle && (now.before || now.asked || (game.gen5 && now.xmenu));
}

bool pk_nds_band_frame(const PkNdsBandGame& game, const PkNdsBandFrame& now, const uint32_t* top, const uint32_t* touch)
{
    run.start = PK_NDS_START_NONE;
    run.choice = -1;
    if (!now.field && run.edge.running()) run.edge.slot = -1;
    if (!pk_nds_band_looks(game, now) || !top || !touch) {
        run.mark = run.learn = 0;
        return false;
    }
    const DsBand menu = game.gen5 && now.xmenu ? ds_band_xmenu_gen5(game.sequel, touch, DsBox{0, 0, 256, 192}, 256) : DsBand{};
    run.learn = menu.shown() ? run.learn + 1 : 0;
    if (run.learn >= LEARN_FRAMES) {
        run.edge.learn(menu);
        run.look++;
    }
    if (now.before && game.start) run.choice = ds_pieces_detect(*game.start, touch);
    if (run.choice >= 0) run.start = PK_NDS_START_CHOICE;
    else if (ds_page_detect(*ds_start_name_pages(game.gen5), top, touch) >= 0) run.start = PK_NDS_START_NAME;
    run.mark = now.before && !run.start && !game.gen5 && ds_start_mark(top) ? run.mark + 1 : 0;
    return now.before && (run.start || run.mark >= MARK_FRAMES || (game.menu && ds_start_touch_only(top, touch)));
}

int pk_nds_band_start(void) { return run.start; }

bool pk_nds_band_keys(const PkNdsBandGame& game, uint32_t& keys, int& x, int& y)
{
    bool touch = run.keys.tick(run.start == PK_NDS_START_CHOICE ? game.start : nullptr, run.choice, keys, x, y);
    if (run.tap > 0) {
        run.tap--;
        x = run.tapX;
        y = run.tapY;
        touch = true;
    }
    const int slot = run.edge.slot;
    // (The menu's buttons are drawn: what the last frame learned from.)
    if (run.edge.tick(game.sequel, run.learn > 0, keys, x, y)) touch = true;
    if (run.edge.slot != slot) run.look++;
    return touch;
}

int pk_nds_band_edge(const PkNdsBandGame& game, int press)
{
    if (!game.gen5 && !game.menu) return 0;
    if (press >= 0 && press < 7 && !run.edge.running() && !run.tap) {
        if (game.gen5) run.edge.press(press);
        else {
            const DsPiece& p = ds_edge_hgss::ICONS[press];
            run.tap = TAP_FRAMES;
            run.tapX = p.x + p.w / 2;
            run.tapY = p.y + p.h / 2;
        }
        run.look++;
    }
    return run.edge.running() ? 2 : 1;
}

int pk_nds_band_edge_look(void) { return run.look; }
