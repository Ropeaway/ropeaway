// SHINY ODDS in DS games: see pk_nds_shiny.h. GPL-3.0, see ../../../../../NOTICE.
#include "pk_nds_shiny.h"

#include <string.h>

namespace {

constexpr int GEN4_SIZE = 0xEC, GEN5_SIZE = 0xDC, BOX = 0x88;
constexpr int UNOWN = 201, WURMPLE = 265, WURMPLE_FEMALE_BELOW = 127;
constexpr int SCAN_EVERY = 4;

// The shuffled order of the four 32-byte blocks (A growth, B moves, C contest, D misc) for (personality >> 13) % 24:
// position n holds block ORDER[i][n] (Gen4Reader.kt's GEN4_BLOCK_ORDERS).
const char ORDER[24][5] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC", "BCAD", "BCDA", "BDAC", "BDCA",
                           "CABD", "CADB", "CBAD", "CBDA", "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};

uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }
unsigned le16(const uint8_t* p) { return p[0] | p[1] << 8; }
void put32(uint8_t* p, uint32_t v) {
    for (int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> (8 * i));
}

uint64_t next(uint64_t* s) {
    *s ^= *s << 13;
    *s ^= *s >> 7;
    *s ^= *s << 17;
    return *s;
}
double unit(uint64_t* s) { return (double) (next(s) >> 11) / 9007199254740992.0; }

int recordSize(int gen) { return gen == 5 ? GEN5_SIZE : GEN4_SIZE; }

// XORs [len] bytes in place with the games' LCG stream from [seed] (one u16 a step): it encrypts and decrypts.
void crypt(uint8_t* p, int len, uint32_t seed) {
    for (int i = 0; i + 1 < len; i += 2) {
        seed = seed * 0x41C64E6Du + 0x6073u;
        const unsigned w = le16(p + i) ^ (seed >> 16);
        p[i] = (uint8_t) w;
        p[i + 1] = (uint8_t) (w >> 8);
    }
}

int shuffle(uint32_t pid) { return (int) (((pid >> 13) & 0x1F) % 24); }

// The record's four blocks decrypted, in A B C D order; false if the checksum doesn't hold.
bool blocks(const uint8_t* rec, uint8_t out[128]) {
    uint8_t stored[128];
    memcpy(stored, rec + 8, 128);
    crypt(stored, 128, le16(rec + 6));
    unsigned sum = 0;
    for (int i = 0; i < 128; i += 2) sum += le16(stored + i);
    if ((sum & 0xFFFF) != le16(rec + 6)) return false;
    const char* order = ORDER[shuffle(le32(rec))];
    for (int pos = 0; pos < 4; pos++) memcpy(out + (order[pos] - 'A') * 32, stored + pos * 32, 32);
    return true;
}

bool unownSame(uint32_t a, uint32_t b) {
    auto letter = [](uint32_t p) {
        return ((((p >> 24) & 3) << 6) | (((p >> 16) & 3) << 4) | (((p >> 8) & 3) << 2) | (p & 3)) % 28;
    };
    return letter(a) == letter(b);
}
bool silcoon(uint32_t p) { return (p >> 16) % 10 <= 4; }

// Each candidate in turn: [pick] < 0 counts them, else stores the pick-th.
long candidates(uint32_t old, uint32_t otId, int species, int gen, long pick, uint32_t* out) {
    const uint32_t tsv = (otId >> 16) ^ (otId & 0xFFFF);
    const int oldLow = (int) (old & 0xFF);
    long n = 0;
    for (int low = 0; low < 256; low++) {
        if (species == UNOWN ? (low & 3) != (oldLow & 3)
            : species == WURMPLE ? (low & 1) != (oldLow & 1) || (low < WURMPLE_FEMALE_BELOW) != (oldLow < WURMPLE_FEMALE_BELOW)
                                 : low != oldLow)
            continue;
        for (uint32_t mid = 0; mid < 256; mid++) {
            const uint32_t lo = mid << 8 | (uint32_t) low;
            for (uint32_t x = 0; x < 8; x++) {
                const uint32_t p = ((tsv ^ lo ^ x) << 16) | lo;
                if (p % 25 != old % 25) continue;
                if (gen == 5 && ((p >> 16) & 1) != ((old >> 16) & 1)) continue;   // Gen 5's ability slot
                if (species == UNOWN && !unownSame(p, old)) continue;
                if (species == WURMPLE && silcoon(p) != silcoon(old)) continue;
                if (n++ == pick) {
                    *out = p;
                    return n;
                }
            }
        }
    }
    return n;
}

bool isShiny(uint32_t pid, uint32_t otId, int below) {
    return (int) ((otId >> 16) ^ (otId & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < below;
}

}  // namespace

extern "C" {

void pk_nds_shiny_init(PkNdsShiny* s, uint64_t seed) {
    memset(s, 0, sizeof *s);
    s->rng = seed ? seed : 0x9E3779B97F4A7C15ull;
}

namespace {
const uint8_t RULE_SIG[] = {0x58, 0x40, 0x12, 0x0C, 0x48, 0x40, 0x50, 0x40, 0x00, 0x28, 0x01, 0xD2, 0x01, 0x20};
const uint32_t RULE_SEARCH = 0x200000;   // the ARM9 binary sits in main RAM's first 2 MB in every game
bool ruleHere(const uint8_t* p) {
    for (size_t i = 0; i < sizeof RULE_SIG; i++)
        if (i != 8 && p[i] != RULE_SIG[i]) return false;
    return p[8] != 0;
}
}  // namespace

int pk_nds_shiny_rule(const uint8_t* ram, uint32_t mask, uint32_t* at) {
    if (!ram) return 0;
    const uint32_t end = (mask + 1 < RULE_SEARCH ? mask + 1 : RULE_SEARCH) - (uint32_t) sizeof RULE_SIG;
    for (uint32_t i = 0; i <= end; i += 2) {   // Thumb code: halfword aligned
        if (ram[i] != 0x58 || !ruleHere(ram + i)) continue;
        if (at) *at = i;
        return ram[i + 8];
    }
    return 0;
}

double pk_nds_shiny_chance(int odds, int shinyBelow) {
    if (odds >= PK_NDS_SHINY_NORMAL || odds <= 0) return 0;
    const double base = (shinyBelow < 8 ? 8 : shinyBelow) / 65536.0, c = (1.0 / odds - base) / (1.0 - base);
    return c < 0 ? 0 : c > 1 ? 1 : c;
}

bool pk_nds_shiny_personality(uint32_t old, uint32_t otId, int species, int gen, uint64_t* rng, uint32_t* out) {
    const long n = candidates(old, otId, species, gen, -1, out);
    if (!n) return false;
    candidates(old, otId, species, gen, (long) (next(rng) % (uint64_t) n), out);
    return true;
}

bool pk_nds_shiny_peek(const uint8_t* rec, int* species, uint32_t* otId, bool* egg) {
    uint8_t b[128];
    if (!blocks(rec, b)) return false;
    *species = (int) le16(b);
    *otId = le32(b + 4);
    *egg = (le32(b + 32 + 0x10) >> 30) & 1;
    return true;
}

bool pk_nds_shiny_repersonalize(uint8_t* rec, int gen, uint32_t pid) {
    if (le16(rec + 4) != 0) return false;   // the game has it open (decrypted) or marks it bad
    uint8_t b[128];
    if (!blocks(rec, b)) return false;
    const int size = recordSize(gen);
    uint8_t party[GEN4_SIZE - BOX];
    memcpy(party, rec + BOX, (size_t) (size - BOX));
    crypt(party, size - BOX, le32(rec));
    const char* order = ORDER[shuffle(pid)];
    put32(rec, pid);
    for (int pos = 0; pos < 4; pos++) memcpy(rec + 8 + pos * 32, b + (order[pos] - 'A') * 32, 32);
    crypt(rec + 8, 128, le16(rec + 6));
    crypt(party, size - BOX, pid);
    memcpy(rec + BOX, party, (size_t) (size - BOX));
    return true;
}

int pk_nds_shiny_tick(PkNdsShiny* s, uint8_t* ram, uint32_t mask, const PkNdsShinyGame* g, int odds, bool inBattle) {
    if (!ram || !g || (g->gen != 4 && g->gen != 5) || !g->otId) return 0;
    if (odds >= PK_NDS_SHINY_NORMAL || odds <= 0 || s->frame++ % SCAN_EVERY) return 0;
    // The shiny rule: given, or the game's own compare (kept while its bytes still read the same; searched again
    // every 64 scans while not found, as after a reset the code may not be loaded yet).
    int below = g->shinyBelow;
    if (below <= 0) {
        if (s->ruleAt && !(s->ruleAt + sizeof RULE_SIG <= mask + 1 && ruleHere(ram + s->ruleAt)
                           && ram[s->ruleAt + 8] == s->rule)) s->ruleAt = 0;
        if (!s->ruleAt && s->ruleTry++ % 64 == 0) {
            uint32_t at = 0;
            const int rule = pk_nds_shiny_rule(ram, mask, &at);
            if (rule) { s->ruleAt = at; s->rule = rule; s->ruleTry = 0; }
        }
        below = s->ruleAt ? s->rule : 8;
    }
    const double chance = pk_nds_shiny_chance(odds, below);
    if (chance <= 0) return 0;
    const uint32_t ramSize = mask + 1, size = (uint32_t) recordSize(g->gen);
    const int maxSpecies = g->maxSpecies > 0 ? g->maxSpecies : g->gen == 5 ? 649 : 493;
    // The player's own party: the save's, and its personalities (the battle's copy of it carries the same).
    // Nothing happens unless it reads as a party (a save moved in a hack, or not loaded yet: its Pokémon could pass for
    // a foe's).
    uint32_t own[6] = {0};
    const uint32_t partyOff = g->partyAddr - 0x02000000u;
    if (g->partyAddr < 0x02000000u || partyOff + 8 + 6 * size > ramSize || le32(ram + partyOff) != 6) return 0;
    const uint32_t ownCount = le32(ram + partyOff + 4);
    if (ownCount < 1 || ownCount > 6) return 0;
    {
        int species;
        uint32_t ot;
        bool egg;
        const uint8_t* lead = ram + partyOff + 8;
        if (le16(lead + 4) == 0 && !pk_nds_shiny_peek(lead, &species, &ot, &egg)) return 0;
    }
    for (uint32_t i = 0; i < ownCount; i++) own[i] = le32(ram + partyOff + 8 + i * size);
    // Every foe party in RAM: { 6, 1 or 2, records made out to the player, not theirs }.
    struct Found { uint32_t off, pid; int species; };
    Found found[8];
    int nFound = 0;
    for (uint32_t off = 0; off + 8 + 2 * size <= ramSize; off += 4) {
        if (le32(ram + off) != 6) continue;
        const uint32_t count = le32(ram + off + 4);
        if (count < 1 || count > 2 || off == partyOff) continue;
        for (uint32_t i = 0; i < count; i++) {
            const uint8_t* rec = ram + off + 8 + i * size;
            const uint32_t pid = le32(rec);
            if (!pid || le16(rec + 4) != 0) continue;
            int species;
            uint32_t ot;
            bool egg;
            if (!pk_nds_shiny_peek(rec, &species, &ot, &egg) || ot != g->otId || egg || species < 1 || species > maxSpecies) continue;
            bool mine = false;
            for (uint32_t p : own) mine |= p == pid;
            if (mine) continue;
            if (nFound < 8) found[nFound++] = {off + 8 + i * size, pid, species};
        }
    }
    int changed = 0;
    for (int f = 0; f < nFound; f++) {
        const uint32_t pid = found[f].pid;
        bool seen = false;
        for (uint32_t p : s->seen) seen |= p == pid;
        if (seen) continue;
        // In RAM once: the battle hasn't copied it yet (a second copy, or the battle running, and it's left alone).
        int copies = 0;
        for (int o = 0; o < nFound; o++) copies += found[o].pid == pid;
        uint8_t* rec = ram + found[f].off;
        if (copies > 1 || inBattle) {
            s->seen[s->seenNext++ % 32] = pid;
            continue;
        }
        // Decided on once it reads the same a scan later (a frame can end while the game still makes it).
        int w = s->waitAddr[0] == found[f].off ? 0 : s->waitAddr[1] == found[f].off ? 1 : -1;
        if (w < 0 || s->waitPid[w] != pid || memcmp(s->wait[w], rec, size)) {
            if (w < 0) {
                // A free slot, else one whose foe has gone.
                auto here = [&](uint32_t a) {
                    for (int o = 0; o < nFound; o++)
                        if (found[o].off == a) return true;
                    return false;
                };
                w = !s->waitAddr[0] || !here(s->waitAddr[0]) ? 0 : 1;
            }
            s->waitAddr[w] = found[f].off;
            s->waitPid[w] = pid;
            memcpy(s->wait[w], rec, size);
            continue;
        }
        s->waitAddr[w] = 0;
        s->seen[s->seenNext++ % 32] = pid;
        if (isShiny(pid, g->otId, below < 8 ? 8 : below) || unit(&s->rng) >= chance) continue;
        uint32_t shiny;
        if (!pk_nds_shiny_personality(pid, g->otId, found[f].species, g->gen, &s->rng, &shiny)) continue;
        if (!pk_nds_shiny_repersonalize(rec, g->gen, shiny)) continue;
        s->seen[s->seenNext++ % 32] = shiny;
        changed++;
    }
    return changed;
}

}  // extern "C"
