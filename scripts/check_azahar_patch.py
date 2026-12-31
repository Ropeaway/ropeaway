#!/usr/bin/env python3
"""The Azahar submodules hold nothing but our patches, and our builds never take their key blob.

Two trees: Azahar (third_party/azahar) and Azahar RF, Android's second 3DS core (third_party/azahar-rf, n3dsrf/,
azahar-rf-pokedaisy.patch). Each is checked the same way.

Like check_melonds_patch.py: the build applies third_party/patches/azahar-pokedaisy.patch to the submodule's working tree
(apply_azahar_patch.cmake), .gitmodules sets `ignore = dirty`, and this check (part of `make check`) passes only a
submodule that is clean or changed by exactly the patch. To keep an edit:

    git -C third_party/azahar diff > third_party/patches/azahar-pokedaisy.patch

Azahar's CMake turns ENABLE_BUILTIN_KEYBLOB on by default (console keys, obfuscated, in src/core/hw/default_keys.h). We
never ship keys: linux/n3ds/build.cmake and the Android module's n3ds/src/main/cpp/CMakeLists.txt force it off and stop
the configure if it comes back on, and this check fails if either line goes from either.

The desktop host (linux/n3ds/build.cmake, POCKET_AZAHAR) and the Android app (the n3ds module, -Ppokedaisy.n3ds=true)
build it with the same patch.
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
AZAHAR = ROOT / "third_party" / "azahar"
PATCH = ROOT / "third_party" / "patches" / "azahar-pokedaisy.patch"
BUILDS = (ROOT / "linux" / "n3ds" / "build.cmake", ROOT / "n3ds" / "src" / "main" / "cpp" / "CMakeLists.txt",
          ROOT / "n3dsrf" / "src" / "main" / "cpp" / "CMakeLists.txt")
FIX = "git -C third_party/azahar diff > third_party/patches/azahar-pokedaisy.patch"
KEYBLOB_LINES = (
    'set(ENABLE_BUILTIN_KEYBLOB OFF CACHE BOOL "" FORCE)',
    "if(ENABLE_BUILTIN_KEYBLOB)",
)


def git(*args: str, stdin: bytes | None = None) -> bytes:
    return subprocess.run(["git", "-C", str(AZAHAR), *args], input=stdin, capture_output=True, check=True).stdout


def patch_id(diff: bytes) -> str:
    out = git("patch-id", "--stable", stdin=diff).split()
    return out[0].decode() if out else ""


def keyblob_off() -> int:
    bad = 0
    for build in BUILDS:
        if not build.exists():
            print(f"Azahar keys: {build.relative_to(ROOT)} missing")
            bad = 1
            continue
        text = build.read_text()
        missing = [line for line in KEYBLOB_LINES if line not in text]
        if missing:
            print(f"Azahar keys: {build.relative_to(ROOT)} must force ENABLE_BUILTIN_KEYBLOB off and refuse it on; missing:")
            for line in missing:
                print(f"  {line}")
            bad = 1
    if not bad:
        print("Azahar keys: every build forces the key blob off")
    return bad


def patch_only() -> int:
    if not (AZAHAR / ".git").exists():
        print(f"Azahar patch: no {AZAHAR.relative_to(ROOT)} checkout, skipped (make submodules)")
        return 0
    # The patch's own new files are untracked once it's applied: known to git from here on, so the diff below has them.
    added = re.findall(rb"^diff --git a/(\S+) b/\S+\nnew file mode", PATCH.read_bytes(), re.M)
    present = [name.decode() for name in added if (AZAHAR / name.decode()).is_file()]
    if present:
        git("add", "-N", "--", *present)
    untracked = [line[3:] for line in git("status", "--porcelain", "--untracked-files=all", "--ignore-submodules=all")
                 .decode().splitlines() if line.startswith("??")]
    if untracked:
        print(f"Azahar patch: files in {AZAHAR.relative_to(ROOT)} the patch doesn't have:")
        for name in untracked:
            print(f"  {name}")
        print(f"Delete them, or add them to the patch: git -C {AZAHAR.relative_to(ROOT)} add -N <file>, then {FIX}")
        return 1
    diff = git("diff", "--no-color", "--no-ext-diff", "--ignore-submodules=all", "HEAD")
    if not diff:
        print("Azahar patch: submodule clean (the build applies the patch)")
        return 0
    if patch_id(diff) == patch_id(PATCH.read_bytes()):
        print("Azahar patch: submodule holds exactly the patch")
        return 0
    print(f"Azahar patch: {AZAHAR.relative_to(ROOT)} has changes that aren't the patch:")
    print(git("diff", "--stat", "--ignore-submodules=all", "HEAD").decode().rstrip())
    print(f"To keep them: {FIX}")
    print(f"To drop them: git -C {AZAHAR.relative_to(ROOT)} checkout . (the next build applies the patch again)")
    return 1


if __name__ == "__main__":
    failed = keyblob_off() | patch_only()
    AZAHAR = ROOT / "third_party" / "azahar-rf"
    PATCH = ROOT / "third_party" / "patches" / "azahar-rf-pokedaisy.patch"
    FIX = "git -C third_party/azahar-rf diff > third_party/patches/azahar-rf-pokedaisy.patch"
    sys.exit(failed | patch_only())
