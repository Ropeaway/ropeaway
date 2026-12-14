#!/usr/bin/env python3
"""Writes PATCH A ROM's xdelta test patches: one pair of small generated files (no game data), patched by xdelta3 with
each secondary compressor it has.

    python3 scripts/gen_vcdiff_fixtures.py    # needs xdelta3 on PATH (apt install xdelta3)

Out: app/src/test/resources/vcdiff/{none,lzma,djw,djw9}.xdelta, read by the Android app's VcdiffPatchTest and the
desktop's linux/test_vcdiff.c. Both rebuild the base and the target with the same generator as base() and target()
here and check each patch's result byte for byte.
"""
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(ROOT, "app", "src", "test", "resources", "vcdiff")


def lcg(seed, n):
    """N bytes of a 32-bit LCG (x * 1103515245 + 12345), bits 16 to 23 of each step."""
    x, out = seed, bytearray(n)
    for i in range(n):
        x = (x * 1103515245 + 12345) & 0xFFFFFFFF
        out[i] = (x >> 16) & 0xFF
    return out


def text(seed, n):
    """N letters from an alphabet of 8: compresses well with any secondary compressor, badly with copies."""
    return bytes(b"PATCHDSY"[b & 7] for b in lcg(seed, n))


def base():
    return bytes(lcg(1, 40000))


def target():
    b = base()
    edited = bytearray(b[5000:15000])
    for i in range(0, len(edited), 97):
        edited[i] ^= 0x5A
    return b[:5000] + text(2, 600) + bytes(edited) + bytes(3000) + b[20000:] + text(3, 1500) + b[100:2000]


def main():
    xdelta3 = shutil.which("xdelta3")
    if not xdelta3:
        sys.exit("gen_vcdiff_fixtures: xdelta3 is not on PATH")
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        with open(os.path.join(tmp, "base.bin"), "wb") as f:
            f.write(base())
        with open(os.path.join(tmp, "target.bin"), "wb") as f:
            f.write(target())
        for sec in ("none", "lzma", "djw", "djw9"):
            # 16 KB windows: three of them, so LZMA's stream runs on from one window to the next. djw9 is DJW at its
            # most work: more than one code table for a section.
            subprocess.run([xdelta3, "-e", "-f", "-S", sec, "-W", "16384", "-s", "base.bin", "target.bin",
                            f"{sec}.xdelta"], cwd=tmp, check=True)
            shutil.copy(os.path.join(tmp, f"{sec}.xdelta"), os.path.join(OUT, f"{sec}.xdelta"))
            print(f"{sec}.xdelta: {os.path.getsize(os.path.join(OUT, sec + '.xdelta'))} bytes")


if __name__ == "__main__":
    main()
