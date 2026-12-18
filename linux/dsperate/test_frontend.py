"""Run the actual launcher/backend with an original cart; inspect its PNG output.

Works on either DS core the host was built with (DSperate or melonDS): the log names it, its state files carry its
tag, and melonDS keeps the battery save beside the ROM.
"""
from pathlib import Path
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

command = sys.argv[2:]  # optional QEMU prefix followed by the actual executable
with tempfile.TemporaryDirectory(prefix='pd-ds-frontend-') as directory:
    # A copy of the cart in a folder of its own: melonDS writes the battery save beside the ROM.
    games = Path(directory) / 'games'
    games.mkdir()
    rom = str(games / 'diagnostic.nds')
    shutil.copyfile(sys.argv[1], rom)
    env = dict(os.environ, SDL_VIDEODRIVER='offscreen' if len(command) > 1 else 'dummy',
               SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='software')
    image = Path(directory) / 'actual.png'
    # melonDS shows the cart's picture a few frames after DSperate does.
    result = subprocess.run(command + ['--data', directory, '--frames', '30',
                            '--shot', str(image), rom], env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0, result.stderr
    core = re.search(r'(DSperate|melonDS) DSPT', result.stderr)
    assert core and 'core frames 30' in result.stderr, result.stderr
    tag = '.dsperate' if core.group(1) == 'DSperate' else '.melonds'
    print('core', core.group(1))
    png = image.read_bytes()
    assert png[:8] == b'\x89PNG\r\n\x1a\n'
    width, height = struct.unpack_from('>II', png, 16)
    compressed, offset = bytearray(), 8
    while offset < len(png):
        size = struct.unpack_from('>I', png, offset)[0]
        if png[offset+4:offset+8] == b'IDAT':
            compressed.extend(png[offset+8:offset+8+size])
        offset += size + 12
    raw = zlib.decompress(compressed)
    stride = width * 3 + 1
    assert all(raw[y*stride] == 0 for y in range(height))  # pd_png's filter
    pixel = raw[(height//2)*stride + 1 + (width//2)*3:][:3]
    assert pixel == b'\0\xfb\0', pixel
    # The actual companion opens but correctly refuses this unsupported cart.
    env['POCKET_DS_COMPANION_AT'] = '2'
    result = subprocess.run(command + ['--data', directory, '--frames', '5', rom],
                            env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0 and 'core frames 2' in result.stderr, result.stderr
    env.pop('POCKET_DS_COMPANION_AT')
    # Enter the shared quick menu through the actual L2 host path, select its
    # companion tile and prove emulation stays paused throughout both overlays.
    env['POCKET_DS_HOST_KEYS'] = '2:4096:1,4:1:1'
    result = subprocess.run(command + ['--data', directory, '--frames', '8', rom],
                            env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0 and 'core frames 2' in result.stderr, result.stderr
    # A missing manual state stays disabled, with the menu still paused.
    env['POCKET_DS_HOST_KEYS'] = '2:4096:1,4:128:1,6:1:1'
    result = subprocess.run(command + ['--data', directory, '--frames', '10', rom],
                            env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0 and 'core frames 2' in result.stderr, result.stderr
    # RIGHT selects SAVE STATE; it uses the existing DS state slot.
    env['POCKET_DS_HOST_KEYS'] = '2:4096:1,4:16:1,6:1:1'
    result = subprocess.run(command + ['--data', directory, '--frames', '10', rom],
                            env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0, result.stderr
    assert (Path(directory) / 'states' / (Path(rom).name + tag + '.ss')).stat().st_size > 1000
    # DOWN selects LOAD STATE: restore the actual state saved at core frame 2.
    env['POCKET_DS_HOST_KEYS'] = '2:4096:1,4:128:1,6:1:1'
    result = subprocess.run(command + ['--data', directory, '--frames', '10', rom],
                            env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0 and 'manual state loaded at core frame 2' in result.stderr, result.stderr
    # LEFT selects LEAVE GAME, returning without advancing a guest frame.
    env['POCKET_DS_HOST_KEYS'] = '2:4096:1,4:32:1,6:1:1'
    result = subprocess.run(command + ['--data', directory, '--frames', '10', rom],
                            env=env, capture_output=True, text=True, timeout=70)
    assert result.returncode == 0 and 'core frames 2' in result.stderr, result.stderr
    env.pop('POCKET_DS_HOST_KEYS')
    env['POCKET_DS_COMPANION_AT'] = '2'
    print('PASS shared quick menu: companion, save state, leave game and paused core')
    # Real process restarts: default-off, persisted opt-in, separate resume slot,
    # failed deserialization recovery, explicit bypass and newer-save precedence.
    env.pop('POCKET_DS_COMPANION_AT')
    env.pop('POCKET_DS_RESUME', None)
    root = Path(directory)
    resume = root / 'states' / (Path(rom).name + tag + '.resume.ss')
    manual = root / 'states' / (Path(rom).name + tag + '.ss')
    assert not resume.exists()
    manual.write_bytes(b'manual-slot-must-not-change')
    (root / 'ds-settings.ini').write_text('bottom=0\nresume=1\nunknown=1\n')

    def run(frames=2):
        result = subprocess.run(command + ['--data', directory, '--frames', str(frames), rom],
                                env=env, capture_output=True, text=True, timeout=70)
        assert result.returncode == 0, result.stderr
        return result.stderr

    assert 'resume captured at core frame 5' in run(5)
    assert resume.stat().st_size > 1000
    log = run()
    assert 'auto-resumed at core frame 5' in log and 'resume captured at core frame 7' in log, log
    assert manual.read_bytes() == b'manual-slot-must-not-change'
    before = resume.read_bytes()
    env['POCKET_DS_RESUME'] = '0'
    log = run()
    assert 'auto-resumed' not in log and 'core frames 2' in log, log
    assert resume.read_bytes() == before
    env.pop('POCKET_DS_RESUME')
    for bad in (b'', b'DSST' + b'\0' * 28, b'MELN' + b'\0' * 28, before[:len(before)//2]):
        resume.write_bytes(bad)
        log = run()
        assert 'resume ignored:' in log and 'core frames 2' in log, log
    # A battery save supplied after the resume file takes precedence.
    battery = (games / 'diagnostic.sav') if tag == '.melonds' else root / 'saves' / (Path(rom).name + '.sav')
    # melonDS sizes an unknown cart's save as an 8 KB EEPROM; DSperate keeps 64 KB.
    battery.write_bytes(b'\xff' * (8192 if tag == '.melonds' else 65536))
    now = resume.stat().st_mtime_ns
    os.utime(battery, ns=(now + 2_000_000_000, now + 2_000_000_000))
    log = run()
    assert 'resume skipped: battery save is newer' in log and 'core frames 2' in log, log
# DOCKED: its own DS LAYOUT (WINGS to begin with), and the controller stylus: the right stick (up and to the right)
# moves the pointer from the middle, R3 presses where it is. Without the stick, R3 is still DS LAYOUT's.
with tempfile.TemporaryDirectory(prefix='pd-ds-docked-') as directory:
    games = Path(directory) / 'games'
    games.mkdir()
    rom = str(games / 'diagnostic.nds')
    shutil.copyfile(sys.argv[1], rom)
    env = dict(os.environ, SDL_VIDEODRIVER='offscreen' if len(command) > 1 else 'dummy',
               SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='software', POCKET_WINDOW='1280x720')

    def docked(extra, *flags):
        result = subprocess.run(command + ['--data', directory, '--frames', '34', *flags, rom],
                                env=dict(env, **extra), capture_output=True, text=True, timeout=70)
        assert result.returncode == 0, result.stderr
        return result.stderr

    log = docked({'POCKET_DS_STICK': '5:0.9:-0.9:20', 'POCKET_DS_HOST_KEYS': '30:16384:2'}, '--docked')
    assert 'DS DOCKED on, layout WINGS' in log, log
    press = re.search(r'DS STYLUS (\d+),(\d+)', log)
    assert press and int(press.group(1)) > 140 and int(press.group(2)) < 84, log
    log = docked({'POCKET_DS_HOST_KEYS': '30:16384:2'}, '--docked')
    assert 'DS STYLUS' not in log and 'DS LAYOUT' in log.split('DS DOCKED')[1], log
    # The handheld pick is its own: ONE SCREEN by default, untouched by the docked runs.
    log = docked({}, '--handheld')
    assert 'DS DOCKED off, layout ONE SCREEN' in log, log
    log = docked({'POCKET_DOCKED': '1'})
    assert 'DS DOCKED on, layout' in log and 'layout WINGS' not in log, log  # R3 stepped the docked pick on
    # AUTO: the handheld pick follows it (upright, STACKED), the docked one is the player's since R3.
    ini = (Path(directory) / 'ds-settings.ini').read_text()
    assert 'layout=-1\n' in ini and 'dockedlayout=-1' not in ini and 'automoved=1' in ini, ini
    log = docked({'POCKET_WINDOW': '720x1280'}, '--handheld')
    assert 'DS DOCKED off, layout STACKED' in log, log
    # The one-time move: the old defaults (ONE SCREEN, WINGS on the TV) follow AUTO; a file written since keeps them.
    (Path(directory) / 'ds-settings.ini').write_text('layout=0\ndockedlayout=6\n')
    assert 'DS DOCKED off, layout STACKED' in docked({'POCKET_WINDOW': '720x1280'}, '--handheld')
    (Path(directory) / 'ds-settings.ini').write_text('layout=0\ndockedlayout=6\nautomoved=1\n')
    assert 'DS DOCKED off, layout ONE SCREEN' in docked({'POCKET_WINDOW': '720x1280'}, '--handheld')
    (Path(directory) / 'ds-settings.ini').write_text('layout=4\n')  # SIDE BY SIDE, picked before AUTO: kept
    assert 'DS DOCKED off, layout SIDE BY SIDE' in docked({'POCKET_WINDOW': '720x1280'}, '--handheld')
    # TV SAFE AREA LARGE: docked, everything is drawn 5% in from each edge (the shot is that picture); handheld, the
    # whole window.
    (Path(directory) / 'settings.ini').write_text('tvsafe=2\n')
    for flag, size in (('--docked', (1152, 648)), ('--handheld', (1280, 720))):
        image = Path(directory) / 'safe.png'
        docked({}, flag, '--shot', str(image))
        assert struct.unpack_from('>II', image.read_bytes(), 16) == size, (flag, size)
print('PASS docked layout and controller stylus')
print('PASS restart/resume, corrupt-state recovery, bypass and newer-save precedence')
print('PASS real DS launcher, diagnostic display screenshot and companion pause')
