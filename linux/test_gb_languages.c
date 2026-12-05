// The Game Boy carts added from PokeDaisy 1.7.0's list (pd_gb.c): the European Reds' RAM 5 bytes past English Red's,
// Japanese Green's 6-byte names in its translation's letters, Brown's species order, and the French / Italian /
// Spanish Gold, Silver and Crystal names (pd_gb_gen.c). A made-up WRAM, no cart.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "pd_gb.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_tables.h"

static uint8_t wram[0x10000];

static bool rd(void* ctx, uint32_t a, void* out, size_t n) {
    (void) ctx;
    if (a + n > sizeof wram) return false;
    memcpy(out, wram + a, n);
    return true;
}

// One Gen 1 party mon: an internal species, its level and HP, at partyMons; its nickname after the OT names.
static void gen1_party(uint32_t partyCount, uint32_t partyMons, int nameLen, int internal, int level, const uint8_t* nick, int nickLen) {
    memset(wram, 0, sizeof wram);
    wram[partyCount] = 1;
    wram[partyCount + 1] = (uint8_t) internal;
    wram[partyCount + 2] = 0xFF;
    uint8_t* m = wram + partyMons;
    m[0] = (uint8_t) internal;
    m[2] = 20;  // HP 20
    m[33] = (uint8_t) level;
    m[35] = 25; // max HP 25
    uint8_t* nicks = wram + partyMons + 6 * 44 + 6 * nameLen;
    memset(nicks, 0x50, (size_t) nameLen);
    memcpy(nicks, nick, (size_t) nickLen);
}

static void read_with(const struct pd_gb_config* gb, struct pd_snapshot* s) {
    struct pd_config cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.gb = gb;
    memset(s, 0, sizeof *s);
    pd_gb_snapshot_read(s, &cfg, rd, NULL);
}

int main(void) {
    struct pd_snapshot s;

    // German Red: the party 5 bytes past English Red's (0xD163 -> 0xD168), money too. Internal 0x99 is Dex 1.
    static const uint8_t ab[] = { 0x80, 0x81 };
    gen1_party(0xD168, 0xD170, 11, 0x99, 12, ab, 2);
    wram[0xD34C] = 0x01; wram[0xD34D] = 0x23; wram[0xD34E] = 0x45; // 12345, BCD
    read_with(&pd_gb_red_de, &s);
    assert(s.partyCount == 1 && s.party[0].species == 1 && s.party[0].level == 12);
    assert(!strcmp(s.party[0].nickname, "AB"));
    assert(s.money == 12345);
    // English Red's addresses read nothing there.
    read_with(&pd_gb_red, &s);
    assert(s.partyCount == 0);
    // Every European Red / Blue shares German Red's RAM.
    const struct pd_gb_config* eu[] = { &pd_gb_blue_de, &pd_gb_red_fr, &pd_gb_blue_fr, &pd_gb_red_it, &pd_gb_blue_it,
                                        &pd_gb_red_es, &pd_gb_blue_es };
    for (size_t i = 0; i < sizeof eu / sizeof *eu; i++) {
        assert(eu[i]->partyCount == pd_gb_red_de.partyCount && eu[i]->guideRam->curMap == pd_gb_red_de.guideRam->curMap);
        assert(eu[i]->language);
    }

    // Green (translated): 6-byte names, lower case from 0xB1.
    static const uint8_t green[] = { 0x80, 0xB2, 0xB3, 0x50 }; // "Abc" (0xB1 is a)
    gen1_party(0xD123, 0xD12B, 6, 0x99, 7, green, 4);
    read_with(&pd_gb_green_landar, &s);
    assert(s.partyCount == 1 && s.party[0].species == 1 && s.party[0].level == 7);
    assert(!strcmp(s.party[0].nickname, "Abc"));

    // Brown: its own species order (internal 0xFC is its 252nd).
    gen1_party(0xD163, 0xD16B, 11, 0xFC, 30, ab, 2);
    read_with(&pd_gb_brown, &s);
    assert(s.partyCount == 1 && s.party[0].species == 252);

    // The French / Italian / Spanish Gen 2 carts' names (Italian and Spanish keep the English creature names; French has its own).
    extern const struct pd_text pd_text_gb_crystal, pd_text_gb_crystal_fr, pd_text_gb_crystal_it, pd_text_gb_crystal_es,
        pd_text_gb_gold_silver_fr, pd_text_gb_gold_silver_it, pd_text_gb_gold_silver_es, pd_text_gb_brown;
    const struct pd_text* t[] = { &pd_text_gb_crystal_fr, &pd_text_gb_crystal_it, &pd_text_gb_crystal_es,
                                  &pd_text_gb_gold_silver_fr, &pd_text_gb_gold_silver_it, &pd_text_gb_gold_silver_es };
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) {
        assert(t[i]->speciesCount > 251 && t[i]->species[1] && t[i]->species[1][0]);
    }
    assert(strcmp(pd_text_gb_crystal_fr.species[4], pd_text_gb_crystal.species[4])); // a French name
    assert(strcmp(pd_text_gb_gold_silver_fr.items[3], pd_text_gb_crystal_es.items[3])); // each its own item names
    assert(pd_text_gb_brown.speciesCount > 252 && pd_text_gb_brown.species[252] && pd_text_gb_brown.species[252][0]);
    assert(pd_gb_crystal_fr.language == 'F' && pd_gb_gold_es.language == 'S');
    puts("gb languages ok");
    return 0;
}
