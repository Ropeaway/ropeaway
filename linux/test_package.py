"""Check the real native/cross package and keep its architecture-specific name."""
from pathlib import Path
import subprocess,sys,tempfile,zipfile
binary=Path(sys.argv[1]).resolve()
options=sys.argv[2:];extra=6 if '--dsperate' in options else 7 if '--melonds' in options else 0
arch=int.from_bytes(binary.read_bytes()[18:20],'little')
name='Ropeaway-linux-'+{62:'x86_64',183:'aarch64'}[arch]
suffix='-ds-experiment' if '--dsperate' in options else '-ds' if '--melonds' in options else ''
name+=suffix
script=Path(__file__).with_name('package.py')
with tempfile.TemporaryDirectory(prefix='pd-linux-package-') as d:
    result=subprocess.run([sys.executable,str(script),*options,str(binary),d],capture_output=True,text=True)
    assert result.returncode==0,result.stderr
    archive=Path(d)/(name+'.zip')
    assert archive.exists() and Path(result.stdout.strip())==archive
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        names=z.namelist()
        # A POCKET_AZAHAR build (3DS games) also carries Azahar's and its libraries' licenses under licenses/azahar/.
        n3ds=b'3DS: running' in binary.read_bytes()
        azahar=[n for n in names if n.startswith(name+'/licenses/azahar/')]
        assert len(names)-len(azahar)==19+extra,names
        assert name+'/CREDITS.md' in names
        if n3ds:
            assert name+'/licenses/azahar/Azahar-GPL-2.0-or-later.txt' in names
            assert b'Azahar: https://github.com/azahar-emu/azahar' in z.read(name+'/SOURCE.txt')
        else:
            assert not azahar,azahar
        assert name+'/licenses/xBRZ.txt' in names
        assert name+'/licenses/rcheevos-MIT.txt' in names
        assert name+'/licenses/librashader-crates.txt' in names
        assert name+'/licenses/xdelta3-Apache-2.0.txt' in names
        if '--melonds' in options:
            assert name+'/licenses/melonDS-GPL-3.0.txt' in names
            assert b'melonDS: https://github.com/melonDS-emu/melonDS' in z.read(name+'/SOURCE.txt')
        if '--dsperate' in options:
            assert name+'/DS-EXPERIMENT.md' in names
            assert name+'/licenses/FreeBIOS-BSD.txt' in names
            assert b'DSperate:' in z.read(name+'/SOURCE.txt')
        assert all(n.startswith(name+'/') for n in names)
        assert b'"label": "Ropeaway"' in z.read(name+'/config.json') and z.read(name+'/icon.png')[:4]==b'\x89PNG'
        assert z.read(name+'/Ropeaway')==binary.read_bytes()
        assert z.getinfo(name+'/Ropeaway').external_attr>>16 & 0o111
        assert z.getinfo(name+'/launch.sh').external_attr>>16 & 0o111
        assert z.read(name+'/SOURCE.txt').startswith(b'Source: https://github.com/otherwurld/ropeaway')
        assert not any(n.lower().endswith(('.gb','.gbc','.gba','.sav','.ss','.srm','.bin')) for n in names)
    before=archive.read_bytes()
    result=subprocess.run([sys.executable,str(script),*options,str(binary),d],capture_output=True,text=True)
    assert result.returncode!=0 and archive.read_bytes()==before
# The PortMaster layout: PokeDaisy.sh beside pokedaisy/, which holds the rest.
pm='pokedaisy-portmaster-'+{62:'x86_64',183:'aarch64'}[arch]
pm+=suffix
with tempfile.TemporaryDirectory(prefix='pd-linux-package-') as d:
    result=subprocess.run([sys.executable,str(script),'--portmaster',*options,str(binary),d],capture_output=True,text=True)
    assert result.returncode==0,result.stderr
    with zipfile.ZipFile(Path(d)/(pm+'.zip')) as z:
        names=z.namelist()
        azahar=[n for n in names if n.startswith(pm+'/pokedaisy/licenses/azahar/')]
        assert len(names)-len(azahar)==17+extra,names
        assert pm+'/pokedaisy/CREDITS.md' in names
        assert bool(azahar)==n3ds,azahar
        assert z.getinfo(pm+'/PokeDaisy.sh').external_attr>>16 & 0o111
        assert z.read(pm+'/pokedaisy/pokedaisy-linux')==binary.read_bytes()
        assert z.getinfo(pm+'/pokedaisy/pokedaisy-linux').external_attr>>16 & 0o111
        assert not any(n.endswith('launch.sh') for n in names)
        assert all(n==pm+'/PokeDaisy.sh' or n.startswith(pm+'/pokedaisy/') for n in names)
print('PASS architecture-specific package, actual executable, license/source records, overwrite refusal and the PortMaster layout')
