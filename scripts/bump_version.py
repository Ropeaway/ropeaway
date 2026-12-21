#!/usr/bin/env python3
"""Set the next joint version of Ropeaway (Windows, Linux and Android share one number: VERSION).

    scripts/bump_version.py 0.4.0        # writes VERSION and a WHAT'S NEW draft for 0.4.0
    scripts/bump_version.py --next       # picks it: the newest ropeaway-v / android-v tag, bumped by the
                                         # conventional commits since the last ropeaway-v (feat minor, fix/perf patch)

The WHAT'S NEW draft (app/.../companion/WhatsNew.kt) lists the feat / fix / perf subjects since the last ropeaway-v
tag, at most 15 lines, each led by "New:", "Fix:" or "Faster:". Read it and shorten it before the PR: it is what an
Android player sees once after updating. Then open "chore: version x.y.z", merge it, and run release-all.yml.
"""
import pathlib, re, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'scripts'))
import release_notes  # noqa: E402
WHATSNEW = ROOT / 'app/src/main/kotlin/com/pokedaisy/app/companion/WhatsNew.kt'


def git(*a):
    return subprocess.run(['git', *a], cwd=ROOT, capture_output=True, text=True, check=True).stdout


def key(v):
    return [int(x) for x in re.split(r'[.]', v.split('-')[0])]


def last_tag(prefixes):
    tags = [t for t in git('tag', '--list').split() if t.startswith(prefixes)]
    return max(tags, key=lambda t: key(t.split('-v', 1)[1]), default=None)


def subjects():
    last = last_tag(('ropeaway-v',))
    rng = f'{last}..HEAD' if last else 'HEAD'
    return [s for s in git('log', '--first-parent', '--format=%s', rng).splitlines() if s]


def next_version():
    newest = last_tag(('ropeaway-v', 'android-v'))
    cur = key(newest.split('-v', 1)[1]) if newest else [0, 0, 0]
    subs = subjects()
    if any(re.match(r'^[a-z]+(\([^)]*\))?!:', s) for s in subs):
        return f'{cur[0] + 1}.0.0'
    if any(re.match(r'^feat(\([^)]*\))?:', s) for s in subs):
        return f'{cur[0]}.{cur[1] + 1}.0'
    if any(re.match(r'^(fix|perf)(\([^)]*\))?:', s) for s in subs):
        return f'{cur[0]}.{cur[1]}.{cur[2] + 1}'
    sys.exit('Nothing to release: no feat / fix / perf commit since the last ropeaway-v tag.')


def kotlin_string(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('$', '\\$') + '"'


def whats_new(version):
    text = WHATSNEW.read_text()
    if f'"{version}"' in text:
        return False
    lead = {'feat': 'New', 'fix': 'Fix', 'perf': 'Faster'}
    new, fixes = [], []
    for s in subjects():
        if not release_notes.keep(s, 'android'):
            continue  # for Windows / Linux only, or a (dev) change: not an Android player's WHAT'S NEW
        s = release_notes.strip_tags(s)
        m = re.match(r'^(feat|fix|perf)(\([^)]*\))?!?:\s*(.+?)(\s*\(#\d+\))?$', s)
        if not m:
            continue
        line = f'{lead[m.group(1)]}: {m.group(3)[0].upper()}{m.group(3)[1:]}'
        (fixes if m.group(1) == 'fix' else new).append(line)
    new, fixes = new[:15], fixes[:max(0, 15 - min(len(new), 15))]
    if not new and not fixes:
        new = [f'Version {version}: the same version as the Windows and Linux program.']
    name = 'NOTES_ROPEAWAY_' + version.replace('.', '_').replace('-', '_')
    sections = []
    for title, items in (('NEW', new), ('FIXES', fixes)):
        if items:
            body = ''.join(f'                    {kotlin_string(i)},\n' for i in items)
            sections.append(f'            Section(\n                {title},\n                listOf(\n{body}                ),\n            ),\n')
    block = (f'    /** {version}: the same version as the Windows and Linux program (one release, release-all.yml). */\n'
             f'    private val {name} = Notes(\n        "{version}",\n        listOf(\n{"".join(sections)}        ),\n    )\n\n')
    text = text.replace('listOf(NOTES_ROPEAWAY_', f'listOf({name}, NOTES_ROPEAWAY_', 1)
    anchor = '    /** The first Ropeaway release'
    if anchor not in text or name not in text:
        sys.exit('WhatsNew.kt changed shape: add the notes by hand.')
    WHATSNEW.write_text(text.replace(anchor, block + anchor, 1))
    return True


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    v = next_version() if sys.argv[1] == '--next' else sys.argv[1]
    if not re.fullmatch(r'\d+\.\d+\.\d+(\.\d+)?(-[0-9A-Za-z.]+)?', v):
        sys.exit(f'{v} is not x.y.z')
    if any(int(x) > 99 for x in v.split('-')[0].split('.')):
        sys.exit(f'{v}: each part is at most 99 (the Android version code), so roll over to the next minor')
    (ROOT / 'VERSION').write_text(v + '\n')
    wrote = whats_new(v.split('-')[0])
    print(f'VERSION = {v}' + ('; WHAT\'S NEW draft written: read and trim it' if wrote else '; WHAT\'S NEW already has it'))


if __name__ == '__main__':
    main()
