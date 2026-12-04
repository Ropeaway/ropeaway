#!/usr/bin/env python3
# GPL-3.0. Boots the bare test program (smoke_elf.py) in the desktop host's 3DS loop with no window and checks that
# frames came and the screenshot holds both screens; then 3DS LAYOUT, a state saved and loaded, fast-forward and the
# controller stylus, by the host's hotkey actions. Usage: test_smoke.py <pokedaisy exe> [opengl]
import os
import struct
import subprocess
import sys
import tempfile


def png_size(path):
    with open(path, "rb") as f:
        head = f.read(24)
    return struct.unpack(">II", head[16:24])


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
    assert png_size(shot) == (400, 480), png_size(shot)

    # The second run: PICTURE IN PICTURE from n3ds-settings.ini, SWAP SCREENS (10), SAVE STATE (4) at 20, FF TOGGLE (3)
    # at 30, LOAD STATE (5) at 50, LAYOUT NEXT (8) at 60, the right stick's stylus from 70; the window drawn at 90.
    with open(os.path.join(data, "n3ds-settings.ini"), "w") as f:
        f.write("layout=2\ndockedlayout=1\n")
    window = os.path.join(tmp, "window.png")
    env = dict(env, POCKET_N3DS_ACTIONS="10:10,20:4,30:3,50:5,60:8", POCKET_N3DS_STICK="70:0.9:0.0:10",
               POCKET_N3DS_WINDOW_SHOT=window)
    run = subprocess.run([exe, "--data", data, "--frames", "90", rom], env=env, capture_output=True, text=True,
                         timeout=300)
    sys.stderr.write(run.stderr[-4000:])
    assert run.returncode == 0, f"exit {run.returncode}"
    for line in ("layout PICTURE IN PICTURE", "SCREENS SWAPPED", "STATE SAVED", "FAST FORWARD ON", "STATE LOADED",
                 "3DS: LARGE + SMALL"):
        assert line in run.stderr, f"no {line!r}"
    assert os.path.getsize(os.path.join(data, "states", "smoke.3ds.ss")) > 0
    with open(os.path.join(data, "n3ds-settings.ini")) as f:
        assert "layout=3" in f.read(), "the stepped layout wasn't kept"
    assert png_size(window) == (1280, 720), png_size(window)
    print(f"n3ds smoke ({renderer}): ok")
