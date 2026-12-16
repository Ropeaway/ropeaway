#!/usr/bin/env python3
"""The BAG's TM / HM facts for both apps: each game family's machine moves and the move facts the bag shows beside
them (category, accuracy, PP), for the families whose own data isn't in the app already.

    python3 -I scripts/gen_machine_tables.py <FireRed.gba> <Emerald.gba> <pokediamond dir> <Black.nds> <Unbound.gba> \
        <RadicalRed.gba>

Writes app/src/main/kotlin/com/pokedaisy/app/companion/data/MachineTablesGen.kt and 3ds/core/pd_machines_gen.c (the
same tables for the desktop host and the 3DS, less the hacks' move facts: the core reads those from the ROM itself).
Numbers only: no names, no text.

  - Gen 3 retail: TM01..TM50, HM01..HM08 (items 289..346), read from FireRed 1.0 (USA) and Emerald (USA) at their
    gamedata `tmhmMoves`, checked equal. Every Gen 3 retail cart in every language has this list.
  - Gen 4 (Diamond, Pearl, Platinum, HeartGold, SoulSilver): accuracy, PP and category by move id from pokediamond's
    files/poketool/waza/waza_tbl.json (the cart's waza_tbl, which Platinum and HeartGold keep). Their machine lists
    are the app's already (Gen4MachinesPlatinum.kt, Gen4TablesHeartGold.kt).
  - Gen 5 (Black, White, Black 2, White 2): the same facts from Black (USA, Europe)'s /a/0/2/1, 0x24-byte records:
    category +2 (0 status, 1 physical, 2 special), accuracy +4 (101 never misses), PP +5.
  - Pokemon Unbound v2.1.1.1 (CFRU on FireRed 1.0), its own 120 TMs and 8 HMs:
      * the moves: gTMHMMoves 0x09A42B2A, the pointer ItemIdToBattleMoveId's CFRU hook (0x089F39B8) loads from 0x08125A8C;
        index = the item's byte +25 in gItems (0x08876200, 44-byte records keyed by .itemId) less one: TM01..TM120 are
        0..119 (items 289..338, then 376..445), HM01..HM08 120..127 (items 339..346);
      * which species fit each: gTMHMLearnsets 0x09650484 (CanMonLearnTMHM's pool, 0x08043C68), 16 bytes a species,
        bit n the machine at index n;
      * its moves' facts: gBattleMoves 0x08900000, 12-byte records: accuracy +3, PP +4, CFRU's split +10
        (0 physical, 1 special, 2 status).
    Checked: TM24 THUNDERBOLT, TM51 ROOST, TM120 NATURE POWER, HM08 ROCK CLIMB; BULBASAUR fits TM06 and HM01, PIDGEY
    HM02, MAGIKARP no TM06.
  - Pokemon Radical Red v4.1 (CFRU on FireRed 1.0), the same layout at its own places: gTMHMMoves 0x098224B8 (from the
    same 0x08125A8C literal), gItems 0x093C0000, gTMHMLearnsets 0x093E6DB4 (from 0x08043C68), species to 1375,
    gBattleMoves 0x091521D0 (its newer numbers: THUNDERBOLT power 90). Checked: TM24 THUNDERBOLT, HM01..HM08 retail's
    then ROCK CLIMB; BULBASAUR fits TM06 and HM01, PIDGEY HM02, MAGIKARP no TM06.

Packed facts: accuracy | PP << 8 | category << 16 (0 physical, 1 special, 2 status, 3 not known); accuracy 0 = never
misses. Move id 0 and holes are 3 << 16.
"""
import hashlib
import json
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KT = os.path.join(ROOT, "app/src/main/kotlin/com/pokedaisy/app/companion/data/MachineTablesGen.kt")
C = os.path.join(ROOT, "3ds/core/pd_machines_gen.c")

FIRERED_SHA1 = "41cb23d8dccc8ebd7c649cd8fbb58eeace6e2fdc"
EMERALD_SHA1 = "f3ae088181bf583e55daf962a92bb46f4f1d07b7"
BLACK_SHA1 = "a68b3bedf5c1e53556e41e59cdf396c20b331896"
UNBOUND_SHA1 = "b4776b82a4c7915d0fadeaa27e013523f99dfd94"
RADICAL_RED_SHA1 = "964f951a0fdaf209e4ea1344883ef0d557bb3a80"

UNKNOWN = 3 << 16


def u16(b, o):
    return struct.unpack_from("<H", b, o)[0]


def u32(b, o):
    return struct.unpack_from("<I", b, o)[0]


def read(path, sha1):
    d = open(path, "rb").read()
    got = hashlib.sha1(d).hexdigest()
    if got != sha1:
        sys.exit(f"{path}: sha1 {got}, expected {sha1}")
    return d


def gba(d, a):
    return a - 0x08000000


def gen3_machines(fr, em):
    a = [u16(fr, gba(fr, 0x0845A5A4) + 2 * i) for i in range(58)]
    b = [u16(em, gba(em, 0x08615B94) + 2 * i) for i in range(58)]
    assert a == b, "FireRed's and Emerald's machine lists differ"
    assert a[23] == 85 and a[50:] == [15, 19, 57, 70, 148, 249, 127, 291], a
    return a


def pack(acc, pp, cat):
    return acc | pp << 8 | cat << 16


def gen4_facts(decomp):
    j = json.load(open(os.path.join(decomp, "files/poketool/waza/waza_tbl.json")))["waza_tbl"]
    cls = {"CLASS_PHYSICAL": 0, "CLASS_SPECIAL": 1, "CLASS_STATUS": 2}
    out = [UNKNOWN] + [pack(m["accuracy"], m["pp"], cls[m["class"]]) for m in j[1:468]]
    assert len(out) == 468, len(out)
    # THUNDERBOLT, TOXIC (85% before Gen 5), EARTHQUAKE.
    assert out[85] == pack(100, 15, 1) and out[92] == pack(85, 10, 2) and out[89] == pack(100, 10, 0), out[92]
    assert out[129] & 0xFF == 0, "SWIFT never misses"
    return out


class Nds:
    def __init__(self, d):
        self.d = d
        self.fnt = d[u32(d, 0x40):u32(d, 0x40) + u32(d, 0x44)]
        self.fat = u32(d, 0x48)
        self.paths = {}
        self._walk(0xF000, "")

    def _walk(self, did, prefix):
        e = (did & 0xFFF) * 8
        p, fid = u32(self.fnt, e), u16(self.fnt, e + 4)
        while True:
            ln = self.fnt[p]
            p += 1
            if ln == 0:
                break
            name = self.fnt[p:p + (ln & 0x7F)].decode("latin1")
            p += ln & 0x7F
            if ln & 0x80:
                self._walk(u16(self.fnt, p), prefix + "/" + name)
                p += 2
            else:
                self.paths[prefix + "/" + name] = fid
                fid += 1

    def narc(self, path):
        i = self.paths[path]
        d = self.d[u32(self.d, self.fat + i * 8):u32(self.d, self.fat + i * 8 + 4)]
        assert d[:4] == b"NARC"
        o = u16(d, 0xC)
        fat, count = o + 12, u16(d, o + 8)
        o += u32(d, o + 4)
        o += u32(d, o + 4)
        base = o + 8
        return [d[base + u32(d, fat + k * 8):base + u32(d, fat + k * 8 + 4)] for k in range(count)]


def gen5_facts(black):
    moves = Nds(black).narc("/a/0/2/1")
    cat = {1: 0, 2: 1, 0: 2}
    out = [UNKNOWN]
    for m in moves[1:560]:
        acc = 0 if m[4] == 101 else m[4]
        out.append(pack(acc, m[5], cat[m[2]]))
    assert out[85] == pack(100, 15, 1) and out[92] == pack(90, 10, 2) and out[89] == pack(100, 10, 0), out[85]
    assert out[129] & 0xFF == 0 and out[468] == pack(0, 15, 2), (out[129], out[468])  # SWIFT; HONE CLAWS
    return out


def cfru(d, moves_at, items_at, learn_at, species, battle_at, own_check):
    """A CFRU hack's 120 TMs and 8 HMs: moves, each machine's item id, learnsets and its moves' facts."""
    table = gba(d, u32(d, gba(d, 0x08125A8C)))
    assert table == gba(d, moves_at), hex(table)
    moves = [u16(d, table + 2 * i) for i in range(128)]
    items = gba(d, items_at)
    item_index = {}
    for slot in range(1, 1000):
        e = items + 44 * slot
        iid = u16(d, e + 14)
        name = d[e:e + 4]
        # "TM" / "HM" in the Gen 3 charset: T 0xCE, H 0xC2, M 0xC7.
        if name[1] == 0xC7 and name[0] in (0xCE, 0xC2) and 0xA1 <= name[2] <= 0xAA and d[e + 25]:
            item_index[iid] = d[e + 25] - 1
    assert len(item_index) == 128 and sorted(item_index.values()) == list(range(128)), len(item_index)
    assert item_index[312] == 23 and moves[23] == 85, "TM24 THUNDERBOLT"
    assert item_index[339] == 120 and item_index[346] == 127
    own_check(item_index, moves)
    learn = gba(d, learn_at)
    assert u32(d, gba(d, 0x08043C68)) == learn_at

    def fits(sp, i):
        return d[learn + 16 * sp + i // 8] >> (i % 8) & 1

    assert fits(1, 5) and fits(1, 120) and fits(16, 121) and not fits(129, 5)
    learnsets = d[learn:learn + 16 * species]
    battle = gba(d, battle_at)
    top = max(moves)
    facts = [UNKNOWN]
    for m in range(1, top + 1):
        r = d[battle + 12 * m:battle + 12 * m + 12]
        facts.append(pack(r[3], r[4], r[10]) if r[10] <= 2 else UNKNOWN)
    assert facts[92] == pack(90, 10, 2) and facts[1] == pack(100, 35, 0), (facts[92], facts[1])
    assert facts[85] == pack(100, 15, 1), facts[85]
    index = [0] * 128
    for iid, i in item_index.items():
        index[i] = iid
    return moves, index, learnsets, facts


def unbound(d):
    def own(item_index, moves):
        assert item_index[376] == 50 and moves[50] == 395, "TM51 ROOST (Unbound's own move ids)"
        assert item_index[445] == 119
        assert moves[120:] == [15, 19, 57, 70, 291, 249, 127, 392], moves[120:]
    return cfru(d, 0x09A42B2A, 0x08876200, 0x09650484, 1294, 0x08900000, own)


def radical_red(d):
    def own(item_index, moves):
        assert moves[120:] == [15, 19, 57, 70, 148, 249, 127, 392], moves[120:]
        assert moves[0] == 365 and moves[50] == 395, (moves[0], moves[50])
    return cfru(d, 0x098224B8, 0x093C0000, 0x093E6DB4, 1376, 0x091521D0, own)


def kt_ints(name, xs, doc, per=16, hexa=False):
    rows = [", ".join(("0x%X" % x) if hexa else str(x) for x in xs[i:i + per]) for i in range(0, len(xs), per)]
    return f"/** {doc} */\ninternal val {name}: IntArray = intArrayOf(\n" + "".join(f"    {r},\n" for r in rows) + ")\n\n"


def c_ints(ctype, name, xs, doc, per=16, hexa=False):
    rows = [", ".join(("0x%X" % x) if hexa else str(x) for x in xs[i:i + per]) for i in range(0, len(xs), per)]
    return (f"// {doc}\nconst {ctype} {name}[{len(xs)}] = {{\n" + "".join(f"    {r},\n" for r in rows) + "};\n"
            f"const int {name}_count = {len(xs)};\n\n")


def main():
    if len(sys.argv) != 7:
        sys.exit(__doc__)
    fr = read(sys.argv[1], FIRERED_SHA1)
    em = read(sys.argv[2], EMERALD_SHA1)
    g3 = gen3_machines(fr, em)
    g4 = gen4_facts(sys.argv[3])
    g5 = gen5_facts(read(sys.argv[4], BLACK_SHA1))
    ub_moves, ub_items, ub_learn, ub_facts = unbound(read(sys.argv[5], UNBOUND_SHA1))
    rr_moves, rr_items, rr_learn, rr_facts = radical_red(read(sys.argv[6], RADICAL_RED_SHA1))

    docs = [
        ("gen3MachineMoves", "pd_gen3_machine_moves", "uint16_t", g3, False,
         "Gen 3 retail: TM01..TM50 then HM01..HM08's moves (items 289..346), every language's."),
        ("gen4MoveFacts", "pd_gen4_move_facts", "uint32_t", g4, True,
         "Gen 4's moves by id (Diamond to SoulSilver): accuracy | PP << 8 | category << 16."),
        ("gen5MoveFacts", "pd_gen5_move_facts", "uint32_t", g5, True,
         "Gen 5's moves by id (Black to White 2): accuracy | PP << 8 | category << 16."),
        ("unboundMachineMoves", "pd_unbound_machine_moves", "uint16_t", ub_moves, False,
         "Unbound's gTMHMMoves: TM01..TM120 then HM01..HM08."),
        ("unboundMachineItems", "pd_unbound_machine_items", "uint16_t", ub_items, False,
         "Unbound: each machine's item id, in gTMHMMoves' order."),
        ("unboundMoveFacts", "pd_unbound_move_facts", "uint32_t", ub_facts, True,
         "Unbound's moves by id, to its last machine move: accuracy | PP << 8 | category << 16 (CFRU's split)."),
        ("radicalRedMachineMoves", "pd_radical_red_machine_moves", "uint16_t", rr_moves, False,
         "Radical Red's gTMHMMoves: TM01..TM120 then HM01..HM08."),
        ("radicalRedMachineItems", "pd_radical_red_machine_items", "uint16_t", rr_items, False,
         "Radical Red: each machine's item id, in gTMHMMoves' order."),
        ("radicalRedMoveFacts", "pd_radical_red_move_facts", "uint32_t", rr_facts, True,
         "Radical Red's moves by id, to its last machine move: accuracy | PP << 8 | category << 16 (CFRU's split)."),
    ]
    learnsets = [("unbound", "UNBOUND", "Unbound", ub_learn), ("radicalRed", "RADICAL_RED", "Radical Red", rr_learn)]
    head = ("// Generated by scripts/gen_machine_tables.py from the FireRed, Emerald, Black, Unbound and Radical Red carts and\n"
            "// pokediamond's waza_tbl - do not hand-edit; rerun the script instead.\n")
    kt = head.replace("//", "//", 1) + "package com.pokedaisy.app.companion.data\n\n"
    for kname, _, _, xs, hexa, doc in docs:
        kt += kt_ints(kname, xs, doc, hexa=hexa)
    for kname, const, title, learn in learnsets:
        h = learn.hex()
        kt += (f"/** {title}'s gTMHMLearnsets, 16 bytes a species (to {len(learn) // 16 - 1}), as hex: bit n of a species' bytes,\n"
               f" * the machine at index n of [{kname}MachineMoves]. */\n"
               f"internal val {kname}MachineLearnsets: ByteArray by lazy {{ unhexBytes({const}_LEARNSETS) }}\n\n"
               f"private const val {const}_LEARNSETS =\n" +
               "".join(f'    "{h[i:i + 96]}" +\n' for i in range(0, len(h), 96)).rstrip(" +\n") + "\n\n")
    kt = kt.rstrip("\n") + "\n"
    open(KT, "w", newline="\n").write(kt)

    c = head + '#include "pd_machines.h"\n\n'
    # The desktop reads a GBA ROM's own move records (pd_move_accuracy, pd_move_kind): Unbound's facts aren't needed there.
    for _, cname, ctype, xs, hexa, doc in docs:
        if not cname.endswith("_move_facts") or cname.startswith("pd_gen"):
            c += c_ints(ctype, cname, xs, doc, hexa=hexa)
    for kname, _, title, learn in learnsets:
        cn = "pd_" + ("unbound" if kname == "unbound" else "radical_red")
        c += (f"// {title}'s gTMHMLearnsets: 16 bytes a species, bit n the machine at index n of {cn}_machine_moves.\n"
              f"const uint8_t {cn}_machine_learnsets[{len(learn)}] = {{\n" +
              "".join("    " + ", ".join(str(b) for b in learn[i:i + 32]) + ",\n" for i in range(0, len(learn), 32)) +
              "};\n" f"const int {cn}_machine_learnsets_count = {len(learn)};\n\n")
    c = c.rstrip("\n") + "\n"
    open(C, "w", newline="\n").write(c)
    print("wrote", KT, "and", C)


if __name__ == "__main__":
    main()
