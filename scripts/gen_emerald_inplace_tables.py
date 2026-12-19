#!/usr/bin/env python3
"""Generates the names of a ROM hack that edits retail Emerald or Ruby in place (its code at retail's addresses), from
the ROM the user owns and the retail ROM it was made from (nothing is downloaded). The desktop runs such a hack as the
retail game with these laid over the shared tables (a `HackText`: only what differs from retail, title-cased like the
shared tables).

    scripts/gen_emerald_inplace_tables.py <game-key> <hack.gba> <retail.gba>

Each retail's tables (RETAIL): gSpeciesNames (11-byte names), gBaseStats (28 bytes, types +6 / +7), gMoveNames (13),
gBattleMoves (12: power +1, type +2), gItems (44 bytes, name inline) and gRegionMapEntries (8 bytes, the name pointer at
+4). A hack that repointed a table is read where retail's literal pools for it now point. Ruby rev 0's tables sit 0x18
below rev 1's: a rev 0 hack is compared with rev 1 (`shift`), its words read at rev 0's addresses. A game is a GAMES
entry; its checks stop a table being read from the wrong release.
"""
import hashlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_firered_hack_tables import CH, kstr, title, u8, u32  # noqa: E402

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "app", "src", "main", "kotlin",
                       "com", "pokedaisy", "app", "companion", "data")
SPECIES, MOVES, ITEMS = 412, 355, 377
RETAIL = {
    "emerald": dict(sha1="f3ae088181bf583e55daf962a92bb46f4f1d07b7", sections_count=213,
                    t=dict(species=0x083185C8, base_stats=0x083203CC, move_names=0x0831977C, battle_moves=0x0831C898,
                           items=0x085839A0, sections=0x085A147C)),
    # Ruby (USA) rev 1 ("V1.1"): gRegionMapEntries' first name is LITTLEROOT{0xFC 0x00}TOWN.
    "ruby": dict(sha1="610b96a9c9a7d03d2bafb655e7560ccff1a6d894", sections_count=88,
                 t=dict(species=0x081F7184, base_stats=0x081FEC30, move_names=0x081F8338, battle_moves=0x081FB144,
                        items=0x083C5580, sections=0x083E73E0)),
}

GAMES = {
    # Pokemon RiverTeal (32 MB, BPEE): retail Emerald edited in place (every table and RAM word of retail's literal pools
    # holds, but gTrainers 0x08FF2000 and the wild headers 0x08F91540), a region of its own: its map sections renamed,
    # Deoxys's forms named at 274-276, a few items and moves of its own.
    "riverteal": dict(
        label="Pokemon RiverTeal", suffix="RiverTeal", out="RiverTealGen.kt", retail="emerald",
        sha1="2a15013b",
        checks=dict(species={274: "Deoxys (N)"}, moves={16: ("Gust", 2, 60)}, items={52: "Shiny Ball"},
                    sections={0: "Maplewoods Town", 16: "Route 301"}),
    ),
    # Pokemon Light Platinum (Ruby rev 0 in place): names in mixed case, five moves of its own, its own region.
    "light_platinum": dict(
        label="Pokemon Light Platinum", suffix="LightPlatinum", out="LightPlatinumGen.kt", retail="ruby", shift=-0x18,
        sha1="3b0d97f9",
        # rev 0's gItems sit 0x1C below rev 1's (MASTER BALL's record at 0x083C5590). Its moves are a table of its own,
        # 511 of them (the code's 42 / 132 literals point there; rev 0's place keeps an older copy nothing reads).
        at=dict(items=0x083C5564, move_names=0x08B1EED0, battle_moves=0x08B193D0, sections=0x083E73CC), moves=512,
        checks=dict(species={252: "Turtwig", 411: "Reshiram"}, moves={148: ("Lava Surf", 10, 95), 415: ("Leaf Storm", 12, 140)},
                    items={1: "Master Ball", 13: "Potion"}, sections={0: "Central City", 1: "Esmerald City"}),
    ),
    # Pokemon Emerald Extended Cut (32 MB, BPEE): retail Emerald rebuilt from the decomp with agbcc, its RAM retail's
    # (functions matched into retail by pret's symbols), its tables moved: each found the same way.
    "emerald_extended_cut": dict(
        label="Pokemon Emerald Extended Cut", suffix="EmeraldExtendedCut", out="EmeraldExtendedCutGen.kt", retail="emerald",
        sha1="1cba8678",
        at=dict(species=0x08355840, base_stats=0x0835D684, move_names=0x083569F4, battle_moves=0x08359B4C,
                items=0x088F9C6C, sections=0x08917E0C),
        checks=dict(species={}, moves={}, items={272: "Skateboard"}, sections={130: "Mt. Silver", 99: "Route 26"}),
    ),
}


def text(d, a, maxlen):
    """A name, its {0xFC xx} control codes read as a space (Ruby's map section names)."""
    out, o = [], a - 0x08000000
    end = o + maxlen
    while 0 <= o < min(end, len(d)) and d[o] != 0xFF:
        b = d[o]
        if b == 0xFC:
            out.append(" ")
            o += 2
            continue
        out.append(None if b not in CH else (" " if b in (0xFA, 0xFB, 0xFE) else CH[b]))
        o += 1
    if None in out:
        return None
    s = " ".join("".join(out).split())
    return s if s and set(s) not in ({"?"}, {"-"}) else None


def tables(retail, rd, d, shift):
    """The hack's address of each table: retail's literal-pool words for it, read in the hack (rev 0: retail's plus shift)."""
    out = {}
    for k, v in retail["t"].items():
        pools = [i for i in range(0, 0x400000, 4) if u32(rd, 0x08000000 + i) == v] if not shift else []
        words = [u32(d, 0x08000000 + i) for i in pools]
        out[k] = max(set(words), key=words.count) if words else v + shift
    return out


def read(d, t, sections_count, moves=MOVES):
    sp, ty = {}, {}
    for i in range(1, SPECIES):
        sp[i] = text(d, t["species"] + 11 * i, 11)
        ty[i] = (u8(d, t["base_stats"] + 28 * i + 6), u8(d, t["base_stats"] + 28 * i + 7))
    mv = {}
    for i in range(1, moves):
        a = t["battle_moves"] + 12 * i
        mv[i] = (text(d, t["move_names"] + 13 * i, 13), u8(d, a + 2), u8(d, a + 1))
    it = {i: text(d, t["items"] + 44 * i, 14) for i in range(1, ITEMS)}
    ms = {}
    for i in range(sections_count):
        p = u32(d, t["sections"] + 8 * i + 4)
        ms[i] = text(d, p, 32) if 0x08000000 <= p < 0x08000000 + len(d) else None
    return dict(species=sp, types=ty, moves=mv, items=it, sections=ms)


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in GAMES:
        sys.exit(__doc__)
    g = GAMES[sys.argv[1]]
    d, rd = open(sys.argv[2], "rb").read(), open(sys.argv[3], "rb").read()
    retail = RETAIL[g["retail"]]
    if hashlib.sha1(rd).hexdigest() != retail["sha1"]:
        sys.exit(f"the last ROM isn't retail {g['retail']} (sha1 {retail['sha1'][:8]}...)")
    if not hashlib.sha1(d).hexdigest().startswith(g["sha1"]):
        sys.exit(f"not {g['label']} (sha1 {g['sha1']}...)")
    t = {**tables(retail, rd, d, g.get("shift", 0)), **g.get("at", {})}
    print({k: hex(v) for k, v in t.items()})
    base, h = read(rd, retail["t"], retail["sections_count"]), read(d, t, retail["sections_count"], g.get("moves", MOVES))
    sp = {k: title(v) for k, v in h["species"].items() if v and v != base["species"][k]}
    ty = {k: v for k, v in h["types"].items() if v != base["types"][k] and h["species"][k]}
    mv = {k: (title(n), t, p) for k, (n, t, p) in h["moves"].items() if n and (n, t, p) != base["moves"].get(k)}
    it = {k: title(v) for k, v in h["items"].items() if v and v != base["items"][k]}
    ms = {k: title(v) for k, v in h["sections"].items() if v and v != base["sections"][k]}
    c = g["checks"]
    assert all(sp.get(k) == v for k, v in c["species"].items()), "species"
    assert all(mv.get(k, ())[:1] == v[:1] and all(x is None or x == y for x, y in zip(v[1:], mv[k][1:]))
               for k, v in c["moves"].items()), "moves"
    assert all(it.get(k) == v for k, v in c["items"].items()), "items"
    assert all(ms.get(k) == v for k, v in c["sections"].items()), "map sections"
    sfx = g["suffix"]
    body = (
        "package com.pokedaisy.app.companion.data\n\n"
        f"// GENERATED by scripts/gen_emerald_inplace_tables.py from the {g['label']} ROM (sha1 {g['sha1']}...)\n"
        f"// against retail {g['retail'].title()} - do not hand-edit. What it names / types differently, by retail's ids.\n\n"
        f"internal val hackText{sfx}: HackText by lazy {{\n"
        "    HackText(\n"
        "        species = mapOf(\n" +
        "".join(f"            {i} to {kstr(s)},\n" for i, s in sorted(sp.items())) + "        ),\n"
        "        types = mapOf(\n" +
        "".join(f"            {i} to SpeciesTypes({a}, {b}),\n" for i, (a, b) in sorted(ty.items())) + "        ),\n"
        "        moves = mapOf(\n" +
        "".join(f"            {i} to MoveInfo({kstr(n)}, {t}, {p}),\n" for i, (n, t, p) in sorted(mv.items())) + "        ),\n"
        "        items = mapOf(\n" +
        "".join(f"            {i} to {kstr(s)},\n" for i, s in sorted(it.items())) + "        ),\n"
        "        mapSecs = mapOf(\n" +
        "".join(f"            {i} to {kstr(s)},\n" for i, s in sorted(ms.items())) + "        ),\n"
        "    )\n"
        "}\n")
    path = os.path.join(OUT_DIR, g["out"])
    with open(path, "w", encoding="utf-8") as f:
        f.write(body)
    print("wrote", os.path.relpath(path), f"({len(sp)} species, {len(ty)} types, {len(mv)} moves, {len(it)} items, "
          f"{len(ms)} map sections its own)")


if __name__ == "__main__":
    main()
