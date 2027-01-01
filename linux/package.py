"""Package a Linux executable and its existing license notices, never game data.

--portmaster lays it out as a PortMaster port instead: PokeDaisy.sh beside a pokedaisy/ folder."""
from pathlib import Path
import argparse, shutil, subprocess, zipfile
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('binary',type=Path);p.add_argument('output',type=Path)
p.add_argument('--portmaster',action='store_true',help='a PortMaster port: PokeDaisy.sh + pokedaisy/')
p.add_argument('--dsperate',action='store_true',help='label the opt-in DS experiment and include its notices')
p.add_argument('--melonds',action='store_true',help='a POCKET_MELONDS build: DS games on melonDS, with its notices')
p.add_argument('--version',default='',help="a release's version: the zip is Ropeaway-<version>-linux-<arch>.zip")
a=p.parse_args();repo=Path(__file__).resolve().parents[1]
header=a.binary.read_bytes()[:20]
if header[:6] != b'\x7fELF\x02\x01':p.error('Expected a 64-bit little-endian Linux ELF')
arch=int.from_bytes(header[18:20],'little')
if arch not in (62,183):p.error('Supported package targets: x86_64 or AArch64')
machine='aarch64' if arch==183 else 'x86_64'
name=('pokedaisy-portmaster-' if a.portmaster else 'Ropeaway-linux-')+machine
if a.dsperate:
    if b'DSperate %s' not in a.binary.read_bytes():p.error('Expected a POCKET_DSPERATE build')
    name+='-ds-experiment'
if a.melonds:
    if b'.melonds' not in a.binary.read_bytes():p.error('Expected a POCKET_MELONDS build')
    # A release keeps its folder's name (on Linux the data lives in it), DS or not.
    if not a.version:name+='-ds'
a.output.mkdir(parents=True,exist_ok=True);top=a.output/name
top.mkdir() # Refuse to overwrite an earlier package.
# A PortMaster port is its launcher in the ports folder beside the port's own folder.
dest=top/'pokedaisy' if a.portmaster else top
dest.mkdir(exist_ok=True)
launcher=(repo/'linux/portmaster/PokeDaisy.sh',top/'PokeDaisy.sh') if a.portmaster else (repo/'linux/launch.sh',dest/'launch.sh')
program='pokedaisy-linux' if a.portmaster else 'Ropeaway'  # PortMaster's launcher and gptokeyb name the former
for source,target in [(a.binary,dest/program),launcher,
                      (repo/'linux/README.md',dest/'README.md'),
                      (repo/'LICENSE',dest/'LICENSE'),(repo/'NOTICE',dest/'NOTICE'),
                      (repo/'docs/CREDITS.md',dest/'CREDITS.md')]:
    shutil.copy2(source,target)
(dest/program).chmod(0o755);launcher[1].chmod(0o755)
if not a.portmaster:
    # The TrimUI menu's app entry (Apps/<folder>/config.json): its name and its icon (linux/make_icon.py).
    shutil.copy2(repo/'linux/icon.png',dest/'icon.png')
    (dest/'config.json').write_text('{\n  "label": "Ropeaway",\n  "icon": "icon.png",\n  "iconsel": "icon.png",\n'
                                    '  "launch": "launch.sh",\n  "description": "Pokemon companion and emulator"\n}\n')
licenses=dest/'licenses';licenses.mkdir()
for path,license_name in [('LICENSE','mGBA-MPL-2.0.txt'),('src/third-party/blip_buf/license.txt','blip_buf-LGPL-2.1.txt'),('src/third-party/inih/LICENSE.txt','inih-BSD.txt')]:
    shutil.copy2(repo/'third_party/mgba'/path,licenses/license_name)
(licenses/'PixelOperator.txt').write_text('Pixel Operator by Jayvee Enaguas. CC0. See NOTICE.\n')
shutil.copy2(repo/'app/src/main/assets/fonts/LICENSE-PixelMplus.txt',licenses/'PixelMplus-M+.txt')  # the Japanese menus (pd_font_gen.c)
shutil.copy2(repo/'app/src/main/assets/fonts/LICENSE-Galmuri.txt',licenses/'Galmuri-OFL-1.1.txt')  # the Korean menus
(licenses/'xBRZ.txt').write_text("xBRZ by Zenju. GNU GPL 3.0 with the author's linking exception: see LICENSE and NOTICE.\n")
shutil.copy2(repo/'third_party/rcheevos/LICENSE',licenses/'rcheevos-MIT.txt')  # RetroAchievements (ra.c)
shutil.copy2(repo/'linux/slang/THIRD_PARTY.txt',licenses/'librashader-crates.txt')  # SHADER > PRESET (slang.cpp)
shutil.copy2(repo/'third_party/licenses/Apache-2.0.txt',licenses/'xdelta3-Apache-2.0.txt')  # PATCH A ROM's DJW decoder (vcdiff_secondary.c)
if a.dsperate:
    ds=repo/'third_party/dsperate'
    for source,target in [('LICENSE','DSperate-GPL-3.0.txt'),
            ('src/core/bios/LICENSE.freebios','FreeBIOS-BSD.txt'),
            ('src/core/cart/miniz/LICENSE','miniz-MIT.txt'),
            ('src/core/io/dsi_font/LICENSE-WenQuanYi-MicroHei.txt','WenQuanYi-MicroHei.txt'),
            ('src/core/io/dsi_font/LICENSE-NotoSans-OFL-1.1.txt','NotoSans-OFL-1.1.txt')]:
        shutil.copy2(ds/source,licenses/target)
    shutil.copy2(repo/'linux/dsperate/README.md',dest/'DS-EXPERIMENT.md')
if a.melonds:
    # melonDS and what it bundles (NOTICE lists them); tiny-AES-c and Steve Reid's SHA-1 carry no license file.
    ds=repo/'third_party/melonds'
    for source,target in [(ds/'LICENSE','melonDS-GPL-3.0.txt'),(ds/'src/fatfs/LICENSE.txt','FatFs.txt'),
            (ds/'src/teakra/LICENSE','Teakra-MIT.txt'),(ds/'src/blip-buf/license.txt','melonDS-blip_buf-LGPL-2.1.txt'),
            (ds/'src/dolphin/license_dolphin.txt','Dolphin-emitter-GPL-2.0.txt'),
            (repo/'third_party/licenses/xxHash-BSD-2-Clause.txt','xxHash-BSD-2-Clause.txt')]:
        shutil.copy2(source,licenses/target)
    (licenses/'melonDS-public-domain.txt').write_text('tiny-AES-c: The Unlicense (public domain).\nSHA-1 by Steve Reid: public domain.\n')
n3ds=b'3DS: running' in a.binary.read_bytes()  # a POCKET_AZAHAR build: 3DS games on Azahar
if n3ds:
    # Azahar (GPL 2.0 or later) and the libraries it builds in: each one's own license file, as its tree has it
    # (the Windows zip's licenses/azahar/ too).
    az=repo/'third_party/azahar';out=licenses/'azahar';out.mkdir(parents=True,exist_ok=True)
    shutil.copy2(az/'license.txt',out/'Azahar-GPL-2.0-or-later.txt')
    for lib in sorted(d for d in (az/'externals').iterdir() if d.is_dir()):
        found=[f for depth in ('*','*/*') for f in sorted(lib.glob(depth))
               if f.is_file() and f.name.lower().startswith(('license','licence','copying'))]
        for f in found[:2]:shutil.copy2(f,out/f'{lib.name}-{f.name}')
sha=subprocess.check_output(['git','rev-parse','HEAD'],cwd=repo,text=True).strip()
core=subprocess.check_output(['git','rev-parse','HEAD:third_party/mgba'],cwd=repo,text=True).strip()
(dest/'SOURCE.txt').write_text(f'Source: https://github.com/otherwurld/ropeaway\nUpstream: https://gitlab.com/pokedaisy/pokedaisy (https://pokedaisy.com)\nFork: https://github.com/keeganwhitacre/pokedaisy-brick\nCommit: {sha}\nmGBA: {core}\nBuild: linux/README.md at this commit\n')
if a.dsperate:
    ds_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=repo/'third_party/dsperate',text=True).strip()
    with (dest/'SOURCE.txt').open('a') as f:
        f.write(f'EXPERIMENTAL DS backend: https://github.com/beebono/DSperate\nDSperate: {ds_commit}\nBuild: linux/dsperate/README.md\n')
if a.melonds:
    melon=subprocess.check_output(['git','rev-parse','HEAD:third_party/melonds'],cwd=repo,text=True).strip()
    with (dest/'SOURCE.txt').open('a') as f:
        f.write(f'melonDS: https://github.com/melonDS-emu/melonDS {melon}\nwith third_party/patches/melonds-pokedaisy.patch at this commit\n')
if n3ds:
    azahar=subprocess.check_output(['git','rev-parse','HEAD:third_party/azahar'],cwd=repo,text=True).strip()
    with (dest/'SOURCE.txt').open('a') as f:
        f.write(f'Azahar: https://github.com/azahar-emu/azahar {azahar}\nwith third_party/patches/azahar-pokedaisy.patch at this commit\n')
archive=a.output/(f'Ropeaway-{a.version}-linux-{machine}'+('-ds-experiment' if a.dsperate else '')+'.zip'
                    if a.version and not a.portmaster else name+'.zip')
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for f in sorted(top.rglob('*')):
        if f.is_file():z.write(f,f.relative_to(a.output))
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    assert not any(n.lower().endswith(('.gb','.gbc','.gba','.sav','.ss','.srm','.bin')) for n in z.namelist())
print(archive)
