#!/usr/bin/env python3
"""Writes linux/game_info_gen.h and the Android app's GameInfoGen.kt from gamedata/info/games.toml (the game info
Home's card shows) and gamedata/info/builds.toml (which version a file is), so both apps read the same entries.

    python3 scripts/gen_game_info.py           # write
    python3 scripts/gen_game_info.py --check   # exit 1 if the written file is stale (CI)
"""
import os
import re
import sys
import tomllib

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC = os.path.join(ROOT, "gamedata", "info", "games.toml")
BUILDS_SRC = os.path.join(ROOT, "gamedata", "info", "builds.toml")
ORDER_SRC = os.path.join(ROOT, "gamedata", "info", "play_order.txt")
OUT = os.path.join(ROOT, "linux", "game_info_gen.h")
KT = os.path.join(ROOT, "app", "src", "main", "kotlin", "com", "pokedaisy", "app", "companion", "ui", "look", "GameInfoGen.kt")

KINDS = {"original", "romhack", "fan game"}
SYSTEMS = {"GBA", "GB", "GBC", "NDS", "3DS", "Switch", "PC", "N64", "GC", "Wii"}
STATUS = {"Complete", "Beta", "Demo"}
DIFFICULTY = {"Vanilla", "Harder", "Hardcore"}
CREATURES = {"Realmon", "Fakemon", "Mixed"}
TAGS = {"Original", "QoL", "New story", "New region", "Big dex", "Open world", "Vanilla+", "Gen-up mechanics",
        "Nuzlocke-friendly", "Roguelite", "Short", "Long", "Anime story", "Remake", "Multi-region", "Villain side",
        "Mature", "Field effects", "Genre twist", "Spin-off"}
STRINGS = ["id", "title", "kind", "system", "base", "region", "author", "version", "status", "difficulty",
           "creatures", "starters", "windows", "android", "synopsis", "checked"]
# Originals only, left out of an entry that hasn't them: the year it came out and its generation ("" a spin-off).
OPTIONAL = ["released", "gen"]
SUPPORT = {"Full", "Partly", "Beta", "Play only", "Untested", "No"}
MAX_NAMES, MAX_TAGS = 12, 6


def fail(msg):
    sys.exit(f"gen_game_info: {msg}")


def c(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def check(g, ids, names):
    for k in STRINGS + ["names", "tags", "sources"]:
        if k not in g:
            fail(f"{g.get('id', '?')}: no {k}")
    gid = g["id"]
    if not re.fullmatch(r"[a-z0-9_]+", gid) or gid in ids:
        fail(f"{gid}: id must be unique lower snake case")
    ids.add(gid)
    for k, allowed in (("kind", KINDS), ("system", SYSTEMS), ("status", STATUS), ("difficulty", DIFFICULTY),
                       ("creatures", CREATURES),
                       ("windows", SUPPORT), ("android", SUPPORT)):
        if g[k] not in allowed:
            fail(f"{gid}: {k} {g[k]!r} is not one of {sorted(allowed)}")
    if not g["names"] or len(g["names"]) > MAX_NAMES:
        fail(f"{gid}: 1 to {MAX_NAMES} names")
    for n in g["names"]:
        if not re.fullmatch(r"[a-z0-9]+", n):
            fail(f"{gid}: name {n!r} must be plain (lower case letters and digits)")
        if n in names:
            fail(f"{gid}: name {n!r} is also {names[n]}'s")
        names[n] = gid
    if len(g["tags"]) > MAX_TAGS:
        fail(f"{gid}: at most {MAX_TAGS} tags")
    for t in g["tags"]:
        if t not in TAGS:
            fail(f"{gid}: tag {t!r} is not in the tag list")
    if g.get("released", "") and not re.fullmatch(r"(19|20)\d\d", g["released"]):
        fail(f"{gid}: released must be a year")
    if g.get("gen", "") and not re.fullmatch(r"[1-9]", g["gen"]):
        fail(f"{gid}: gen must be 1 to 9")
    if (g.get("released") or g.get("gen")) and g["kind"] != "original":
        fail(f"{gid}: released and gen are for originals")
    if not re.fullmatch(r"\d{4}-\d{2}-\d{2}", g["checked"]):
        fail(f"{gid}: checked must be YYYY-MM-DD")
    if not g["sources"]:
        fail(f"{gid}: give a source")
    for k in STRINGS:
        if "—" in g[k] or "–" in g[k]:
            fail(f"{gid}: no em or en dashes in {k}")


# Games the app knows that no generated table names (DS, 3DS, Switch and Game Boy carts found by their code, PC fan
# games by their folder). Every supported game needs an entry: add a game here when its support lands.
SUPPORTED = [
    "Diamond", "Pearl", "Platinum", "HeartGold", "SoulSilver", "Black", "White", "Black 2", "White 2",
    "Renegade Platinum", "Storm Silver", "Sacred Gold", "Blaze Black", "Blaze Black 2", "Volt White 2 Redux",
    "Boundless Black 2", "Heartfelt Gold", "Moon Black 2", "Origin HeartGold", "Mythic Silver", "Timeless Diamond",
    "Mystery Dungeon: Explorers of Sky", "Mystery Dungeon: Explorers of Time", "Mystery Dungeon: Explorers of Darkness",
    "Mystery Dungeon: Red Rescue Team", "X", "Y", "Omega Ruby", "Alpha Sapphire", "Sun", "Moon", "Ultra Sun",
    "Ultra Moon", "Rising Ruby", "Sinking Sapphire", "Prismatic Moon", "Mystery Dungeon - Gates to Infinity",
    "Super Mystery Dungeon", "Green", "Brown", "Red Gen II Graphics", "Yellow Gen II Graphics", "Mercury", "Clover",
    "Epsilon Emerald", "Crestfall", "Elysium", "Crystal Advance Redux", "Rhythm",
    "Let's Go Pikachu", "Shield", "Brilliant Diamond", "Legends Arceus", "Legends Z-A", "Scarlet",
    "Mystery Dungeon Rescue Team DX", "Pokkén Tournament DX", "Luminescent Platinum",
    "Awakening", "Bushido", "Desolation", "Empire", "Eon Guardians", "Fire Ash", "GS Vitro", "Giovanni Origins",
    "Indigo", "Insurgence", "Itinerant", "Keishou", "Opalo", "Phoenix Rising", "Realidea", "Reborn", "Rejuvenation",
    "Reminiscencia", "Tectonic", "Africanvs", "Floral Tempus",
]


def plain(name):
    """linux/game_info.c's game_info_plain, in Python."""
    name = re.sub(r"\([^)]*\)|\[[^\]]*\]", " ", name).replace("é", "e").replace("É", "e")
    p = re.sub(r"[^a-z0-9]", "", name.lower())
    return p[7:] if p.startswith("pokemon") and len(p) > 7 else p


def supported_titles():
    """Every game name the app's own tables give, plus SUPPORTED."""
    titles = list(SUPPORTED)
    games = open(os.path.join(ROOT, "3ds", "core", "pd_games_gen.c"), encoding="utf-8").read()
    titles += re.findall(r'\.title = "([^"]+)"', games)
    known = open(os.path.join(ROOT, "3ds", "core", "pd_game.c"), encoding="utf-8").read()
    a = known.index("KNOWN_ROMS[] = {")
    for t in re.findall(r'"([^"]{3,})"', known[a:known.index("\n};", a)]):
        if not re.fullmatch(r"[0-9a-f]{40}|B24[EP]", t) and "companion knows" not in t and "Game Boy" not in t:
            titles.append(re.sub(r"\s+v?\d+(\.\d+)+.*$", "", t)) # "Crestfall 2.1.0" is Crestfall
    return titles


def check_coverage(names):
    missing = sorted({t for t in supported_titles() if plain(t) and plain(t) not in names})
    if missing:
        fail("no game info for " + ", ".join(missing) + " (add an entry, or the name to one)")


def play_order(ids):
    """gamedata/info/play_order.txt (the play order file format, linux/play_order.h): game info ids, first to last,
    in phases. Returns the ids and the file's text from its ROPEAWAY PLAY ORDER line on, as the apps read it."""
    order, text, started = [], [], False
    for line in open(ORDER_SRC, encoding="utf-8"):
        line = line.strip()
        if not started:
            started = line == "ROPEAWAY PLAY ORDER"
            if started:
                text.append(line)
            continue
        if not line or line.startswith("#"):
            continue
        text.append(line)
        if line == "END":
            break
        if re.match(r"(NAME|ABOUT|PHASE|SKIP):", line):
            continue
        if line not in ids:
            fail(f"play_order.txt: {line!r} is no game info id")
        if line in order:
            fail(f"play_order.txt: {line!r} is listed twice")
        order.append(line)
    if not started or text[-1] != "END":
        fail("play_order.txt: needs a ROPEAWAY PLAY ORDER line and an END line")
    return order, "\n".join(text) + "\n"


FINGERPRINT = re.compile(r"[0-9a-f]{40}|(scripts|rgssad):[1-9][0-9]{4,9}")


def builds(ids):
    """gamedata/info/builds.toml: (fingerprint, game id, version), sorted by fingerprint."""
    with open(BUILDS_SRC, "rb") as f:
        data = tomllib.load(f)
    out, seen = [], set()
    for gid, table in data.items():
        if gid not in ids:
            fail(f"builds.toml: [{gid}] is no game info id")
        for fp, ver in table.items():
            if not FINGERPRINT.fullmatch(fp):
                fail(f"builds.toml: [{gid}] {fp!r} is no fingerprint (a SHA-1, scripts:<bytes> or rgssad:<bytes>)")
            if fp in seen:
                fail(f"builds.toml: {fp} is listed twice")
            if not isinstance(ver, str) or not ver or len(ver) > 31 or "—" in ver or "–" in ver:
                fail(f"builds.toml: [{gid}] {fp}: give its version (at most 31 bytes, no em or en dashes)")
            seen.add(fp)
            out.append((fp, gid, ver))
    return sorted(out)


def render(games, order, order_text, blds):
    out = ["/* Generated by scripts/gen_game_info.py from gamedata/info/games.toml: don't edit by hand. */",
           "#ifndef POCKET_GAME_INFO_GEN_H", "#define POCKET_GAME_INFO_GEN_H", "#include \"game_info.h\"", "",
           "static const struct game_info GAME_INFO[] = {"]
    for g in games:
        out.append("    {")
        for k in STRINGS:
            out.append(f"        .{k} = {c(g[k])},")
        for k in OPTIONAL:
            if g.get(k):
                out.append(f"        .{k} = {c(g[k])},")
        out.append("        .names = {" + ", ".join(c(n) for n in g["names"]) + "},")
        out.append("        .tags = {" + ", ".join(c(t) for t in g["tags"]) + "},")
        out.append("    },")
    out += ["};", "#define GAME_INFO_COUNT (int)(sizeof GAME_INFO / sizeof GAME_INFO[0])", "",
            "/* gamedata/info/play_order.txt: HOME's play order, first to last. */",
            "static const char *const GAME_PLAY_ORDER[] = {"]
    out += [f"    {c(i)}," for i in order]
    out += ["};", "#define GAME_PLAY_ORDER_COUNT (int)(sizeof GAME_PLAY_ORDER / sizeof GAME_PLAY_ORDER[0])", "",
            "/* gamedata/info/builds.toml: which version a file is, by its fingerprint (sorted, for bsearch). */",
            "static const struct game_build GAME_BUILDS[] = {"]
    out += [f"    {{{c(fp)}, {c(gid)}, {c(ver)}}}," for fp, gid, ver in blds]
    out += ["};", "#define GAME_BUILDS_COUNT (int)(sizeof GAME_BUILDS / sizeof GAME_BUILDS[0])", "",
            "/* The same file as PLAY ORDERS reads it (play_order.h): its name, phases and games. */",
            "static const char GAME_PLAY_ORDER_TEXT[] ="]
    out += ["    " + c(l)[:-1] + '\\n"' for l in order_text.splitlines()]
    out[-1] += ";"
    out += ["", "#endif", ""]
    return "\n".join(out)


def k(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("$", "\\$") + '"'


def render_kt(games, order, order_text, blds):
    out = ["// Generated by scripts/gen_game_info.py from gamedata/info/games.toml: don't edit by hand.",
           "package com.pokedaisy.app.companion.ui.look", "",
           "internal val GAME_INFO: List<RopeGameInfo> = listOf("]
    for g in games:
        out.append("    RopeGameInfo(")
        for key in STRINGS:
            out.append(f"        {key} = {k(g[key])},")
        for key in OPTIONAL:
            if g.get(key):
                out.append(f"        {key} = {k(g[key])},")
        out.append("        names = listOf(" + ", ".join(k(n) for n in g["names"]) + "),")
        out.append("        tags = listOf(" + ", ".join(k(t) for t in g["tags"]) + "),")
        out.append("    ),")
    out += [")", "", "/** gamedata/info/play_order.txt: HOME's play order, first to last. */",
            "internal val GAME_PLAY_ORDER: List<String> = listOf("]
    out += [f"    {k(i)}," for i in order]
    out += [")", "", "/** gamedata/info/builds.toml: which version a file is, by its fingerprint: (game info id, version). */",
            "internal val GAME_BUILDS: Map<String, Pair<String, String>> = mapOf("]
    out += [f"    {k(fp)} to ({k(gid)} to {k(ver)})," for fp, gid, ver in blds]
    out += [")", "", "/** The same file as PLAY ORDERS reads it (PlayOrders.kt): its name, phases and games. */",
            "internal val GAME_PLAY_ORDER_TEXT: String = listOf("]
    out += [f"    {k(l)}," for l in order_text.splitlines()]
    out += [').joinToString("\\n", postfix = "\\n")', ""]
    return "\n".join(out)


def main():
    with open(SRC, "rb") as f:
        data = tomllib.load(f)
    games = data.get("game", [])
    ids, names = set(), {}
    for g in games:
        check(g, ids, names)
    check_coverage(names)
    order, order_text = play_order(ids)
    blds = builds(ids)
    outs = {OUT: render(games, order, order_text, blds), KT: render_kt(games, order, order_text, blds)}
    if "--check" in sys.argv:
        for path, text in outs.items():
            old = open(path, encoding="utf-8").read() if os.path.exists(path) else ""
            if old != text:
                fail(f"{os.path.relpath(path, ROOT)} is stale: run python3 scripts/gen_game_info.py")
        return
    for path, text in outs.items():
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
    print(f"gen_game_info: {len(games)} games, {len(blds)} builds -> linux/game_info_gen.h, GameInfoGen.kt")


main()
