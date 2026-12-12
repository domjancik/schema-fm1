"""Build an offline file from the same app, generated fonts and pinned fm1-base checkout."""
from pathlib import Path
import os, subprocess, base64, json, re, sys
root = Path(__file__).resolve().parents[1]
os.chdir(root)
base = Path('work/fm1-base')
web = base/'web'
sim = Path('sim')
wasm = Path('work/schema.wasm')
if '--pack' not in sys.argv:
    includes = [base / d for d in ('host','device','include','lib','web/emu')] + [Path('app'),Path('app/build/gen')]
    sizes=json.loads(Path('app/build/sizes.json').read_text())
    flags = ['-I'+str(d) for d in includes]+[f"-DSIM_TARGET_RAM={sizes['ram']}",f"-DSIM_TARGET_POOL={sizes['pool']}"]
    subprocess.run([os.getenv('ZIG','zig'),'cc','-target','wasm32-wasi','-mexec-model=reactor',
        '-O2','-ffp-contract=off','-std=gnu11','-DPLAT_HOST','-DPLAT_WEB','-DFM1B_BLE=1',
        '-Wl,--export-dynamic','-Wl,-z,stack-size=1048576',*flags,'sim/bridge.c','app/dsp.c','-o',str(wasm)],check=True)
def read(p): return p.read_text(encoding='utf8')
def b64(p): return base64.b64encode(p.read_bytes()).decode()
template=read(sim/'page.html')
from installer import build_installer
version=re.search(r'^#define SCHEMA_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"$',read(Path('app/version.h')),re.M)[1]
template=template.replace('@@VERSION@@',version)
build_installer(web,Path('outputs'),version)
panel=re.sub('^export ', '', read(web/'fm1panel.js'),flags=re.M)
license_text='\n'.join(read(p) for p in (base/'LICENSE',base/'NOTICE',web/'fonts/OFL.txt'))
import html
for token, data in {'MANAGER':read(sim/'patch_manager.html'),'PATCH_JS':read(sim/'patch_manager.js'),'LOGO':b64(sim/'assets/schema-mark.png'),'PANEL':panel,'SCRIPT':read(sim/'controls.js'),'WASM':b64(wasm),
    'WORKLET':json.dumps(read(sim/'processor.js')),'FONT':b64(web/'fonts/BarlowSemiCondensed-600.woff2'),
    'NOTICE':html.escape(license_text)}.items():
    template=template.replace('@@'+token+'@@',data)
dest=Path('outputs/Schema-FM1.html')
from zipfile import ZipFile
with ZipFile('outputs/FM1-Preset-Set.zip') as bank:
    orbit=json.loads(bank.read('011-Orbit-PWM.json'))['data']
dest.with_name('Schema-FM1-Orbit.html').write_text(template.replace('const gridDemo=false;', 'const gridDemo=8;').replace('@@ORBIT@@',json.dumps(orbit)),encoding='utf8')
template=template.replace('@@ORBIT@@','null')
dest.write_text(template,encoding='utf8')
print(dest,dest.stat().st_size)
demo=dest.with_name('Schema-FM1-Grid-Demo.html')
demo.write_text(template.replace('const gridDemo=false;', 'const gridDemo=true;'),encoding='utf8')
(dest.with_name('Schema-FM1-Motion.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=2;'),encoding='utf8')

(dest.with_name('Schema-FM1-Branches.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=3;'),encoding='utf8')

(dest.with_name('Schema-FM1-Layers.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=4;'),encoding='utf8')

(dest.with_name('Schema-FM1-Drivers.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=5;'),encoding='utf8')

(dest.with_name('Schema-FM1-Effects.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=6;'),encoding='utf8')

(dest.with_name('Schema-FM1-Master.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=7;'),encoding='utf8')
