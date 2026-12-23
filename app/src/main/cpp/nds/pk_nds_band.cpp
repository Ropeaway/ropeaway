// See pk_nds_band.h. Pure: the screens come in as pixels, so linux/dsperate/test_android_band.cpp runs it off the device.
#include "pk_nds_band.h"
#include "pk_nds_field.h"
#include "ds_band.h"

namespace {

constexpr int GEN5_SEQUEL_BATTLE = 167;   // Black 2 / White 2's battle overlay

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
    } else if (battleField) g.battle = &ds_pieces_diamond::GAME;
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
    if (ask.what == PK_NDS_BAND_MENU) {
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
