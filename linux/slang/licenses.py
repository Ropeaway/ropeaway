"""Writes THIRD_PARTY.txt: every crate linked into pd_slang (Linux and Windows builds), its license and the license
text it ships. Run after changing Cargo.lock: python3 linux/slang/licenses.py (needs cargo and the crates fetched)."""
import json, pathlib, re, subprocess

here = pathlib.Path(__file__).resolve().parent
TARGETS = ['x86_64-unknown-linux-gnu', 'aarch64-unknown-linux-gnu', 'x86_64-pc-windows-gnu']
NAMES = re.compile(r'^(LICEN[CS]E|COPYING|NOTICE|UNLICENSE)(?!.*\.cfg$)', re.I)


def apache(text):
    return 'Apache License' in text[:400] and 'Version 2.0, January 2004' in text[:600]


def run(*args):
    return subprocess.run(['cargo', *args], cwd=here, check=True, capture_output=True, text=True).stdout


linked = set()
for target in TARGETS:
    for line in run('tree', '--locked', '-e', 'normal', '--target', target, '--prefix', 'none',
                    '--format', '{p}').splitlines():
        if '(proc-macro)' in line or not line.strip():
            continue
        name, version = line.split()[:2]
        linked.add((name, version.lstrip('v')))
meta = json.loads(run('metadata', '--locked', '--format-version', '1'))
packages = sorted((p for p in meta['packages'] if (p['name'], p['version']) in linked and p['source']),
                  key=lambda p: (p['name'], p['version']))


def files(root):
    found = [f for f in sorted(root.iterdir()) if f.is_file() and NAMES.match(f.name)]
    # *-sys crates carry C/C++ sources: their own license files too.
    if root.name.split('-')[0].endswith('sys') or '-sys-' in root.name:
        for f in sorted(root.rglob('*')):
            if f.is_file() and NAMES.match(f.name) and f.parent != root and len(f.relative_to(root).parts) <= 4:
                found.append(f)
    return found


def mit_only(license_id, found):
    """Where MIT is one of the choices, the MIT text alone (it carries the copyright line)."""
    if not re.search(r'\bMIT\b', license_id) or ' AND ' in license_id:
        return found
    mit = [f for f in found if 'MIT' in f.name.upper() or 'Permission is hereby granted' in f.read_text(errors='replace')[:3000]]
    return mit or found


def no_apache(found):
    """The Apache 2.0 text is shown once at the end; a crate that offers something else shows that."""
    other = [f for f in found if not apache(f.read_text(errors='replace'))]
    return other or found


out = ['Crates linked into the shader-preset library (linux/slang): librashader and what it needs.',
       'Where a crate offers a choice of licenses, it is used under the first one named below that is shown in',
       'full (MIT where offered). librashader and its own crates (MPL-2.0 OR GPL-3.0) are used under GPL-3.0',
       '(see LICENSE). Every crate\'s source is on https://crates.io at the version shown.', '']
for p in packages:
    out.append(f"- {p['name']} {p['version']}: {p['license'] or 'see below'}" + (f" ({p['repository']})" if p.get('repository') else ''))
out.append('')
apache_text = ''
for p in packages:
    root = pathlib.Path(p['manifest_path']).parent
    if p['name'].startswith('librashader'):
        continue  # GPL-3.0: LICENSE
    chosen = no_apache(mit_only(p['license'] or '', files(root)))
    out.append('=' * 78)
    out.append(f"{p['name']} {p['version']} ({p['license']})")
    out.append('=' * 78)
    if not chosen:
        out.append(f"No license file in the crate; licensed {p['license']}: the standard text of that license applies.")
    seen = set()
    for f in chosen:
        text = f.read_text(errors='replace').strip()
        if text in seen:
            continue
        seen.add(text)
        out.append(f"--- {f.relative_to(root)}")
        if apache(text):
            apache_text = text
            out.append('The Apache License 2.0: its full text is at the end of this file.')
            continue
        out.append(text)
    out.append('')
out += ['=' * 78, 'The Apache License 2.0', '=' * 78, apache_text, '']
(here / 'THIRD_PARTY.txt').write_text('\n'.join(out) + '\n')
print(len(packages), 'crates,', (here / 'THIRD_PARTY.txt').stat().st_size, 'bytes')
