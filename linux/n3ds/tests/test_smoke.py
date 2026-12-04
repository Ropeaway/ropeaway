#!/usr/bin/env python3
# GPL-3.0. Boots the bare test program (smoke_elf.py) in the desktop host's 3DS loop with no window and checks that
# frames came and the screenshot holds both screens. Usage: test_smoke.py <pokedaisy exe> [opengl]
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
exe = sys.argv[1]
renderer = sys.argv[2] if len(sys.argv) > 2 else "software"
with tempfile.TemporaryDirectory() as tmp:
    rom, data, shot = os.path.join(tmp, "smoke.3ds"), os.path.join(tmp, "data"), os.path.join(tmp, "shot.png")
    subprocess.run([sys.executable, os.path.join(HERE, "smoke_elf.py"), rom], check=True)
    env = dict(os.environ, POCKET_N3DS_ANY="1", POCKET_N3DS_RENDERER=renderer, SDL_AUDIODRIVER="dummy",
               POCKET_WINDOW="1280x720", POCKET_N3DS_TRACE="1")
    if renderer == "software":
        env["SDL_VIDEODRIVER"] = "dummy"
    run = subprocess.run([exe, "--data", data, "--frames", "90", "--shot", shot, rom], env=env,
                         capture_output=True, text=True, timeout=300)
    sys.stderr.write(run.stderr[-4000:])
    assert run.returncode == 0, f"exit {run.returncode}"
    assert os.path.exists(shot), "no screenshot"
    with open(shot, "rb") as f:
        head = f.read(24)
    w, h = struct.unpack(">II", head[16:24])
    assert (w, h) == (400, 480), (w, h)
    print(f"n3ds smoke ({renderer}): ok")
