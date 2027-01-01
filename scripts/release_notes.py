#!/usr/bin/env python3
"""Release notes that say only what matters to the people reading them.

Both apps ship from one version, but a player on Android has no use for a Windows-only fix, and the update box
is no place for a table of every console on every platform. So:

  android  the android-v release body (what the app's update box shows): the version's WHAT'S NEW lines from
           WhatsNew.kt (the same short lines the app shows after an update), then one "On Android" line
           from README's Platforms table. The full table stays on the ropeaway-v release page.
  filter   commit subjects (stdin) for one platform's release page: a line tagged for the other platform, or
           "(dev)", is dropped.

Tags go at the end of a subject, in brackets: (Android), (Windows), (Linux), (desktop), (dev). A subject with no
tag, or with "on both apps", is for everyone. Several tags on one subject (Android and Windows) keep it for both.

  python3 scripts/release_notes.py android --version 0.4.97 [--repo OWNER/NAME]
  python3 scripts/release_notes.py filter android|desktop < subjects.txt
"""
import argparse
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import release_support as rs  # noqa: E402

WHATSNEW = rs.ROOT / "app/src/main/kotlin/com/pokedaisy/app/companion/WhatsNew.kt"
TAG = re.compile(r"\((Android|Windows|Linux|desktop|dev)\)", re.I)
DESKTOP = {"windows", "linux", "desktop"}


def keep(line, platform):
    """Whether a subject is for `platform` ('android' or 'desktop')."""
    tags = {t.lower() for t in TAG.findall(line)}
    if not tags:
        return True
    if tags == {"dev"}:
        return False
    tags.discard("dev")
    mine = {"android"} if platform == "android" else DESKTOP
    return bool(tags & mine)


def strip_tags(line):
    return re.sub(r"\s*\((?:Android|Windows|Linux|desktop|dev)\)", "", line, flags=re.I)


def unescape(s):
    return re.sub(r"\\(.)", lambda m: {"n": " ", "t": " "}.get(m.group(1), m.group(1)), s)


def whats_new(version, text):
    """{'NEW': [...], 'FIXES': [...]} for one version's notes in WhatsNew.kt."""
    name = "NOTES_ROPEAWAY_" + version.replace(".", "_").replace("-", "_")
    m = re.search(r"private val " + re.escape(name) + r" = Notes\((.*?)(?=\n    /\*\*|\n    private val |\Z)", text, re.S)
    if not m:
        raise SystemExit(f"release_notes: WhatsNew.kt has no {name}")
    out = {}
    for chunk in m.group(1).split("Section(")[1:]:
        head = re.match(r"\s*(NEW|FIXES)\b", chunk)
        if head:
            out[head.group(1)] = [unescape(s) for s in re.findall(r'"((?:[^"\\]|\\.)*)"', chunk)]
    return out


def android_body(version, repo, whatsnew_text, readme_text):
    notes = whats_new(version, whatsnew_text)
    out = []
    for key, title in (("NEW", "New"), ("FIXES", "Fixes")):
        if notes.get(key):
            out += [f"### {title}", ""] + [f"- {s}" for s in notes[key]] + [""]
    out += [rs.section(rs.read_table(readme_text), repo, "Android"), ""]
    out += [f"The Windows and Linux zips of the same version are on the "
            f"[ropeaway-v{version}](https://github.com/{repo}/releases/tag/ropeaway-v{version}) release, with the "
            f"full list of what plays where.", ""]
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    a = sub.add_parser("android")
    a.add_argument("--version", required=True)
    a.add_argument("--repo", default="otherwurld/ropeaway")
    f = sub.add_parser("filter")
    f.add_argument("platform", choices=("android", "desktop"))
    args = ap.parse_args()
    if args.cmd == "android":
        sys.stdout.write(android_body(args.version.split("-")[0], args.repo,
                                      WHATSNEW.read_text(encoding="utf-8"), rs.README.read_text(encoding="utf-8")))
    else:
        for line in sys.stdin.read().splitlines():
            if keep(line, args.platform):
                print(strip_tags(line))


if __name__ == "__main__":
    main()
