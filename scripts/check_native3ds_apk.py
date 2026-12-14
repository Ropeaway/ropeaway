#!/usr/bin/env python3
"""Checks an APK built with -Ppokedaisy.native3ds=true without a phone: what PLAYER: NATIVE 3DS loads at run time is
there and links. JNI finds a native method's symbol only when it's first called, and the bridge's calls are dlsym'd
when a game starts, so a name missing on either side would only show on a device.

- lib/arm64-v8a/libpk_native3ds.so (pk_native3ds_jni.c) exports a Java_..._Native3dsBridge_<name> for every
  `external fun` in native3ds/Native3dsBridge.kt;
- lib/arm64-v8a/libropeaway_native3ds.so (the bridge) is AArch64 and exports every rw_n3ds_* call
  linux/native3ds_bridge.c looks up;
- both need only libraries every Android has.

    python3 scripts/check_native3ds_apk.py app/build/outputs/apk/debug/app-debug.apk [--ndk <ndk dir>]
"""
import argparse
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
KOTLIN = ROOT / 'app/src/main/kotlin/com/pokedaisy/app/native3ds/Native3dsBridge.kt'
LOADER = ROOT / 'linux/native3ds_bridge.c'
SYSTEM = {'libc.so', 'libm.so', 'libdl.so', 'liblog.so', 'libandroid.so'}


def tool(ndk, name):
    for host in ('windows-x86_64', 'linux-x86_64', 'darwin-x86_64'):
        for ext in ('.exe', ''):
            p = pathlib.Path(ndk) / 'toolchains/llvm/prebuilt' / host / 'bin' / (name + ext)
            if p.is_file():
                return str(p)
    sys.exit(f'no {name} in the NDK at {ndk}')


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('apk')
    ap.add_argument('--ndk', default=os.environ.get('ANDROID_NDK_HOME'))
    a = ap.parse_args()
    ndk = a.ndk
    if not ndk:
        sdk = os.environ.get('ANDROID_HOME') or os.environ.get('ANDROID_SDK_ROOT')
        versions = sorted((pathlib.Path(sdk) / 'ndk').iterdir()) if sdk and (pathlib.Path(sdk) / 'ndk').is_dir() else []
        ndk = str(versions[-1]) if versions else sys.exit('give --ndk, or set ANDROID_HOME')
    nm, readelf = tool(ndk, 'llvm-nm'), tool(ndk, 'llvm-readelf')

    wanted_jni = {'Java_com_pokedaisy_app_native3ds_Native3dsBridge_' + n
                  for n in re.findall(r'external fun (\w+)\(', KOTLIN.read_text(encoding='utf-8'))}
    wanted_bridge = set(re.findall(r'\{"(rw_n3ds_\w+)"', LOADER.read_text(encoding='utf-8')))
    problems = []
    with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(a.apk) as apk:
        for lib, wanted in (('libpk_native3ds.so', wanted_jni), ('libropeaway_native3ds.so', wanted_bridge)):
            name = 'lib/arm64-v8a/' + lib
            if name not in apk.namelist():
                problems.append(f'{name} is not in the APK')
                continue
            path = apk.extract(name, tmp)
            header = run(readelf, '-h', path)
            if 'AArch64' not in header or 'DYN' not in header:
                problems.append(f'{lib} is not an AArch64 shared object')
            exported = set(run(nm, '-D', '--defined-only', '--format=just-symbols', path).split())
            problems += [f'{lib} lacks {s}' for s in sorted(wanted - exported)]
            needed = set(re.findall(r'\(NEEDED\)\s+Shared library: \[([^\]]+)\]', run(readelf, '-d', path)))
            problems += [f'{lib} needs {n}, which isn\'t on every Android' for n in sorted(needed - SYSTEM)]
            print(f'{lib}: {len(wanted & exported)} of {len(wanted)} calls, needs {", ".join(sorted(needed))}')
    for p in problems:
        print('error:', p)
    sys.exit(1 if problems else 0)


if __name__ == '__main__':
    main()
