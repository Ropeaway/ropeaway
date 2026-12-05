// Epsilon Emerald's packed bag (pd_snapshot.c's read_packed_bag, pd_packed_bag_gen.c's tables): 6-byte pocket entries,
// the TM pocket a bit per machine, and an Items pocket that keeps only the items whose own pocket it is. A made-up RAM.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "pd_game.h"
#include "pd_snapshot.h"

extern const int pd_epsilon_item_pocket_count, pd_epsilon_tm_count;
extern const uint8_t pd_epsilon_item_pockets[];
extern const uint16_t pd_epsilon_tm_items[];

static uint8_t ewram[0x40000], iwram[0x8000];

static bool rd(void* ctx, uint32_t a, void* out, size_t n) {
    (void) ctx;
    memset(out, 0, n);
    if (a >= 0x02000000 && a + n <= 0x02000000 + sizeof ewram) memcpy(out, ewram + (a - 0x02000000), n);
    else if (a >= 0x03000000 && a + n <= 0x03000000 + sizeof iwram) memcpy(out, iwram + (a - 0x03000000), n);
    return true;
}

static void put32(uint32_t a, uint32_t v) {
    uint8_t* p = a >= 0x03000000 ? iwram + (a - 0x03000000) : ewram + (a - 0x02000000);
    for (int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> (8 * i));
}
static void put16(uint32_t a, uint16_t v) {
    uint8_t* p = ewram + (a - 0x02000000);
    p[0] = (uint8_t) v;
    p[1] = (uint8_t) (v >> 8);
}

// The first item id whose own pocket is `pocket`.
static int item_in(int pocket) {
    for (int i = 1; i < pd_epsilon_item_pocket_count; i++)
        if (pd_epsilon_item_pockets[i] == pocket) return i;
    return 0;
}

int main(void) {
    struct pd_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.saveBlock1Ptr = 0x0300454C;
    cfg.saveBlock2Ptr = 0x03004550;
    cfg.encryptionKeyOff = 0xAC;
    cfg.bagPockets = 0x0203AD44;
    cfg.bagCount = 5;
    const uint8_t order[] = { PD_POCKET_ITEMS, PD_POCKET_BALLS, PD_POCKET_TMHM, PD_POCKET_BERRIES, PD_POCKET_KEY };
    memcpy(cfg.bagOrder, order, sizeof order);
    cfg.bagStride = 6;
    cfg.bagFlagPocket = 2;
    cfg.bagFlagItems = pd_epsilon_tm_items;
    cfg.bagFlagCount = pd_epsilon_tm_count;
    cfg.bagItemPockets = pd_epsilon_item_pockets;
    cfg.bagItemPocketCount = pd_epsilon_item_pocket_count;
    assert(pd_epsilon_tm_count > 100 && pd_epsilon_item_pocket_count > 600);

    const uint32_t sb1 = 0x02025A00, sb2 = 0x02024A00, key = 0x1234;
    put32(cfg.saveBlock1Ptr, sb1);
    put32(cfg.saveBlock2Ptr, sb2);
    put32(sb2 + 0xAC, key);
    // Items pocket (index 0): an Items item x3 and a ball left over from an Emerald save (not shown here).
    int item = item_in(PD_POCKET_ITEMS), ball = item_in(PD_POCKET_BALLS);
    assert(item && ball);
    const uint32_t itemSlots = 0x02026000, ballSlots = 0x02026400, tmBits = 0x02026800;
    put32(cfg.bagPockets + 0, itemSlots);
    put16(cfg.bagPockets + 4, 72);
    put16(itemSlots, (uint16_t) item);
    put16(itemSlots + 2, (uint16_t) (3 ^ key));
    put16(itemSlots + 4, (uint16_t) ball);
    put16(itemSlots + 6, (uint16_t) (9 ^ key));
    // Balls pocket (index 1): that ball x5.
    put32(cfg.bagPockets + 6, ballSlots);
    put16(cfg.bagPockets + 10, 16);
    put16(ballSlots, (uint16_t) ball);
    put16(ballSlots + 2, (uint16_t) (5 ^ key));
    // TM pocket (index 2): the 1st and 10th machines.
    put32(cfg.bagPockets + 12, tmBits);
    put16(cfg.bagPockets + 16, (uint16_t) pd_epsilon_tm_count);
    ewram[tmBits - 0x02000000] = 0x01;
    ewram[tmBits - 0x02000000 + 1] = 0x02;

    struct pd_game g;
    memset(&g, 0, sizeof g);
    g.kind = PD_GAME_EMERALD;
    g.cfg = &cfg;
    static struct pd_snapshot s;
    pd_snapshot_read(&s, &g, rd, NULL);
    assert(s.bagOk);
    assert(s.bag[PD_POCKET_ITEMS].count == 1 && s.bag[PD_POCKET_ITEMS].items[0].id == item);
    assert(s.bag[PD_POCKET_ITEMS].items[0].quantity == 3);
    assert(s.bag[PD_POCKET_BALLS].count == 1 && s.bag[PD_POCKET_BALLS].items[0].quantity == 5);
    assert(s.bag[PD_POCKET_TMHM].count == 2);
    assert(s.bag[PD_POCKET_TMHM].items[0].id == pd_epsilon_tm_items[0]);
    assert(s.bag[PD_POCKET_TMHM].items[1].id == pd_epsilon_tm_items[9]);
    puts("packed bag ok");
    return 0;
}
