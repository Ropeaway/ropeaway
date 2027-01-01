#!/usr/bin/env python3
"""The "What plays where" section of every release's notes, made from README.md's Platforms table.

README's "## Platforms" table is where a support change is written (a console starts to play on a platform, a beta
is checked on a device, Linux gets tested), so the release notes read it instead of keeping their own copy:
desktop-release.yml puts this section in the ropeaway-v notes, and release-all.yml's android-v notes are made from
those. The table's marks become words: a check is "plays", a cross is "doesn't play", the play-only mark is dropped
(its cell says "beta" or "play only" itself), and any other cell is kept as written.

  python3 scripts/release_support.py [--repo OWNER/NAME]   print the section (markdown)
  python3 scripts/release_support.py --check               only check the table still reads (CI, release-all plan)
"""
import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
README = ROOT / "README.md"
PLATFORMS = ("Windows", "Linux", "Android")
# The consoles every release should speak about; a README edit that drops or renames one fails --check.
CONSOLES = ("Game Boy / Color", "Game Boy Advance", "Nintendo DS", "Nintendo 3DS", "RPG Maker fan games")
DASHES = re.compile("[‒–—―]")


def read_table(text):
    """The Platforms table as {row label: [cell per platform]}, in README order."""
    m = re.search(r"^## Platforms\s*\n(.*?)(?=^## )", text, re.S | re.M)
    if not m:
        raise SystemExit("release_support: README.md has no '## Platforms' section")
    rows = [line for line in m.group(1).splitlines() if line.startswith("|")]
    if len(rows) < 3:
        raise SystemExit("release_support: README.md's Platforms section has no table")
    head = [c.strip() for c in rows[0].strip("|").split("|")]
    if head[1:] != list(PLATFORMS):
        raise SystemExit(f"release_support: the Platforms table's columns are {head[1:]}, expected {list(PLATFORMS)}")
    table = {}
    for line in rows[2:]:
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) != len(PLATFORMS) + 1:
            raise SystemExit(f"release_support: this Platforms row doesn't have {len(PLATFORMS)} cells: {line}")
        table[cells[0].strip("*").strip()] = cells[1:]
    missing = [c for c in ("State",) + CONSOLES if c not in table]
    if missing:
        raise SystemExit(f"release_support: the Platforms table has no row for {', '.join(missing)}")
    return table


def words(cell):
    """One cell in plain words: the table's marks become 'plays' / 'doesn't play'."""
    cell = cell.replace("`", "").strip()
    if cell.startswith("✅"):
        rest = cell[1:].strip()
        if not rest:
            return "plays"
        return "plays " + rest if rest.startswith("(") else "plays, " + rest
    if cell.startswith("❌"):
        rest = cell[1:].strip()
        return "doesn't play" + (" " + rest if rest else "")
    if cell.startswith("▶"):
        cell = cell[1:].strip()
    cell = re.sub(r"^(\w+):", r"\1,", cell)  # "Beta: they play" reads "beta, they play" after "Android:"
    return cell[:1].lower() + cell[1:] if cell else "not known"


def section(table, repo, platform=None):
    """The full section, or (with a platform) just that platform's lines, for the update box."""
    if platform:
        i = PLATFORMS.index(platform)
        out = [f"### On {platform}", "", f"- State: {words(table['State'][i])}."]
        out += [f"- {c}: {words(table[c][i])}." for c in CONSOLES]
        text = "\n".join(out + [""])
        if DASHES.search(text):
            raise SystemExit("release_support: README.md's Platforms table has an em or en dash; use a comma or colon")
        return text
    out = ["### What plays where", ""]
    state = dict(zip(PLATFORMS, table["State"]))
    out.append("- " + "; ".join(f"**{p}**: {words(state[p])}" for p in PLATFORMS) + ".")
    for console in CONSOLES:
        cells = dict(zip(PLATFORMS, table[console]))
        out.append(f"- **{console}**: " + "; ".join(f"{p}: {words(cells[p])}" for p in PLATFORMS) + ".")
    out += ["", f"Every game, ROM hack and fan game you can play, and what the companion follows in each, is in "
                f"[Game support](https://github.com/{repo}#game-support).", ""]
    text = "\n".join(out)
    if DASHES.search(text):
        raise SystemExit("release_support: README.md's Platforms table has an em or en dash; use a comma or colon")
    return text


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--repo", default="otherwurld/ropeaway", help="OWNER/NAME for the Game support link")
    ap.add_argument("--check", action="store_true", help="only check that README's Platforms table reads")
    args = ap.parse_args()
    text = section(read_table(README.read_text(encoding="utf-8")), args.repo)
    if args.check:
        print("release_support: README.md's Platforms table reads")
        return
    sys.stdout.write(text)


if __name__ == "__main__":
    main()
