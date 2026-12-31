#!/usr/bin/env python3
"""
The GUIDE's per-area data (HERE's ITEMS and PEOPLE, and from it WHERE IS) for a closed ROM hack on Emerald's engine
(pokeemerald, pokeemerald-expansion, or a fork of either), read from the ROM the user owns (nothing downloaded), in
the line format gen_guide_areas_rom.py writes:

    python3 scripts/gen_guide_areas_emerald_rom.py <hack> "<rom.gba>" [--out FILE] [--rows] [--profile P]

<hack> is a key of HACKS below (its SHA-1, the GuideId name and the item table the app already reads). Writes
app/src/main/kotlin/com/pokedaisy/app/companion/data/GuideAreas<Cls>Gen.kt (--out another file, --rows prints the
lines instead). gen_guide_areas_monomyth.py's reading of the map data, generalized:

  - gMapGroups by shape (pointers to lists of 0x1C-byte map headers); a map's area is its header's mapsec (+0x14).
  - The items: the hack's gItems / gItemsInfo (its name field's address and stride, from the hack's TOML) and its
    names (the app's ItemNames<Hack>.kt). The item count bounds every item id; the key pocket is the value the
    bikes, rods and the like share in the record's pocket byte, found as the one byte every record keeps small
    where those items agree and the Potion and the Poke Ball each differ.
  - gStdScripts, item balls, hidden items and gifts as gen_guide_areas_monomyth.py finds them. A ball whose shared
    script finds VAR_RESULT takes its item from the object template field the ball's native reads (pokeemerald's
    `ldrh` pattern, else the field that gives every such ball a named item), its count from the template's
    movement-range nibble where pokeemerald-expansion keeps it. Hidden items read either the u16 item / u16 flag
    pair or expansion 1.16's packed word (item:11, flag:13, quantity:7), whichever gives every hidden item a named
    item and a flag of its own; the flag base is read from GetInteractedBackgroundEventScript's code where it is
    pokeemerald's, else FLAG_HIDDEN_ITEMS_START (0x1F4).
  - Gifts: also expansion's `givemon` (a callnative to ScrCmd_createmon / ScrCmd_givemon with its argument block,
    found as the native whose calls carry that block's shape).

Script commands are decoded with the argument sizes of one PROFILES entry: pokeemerald's (data/script_cmd_table.inc
and asm/macros/event.inc), each pokeemerald-expansion release group's changes to them, or Monomyth's own. With no
--profile the one that decodes the hack's scripts with the fewest unknown commands wins (printed). A command past
the profile's stops that path.
"""
import collections
import hashlib
import os
import re
import struct
import sys

BASE = 0x08000000
ROM_SIZE = 0x02000000  # expansion's callnative / command-table `requests_effects` marker
DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "app", "src", "main", "kotlin", "com",
                    "pokedaisy", "app", "companion", "data")
MAX_SPECIES = 0x4000  # a var's id (0x4000+) is no species
MAX_GIFTS_PER_SCRIPT = 5
MAX_AREAS_PER_GIFT = 6  # more areas than this: a shared center / mart script
FLAG_HIDDEN_ITEMS_START = 0x1F4

# key: (sha1, GuideId name, generated file's class part, ItemNames file, name-field base, stride, title)
HACKS = {
    "lazarus": ("7dcdc7e2", "LAZARUS", "Lazarus", "ItemNamesLazarus.kt",
                0x0886855C, 0x50, "Lazarus v2.0"),
    "monomyth_v1_1": ("eb660caf", "MONOMYTH_V1_1", "MonomythV11", None, None, None, "Monomyth v1.1"),
    "seaglass": ("b9f4d332", "SEAGLASS", "Seaglass", "ItemNamesSeaglass.kt", 0x0867E77C, 0x54, "Emerald Seaglass"),
    "tmt2": ("3fa8e61e", "TMT2", "Tmt2", "ItemNamesTmt2.kt", 0x086B99B0, 0x54, "Too Many Types 2 v1.5.2"),
    "soulgold": ("dacb6e40", "SOULGOLD", "SoulGold", "ItemNamesSoulGold.kt", 0x0875B360, 0x2C, "SoulGold v1.2.1"),
    "glazed": ("e10105d8", "GLAZED", "Glazed", "ItemNamesGlazed.kt", 0x085839A0, 0x2C, "Glazed"),
    "imperium": ("1d20091c", "IMPERIUM", "Imperium", "ItemNamesImperium.kt", 0x086C7A78, 0x50, "Emerald Imperium"),
    "dreamstone": ("20e91aec", "DREAMSTONE", "Dreamstone", "ItemNamesDreamstone.kt", 0x0872F6CC, 0x50,
                   "Dreamstone Mysteries"),
    "petalburg": ("648c88a4", "PETALBURG", "Petalburg", "ItemNamesPetalburg.kt", 0x086FDAD4, 0x30,
                  "Petalburg Dynasty v1.12.2"),
    "petalburg_v1_14_2": ("0870a6d8", "PETALBURG_V1_14_2", "PetalburgV1142", "ItemNamesPetalburgV1142.kt", 0x0871E36C, 0x30,
                          "Petalburg Dynasty v1.14.2"),
    "wishes": ("60182b93", "WISHES", "Wishes", "ItemNamesWishes.kt", 0x086AF788, 0x2C, "Wishes of Tomorrow v1.2.6"),
    "wishes_v1_3_2": ("4a0eb6af", "WISHES_V1_3_2", "WishesV132", "ItemNamesWishesV132.kt", 0x086E9390, 0x2C,
                      "Wishes of Tomorrow v1.3.2"),
    "rowe": ("81bd0f4b", "ROWE", "Rowe", "ItemNamesRowe.kt", 0x08F76D78, 0x38, "R.O.W.E."),
    # Names read from the cart (gItemsInfo's name pointer at +0x14, as pd_rom_text.c reads them): "rom:<count>".
    "super_emerald": ("80f33214", "SUPER_EMERALD", "SuperEmerald", "rom:909", 0x08ADA8FC, 0x30, "Super Emerald"),
    # Names inline at the record's start (14 bytes), as pd_rom_text.c's pd_rom_text_tourmaline reads them: "rominline:<count>".
    "tourmaline": ("8879916a", "TOURMALINE", "Tourmaline", "rominline:829", 0x0883733C, 0x34, "Tourmaline"),
    "mu_magma": ("8d864746", "MU_MAGMA", "MuMagma", "rominline:828", 0x08651ADC, 0x50, "Mu Magma"),
    "gen3_evolved_v1_1_3": ("a023a48a", "GEN3_EVOLVED_V1_1_3", "Gen3EvolvedV113", "rom:901", 0x087C0CA4, 0x30,
                            "Generation 3 Evolved v1.1.3"),
    "gen3_evolved_v1_1_7": ("3ea196b3", "GEN3_EVOLVED_V1_1_7", "Gen3EvolvedV117", "rom:901", 0x087C72E0, 0x30,
                            "Generation 3 Evolved v1.1.7"),
    # Retail Emerald's gItems in place (inline names), as RiverTeal keeps it.
    "riverteal": ("2a15013b", "RIVERTEAL", "RiverTeal", "rominline:377", 0x085839A0, 0x2C, "RiverTeal"),
    "emerald_extended_cut": ("1cba8678", "EMERALD_EXTENDED_CUT", "EmeraldExtendedCut", "rominline:377", 0x088F9C6C, 0x2C,
                             "Emerald Extended Cut"),
    "crestfall_v2_1_0": ("75f4ba9c", "CRESTFALL_V2_1_0", "CrestfallV210", "rom:884", 0x089ED4F0, 0x30, "Crestfall v2.1.0"),
    "hns_legends_m9_17f": ("60eeefa2", "HNS_LEGENDS_M9_17F", "HnsLegendsM917f", "ItemNamesHnsLegends.kt", 0x08945A24, 0x2C,
                           "Heart and Soul Legends M9.17f"),
    "investigations": ("01392ba2", "INVESTIGATIONS", "Investigations", "rom:922", 0x086C3270, 0x30,
                       "Investigations: Turnabout at Sea"),
    # Ruby rev 0's gItems in place (inline names, its own in mixed case), as Light Platinum keeps it.
    "light_platinum": ("3b0d97f9", "LIGHT_PLATINUM", "LightPlatinum", "rominline:349", 0x083C5564, 0x2C, "Light Platinum"),
    # Ruby's gItems in place (inline names), as Ruby Destiny keeps it; its records' pocket bytes are overwritten (see
    # KEY_ITEMS_FIXED).
    "ruby_destiny": ("d4fccf1f", "RUBY_DESTINY", "RubyDestiny", "rominline:349", 0x083C5580, 0x2C, "Ruby Destiny"),
    "ceruleum_alt": ("1e27af00", "CERULEUM_ALT", "CeruleumAlt", "rom:831", 0x086FBC8C, 0x2C, "Ceruleum v1.1.1"),
    "spirits_of_the_storm": ("a0ebb902", "SPIRITS_OF_THE_STORM", "SpiritsOfTheStorm", "rom:829", 0x08650868, 0x2C,
                             "Spirits of the Storm"),
    # Epsilon Emerald v1.0.6: its gItems keeps the names inline (36-byte records, the description at + 0x14).
    "epsilon_emerald": ("5efff352", "EPSILON_EMERALD", "EpsilonEmerald", "rominline:629", 0x08FF57B4, 0x24,
                        "Epsilon Emerald v1.0.6"),
    # Team Rocket Edition: Dragonsden 1.5: vanilla's 0x2C-byte gItems shape with expansion's 923 ids, names inline.
    "team_rocket_v1_5": ("40780347", "TEAM_ROCKET_V1_5", "TeamRocketV15", "rominline:923", 0x08C833B0, 0x2C,
                         "Team Rocket Edition: Dragonsden 1.5"),
}

# Argument codes: B 1 byte, H 2, W 4, digits that many opaque bytes, D dynmultichoice (HHBBBHBB, a count byte, that
# many words). pokeemerald's commands 0x00-0xE2:
VANILLA = (
    ("00 01 02 03 0c 0d 27 2d 2e 30 32 35 43 5a 5d 5e 5f 66 68-6d 72 76 78 8b-8e 94 96 a0 a3 a5 ae b2 b7"
     " c5 c8-cb cf d0 d4 d6 d8-da", ""),
    ("04 05 23 24 67 86-88 9b b8-ba bd be db df", "W"),
    ("06 07 0f 11 12 13 1d 85 bb bc bf", "BW"),
    ("08 09 0e 37 38 77 7e 97 a6 c3 c7 dc", "B"),
    ("0a 0b 10 14 1b 1c 3c 6e 98 ab c0 c1 c2", "BB"),
    ("15 20", "WW"),
    ("16-1a 21 22 26 2c 42 44-47 49 4a a1 ac ad af b0", "HH"),
    ("1e 1f", "WB"),
    ("25 28 29 2a 2b 2f 31 34 36 48 4b-4e 51 53 55 60-62 64 7a 7c 89 8f 99 9a 9c 9e 9f a4 a7 b3-b5"
     " cd ce d3 d5", "H"),
    ("33 5b 65 d2", "HB"),
    ("39-3b 3d-41 c4 d1 d7 e0", "7"),
    ("4f", "HW"),
    ("50", "HWBB"),
    ("52 54 56 58 59 75 a9", "HBB"),
    ("57 63", "HHH"),
    ("6f 73 74", "4"),
    ("70 71", "5"),
    ("79", "HBHWWB"),
    ("7b", "BBH"),
    ("7d 7f-84 9d c6 dd de e1", "BH"),
    ("8a 93", "BBB"),
    ("90-92", "WB"),
    ("95", "3"),
    ("a2", "HHHH"),
    ("a8", "HBBB"),
    ("aa", "BBHHBB"),
    ("b1", "BHHH"),
    ("b6", "HBH"),
    ("e2", "BHH"),
)
# Monomyth's own 247 commands (read off its command table's handlers; gen_guide_areas_monomyth.py).
MONOMYTH = (
    ("00 01 02 03 0c 0d 27 2d 2e 30 32 35 43 5a 5d 5e 5f 66 68-6d 72 76 78 8b-8e 94 96 a0 a3 a5 ae b2 b7"
     " c5 c7-cc cf d0 d4 d6 d8-da e5 e6 e7 ed", ""),
    ("04 05 23 24 67 86-88 9b b8-ba bd be db df ee f6", "W"),
    ("06 07 0f 11 12 13 1d 85 bb bc bf", "BW"),
    ("08 09 0e 37 38 77 7e 97 a6 c3 dc f3", "B"),
    ("0a 0b 10 14 1b 1c 3c 6e 98 ab c0 c1 c2", "BB"),
    ("15 20", "WW"),
    ("16-1a 21 22 26 2c 42 44-47 49 4a a1 ac ad af b0 ec f1 f5", "HH"),
    ("1e 1f", "WB"),
    ("25 28 29 2a 2b 2f 31 34 36 48 4b-4e 51 53 55 60-62 64 7a 7c 89 8f 99 9a 9c 9e 9f a4 a7 b3-b5"
     " cd ce d3 d5 e3 e9 ea eb f4", "H"),
    ("33 5b 65 d2", "HB"),
    ("39-3b 3d-41 c4 d1 d7 e0", "7"),
    ("4f", "HW"),
    ("50", "HWBB"),
    ("52 54 56 58 59 75 a9", "HBB"),
    ("57 63 f0", "HHH"),
    ("6f 73 74", "4"),
    ("70 71", "5"),
    ("79", "HBHWWB"),
    ("7b", "BBH"),
    ("7d 7f-84 9d c6 dd de e1", "BH"),
    ("8a 93", "BBB"),
    ("90-92", "WB"),
    ("95", "3"),
    ("a2", "HHHH"),
    ("a8", "HBBB"),
    ("aa", "HBHHBB"),
    ("b1", "BHHH"),
    ("b6", "HBHBW"),
    ("e2", "BHH"),
    ("e4 f2", "BBBHH"),
    ("e8", "BW"),
    ("ef", "HBHWHHHH"),
)
TB_OLD = "old"   # trainerbattle's arguments by its type byte (pokeemerald up to expansion 1.10)
TB_111 = "BBHWWWBHWWWWW"   # expansion 1.11-1.14: one fixed block
TB_115 = TB_111 + "B"      # 1.15+: and the rival flags
# Each expansion release group's changes on top of the one before (asm/macros/event.inc at each tag).
PROFILES = collections.OrderedDict()
PROFILES["pokeemerald"] = (VANILLA, {}, TB_OLD)
PROFILES["expansion-1.7"] = (VANILLA, {0xB6: "HBHHBH"}, TB_OLD)
PROFILES["expansion-1.8"] = (VANILLA, {0xB6: "HBHHBH", 0xE3: "D", 0xE4: "WH"}, TB_OLD)
PROFILES["expansion-1.9"] = (VANILLA, {0xB6: "HBHHBH", 0xE3: "D", 0xE4: "WH", 0xAA: "HBHHBB"}, TB_OLD)
PROFILES["expansion-1.11"] = (VANILLA, {0xB6: "HBHHBH", 0xE3: "D", 0xE4: "WH", 0xAA: "HBHHBB"}, TB_111)
PROFILES["expansion-1.12"] = (VANILLA, {0xB6: "HBHHBH", 0xE3: "D", 0xE4: "WH", 0xAA: "HBHHBB", 0xDC: "BB"}, TB_111)
PROFILES["expansion-1.13"] = (VANILLA, {0xB6: "HBHHBH", 0xE3: "D", 0xE4: "WH", 0xAA: "HBHHBB", 0xDC: "BB",
                                        0x7C: "BB", 0xE5: "H"}, TB_111)
PROFILES["expansion-1.15"] = (VANILLA, {0xB6: "HBHHBH", 0xE3: "D", 0xE4: "WH", 0xAA: "HBHHBB", 0xDC: "BB",
                                        0x7C: "BB", 0xE5: "H", 0xE6: "W"}, TB_115)
PROFILES["monomyth"] = (MONOMYTH, {}, TB_OLD)

ARG_SIZE = {"B": 1, "H": 2, "W": 4, "S": 4, "3": 3, "4": 4, "5": 5, "7": 7}
TB_TYPES = {0: "HHWW", 1: "HHWWS", 2: "HHWWS", 3: "HHW", 4: "HHWWW", 5: "HHWW", 6: "HHWWWS", 7: "HHWWW",
            8: "HHWWWS", 9: "HHWW", 10: "HHWW", 11: "HHWW", 12: "HHWW", 13: "HHW", 14: "HHWWS", 15: "HHWWS",
            16: "HHWWWS", 17: "HHWWWS", 18: None, 19: "HHWW"}
END, RETURN, CALL, GOTO, GOTO_IF, CALL_IF, GOTOSTD, CALLSTD = 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09
BRANCH_E8 = 0xE8  # Monomyth's own goto_if: byte, then the target
CALLNATIVE, SETVAR, SETORCOPYVAR, SETFLAG, CHECKFLAG = 0x23, 0x16, 0x1A, 0x29, 0x2B
ADDITEM, CHECKITEMSPACE, TRAINERBATTLE, GIVEMON, GIVEEGG, GIVEMON_MOVES = 0x44, 0x46, 0x5C, 0x79, 0x7A, 0xEF
LOCK, FACEPLAYER = 0x6A, 0x5A
STOPS = {0x02, 0x03, 0x05, 0x08, 0x0C, 0x0D, 0x5E, 0x5F}
VAR_8000, VAR_8001, VAR_8004, VAR_8005, VAR_RESULT = 0x8000, 0x8001, 0x8004, 0x8005, 0x800D
KEY_NAMES = {"mach bike", "acro bike", "bicycle", "bike", "old rod", "good rod", "super rod", "town map", "coin case",
             "itemfinder", "dowsing machine", "dowsing mchn", "wailmer pail", "sprayduck", "devon goods", "go-goggles",
             "basement key", "s.s. ticket", "ss ticket", "pokéblock case", "pokeblock case", "pokéflute",
             "poké flute", "vs seeker", "vs. seeker", "exp. share", "card key", "silph scope"}


def build_sizes(groups, over):
    out = {}
    for ops, spec in groups:
        for o in ops.split():
            lo, hi = (int(x, 16) for x in o.split("-")) if "-" in o else (int(o, 16),) * 2
            for k in range(lo, hi + 1):
                out[k] = spec
    out.update(over)
    return out


class Rom:
    def __init__(self, data):
        self.d = data

    def u8(self, a): return self.d[a - BASE]
    def u16(self, a): return struct.unpack_from("<H", self.d, a - BASE)[0]
    def u32(self, a): return struct.unpack_from("<I", self.d, a - BASE)[0]
    def isrom(self, p): return BASE <= p <= BASE + len(self.d) - 4
    def raw(self, a, n): return self.d[a - BASE:a - BASE + n]


def fail(msg):
    raise RuntimeError(msg)


def note(msg):
    print(msg, file=sys.stderr)


def native(p):
    """A callnative / command-table target without expansion's +ROM_SIZE `requests_effects` marker."""
    return p - ROM_SIZE if BASE + ROM_SIZE <= p < BASE + 2 * ROM_SIZE else p


# Key items by id where a hack's gItems records can't tell them (Ruby Destiny wrote text over the records' pocket bytes
# but kept Ruby's ids: MACH BIKE 259 .. DEVON SCOPE 288).
KEY_ITEMS_FIXED = {
    "ruby_destiny": (349, set(range(259, 289))),
}

# gStdScripts' obtain-item and find-item ids where its table can't be read (Ruby Destiny overwrote its first entries;
# its scripts still `callstd 0` / `callstd 1` as Ruby's).
STD_FIXED = {
    "ruby_destiny": ({0}, {1}),
}

# gMapGroups where the shape search can't find it (a hack that moved it and blanked a map header): its address.
MAP_GROUPS_AT = {
    "ruby_destiny": 0x0880B5E8,  # 29 groups, the last one new (its 0x0880E260 list)
    "team_rocket_v1_5": 0x08A335D8,  # GUIDE_TABLES_TEAM_ROCKET's (its lists only 2-aligned)
}


def map_groups_at(r, g):
    """(gMapGroups, group count) for a known address: the pointers to lists of map headers there."""
    n = 0
    while n < 64 and r.isrom(r.u32(g + 4 * n)) and r.isrom(r.u32(r.u32(g + 4 * n))):
        n += 1
    return g, n


def find_map_groups(r):
    """(gMapGroups, group count): the longest run of pointers to lists of map headers."""
    def header_ok(h):
        return r.isrom(h) and h % 4 == 0 and r.isrom(r.u32(h)) and r.isrom(r.u32(h + 4)) and r.u8(r.u32(h + 4)) < 64
    words = memoryview(r.d)[:len(r.d) // 4 * 4].cast("I")
    best = None
    for i, w in enumerate(words):
        if not (BASE <= w < BASE + len(r.d) - 4) or w % 4:
            continue
        g, n = BASE + 4 * i, 0
        while n < 64:
            lst = r.u32(g + 4 * n)
            if not r.isrom(lst) or lst % 4 or not header_ok(r.u32(lst)):
                break
            n += 1
        if n >= 20 and (best is None or n > best[1]):
            best = (g, n)
    if best is None:
        fail("no gMapGroups in the ROM")
    return best


def maps(r, groups, count):
    """(group, num, header) of every map. A group's list ends where the next list in ROM order starts."""
    out, seen = [], set()
    starts = sorted({r.u32(groups + 4 * gi) for gi in range(count)} | {groups})
    for gi in range(count):
        lst = r.u32(groups + 4 * gi)
        end = next((s for s in starts if s > lst), None)
        for mi in range(256):
            p = lst + 4 * mi
            if end is not None and p >= end:
                break
            h = r.u32(p)
            if not r.isrom(h) or h % 4:
                break
            if r.isrom(r.u32(h)) and r.isrom(r.u32(h + 4)) and h not in seen:
                seen.add(h)
                out.append((gi, mi, h))
    return out


def find_items_monomyth(r):
    """Monomyth's gItems by shape (32-byte records from its "????????" item 0): (count, pocket by item)."""
    def rec_ok(e):
        name = r.raw(e + 6, 14)
        if 0xFF not in name:
            return False
        desc, f1, f2 = r.u32(e + 0x1C), r.u32(e + 0x14), r.u32(e + 0x18)
        return r.isrom(desc) and (f1 == 0 or r.isrom(f1)) and (f2 == 0 or r.isrom(f2)) and r.u8(e + 3) >> 3 < 16
    best = None
    for m in re.finditer(re.escape(b"\xac" * 8 + b"\xff"), r.d):
        e = BASE + m.start() - 6
        if e % 4:
            continue
        n = 0
        while rec_ok(e + 32 * n):
            n += 1
        if n >= 100 and (best is None or n > best[1]):
            best = (e, n)
    if best is None:
        fail("no gItems in the ROM")
    e, n = best
    pockets = [r.u8(e + 32 * i + 3) >> 3 for i in range(n)]
    note("gItems at %#x, %d items, key pocket %d" % (e, n, max(pockets)))
    return n, set(i for i in range(n) if pockets[i] == max(pockets))


def item_names(fname):
    text = open(os.path.join(DATA, fname), encoding="utf-8").read()
    return {int(i): n for i, n in re.findall(r'^\s*(\d+) to "((?:[^"\\]|\\.)*)"', text, re.M)}


def rom_item_names(r, base, stride, count, inline=0):
    """{id: name} from the name pointer each record keeps at `base`, or the name itself there (`inline` bytes long)
    (Gen 3 text, as far as the key-item match needs)."""
    names = {}
    for i in range(count):
        p = base + stride * i if inline else r.u32(base + stride * i)
        if not BASE <= p < BASE + len(r.d):
            continue
        s = ""
        for b in r.d[p - BASE:p - BASE + 20]:
            if b == 0xFF:
                break
            s += (chr(b - 0xBB + 65) if 0xBB <= b <= 0xD4 else chr(b - 0xD5 + 97) if 0xD5 <= b <= 0xEE
                  else chr(b - 0xA1 + 48) if 0xA1 <= b <= 0xAA else "é" if b == 0x1B else " " if b == 0 else "?")
        names[i] = s
    return names


def find_items_named(r, names, base, stride):
    """(item count, key item ids): the pocket byte is the offset in the record where every item's value is small,
    the key items by name all agree and the Potion and the Poke Ball each differ from them."""
    n = max(names) + 1
    low = {i: s.lower().replace("é", "e") for i, s in names.items()}
    keys = [i for i, s in low.items() if s.replace("e", "é") in KEY_NAMES or s in KEY_NAMES]
    potion = next(i for i, s in low.items() if s == "potion")
    ball = next(i for i, s in low.items() if s in ("poke ball", "pokeball"))
    if len(keys) < 3:
        fail("only %d key items by name" % len(keys))
    found = []
    # A whole byte, or expansion 1.16's `importance:2, notConsumed:1, pocket:5` bitfield's top five bits.
    for off in range(-stride + 1, stride):
        for shift in (0, 3):
            val = lambda i: r.u8(base + stride * i + off) >> shift
            vals = [val(i) for i in range(1, n)]
            # (A names file may run a few ids past the ROM's table.)
            if sum(v > 12 for v in vals) > 0.01 * len(vals) or len(set(vals)) < 4:
                continue
            kv = collections.Counter(val(i) for i in keys)
            key, agree = kv.most_common(1)[0]
            p, b = val(potion), val(ball)
            # POCKET_NONE (0) is no pocket: the key pocket is never 0. A hack may move one of them (Exp. Share).
            if agree >= 0.8 * len(keys) and key != 0 and p != key and b != key and p != b:
                found.append((off, shift, key))
    # off and off +- stride read the same field (of the next or the previous record): keep the nearer one.
    found = sorted({min(((o, sh, k), (o - stride if o > 0 else o + stride, sh, k)), key=lambda x: abs(x[0]))
                    for o, sh, k in found}, key=lambda x: abs(x[0]))
    found = [f for i, f in enumerate(found) if all((f[0] - g[0]) % stride or f[1:] != g[1:] for g in found[:i])]
    if len(found) != 1:
        fail("pocket byte: %d candidates %s" % (len(found), found))
    off, shift, key = found[0]
    ids = {i for i in range(1, n) if r.u8(base + stride * i + off) >> shift == key}
    note("items: %d (names file), pocket at name%+d >> %d, key pocket %d (%d key items)" % (n, off, shift, key, len(ids)))
    return n, ids


def find_std(r, decode):
    """({obtain-item std ids}, {find-item std ids}): gStdScripts is the [start, end) pair its handlers' literal
    pools hold."""
    words = memoryview(r.d)[:len(r.d) // 4 * 4].cast("I")
    pairs = collections.Counter()
    for i in range(len(words) - 1):
        s, e = words[i], words[i + 1]
        if BASE <= s < e <= s + 4 * 64 and (e - s) % 4 == 0 and r.isrom(e):
            if all(r.isrom(r.u32(p)) for p in range(s, e, 4)):
                pairs[s, e] += 1
    for (s, e), hits in pairs.most_common():
        if hits < 2:
            break
        entries = [r.u32(p) for p in range(s, e, 4)]
        # Std_ObtainItem: `additem VAR_0x8000, VAR_0x8001` first (newer expansion copies VAR_0x8000 to VAR_0x8006
        # before it).
        add = bytes([ADDITEM]) + struct.pack("<HH", VAR_8000, VAR_8001)
        # (Or a native or a copyvar or two first: SoulGold, Imperium.)
        ob = [k for k, a in enumerate(entries) if r.raw(a, 5) == add or (r.raw(a, 1)[0] in (CALLNATIVE, 0x19)
                                                                       and add in r.raw(a, 20))]
        fi = [k for k, a in enumerate(entries)
              if r.raw(a, 2) == bytes([LOCK, FACEPLAYER]) and bytes([CHECKITEMSPACE]) + struct.pack("<HH", VAR_8000, VAR_8001) in r.raw(a, 64)
              and bytes([0x19]) + struct.pack("<HH", VAR_8004, VAR_8000) in r.raw(a, 64)]
        core_op = CHECKITEMSPACE
        if not fi:
            # Ruby's Std_FindItem: `lock; faceplayer; waitse; additem VAR_0x8000, VAR_0x8001`, no checkitemspace.
            fi = [k for k, a in enumerate(entries) if k not in ob and r.raw(a, 2) == bytes([LOCK, FACEPLAYER])
                  and add in r.raw(a, 16)]
            core_op = ADDITEM
        if 1 <= len(ob) <= 2 and len(fi) == 1:  # (Imperium has two obtain-item variants.)
            core_find = [a for a, op, _ in decode(entries[fi[0]]) if op == core_op]
            if not core_find:
                continue
            reach = [{a for a, _, _ in decode(x)} for x in entries]
            obtain = {k for k in range(len(entries)) for o in ob if entries[o] in reach[k] or entries[o] + 5 in reach[k]}
            find = {k for k in range(len(entries)) if core_find[0] in reach[k]}
            note("gStdScripts at %#x (%d entries): obtain-item %s, find-item %s" % (s, len(entries), sorted(obtain),
                 sorted(find)))
            return obtain, find
    fail("no gStdScripts with an obtain-item and a find-item entry")


def thumb_ldr_lit(r, pc):
    return r.u32(((pc + 4) & ~3) + 4 * (r.u16(pc) & 0xFF))


BG_SWITCH = re.compile(rb"\x48\x79(.)\x28.\xd8\x80\x00.\x49\x40\x18\x00\x68\x87\x46", re.S)
HIDDEN_CASE = re.compile(rb".\x48(..)(.)\x23(..)\xc9\x18\x01\x80.\x49\x0a\x80", re.S)


def find_hidden_code(r):
    """pokeemerald's hidden-item case in GetInteractedBackgroundEventScript: (kinds, shift, base, script), else
    None."""
    found = []
    for m in BG_SWITCH.finditer(r.d):
        at = BASE + m.start()
        top = m.group(1)[0]
        table = thumb_ldr_lit(r, at + 8)
        if not r.isrom(table):
            continue
        cases = [r.u32(table + 4 * k) for k in range(top + 1)]
        if not all(r.isrom(c) and c & 1 == 0 for c in cases):
            continue
        for c in set(cases):
            h = HIDDEN_CASE.match(r.d, c - BASE)
            if not h:
                continue
            lsrs, imm, lsls = struct.unpack("<H", h.group(1))[0], h.group(2)[0], struct.unpack("<H", h.group(3))[0]
            if lsrs & 0xF83F != 0x0811 or lsls & 0xF83F != 0x001B:
                continue
            shift, base = (lsrs >> 6) & 0x1F, imm << ((lsls >> 6) & 0x1F)
            tail = re.compile(rb"\x01\x28.\xd0.\x48", re.S).search(r.d, c - BASE, c - BASE + 0x80)
            if not tail:
                continue
            script = thumb_ldr_lit(r, BASE + tail.start() + 4)
            found.append((tuple(k for k, x in enumerate(cases) if x == c), shift, base, script, at))
    if len(found) != 1:
        return None
    kinds, shift, base, script, at = found[0]
    note("bg event switch at %#x: kinds %s are hidden items, flag = ((word >> %d) + %#x) & 0xFFFF" % (at, list(kinds),
         shift, base))
    return kinds, shift, base, script


BALL_NATIVE = re.compile(rb".\x4b.\x48\x42\x68.\x48\x01\x88\x52\x68\x48\x00\x40\x18\xc0\x00\x80\x18\x18\x38(..)\x18\x80\x70\x47",
                         re.S)


def ball_field_code(r, nat):
    nat = native(nat)
    if not r.isrom(nat) or not nat & 1:
        return None
    m = BALL_NATIVE.match(r.d, (nat & ~1) - BASE)
    if not m:
        return None
    ins = struct.unpack("<H", m.group(1))[0]
    if ins & 0xF83F != 0x8800:
        return None
    return 2 * ((ins >> 6) & 0x1F)


class Decoder:
    def __init__(self, r, profile, n_cmds=256):
        groups, over, tb = PROFILES[profile]
        self.r, self.args, self.tb = r, build_sizes(groups, over), tb
        self.profile = profile
        for op in [k for k in self.args if k >= n_cmds]:
            del self.args[op]
        self.unknown = collections.Counter()
        self.mon_natives = {}  # native -> header form ("cs": side/slot first, "s": species first)
        self.item_cmd = None  # ITEM_CMDS
        self.cache = {}

    def mon_block(self, a):
        """(length past the callnative's word, species) when a's callnative is a createmon / givemon one."""
        r = self.r
        form = self.mon_natives.get(native(r.u32(a + 1)))
        if form is None:
            return None
        p = a + 5 + (2 if form == "cs" else 0)
        species, level, flags = r.u16(p), r.u16(p + 2), r.u32(p + 4)
        return 4 + (2 if form == "cs" else 0) + 8 + 2 * bin(flags).count("1"), species

    def size(self, a, op):
        """The command's length at a, else None."""
        r = self.r
        if op == TRAINERBATTLE:
            if self.tb == TB_OLD:
                spec = TB_TYPES.get(r.u8(a + 1), "HHWW")
                return None if spec is None else 2 + sum(ARG_SIZE[c] for c in spec)
            return 1 + sum(ARG_SIZE[c] for c in self.tb)
        if op == CALLNATIVE:
            mb = self.mon_block(a)
            if mb:
                return 1 + mb[0]
        spec = self.args.get(op)
        if spec is None:
            return None
        if spec == "D":
            return 1 + 11 + 4 * r.u8(a + 11)
        if spec[:1] == "#":
            return 1 + int(spec[1:])
        return 1 + sum(ARG_SIZE[c] for c in spec)

    def tb_scripts(self, a):
        r = self.r
        if self.tb == TB_OLD:
            spec, k, out = TB_TYPES.get(r.u8(a + 1), "HHWW"), a + 2, []
            for c in spec:
                if c == "S":
                    out.append(r.u32(k))
                k += ARG_SIZE[c]
            return out
        return [r.u32(a + 15), r.u32(a + 33)]  # event_script_a / event_script_b

    def decode(self, start):
        """[(addr, op, raw)] of every command reachable from start, each once, by address."""
        if start in self.cache:
            return self.cache[start]
        r = self.r
        out, todo, seen = [], [start], set()
        while todo:
            a = todo.pop()
            while r.isrom(a) and a not in seen:
                seen.add(a)
                op = r.u8(a)
                n = self.size(a, op)
                if n is None:
                    if op != TRAINERBATTLE:
                        self.unknown[op] += 1
                    break
                raw = r.raw(a, n)
                out.append((a, op, raw))
                if op == TRAINERBATTLE:
                    todo.extend(p for p in self.tb_scripts(a) if r.isrom(p))
                elif op in (CALL, GOTO):
                    todo.append(struct.unpack_from("<I", raw, 1)[0])
                elif op in (GOTO_IF, CALL_IF) or (op == BRANCH_E8 and self.args.get(BRANCH_E8) == "BW"):
                    todo.append(struct.unpack_from("<I", raw, 2)[0])
                if op in STOPS:
                    break
                a += n
        out.sort()
        self.cache[start] = out
        return out


def find_mon_natives(r, dec, starts):
    """The callnatives that are expansion's createmon / givemon: most of their calls carry its argument block."""
    hits, calls = collections.Counter(), collections.Counter()
    for s in starts:
        for a, op, raw in dec.decode(s):
            if op != CALLNATIVE:
                continue
            nat = native(struct.unpack_from("<I", raw, 1)[0])
            calls[nat] += 1
            for form, p in (("cs", a + 7), ("s", a + 5)):
                if form == "cs" and (r.u8(a + 5) > 1 or r.u8(a + 6) > 6):
                    continue
                sp, lv, fl = r.u16(p), r.u16(p + 2), r.u32(p + 4)
                if 0 < sp < MAX_SPECIES and 0 < lv <= 100 and fl < 1 << 26:
                    hits[nat, form] += 1
                    break
    out = {}
    for (nat, form), k in hits.items():
        if k >= 3 and k >= 0.5 * calls[nat]:
            out[nat] = form
    return out


def ball_head(dec, start):
    r, out, a = dec.r, [], start
    while r.isrom(a) and len(out) < 8:
        op = r.u8(a)
        n = dec.size(a, op)
        if n is None:
            return []
        raw = r.raw(a, n)
        out.append((a, op, raw))
        if op == CALLSTD:
            return out
        if op not in (CALLNATIVE, SETORCOPYVAR, LOCK, FACEPLAYER, CALL, GOTO, dec.item_cmd):
            return []
        a = struct.unpack_from("<I", raw, 1)[0] if op in (CALL, GOTO) else a + n
    return []


# Commands a hack added that put an item (u16 item, u16 count) in VAR_RESULT for the std script that follows:
# R.O.W.E.'s 0xE9 (its item randomizer's lookup; the item given is the unrandomized one).
ITEM_CMDS = {"rowe": 0xE9}


def var_pair(cmds, i, item_cmd=None):
    if i < 2 or cmds[i - 2][1] != SETORCOPYVAR or cmds[i - 1][1] != SETORCOPYVAR:
        return None
    a, b = struct.unpack_from("<HH", cmds[i - 2][2], 1), struct.unpack_from("<HH", cmds[i - 1][2], 1)
    if a[0] != VAR_8000 or b[0] != VAR_8001:
        return None
    if a[1] == VAR_RESULT and item_cmd is not None and i >= 3 and cmds[i - 3][1] == item_cmd:
        return struct.unpack_from("<H", cmds[i - 3][2], 1)[0], b[1]
    return a[1], b[1]


def flag_near(cmds, i):
    for _, op, raw in cmds[i + 1:i + 12]:
        if op == SETFLAG:
            return struct.unpack_from("<H", raw, 1)[0]
        if op in (END, RETURN):
            break
    for _, op, raw in reversed(cmds[max(0, i - 12):i]):
        if op == CHECKFLAG:
            return struct.unpack_from("<H", raw, 1)[0]
    return 0


def map_scripts(r, h):
    out, a = [], r.u32(h + 8)
    for _ in range(32 if r.isrom(a) else 0):
        t = r.u8(a)
        if t == 0:
            break
        p = r.u32(a + 1)
        if r.isrom(p):
            if t in (2, 4):
                for k in range(64):
                    if r.u16(p + 8 * k) == 0:
                        break
                    s = r.u32(p + 8 * k + 4)
                    if r.isrom(s):
                        out.append(s)
            else:
                out.append(p)
        a += 5
    return out


def all_starts(r, all_maps):
    """Every script a map's objects, coord events, bg scripts and map scripts start (sec, start, kind, obj)."""
    out = []
    for gi, mi, h in all_maps:
        sec, ev = r.u8(h + 0x14), r.u32(h + 4)
        if not r.isrom(ev):
            continue
        n_obj, n_coord, n_bg = r.u8(ev), r.u8(ev + 2), r.u8(ev + 3)
        objs, coords, bgs = r.u32(ev + 4), r.u32(ev + 12), r.u32(ev + 16)
        for k in range(n_obj if r.isrom(objs) else 0):
            o = objs + 0x18 * k
            if r.isrom(r.u32(o + 0x10)):
                out.append((sec, r.u32(o + 0x10), "obj", o))
        for k in range(n_coord if r.isrom(coords) else 0):
            if r.isrom(r.u32(coords + 0x10 * k + 0xC)):
                out.append((sec, r.u32(coords + 0x10 * k + 0xC), "coord", None))
        for k in range(n_bg if r.isrom(bgs) else 0):
            b = bgs + 0xC * k
            if r.isrom(r.u32(b + 8)):
                out.append((sec, r.u32(b + 8), "bg", b))
            else:
                out.append((sec, None, "bgword", b))
        for s in map_scripts(r, h):
            out.append((sec, s, "map", None))
    return out


def find_cmd_count(r):
    """gScriptCmdTable's length: the [start, end) pair of the two script contexts' InitScriptContext calls, every
    entry a Thumb handler (expansion's `requests_effects` ones +ROM_SIZE)."""
    words = memoryview(r.d)[:len(r.d) // 4 * 4].cast("I")
    pairs = collections.Counter()
    for i in range(len(words) - 1):
        s, e = words[i], words[i + 1]
        if BASE <= s < e and 190 * 4 <= e - s <= 300 * 4 and (e - s) % 4 == 0 and r.isrom(e):
            pairs[s, e] += 1
    for (s, e), hits in pairs.most_common():  # every pair: a big hack has more than 20 busier ones (Dragonsden)
        if hits >= 2 and all(native(r.u32(p)) & 1 and r.isrom(native(r.u32(p))) for p in range(s, e, 4)):
            note("gScriptCmdTable at %#x: %d commands" % (s, (e - s) // 4))
            return (e - s) // 4
    fail("no gScriptCmdTable")


def score(dec, starts):
    """(paths stopped on an unknown command, -commands decoded) over every script."""
    dec.unknown.clear()
    dec.cache.clear()
    cmds = sum(len(dec.decode(s)) for s in starts)
    return sum(dec.unknown.values()), -cmds


def pick_decoder(r, starts, n_cmds, profile=None):
    """The decoder for the hack: the PROFILES entry that decodes its scripts best (or the one given), then the size
    of each command it adds to that release's (0xE3 up, and any the profile doesn't know) found the same way: the
    argument size from 0 to 12 bytes that decodes the most."""
    uniq = sorted({s for _, s, _, _ in starts if s})
    mons = None
    tried = []
    for p in ([profile] if profile else [k for k in PROFILES if k != "monomyth"]):
        dec = Decoder(r, p, n_cmds)
        if mons is None:
            mons = find_mon_natives(r, dec, uniq)
        dec.mon_natives = mons
        tried.append(score(dec, uniq) + (p,))
    tried.sort()
    note("profiles (unknown, commands): %s" % ", ".join("%s %d/%d" % (p, b, -c) for b, c, p in tried))
    best = tried[0][2]
    dec = Decoder(r, best, n_cmds)
    dec.mon_natives = mons
    base = score(dec, uniq)
    todo = [op for op in range(0xE3, n_cmds) if dec.args.get(op) != "D"]
    todo += [op for op, _ in dec.unknown.most_common() if op < 0xE3 and op != TRAINERBATTLE]
    found = {}
    for op in todo:
        results = []
        for n in range(0, 13):
            dec.args[op] = "#%d" % n
            results.append(score(dec, uniq) + (n,))
        results.sort()
        (bad, cmds, n) = results[0]
        default = next((x for x in results if "#%d" % x[2] == PROFILE_SPEC(best, op)), None)
        if default and default[:2] == results[0][:2]:
            n = default[2]  # the profile's own size decodes as well: keep it
        dec.args[op] = "#%d" % n
        if (bad, cmds) < base or op >= 0xE3:
            found[op] = n
        base = min(base, (bad, cmds))
    dec.cache.clear()
    dec.unknown.clear()
    note("profile %s; command sizes found from the scripts: %s; unknown %d, commands %d" % (
        best, " ".join("%02x:%d" % kv for kv in sorted(found.items())), base[0], -base[1]))
    return dec


def PROFILE_SPEC(profile, op):
    groups, over, tb = PROFILES[profile]
    spec = build_sizes(groups, over).get(op)
    if spec is None or spec == "D":
        return None
    return "#%d" % sum(ARG_SIZE[c] for c in spec)


def hidden_rows(r, starts, n_items, names_ok):
    """HIDDEN rows: the bg events of the hidden-item kind, read by pokeemerald's code or by the layout that gives
    every one a named item and a flag of its own."""
    code = find_hidden_code(r)
    bgw = [(sec, b) for sec, s, kind, b in starts if kind == "bgword"]
    rows = set()
    if code:
        kinds, shift, base, _ = code
        for sec, b in bgw:
            if r.u8(b + 5) in kinds:
                w = r.u32(b + 8)
                item, flag = w & 0xFFFF, ((w >> shift) + base) & 0xFFFF
                if 0 < item < n_items:
                    rows.add((sec, "HIDDEN", item, flag, 1, 0, ""))
        return rows, "pokeemerald's code"
    # Either layout's flag offsets stay under 0x400 (FLAG_HIDDEN_ITEMS_START..0x5F4 at most); the packed one's
    # quantity is never 0. Hacks reuse a flag here and there, so most (not all) flags are distinct.
    layouts = {
        "u16 item / u16 flag": lambda w: (w & 0xFFFF, w >> 16, 1),
        "item:11 flag:13 quantity:7": lambda w: (w & 0x7FF, (w >> 11) & 0x1FFF, (w >> 24) & 0x7F),
    }
    best = None
    for kind in range(16):
        evs = [(sec, r.u32(b + 8)) for sec, b in bgw if r.u8(b + 5) == kind]
        if len(evs) < 10:
            continue
        for name, f in layouts.items():
            got = [(sec,) + f(w) for sec, w in evs]
            ok = sum(1 for _, i, fl, q in got if 0 < i < n_items and names_ok(i) and fl < 0x400 and q >= 1) / len(got)
            distinct = len({fl for _, _, fl, _ in got}) / len(got)
            # (R.O.W.E. is 87% clean: some of its flags are past the hidden range.)
            if ok > 0.85 and distinct > 0.6 and (best is None or (ok, len(got)) > best[0]):
                best = ((ok, len(got)), kind, name, got)
    if best is None:
        note("no hidden items found")
        return rows, "none"
    (score, cnt), kind, name, got = best
    for sec, item, fl, qty in got:
        if 0 < item < n_items and names_ok(item) and fl < 0x400 and qty >= 1:
            rows.add((sec, "HIDDEN", item, (fl + FLAG_HIDDEN_ITEMS_START) & 0xFFFF, qty, 0, ""))
    note("hidden items: bg kind %d, %s (%d events, %.0f%% clean), flag base %#x" % (kind, name, cnt, 100 * score,
         FLAG_HIDDEN_ITEMS_START))
    return rows, name


def generate(r, hack, profile=None):
    sha, gid, cls, names_file, item_base, stride, title = HACKS[hack]
    groups, count = map_groups_at(r, MAP_GROUPS_AT[hack]) if hack in MAP_GROUPS_AT else find_map_groups(r)
    all_maps = maps(r, groups, count)
    note("gMapGroups at %#x, %d groups, %d maps" % (groups, count, len(all_maps)))
    max_species = MAX_SPECIES
    if names_file and names_file.startswith("rominline:"):
        names = rom_item_names(r, item_base, stride, int(names_file[10:]), inline=14)
        n_items, key_items = KEY_ITEMS_FIXED.get(hack) or find_items_named(r, names, item_base, stride)
        names_ok = lambda i: bool(names.get(i, "").strip("? "))
    elif names_file and names_file.startswith("rom:"):
        names = rom_item_names(r, item_base, stride, int(names_file[4:]))
        n_items, key_items = find_items_named(r, names, item_base, stride)
        names_ok = lambda i: bool(names.get(i, "").strip("? "))
    elif names_file:
        names = item_names(names_file)
        sp_file = names_file.replace("ItemNames", "SpeciesNames")
        if os.path.exists(os.path.join(DATA, sp_file)):
            max_species = max(item_names(sp_file)) + 1  # the hack's own species count bounds a gift's species
        n_items, key_items = find_items_named(r, names, item_base, stride)
        names_ok = lambda i: bool(names.get(i, "").strip("? "))
    else:
        n_items, key_items = find_items_monomyth(r)
        names_ok = lambda i: True
    starts = all_starts(r, all_maps)
    profile = profile or ("monomyth" if hack.startswith("monomyth") else None)
    dec = pick_decoder(r, starts, find_cmd_count(r), profile)
    dec.item_cmd = ITEM_CMDS.get(hack)
    if dec.item_cmd is not None:
        dec.args[dec.item_cmd] = "#4"
        dec.cache.clear()
    profile = dec.profile
    note("createmon / givemon natives %s" % {hex(k): v for k, v in dec.mon_natives.items()})
    std_obtain, std_find = STD_FIXED.get(hack) or find_std(r, dec.decode)
    stats = collections.Counter()

    # Pass 1: item balls.
    rows, balls = set(), set()
    objects = [(sec, s, o) for sec, s, kind, o in starts if kind == "obj"]
    natives, shared = {}, collections.defaultdict(list)
    for sec, s, o in objects:
        cmds = ball_head(dec, s)
        for j, (_, op, raw) in enumerate(cmds):
            pair = var_pair(cmds, j, dec.item_cmd) if op == CALLSTD and raw[1] in std_find else None
            if not pair:
                continue
            item, qty = pair
            if item >= 0x4000:
                nats = [struct.unpack_from("<I", c[2], 1)[0] for c in cmds[:j] if c[1] == CALLNATIVE]
                fields = [f for f in (natives.setdefault(n, ball_field_code(r, n)) for n in nats) if f is not None]
                if len(fields) == 1:
                    item = r.u16(o + fields[0])
                    stats["ball from its field (code)"] += 1
                else:
                    shared[s].append((sec, o, qty))
                    continue
            else:
                stats["ball in its script"] += 1
            if 0 < item < n_items and 0 < qty < 0x4000:
                rows.add((sec, "ITEM", item, r.u16(o + 0x14), qty, 0, ""))
                balls.add(o)
    # Shared ball scripts whose native the code pattern doesn't know: the template field that names every ball's
    # item (+0x0E trainerRange_berryTreeId in pokeemerald-expansion), the count from movementRangeX if it's set.
    for s, objs in shared.items():
        if len(objs) < 5:
            continue
        best = None
        for off in (0x0E, 0x0C):
            vals = [r.u16(o + off) for _, o, _ in objs]
            ok = sum(1 for v in vals if 0 < v < n_items and names_ok(v))
            # (R.O.W.E. leaves a few balls' field 0.) A field that names a different item for most balls.
            if ok >= 0.85 * len(objs) and len(set(vals)) > len(vals) / 4 and (best is None or ok > best[1]):
                best = (off, ok)
        if best is None:
            note("shared ball script %#x (%d balls): no item field" % (s, len(objs)))
            continue
        off = best[0]
        nib = [r.u8(o + 9) & 0xF for _, o, _ in objs]
        # Most balls hold one item, so a count field reads 1 most often (Super Emerald keeps 8 in most balls' nibble:
        # no count).
        use_nib = (sum(1 for x in nib if x >= 1) >= 0.95 * len(objs)
                   and collections.Counter(nib).most_common(1)[0][0] == 1)
        for sec, o, qty in objs:
            item = r.u16(o + off)
            q = (r.u8(o + 9) & 0xF) if use_nib else (qty if qty < 0x4000 else 1)
            if 0 < item < n_items and names_ok(item):
                rows.add((sec, "ITEM", item, r.u16(o + 0x14), max(q, 1), 0, ""))
                balls.add(o)
                stats["ball from template +%#x%s" % (off, " (count from movement range)" if use_nib else "")] += 1

    # Pass 2: gifts; hidden items.
    hid, how = hidden_rows(r, starts, n_items, names_ok)
    rows |= hid
    stats["hidden (%s)" % how] = len(hid)
    scripts = [(sec, s, dec.decode(s), kind == "obj" and o in balls) for sec, s, kind, o in starts if s]
    uses = collections.Counter(s for _, s, _, _ in scripts)
    for sec, start, cmds, ball in scripts:
        before = set(rows)
        gives = std_obtain | std_find if uses[start] == 1 and not ball else std_obtain
        for i, (a, op, raw) in enumerate(cmds):
            pair = var_pair(cmds, i, dec.item_cmd) if op == CALLSTD and raw[1] in gives else None
            if op == ADDITEM:
                pair = struct.unpack_from("<HH", raw, 1)
            if pair and 0 < pair[0] < n_items and 0 < pair[1] < 0x4000 and names_ok(pair[0]):
                kind = "ITEM" if ball else "KEY" if pair[0] in key_items else "GIFT"
                rows.add((sec, kind, pair[0], flag_near(cmds, i), pair[1], 0, ""))
            elif op in (GIVEMON, GIVEEGG) or (op == GIVEMON_MOVES and profile == "monomyth"):
                species = struct.unpack_from("<H", raw, 1)[0]
                if 0 < species < max_species:
                    rows.add((sec, "EGG" if op == GIVEEGG else "MON", species, flag_near(cmds, i), 1, 0, ""))
            elif op == CALLNATIVE:
                mb = dec.mon_block(a)
                if mb and 0 < mb[1] < max_species:
                    rows.add((sec, "MON", mb[1], flag_near(cmds, i), 1, 0, ""))
        new = rows - before
        if len({(x[1], x[2]) for x in new}) > MAX_GIFTS_PER_SCRIPT:
            rows.difference_update(new)
            stats["scripts dropped as shops / menus"] += 1
    # A gift that turns up in many areas comes from a script every town's center or mart calls (the mystery-event
    # ticket, a hack's heal pass), not from anyone you can walk up to there.
    spread = collections.Counter(x[1:] for x in {(x[0], x[1], x[2], x[3]) for x in rows})
    common = {k for k, n in spread.items() if n > MAX_AREAS_PER_GIFT and k[0] not in ("ITEM", "HIDDEN")}
    if common:
        rows = {x for x in rows if (x[1], x[2], x[3]) not in common}
        stats["gifts dropped as shared center / mart scripts"] = len(common)
    if dec.unknown:
        note("unknown script commands (paths stopped there): %s" % {hex(k): v for k, v in dec.unknown.most_common(8)})
    note("found: %s" % dict(stats))
    return rows


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    opts = sys.argv[1:]
    val = lambda k: opts[opts.index(k) + 1] if k in opts else None
    for k in ("--out", "--profile"):
        if val(k) in args:
            args.remove(val(k))
    if len(args) < 2 or args[0] not in HACKS:
        sys.exit(__doc__ + "\nhacks: " + ", ".join(HACKS))
    hack = args[0]
    sha, gid, cls, *_, title = HACKS[hack]
    data = open(args[1], "rb").read()
    got = hashlib.sha1(data).hexdigest()
    if not got.startswith(sha):
        sys.exit("%s: SHA-1 %s, not %s's %s..." % (args[1], got, title, sha))
    rows = generate(Rom(data), hack, val("--profile"))
    lines = sorted("%d|%s|%d|%d|%d|%d|%s" % x for x in rows)
    kinds = collections.Counter(l.split("|")[1] for l in lines)
    note("%d lines in %d areas: %s" % (len(lines), len({l.split('|')[0] for l in lines}), dict(sorted(kinds.items()))))
    if "--rows" in opts:
        print("\n".join(lines))
        return
    out = val("--out") or os.path.join(DATA, "GuideAreas%sGen.kt" % cls)
    text = ["package com.pokedaisy.app.companion.data", "",
            "// Generated by scripts/gen_guide_areas_emerald_rom.py %s from the %s ROM (sha1 %s...); don't edit by hand."
            % (hack, title, got[:8]),
            "// %d things in %d areas. Line format: mapsec|kind|id|flag|qty|wants|where (see GuideAreas.kt)."
            % (len(lines), len({l.split('|')[0] for l in lines})),
            "internal val GUIDE_AREAS_%s_RAW: List<String> = listOf(" % gid]
    for k in range(0, len(lines), 800):
        text += ['    """'] + lines[k:k + 800] + ['""",']
    text.append(")")
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(text) + "\n")
    note("wrote %s" % os.path.normpath(out))


if __name__ == "__main__":
    main()
