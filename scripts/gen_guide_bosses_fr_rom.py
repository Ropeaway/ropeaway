#!/usr/bin/env python3
"""
NEXT BOSS for a FireRed-engine hack with no source, read from the ROM: the Kotlin `BOSSES_<NAME>` list a
Guide<Name>.kt holds (3ds/tools/gen_guide.py turns it into C).

Every map script that runs a trainerbattle and sets a badge flag (FLAG_BADGE01_GET 0x820 .. 0x827) or one of the
League's (FLAG_DEFEATED_LORELEI 0x4B8 .. 0x4BB) names a boss (gen_guide_areas_rom.py --bosses finds them). Each
badge's leader is the battled trainer whose class is a leader's (else the first one battled); its title is the class
and name from the ROM's gTrainers / gTrainerClassNames, its place the gym map's section name from sMapNames. The
League's members keep FireRed's first / rematch pair (the second trainer the room's script battles); the champion is
FireRed's rival when TRAINER_CHAMPION_FIRST_* (438 .. 440) still are CHAMPIONs, whose team answers the starter.

The tables are read through rev 0's literal pools (the words at FireRed's own literal offsets), so this only fits a
hack edited in place (CFRU builds included). `--trainers`, `--classes`, `--mapnames` override them.

    python3 scripts/gen_guide_bosses_fr_rom.py <rom.gba> <NAME> [--log areas.err] [--groups 083526A8]
"""
import collections
import os
import re
import struct
import subprocess
import sys

ROM_PATH, NAME = sys.argv[1], sys.argv[2]
R = open(ROM_PATH, "rb").read()
BASE = 0x08000000


def arg(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def u32(a): return struct.unpack_from("<I", R, a - BASE)[0]


# FireRed rev 0's literal-pool offsets of gTrainers, gTrainerClassNames and sMapNames.
TRAINERS = int(arg("--trainers", "0"), 16) or struct.unpack_from("<I", R, 0xFC00)[0]
CLASSES = int(arg("--classes", "0"), 16) or struct.unpack_from("<I", R, 0xD80A0)[0]
MAPNAMES = int(arg("--mapnames", "0"), 16) or struct.unpack_from("<I", R, 0xC0C94)[0]
MAPSEC_FIRST = 0x58  # KANTO_MAPSEC_START: sMapNames' first entry

CH = {0x00: " ", 0x1B: "é", 0x2D: "&", 0xAB: "!", 0xAC: "?", 0xAD: ".", 0xAE: "-", 0xB4: "'", 0xB8: ",", 0xBA: "/", 0xF0: ":"}
CH.update({0xA1 + i: str(i) for i in range(10)})
CH.update({0xBB + i: chr(65 + i) for i in range(26)})
CH.update({0xD5 + i: chr(97 + i) for i in range(26)})


def text(a, n=40):
    out = ""
    for b in R[a - BASE:a - BASE + n]:
        if b == 0xFF:
            break
        if b == 0x53 or b == 0x54:  # the PK / MN glyphs of "POKéMON"
            out += "PK" if b == 0x53 else "MN"
            continue
        out += CH.get(b, "?")
    return out.replace("PKMN", "POKéMON").strip()


def up(s):
    """Upper case, but POKéMON keeps its small é (as the games print it)."""
    return s.upper().replace("É", "é")


def trainer(t):
    rec = TRAINERS + 0x28 * t
    return R[rec - BASE + 1], text(rec + 4, 12)


def top_level(t):
    """The highest level in trainer t's party (vanilla's 8- / 16-byte structs by its party flags)."""
    rec = TRAINERS + 0x28 * t
    flags, size, party = R[rec - BASE], R[rec - BASE + 0x20], u32(rec + 0x24)
    stride = 16 if flags & 1 else 8
    if not BASE <= party < BASE + len(R) or not 0 < size <= 6:
        return 0
    return max(struct.unpack_from("<H", R, party - BASE + stride * i + 2)[0] for i in range(size))


def cls_name(c):
    return up(text(CLASSES + 13 * c, 13))


def mapsec(sec):
    if sec < MAPSEC_FIRST:
        return "MAP %d" % sec
    return up(text(u32(MAPNAMES + 4 * (sec - MAPSEC_FIRST))))


def boss_log():
    log = arg("--log")
    if log:
        return open(log, encoding="utf-8").read()
    cmd = [sys.executable, os.path.join(os.path.dirname(__file__), "gen_guide_areas_rom.py"), ROM_PATH, NAME, "--bosses"]
    if arg("--groups"):
        cmd += ["--groups", arg("--groups")]
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stderr


def main():
    hits = collections.defaultdict(list)  # flag -> [(mapsec, [trainers])]
    for m in re.finditer(r"BOSS mapsec (\d+) map \S+ trainers \[([^\]]*)\] flags \[([^\]]*)\]", boss_log()):
        sec, ts = int(m.group(1)), [int(x) for x in m.group(2).split(",")]
        flags = [int(f, 16) for f in re.findall(r"0x([0-9a-f]+)", m.group(3))]
        # FireRed's own gym script also sets its FLAG_DEFEATED_<LEADER> (0x4B0 ..): one that does is FireRed's left
        # behind where a hack wrote new gyms of its own (Dreams), so it counts a little less.
        stale = any(0x4B0 <= f <= 0x4B7 for f in flags)
        for f in flags:
            hits[f].append((sec, ts, stale))
    lines, why, picks = [], [], {}
    for n in range(8):
        flag = 0x820 + n
        if flag not in hits:
            why.append("badge %d: no script sets 0x%X" % (n + 1, flag))
            continue
        votes = collections.Counter()
        for sec, ts, stale in hits[flag]:
            for i, t in enumerate(ts):
                c, _ = trainer(t)
                votes[(t, sec)] += (10 if "LEADER" in cls_name(c) else 1) + (2 if i == 0 else 0) - (1 if stale else 0)
        picks[n] = votes
    # One trainer leads one gym: where two badges' best is the same trainer (Dreams' Jim, in its own gym and in FireRed's
    # old Saffron one), the badge it scores less for takes its best other trainer.
    for _ in range(8):
        best = {n: v.most_common(1)[0] for n, v in picks.items()}
        clash = [(a, b) for a in best for b in best if a < b and best[a][0][0] == best[b][0][0]]
        if not clash:
            break
        a, b = clash[0]
        loser = a if best[a][1] < best[b][1] else b
        t = best[loser][0][0]
        rest = collections.Counter({k: v for k, v in picks[loser].items() if k[0] != t})
        if not rest:
            break
        picks[loser] = rest
    # A gym town two badges' scripts share (Rhythm's Marina also battles in the Sylens's gym map) goes to the badge
    # that has no other; the other takes its next best town.
    for n, votes in picks.items():
        best = votes.most_common()
        sole = {v.most_common(1)[0][0][1] for m, v in picks.items() if m != n and len(v) == 1}
        (t, sec), _ = next((b for b in best if b[0][1] not in sole and b[0][0] == best[0][0][0]), best[0])
        # A leader with a first battle and a rematch record in the same script (Crystal Advance Redux, Liquid Crystal:
        # Falkner 21 at L14, 470 at L52): NEXT BOSS wants the first, the lower team.
        same = [k for k in votes if trainer(k[0])[1] == trainer(t)[1] and k[1] == sec]
        t = min(same, key=lambda k: top_level(k[0]))[0]
        flag = 0x820 + n
        c, name = trainer(t)
        title = up("%s %s" % (cls_name(c), name))
        # A town has its gym; a badge won elsewhere (Adventure Red's from TEAM ROCKET in SILPH CO.) is just there.
        town = re.search(r"\b(CITY|TOWN|ISLAND|HAMLET|VILLAGE|VOLCANO)$", mapsec(sec)) or "LEADER" in cls_name(c)
        where = mapsec(sec) + (" GYM" if town else "")
        lines.append('    Boss("%s", "%s", FLAG_BADGE01_GET + %d) { %d },' % (title, where, n, t))
        why.append("badge %d: trainer %d %s at %s (of %s)" % (n + 1, t, title, mapsec(sec), dict(votes)))
    league = []
    for n in range(4):
        flag = 0x4B8 + n
        if flag not in hits:
            break
        sec, ts, _ = hits[flag][0]
        c, name = trainer(ts[0])
        title = up("%s %s" % (cls_name(c), name))
        rematch = ts[1] if len(ts) > 1 else ts[0]
        if rematch == ts[0]:  # one team only (Jessie & James's League)
            league.append('    Boss("%s", "%s", FLAG_DEFEATED_LORELEI + %d) { %d },' % (title, mapsec(sec), n, ts[0]))
        else:
            league.append('    Boss("%s", "%s", FLAG_DEFEATED_LORELEI + %d, trainer = league(%d, %d)),'
                          % (title, mapsec(sec), n, ts[0], rematch))
        why.append("league %d: %d / %d %s" % (n + 1, ts[0], rematch, title))
    if len(league) == 4:
        lines += league
        champs = [trainer(t) for t in (438, 439, 440)]
        # FireRed's rival, unless a hack left its teams behind (Rhythm's League tops out above them: its champion is
        # someone else).
        league_top = max(top_level(int(re.search(r"(?:league\(|\{ )(\d+)", l).group(1))) for l in league)
        champ_top = min(top_level(t) for t in (438, 439, 440))
        if all("CHAMPION" in cls_name(c) for c, _ in champs) and champ_top >= league_top:
            lines.append('    Boss("CHAMPION (YOUR RIVAL)", "%s", FLAG_DEFEATED_LORELEI + 4) { p ->' % mapsec(hits[0x4B8][0][0]))
            lines.append("        val rivalOffset = when (p.variable(VAR_STARTER_MON)) { 2 -> 0; 1 -> 1; else -> 2 }")
            lines.append("        league(438, 739)(p) + rivalOffset")
            lines.append("    },")
            why.append("champion: FireRed's rival (438 .. 440)")
        else:
            why.append("champion: left out (438 .. 440 top level %d, the League's %d)" % (champ_top, league_top))
    else:
        why.append("league: %d of 4 rooms found, left out" % len(league))
    for w in why:
        print("# " + w, file=sys.stderr)
    print("internal val BOSSES_%s = listOf(" % NAME)
    print("\n".join(lines))
    print(")")


main()
