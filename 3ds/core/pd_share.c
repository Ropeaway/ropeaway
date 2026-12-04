// SHARE CARD: see pd_share.h.
#include "pd_share.h"

#include <stdio.h>
#include <string.h>

#include "pd_canvas.h"
#include "pd_card.h"
#include "pd_font.h"
#include "pd_icon.h"

const char* const pd_share_frame_names[PD_SHARE_FRAMES] = {"DUSK", "SUNSET", "MEADOW", "SLATE"};

// Each frame: the ground, the panel the party sits on, its text and the text's shadow.
static const uint32_t FRAME[PD_SHARE_FRAMES][4] = {
    {0x2B2F5C, 0x1D2045, 0xFFFFFF, 0x0E1030},
    {0x6B2A1F, 0x4A1B13, 0xFFFFFF, 0x2A0D08},
    {0x1F4D3A, 0x143628, 0xFFFFFF, 0x081C13},
    {0x2A2F3A, 0x1B1F27, 0xFFFFFF, 0x0B0D11},
};
#define GOLD 0xF0B84A

void pd_share_compose(const struct pd_game* g, const uint32_t* card, int cw, int ch, const struct pd_share_info* info,
                      int frame, uint32_t* out) {
    if (frame < 0 || frame >= PD_SHARE_FRAMES) frame = 0;
    const uint32_t* f = FRAME[frame];
    struct pd_canvas c;
    pd_canvas_init(&c, PD_SHARE_W, PD_SHARE_H, out);
    pd_fill(&c, 0, 0, PD_SHARE_W, PD_SHARE_H, f[0]);

    // The card, centred down the left, as the game draws it (its see-through corners show the frame).
    int x = 14;
    if (card && cw > 0 && ch > 0 && cw <= PD_CARD_W && ch <= PD_CARD_H) {
        int y = (PD_SHARE_H - ch) / 2;
        for (int dy = 0; dy < ch; dy++)
            for (int dx = 0; dx < cw; dx++) {
                uint32_t v = card[dy * cw + dx];
                if (v) out[(y + dy) * PD_SHARE_W + x + dx] = v & 0xFFFFFF;
            }
        x += cw + 12;
    }

    // The right: a panel with the trainer, the game and the party.
    int pw = PD_SHARE_W - 10 - x, py = 10, ph = PD_SHARE_H - 20;
    pd_round_rect(&c, x, py, pw, ph, 4, f[1]);
    int tx = x + 8, tw = pw - 16, y = py + 4;
    if (info->trainer[0]) {
        pd_heading_fit(&c, tx, y, tw, info->trainer, f[2], f[3]);
        y += PD_FONT_HEIGHT + 2;
    }
    if (info->game[0]) {
        pd_text_fit(&c, tx, y, tw, info->game, GOLD, f[3]);
        y += PD_FONT_HEIGHT + 4;
    }
    // Up to six, three a row, each with its level under it.
    int n = info->partyCount < 0 ? 0 : info->partyCount > 6 ? 6 : info->partyCount;
    int cols = 3, cellW = tw / cols, cellH = PD_ICON + PD_FONT_HEIGHT;
    for (int i = 0; i < n; i++) {
        int cx = tx + (i % cols) * cellW, cy = y + (i / cols) * (cellH + 2);
        int ix = cx + (cellW - PD_ICON) / 2;
        if (!g || !pd_draw_mon_icon_shiny(&c, g, info->species[i], info->shiny[i], ix, cy, 1, false))
            pd_draw_party_ball(&c, ix + (PD_ICON - 20) / 2, cy + (PD_ICON - 20) / 2);
        if (info->level[i] > 0) {
            char lv[16];
            snprintf(lv, sizeof lv, "Lv%d", info->level[i]);
            int lw = pd_text_width(lv);
            pd_text(&c, cx + (cellW - lw) / 2, cy + PD_ICON - 2, lv, f[2], f[3]);
        }
    }
    // The foot: CHAMPION where the card has a Hall of Fame entry, and the day it was made.
    int footY = py + ph - PD_FONT_HEIGHT - 4;
    if (info->champion) pd_text(&c, tx, footY, "CHAMPION", GOLD, f[3]);
    if (info->date[0]) pd_text_right(&c, tx + tw, footY, info->date, f[2], f[3]);
}

// "Pokémon FireRed" -> "FireRed"; a hack's own title stays as it is.
static void game_name(const char* title, char* out, size_t n) {
    static const char* const prefixes[] = {"Pok\xC3\xA9mon ", "Pokemon "};
    if (!title) title = "";
    for (size_t i = 0; i < sizeof prefixes / sizeof *prefixes; i++) {
        size_t len = strlen(prefixes[i]);
        if (!strncmp(title, prefixes[i], len) && title[len]) {
            title += len;
            break;
        }
    }
    snprintf(out, n, "%s", title);
}

bool pd_share_render(const struct pd_game* g, const struct pd_snapshot* s, int frame, const char* date, uint32_t* out) {
    struct pd_card_info card;
    if (!g || !s || !pd_card_info(g, s, &card)) return false;
    static uint32_t full[PD_CARD_W * PD_CARD_H], crop[PD_CARD_W * PD_CARD_H];
    if (!pd_card_render(g, &card, false, true, false, full)) return false;
    int l = 0, t = 0, r = PD_CARD_W, b = PD_CARD_H;
    pd_card_bounds(full, &l, &t, &r, &b);
    if (r <= l || b <= t) return false;
    int cw = r - l, ch = b - t;
    for (int y = 0; y < ch; y++) memcpy(&crop[y * cw], &full[(t + y) * PD_CARD_W + l], (size_t) cw * sizeof(uint32_t));

    struct pd_share_info info;
    memset(&info, 0, sizeof info);
    if (s->cardOk) pd_gen3_text(s->playerName, sizeof s->playerName, info.trainer, sizeof info.trainer);
    game_name(g->title, info.game, sizeof info.game);
    for (int i = 0; i < s->partyCount && i < 6; i++) {
        const struct pd_mon* m = &s->party[i];
        info.species[info.partyCount] = m->species;
        info.level[info.partyCount] = m->egg ? 0 : m->level;
        info.shiny[info.partyCount] = m->shiny;
        info.partyCount++;
    }
    info.champion = card.hofDebut != 0;
    if (date) snprintf(info.date, sizeof info.date, "%s", date);
    pd_share_compose(g, crop, cw, ch, &info, frame, out);
    return true;
}

void pd_share_upscale(const uint32_t* out, uint32_t* big) {
    const int W = PD_SHARE_W * PD_SHARE_SCALE;
    for (int y = 0; y < PD_SHARE_H; y++) {
        uint32_t* row = &big[y * PD_SHARE_SCALE * W];
        for (int x = 0; x < PD_SHARE_W; x++)
            for (int k = 0; k < PD_SHARE_SCALE; k++) row[x * PD_SHARE_SCALE + k] = out[y * PD_SHARE_W + x];
        for (int k = 1; k < PD_SHARE_SCALE; k++) memcpy(row + k * W, row, (size_t) W * sizeof(uint32_t));
    }
}
