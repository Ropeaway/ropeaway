// SHINY ODDS in DS games (app/src/main/cpp/nds/pk_nds_shiny.cpp): made-up Gen 4 and Gen 5 foe parties in a fake main
// RAM, each made shiny with what its personality decides kept, its checksum holding, and the player's own party, a
// trainer's Pokémon, an egg and a foe the battle has already copied left alone. GPL-3.0, see ../../NOTICE.
#include "pk_nds_shiny.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

constexpr uint32_t RAM = 0x400000, MASK = RAM - 1, BASE = 0x02000000;
const char ORDER[24][5] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC", "BCAD", "BCDA", "BDAC", "BDCA",
                           "CABD", "CADB", "CBAD", "CBDA", "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};

uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }
unsigned le16(const uint8_t* p) { return p[0] | p[1] << 8; }
void put16(uint8_t* p, unsigned v) { p[0] = (uint8_t) v; p[1] = (uint8_t) (v >> 8); }
void put32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> (8 * i)); }
void crypt(uint8_t* p, int len, uint32_t seed) {
    for (int i = 0; i + 1 < len; i += 2) {
        seed = seed * 0x41C64E6Du + 0x6073u;
        put16(p + i, le16(p + i) ^ (seed >> 16));
    }
}
int size(int gen) { return gen == 5 ? 0xDC : 0xEC; }

// A record as the game keeps it: blocks A..D (species, item, OT, IVs with the egg bit) shuffled for [pid], both parts encrypted.
std::vector<uint8_t> record(int gen, uint32_t pid, int species, uint32_t ot, bool egg = false, int level = 7) {
    std::vector<uint8_t> r((size_t) size(gen), 0);
    uint8_t b[128] = {0};
    put16(b, (unsigned) species);
    put16(b + 2, 17);
    put32(b + 4, ot);
    put32(b + 8, 1234);
    put32(b + 32 + 0x10, 0x1234567u | (egg ? 1u << 30 : 0));
    b[32 + 0x18] = 2;   // female
    put16(b + 32, 33);  // a move
    if (gen == 5) b[32 + 0x19] = 11;  // Gen 5's nature byte (0x41)
    unsigned sum = 0;
    for (int i = 0; i < 128; i += 2) sum += le16(b + i);
    put32(r.data(), pid);
    put16(r.data() + 6, sum & 0xFFFF);
    const char* o = ORDER[((pid >> 13) & 31) % 24];
    for (int pos = 0; pos < 4; pos++) memcpy(r.data() + 8 + pos * 32, b + (o[pos] - 'A') * 32, 32);
    crypt(r.data() + 8, 128, sum & 0xFFFF);
    r[0x88 + 4] = (uint8_t) level;
    put16(r.data() + 0x88 + 6, 20);
    put16(r.data() + 0x88 + 8, 24);
    crypt(r.data() + 0x88, size(gen) - 0x88, pid);
    return r;
}

// Decrypted again: the blocks in A..D order (false if the checksum fails) and the party fields.
bool open(const uint8_t* r, int gen, uint8_t b[128], uint8_t* party) {
    uint8_t s[128];
    memcpy(s, r + 8, 128);
    crypt(s, 128, le16(r + 6));
    unsigned sum = 0;
    for (int i = 0; i < 128; i += 2) sum += le16(s + i);
    if ((sum & 0xFFFF) != le16(r + 6)) return false;
    const char* o = ORDER[((le32(r) >> 13) & 31) % 24];
    for (int pos = 0; pos < 4; pos++) memcpy(b + (o[pos] - 'A') * 32, s + pos * 32, 32);
    memcpy(party, r + 0x88, (size_t) (size(gen) - 0x88));
    crypt(party, size(gen) - 0x88, le32(r));
    return true;
}

bool shiny(uint32_t pid, uint32_t ot) { return ((ot >> 16) ^ (ot & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < 8; }

void party(std::vector<uint8_t>& ram, uint32_t at, const std::vector<std::vector<uint8_t>>& mons, int gen) {
    put32(&ram[at], 6);
    put32(&ram[at + 4], (uint32_t) mons.size());
    for (size_t i = 0; i < mons.size(); i++) memcpy(&ram[at + 8 + i * (size_t) size(gen)], mons[i].data(), mons[i].size());
}

int run(PkNdsShiny& s, std::vector<uint8_t>& ram, const PkNdsShinyGame& g, int frames, bool battle = false) {
    int n = 0;
    for (int f = 0; f < frames; f++) n += pk_nds_shiny_tick(&s, ram.data(), MASK, &g, 1, battle);
    return n;
}

void game(int gen) {
    const uint32_t ot = 0x5A3C1234u, savePartyAt = 0x100000, foeAt = 0x2A0000;
    const PkNdsShinyGame g{gen, ot, BASE + savePartyAt, 8, gen == 5 ? 649 : 493};
    std::vector<uint8_t> ram(RAM, 0);
    // The player's own party: one Pokémon (as early in a game), its OT the player's.
    party(ram, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    // A wild foe: the battle setup's party of one.
    const uint32_t pid = 0x9ABC7F35u;
    party(ram, foeAt, {record(gen, pid, 396, ot)}, gen);
    PkNdsShiny s;
    pk_nds_shiny_init(&s, 42);
    assert(run(s, ram, g, 12) == 1);
    const uint8_t* foe = &ram[foeAt + 8];
    const uint32_t np = le32(foe);
    assert(np != pid && shiny(np, ot));
    assert((np & 0xFF) == (pid & 0xFF));             // gender, the Gen 4 ability
    assert(np % 25 == pid % 25);                      // nature
    if (gen == 5) assert(((np >> 16) & 1) == ((pid >> 16) & 1));   // the Gen 5 ability slot
    uint8_t b[128], p[100];
    assert(open(foe, gen, b, p));
    assert(le16(b) == 396 && le16(b + 2) == 17 && le32(b + 4) == ot && le32(b + 32 + 0x10) == 0x1234567u && le16(b + 32) == 33);
    assert(p[4] == 7 && le16(p + 6) == 20 && le16(p + 8) == 24);
    if (gen == 5) assert(b[32 + 0x19] == 11);
    // The player's party is untouched, and the foe isn't rolled again.
    assert(le32(&ram[savePartyAt + 8]) == 0x11112222u);
    assert(run(s, ram, g, 40) == 0 && le32(foe) == np);

    // A trainer's Pokémon (another OT), an egg, and a foe already copied by the battle: all left alone.
    std::vector<uint8_t> ram2(RAM, 0);
    party(ram2, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    party(ram2, 0x200000, {record(gen, 0x0F0F0F0Fu, 25, 0x77778888u)}, gen);
    party(ram2, 0x210000, {record(gen, 0x01020304u, 25, ot, true)}, gen);
    party(ram2, 0x220000, {record(gen, 0x13572468u, 25, ot)}, gen);
    party(ram2, 0x230000, {record(gen, 0x13572468u, 25, ot)}, gen);
    PkNdsShiny s2;
    pk_nds_shiny_init(&s2, 7);
    assert(run(s2, ram2, g, 40) == 0);
    // No party where the save should have one (a hack's moved save): nothing changes.
    std::vector<uint8_t> ram6(RAM, 0);
    party(ram6, foeAt, {record(gen, pid, 396, ot)}, gen);
    PkNdsShiny s6;
    pk_nds_shiny_init(&s6, 11);
    assert(run(s6, ram6, g, 40) == 0 && le32(&ram6[foeAt + 8]) == pid);
    // In a battle nothing changes.
    std::vector<uint8_t> ram3(RAM, 0);
    party(ram3, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    party(ram3, foeAt, {record(gen, pid, 396, ot)}, gen);
    PkNdsShiny s3;
    pk_nds_shiny_init(&s3, 9);
    assert(run(s3, ram3, g, 40, true) == 0 && le32(&ram3[foeAt + 8]) == pid);
    // A double: both foes.
    std::vector<uint8_t> ram4(RAM, 0);
    party(ram4, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    party(ram4, foeAt, {record(gen, 0x2468ACE1u, 10, ot), record(gen, 0x369CF258u, 13, ot)}, gen);
    PkNdsShiny s4;
    pk_nds_shiny_init(&s4, 3);
    assert(run(s4, ram4, g, 20) == 2);
    assert(shiny(le32(&ram4[foeAt + 8]), ot) && shiny(le32(&ram4[foeAt + 8 + (uint32_t) size(gen)]), ot));
    // NORMAL odds: nothing.
    std::vector<uint8_t> ram5(RAM, 0);
    party(ram5, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    party(ram5, foeAt, {record(gen, pid, 396, ot)}, gen);
    PkNdsShiny s5;
    pk_nds_shiny_init(&s5, 5);
    for (int f = 0; f < 40; f++) assert(pk_nds_shiny_tick(&s5, ram5.data(), MASK, &g, PK_NDS_SHINY_NORMAL, false) == 0);

    // The rule read from the game's code: a hack's compare against 128 (1 in 512).
    std::vector<uint8_t> ram7(RAM, 0);
    const uint8_t code[] = {0x00, 0x0C, 0x09, 0x0C, 0x58, 0x40, 0x12, 0x0C, 0x48, 0x40, 0x50, 0x40, 0x80, 0x28,
                            0x01, 0xD2, 0x01, 0x20, 0x00, 0xE0};
    uint32_t at = 0;
    assert(pk_nds_shiny_rule(ram7.data(), MASK, &at) == 0);
    memcpy(&ram7[0x75E4C], code, sizeof code);
    assert(pk_nds_shiny_rule(ram7.data(), MASK, &at) == 128 && at == 0x75E50);
    party(ram7, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    // Already shiny by the hack's rule (xor 64): left as it is. Not shiny (xor large): made shiny.
    party(ram7, foeAt, {record(gen, 0x48480000u, 396, ot)}, gen);
    party(ram7, 0x2B0000, {record(gen, pid, 396, ot)}, gen);
    PkNdsShinyGame read = g;
    read.shinyBelow = 0;
    PkNdsShiny s7;
    pk_nds_shiny_init(&s7, 13);
    int made = 0;
    for (int f = 0; f < 40; f++) made += pk_nds_shiny_tick(&s7, ram7.data(), MASK, &read, 1, false);
    assert(made == 1 && le32(&ram7[foeAt + 8]) == 0x48480000u && shiny(le32(&ram7[0x2B0000 + 8]), ot));
    // 1 in 1024 is worse than the hack's own: nothing changes.
    std::vector<uint8_t> ram8(RAM, 0);
    memcpy(&ram8[0x75E4C], code, sizeof code);
    party(ram8, savePartyAt, {record(gen, 0x11112222u, 1, ot)}, gen);
    party(ram8, foeAt, {record(gen, pid, 396, ot)}, gen);
    PkNdsShiny s8;
    pk_nds_shiny_init(&s8, 17);
    for (int f = 0; f < 400; f++) assert(pk_nds_shiny_tick(&s8, ram8.data(), MASK, &read, 1024, false) == 0);
}

}  // namespace

int main() {
    // The chance on top of the game's own: none at its own odds, all at 1 in 1.
    assert(pk_nds_shiny_chance(8192, 8) == 0 && pk_nds_shiny_chance(1, 8) == 1);
    assert(pk_nds_shiny_chance(512, 128) == 0);   // a hack already at 1 in 512
    // Every personality kept its nature / low byte, UNOWN its letter, WURMPLE its branch.
    uint64_t rng = 1;
    for (uint32_t old = 1; old < 2000000000u; old += 104729u * 97u) {
        for (int species : {1, 201, 265}) {
            uint32_t p;
            assert(pk_nds_shiny_personality(old, 0xBEEF1234u, species, 4, &rng, &p));
            assert(shiny(p, 0xBEEF1234u) && p % 25 == old % 25);
            if (species != 201 && species != 265) assert((p & 0xFF) == (old & 0xFF));
        }
    }
    game(4);
    game(5);
    std::puts("ds shiny odds: ok");
    return 0;
}
