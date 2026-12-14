// COPY AS SHOWDOWN (pd_showdown.h): the live party's Pokémon as Showdown sets.
#include "pd_showdown.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "pd_dex.h"
#include "pd_gb.h"
#include "pd_tables.h"

void pd_showdown_title(char* out, size_t n, const char* s) {
    if (!n) return;
    size_t k = 0;
    bool start = true;
    for (; s && *s && k + 1 < n; s++) {
        unsigned char c = (unsigned char) *s;
        out[k++] = (char) (start ? toupper(c) : tolower(c));
        start = c == ' ' || c == '-' || c == '.' || c == '(';
    }
    out[k] = 0;
}

int pd_showdown_write(const struct pd_showdown_set* s, char* out, size_t n) {
    static const char* const STAT[6] = { "HP", "Atk", "Def", "Spe", "SpA", "SpD" };
    static const int ORDER[6] = { 0, 1, 2, 4, 5, 3 }; // Showdown writes Speed last
    char species[48], nick[48], buf[64];
    size_t k = 0;
#define PUT(...)                                                                                                       \
    do {                                                                                                               \
        int w_ = snprintf(out + (k < n ? k : 0), k < n ? n - k : 0, __VA_ARGS__);                                      \
        if (w_ > 0) k += (size_t) w_;                                                                                  \
    } while (0)
    if (n) out[0] = 0;
    pd_showdown_title(species, sizeof species, s->species);
    pd_showdown_title(nick, sizeof nick, s->nickname);
    if (s->nickname && *s->nickname && strcasecmp(nick, species)) PUT("%s (%s)", s->nickname, species);
    else PUT("%s", species);
    if (s->item && *s->item) {
        pd_showdown_title(buf, sizeof buf, s->item);
        PUT(" @ %s", buf);
    }
    PUT("\n");
    if (s->ability && *s->ability) {
        pd_showdown_title(buf, sizeof buf, s->ability);
        PUT("Ability: %s\n", buf);
    }
    if (s->level != 100) PUT("Level: %d\n", s->level);
    if (s->shiny) PUT("Shiny: Yes\n");
    int any = 0;
    for (int j = 0; s->hasEvs && j < 6; j++)
        if (s->evs[ORDER[j]]) PUT("%s%d %s", any++ ? " / " : "EVs: ", s->evs[ORDER[j]], STAT[ORDER[j]]);
    if (any) PUT("\n");
    if (s->nature && *s->nature) {
        pd_showdown_title(buf, sizeof buf, s->nature);
        PUT("%s Nature\n", buf);
    }
    any = 0;
    for (int j = 0; s->hasIvs && j < 6; j++)
        if (s->ivs[ORDER[j]] != 31) PUT("%s%d %s", any++ ? " / " : "IVs: ", s->ivs[ORDER[j]], STAT[ORDER[j]]);
    if (any) PUT("\n");
    for (int i = 0; i < 4; i++) {
        const char* mv = s->moves[i];
        if (!mv || !*mv) continue;
        pd_showdown_title(buf, sizeof buf, mv);
        if (!strcasecmp(mv, "HIDDEN POWER") && s->hiddenPower && *s->hiddenPower) {
            char type[16];
            pd_showdown_title(type, sizeof type, s->hiddenPower);
            PUT("- %s [%s]\n", buf, type);
        } else
            PUT("- %s\n", buf);
    }
#undef PUT
    if (k >= n && n) out[n - 1] = 0;
    return (int) k;
}

const char* pd_showdown_ability_of(const char* a1, const char* a2, const char* hidden, int abilityNum) {
    bool two = a2 && *a2, third = hidden && *hidden;
    if (!a1 || !*a1) return NULL;
    if (!two && !third) return a1; // its only one
    if (third || abilityNum < 0) return NULL;
    return abilityNum ? a2 : a1;
}

// A Game Boy game's generation (1 or 2), 0 for the GBA's.
static int gb_gen(const struct pd_game* g) {
    return g && g->cfg && g->cfg->gb ? g->cfg->gb->gen : 0;
}

// Gen 2's shiny rule on the DVs (Gold / Silver / Crystal; Polished Crystal keeps a bit of its own).
static bool gen2_shiny(const struct pd_game* g, const struct pd_mon* m) {
    if (gb_gen(g) != 2 || g->cfg->gb->polished || !m->stats.valid || !m->stats.hasIvs) return false;
    const uint8_t* dv = m->stats.ivs; // HP, Attack, Defense, Speed, Special, Special
    return dv[2] == 10 && dv[3] == 10 && dv[4] == 10 && (dv[1] & 2);
}

static const char* nature_name(int nature) {
    if (nature >= 0 && nature < pd_nature_names_count) return pd_nature_names[nature];
    if (nature >= PD_MONOMYTH_NATURE_BASE && nature < PD_MONOMYTH_NATURE_BASE + 250)
        return pd_monomyth_natures[nature - PD_MONOMYTH_NATURE_BASE];
    return NULL;
}

int pd_showdown_mon(const struct pd_game* g, const struct pd_mon* m, char* out, size_t n) {
    if (n) out[0] = 0;
    if (!m || m->egg || m->species <= 0 || m->species == PD_SPECIES_EGG) return 0;
    const int gen = gb_gen(g);
    const struct pd_mon_stats* st = &m->stats;
    char species[48], moves[PD_NUM_MOVES][48];
    struct pd_showdown_set s = {
        .species = pd_species_name(g, m->species, species, sizeof species),
        .nickname = m->nickname,
        .level = m->level,
        .shiny = m->shiny || gen2_shiny(g, m),
    };
    if (gen != 1 && m->hasHeldItem && m->heldItem > 0 && g) {
        const char* item = pd_item_name(g, m->heldItem);
        if (item && *item) s.item = item;
    }
    // Abilities: the species' from the ROM's own table (GBA games), the slot where the decoder read it.
    struct pd_dex_entry e;
    int national = !gen && g && g->rom ? pd_dex_national(g, m->species) : 0;
    if (national > 0 && pd_dex_entry(g, national, &e))
        s.ability = pd_showdown_ability_of(e.ability1, e.ability2, e.hiddenAbility, m->hasAbilityNum ? m->abilityNum : -1);
    // IVs and EVs: only where the decoder read them (a Game Boy game's DVs and stat experience aren't Showdown's).
    if (!gen && st->valid) {
        s.hasEvs = st->hasEvs;
        s.hasIvs = st->hasIvs;
        for (int i = 0; i < 6; i++) {
            s.evs[i] = st->evs[i];
            s.ivs[i] = st->ivs[i];
        }
    }
    // Nature: read, else the personality's (Gen 3), unless the game can change it another way (Monomyth's key, a Mint).
    if (st->valid && st->hasNature) s.nature = nature_name(st->nature);
    else if (!gen && g && g->cfg) {
        const struct pd_party_layout* l = g->cfg->partyLayout;
        if (!l || (!l->monomythKey && !l->natureModifier)) s.nature = nature_name((int) (m->personality % 25));
    }
    if (st->valid && st->hasHiddenPower) s.hiddenPower = pd_type_name(NULL, st->hiddenPowerType);
    for (int i = 0; i < PD_NUM_MOVES; i++)
        if (m->moves[i] > 0) s.moves[i] = pd_move_name(g, m->moves[i], moves[i], sizeof moves[i]);
    return pd_showdown_write(&s, out, n);
}

int pd_showdown_team(const struct pd_game* g, const struct pd_mon* party, int count, char* out, size_t n) {
    if (n) out[0] = 0;
    size_t k = 0;
    for (int i = 0; i < count && i < PD_PARTY_SIZE; i++) {
        char set[1024];
        if (pd_showdown_mon(g, &party[i], set, sizeof set) <= 0) continue;
        // A blank line between two sets.
        int w = snprintf(out + (k < n ? k : 0), k < n ? n - k : 0, "%s%s", k ? "\n" : "", set);
        if (w > 0) k += (size_t) w;
    }
    if (k >= n && n) out[n - 1] = 0;
    return (int) k;
}
