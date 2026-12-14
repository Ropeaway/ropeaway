#!/usr/bin/env python3
"""DATA PACKS (datapacks/README.md): check the pack source, sign it, and check a signed pack.

    python3 scripts/datapack.py check [datapacks/pack.txt]
        The source reads as a pack: its header, every entry complete, each config a gamedata config the desktop
        builds too (gamedata/targets/3ds.toml), each `set` a number field of the config schema. make check runs it.
    python3 scripts/datapack.py sign --key KEYFILE [--serial N] SOURCE OUTDIR
        Writes OUTDIR/pack.txt (the source with `serial N` after its header; N defaults to the time now) and
        OUTDIR/pack.sig (128 hex digits: the Ed25519 signature of pack.txt's bytes). KEYFILE is an OpenSSH private key
        (ssh-keygen -t ed25519) or 64 hex digits; - reads it from the DATAPACK_SIGNING_KEY environment variable.
    python3 scripts/datapack.py verify DIR [PUBLIC_KEY_HEX]
        DIR/pack.sig is the signature of DIR/pack.txt by the key (default: the one linux/datapack.c is built with).
    python3 scripts/datapack.py pubkey KEYFILE
        Prints the public key, as hex, for linux/datapack.c's POCKET_DATAPACK_KEY and DataPacks.PUBLIC_KEY.
"""
import os
import re
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "scripts"))

FORMAT = 1


def _info_tags():
    """gen_game_info.py's TAGS (read, not imported: that script runs when imported)."""
    import ast
    src = open(os.path.join(ROOT, "scripts", "gen_game_info.py"), encoding="utf-8").read()
    for node in ast.parse(src).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "TAGS":
            return ast.literal_eval(node.value)
    return set()


INFO_TAGS = _info_tags()
FILE_MAX = 256 * 1024
SHA1 = re.compile(r"[0-9a-f]{40}")
NAME = re.compile(r"[A-Za-z0-9_]{1,47}")


def fail(msg):
    sys.exit(f"datapack: {msg}")


def number(s):
    try:
        neg = s.startswith("-")
        t = s[1:] if neg else s
        v = int(t, 16) if t.lower().startswith("0x") else int(t, 8) if len(t) > 1 and t.startswith("0") else int(t)
        return -v if neg else v
    except ValueError:
        return None


def known():
    """The configs the desktop builds (by gamedata name) and the config schema's number fields."""
    import gen_gamedata as g
    schema = g.load_schema(g.CONFIG_SCHEMA)
    numbers = {n for n, f in schema["fields"].items() if f["type"] in ("long", "int", "bool")}
    tables = g.read_toml(os.path.join(ROOT, "gamedata/targets/3ds.toml"))
    desktop = {t["name"][7:] for t in tables[1:] if t["name"].startswith("config.")}
    return desktop, numbers


def check(path):
    data = open(path, "rb").read()
    if len(data) > FILE_MAX - 64:
        fail(f"{path}: over {FILE_MAX - 64} bytes")
    text = data.decode("utf-8")
    desktop, numbers = known()
    lines = text.split("\n")
    header = next((i for i, l in enumerate(lines) if l.strip() and not l.strip().startswith("#")), None)
    if header is None or lines[header].split() != ["ropeaway-datapack", str(FORMAT)]:
        fail(f"{path}: the first line must be 'ropeaway-datapack {FORMAT}'")
    roms, cur, problems = [], None, []
    infos, info = [], None
    INFO_SIZES = {"title": 96, "kind": 16, "system": 16, "base": 64, "region": 96, "author": 64, "version": 32,
                  "status": 16, "difficulty": 16, "creatures": 16, "starters": 96, "synopsis": 448}

    def done_info():
        if info is None:
            return
        for k in ("title", "region", "synopsis", "names"):
            if not info.get(k):
                problems.append(f"{path}:{info['line']}: info {info['id']} has no {k}")
        if info["id"] in (i["id"] for i in infos):
            problems.append(f"{path}:{info['line']}: info {info['id']} twice")
        infos.append(info)

    def done():
        if cur is None:
            return
        for k in ("title", "engine", "config"):
            if k not in cur:
                problems.append(f"{path}:{cur['line']}: rom {cur['sha1']} has no {k}")
        if cur["sha1"] in (r["sha1"] for r in roms):
            problems.append(f"{path}:{cur['line']}: rom {cur['sha1']} twice")
        roms.append(cur)

    for n, raw in enumerate(lines[header + 1:], header + 2):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if len(raw.encode()) >= 512:
            problems.append(f"{path}:{n}: a line of 512 bytes or more")
        key, _, value = line.partition(" ")
        value = value.strip()
        where = f"{path}:{n}"
        if key == "serial":
            problems.append(f"{where}: no serial in the source: the signer adds it")
        elif key == "info":
            if roms or cur is not None:
                problems.append(f"{where}: info entries go before the first rom (older apps read them as the rom's)")
            done_info()
            info = {"id": value, "line": n}
            if not re.fullmatch(r"[a-z0-9_]{1,47}", value):
                problems.append(f"{where}: info id '{value}' must be lower snake case")
        elif info is not None and key != "rom":
            if key == "names":
                names = value.split()
                if not names or len(names) > 12 or any(not re.fullmatch(r"[a-z0-9]{1,47}", x) for x in names):
                    problems.append(f"{where}: 1 to 12 plain names (lower-case letters and digits)")
                info["names"] = names
            elif key == "tags":
                tags = [t.strip() for t in value.split(",") if t.strip()]
                if len(tags) > 6 or any(t not in INFO_TAGS for t in tags):
                    problems.append(f"{where}: at most 6 tags, from scripts/gen_game_info.py's list")
            elif key in INFO_SIZES:
                if len(value.encode()) >= INFO_SIZES[key]:
                    problems.append(f"{where}: {key} under {INFO_SIZES[key]} bytes")
                if "\u2014" in value or "\u2013" in value:
                    problems.append(f"{where}: no em or en dashes")
                info[key] = value
            else:
                problems.append(f"{where}: '{key}' isn't an info key" + (" (needs would hide the whole pack from older apps)" if key == "needs" else ""))
        elif key == "rom":
            done_info()
            info = None
            done()
            cur = {"sha1": value, "line": n, "sets": []}
            if not SHA1.fullmatch(value):
                problems.append(f"{where}: '{value}' isn't a lower-case SHA-1")
        elif cur is None:
            if key != "needs":
                problems.append(f"{where}: '{key}' before the first rom")
        elif key == "title":
            if not value or len(value.encode()) >= 96:
                problems.append(f"{where}: a title of 1 to 95 bytes")
            cur["title"] = value
        elif key == "engine":
            if value not in ("firered", "emerald"):
                problems.append(f"{where}: engine is firered or emerald")
            cur["engine"] = value
        elif key == "config":
            if value not in desktop:
                problems.append(f"{where}: {value} isn't a config both apps have (gamedata/targets/3ds.toml)")
            cur["config"] = value
        elif key == "set":
            field, _, v = value.partition(" ")
            if field not in numbers:
                problems.append(f"{where}: {field} isn't a number field of gamedata/schema/gen3_config.toml")
            if number(v.strip()) is None:
                problems.append(f"{where}: '{v}' isn't a number")
            if len(cur["sets"]) >= 48:
                problems.append(f"{where}: more than 48 sets")
            cur["sets"].append(field)
        elif key in ("needs", "verified", "android-kind"):
            pass
        else:
            problems.append(f"{where}: unknown key '{key}'")
    done_info()
    done()
    if len(infos) > 256:
        problems.append(f"{path}: more than 256 info entries")
    if len(roms) > 512:
        problems.append(f"{path}: more than 512 roms")
    if problems:
        fail("\n".join(problems))
    print(f"datapack: {path} reads: {len(roms)} game(s), {len(infos)} info entr{'y' if len(infos) == 1 else 'ies'}")


def load_key(spec):
    from cryptography.hazmat.primitives import serialization
    from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
    raw = os.environ.get("DATAPACK_SIGNING_KEY", "") if spec == "-" else open(spec, encoding="utf-8").read()
    raw = raw.strip()
    if not raw:
        fail("no signing key (DATAPACK_SIGNING_KEY is empty)")
    if re.fullmatch(r"[0-9a-fA-F]{64}", raw):
        return Ed25519PrivateKey.from_private_bytes(bytes.fromhex(raw))
    # A key made with a passphrase needs it too: DATAPACK_KEY_PASSPHRASE (an Actions secret beside the key).
    passphrase = os.environ.get("DATAPACK_KEY_PASSPHRASE", "")
    try:
        key = serialization.load_ssh_private_key(raw.encode() + b"\n", password=passphrase.encode() or None)
    except TypeError:
        if passphrase:  # a passphrase left set for a key that has none
            key = serialization.load_ssh_private_key(raw.encode() + b"\n", password=None)
        else:
            fail("the signing key has a passphrase: set it as DATAPACK_KEY_PASSPHRASE (gh secret set DATAPACK_KEY_PASSPHRASE)")
    except ValueError as e:
        fail(f"the signing key doesn't load ({e}); a wrong DATAPACK_KEY_PASSPHRASE reads like this too")
    if not isinstance(key, Ed25519PrivateKey):
        fail("the signing key isn't an Ed25519 key (ssh-keygen -t ed25519)")
    return key


def public_hex(key):
    from cryptography.hazmat.primitives import serialization
    return key.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw).hex()


def built_in_key():
    src = open(os.path.join(ROOT, "linux/datapack.c"), encoding="utf-8").read()
    m = re.search(r'#define POCKET_DATAPACK_KEY "([0-9a-f]{64})"', src)
    kt = open(os.path.join(ROOT, "app/src/main/kotlin/com/pokedaisy/app/companion/data/DataPacks.kt"), encoding="utf-8").read()
    k = re.search(r'const val PUBLIC_KEY = "([0-9a-f]{64})"', kt)
    if not m or not k or m.group(1) != k.group(1):
        fail("linux/datapack.c's POCKET_DATAPACK_KEY and DataPacks.PUBLIC_KEY must be the same key")
    return m.group(1)


def sign(argv):
    key_file, serial, rest = None, None, []
    it = iter(argv)
    for a in it:
        if a == "--key":
            key_file = next(it)
        elif a == "--serial":
            serial = int(next(it))
        else:
            rest.append(a)
    if not key_file or len(rest) != 2:
        fail("sign --key KEYFILE [--serial N] SOURCE OUTDIR")
    src, out = rest
    check(src)
    key = load_key(key_file)
    text = open(src, encoding="utf-8").read()
    serial = serial or int(time.time())
    lines = text.split("\n")
    i = next(i for i, l in enumerate(lines) if l.strip() and not l.strip().startswith("#"))
    lines.insert(i + 1, f"serial {serial}")
    body = "\n".join(lines).encode("utf-8")
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "pack.txt"), "wb") as fh:
        fh.write(body)
    with open(os.path.join(out, "pack.sig"), "w", encoding="ascii") as fh:
        fh.write(key.sign(body).hex() + "\n")
    print(f"datapack: signed serial {serial} with key {public_hex(key)}")


def verify(argv):
    from cryptography.exceptions import InvalidSignature
    from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
    d = argv[0]
    pub = argv[1] if len(argv) > 1 else built_in_key()
    if set(pub) == {"0"}:
        fail("the apps have no key yet (POCKET_DATAPACK_KEY is all zeros)")
    body = open(os.path.join(d, "pack.txt"), "rb").read()
    sig = bytes.fromhex(open(os.path.join(d, "pack.sig"), encoding="ascii").read().strip())
    try:
        Ed25519PublicKey.from_public_bytes(bytes.fromhex(pub)).verify(sig, body)
    except InvalidSignature:
        fail(f"{d}/pack.sig isn't {pub}'s signature of pack.txt")
    print(f"datapack: {d} is signed by {pub}")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cmd, argv = sys.argv[1], sys.argv[2:]
    if cmd == "check":
        check(argv[0] if argv else os.path.join(ROOT, "datapacks/pack.txt"))
        built_in_key()
    elif cmd == "sign":
        sign(argv)
    elif cmd == "verify":
        verify(argv)
    elif cmd == "pubkey":
        print(public_hex(load_key(argv[0])))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
