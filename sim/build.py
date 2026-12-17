"""Build an offline file from the same app, generated fonts and pinned fm1-base checkout."""
from pathlib import Path
import os, subprocess, base64, json, re, sys
root = Path(__file__).resolve().parents[1]
os.chdir(root)
base = Path('work/fm1-base')
web = base/'web'
sim = Path('sim')
wasm = Path('work/schema.wasm')
if '--release' in sys.argv:
    if '--pack' in sys.argv:
        raise ValueError('Release requires a fresh build')
    subprocess.run(['make','target'],check=True)
if '--pack' not in sys.argv:
    includes = [base / d for d in ('host','device','include','lib','web/emu')] + [Path('app'),Path('app/build/gen')]
    sizes=json.loads(Path('app/build/sizes.json').read_text())
    flags = ['-I'+str(d) for d in includes]+[f"-DSIM_TARGET_RAM={sizes['ram']}",f"-DSIM_TARGET_POOL={sizes['pool']}"]
    subprocess.run([os.getenv('ZIG','zig'),'cc','-target','wasm32-wasi','-mexec-model=reactor',
        '-O2','-g0','-Wl,--strip-debug','-ffp-contract=off','-std=gnu11','-DPLAT_HOST','-DPLAT_WEB','-DFM1B_BLE=1',
        '-Wl,--export-dynamic','-Wl,-z,stack-size=1048576',*flags,'sim/bridge.c','app/dsp.c','-o',str(wasm)],check=True)
def read(p): return p.read_text(encoding='utf8')
def b64(p): return base64.b64encode(p.read_bytes()).decode()
template=read(sim/'page.html').replace('@@PM_CSS@@',read(sim/'patch_manager.css'))
from installer import build_installer
from release import local_release, package
version, firmware = local_release('--release' in sys.argv)
template=template.replace('@@VERSION@@',version)
build_installer(web,Path('outputs'),version,firmware)
index=Path('outputs/index.html')
site=re.sub(r'EXPERIMENTAL FIRMWARE / [0-9.]+','EXPERIMENTAL FIRMWARE / '+version,read(index))
site=re.sub(r'schema-sound-1-v[0-9.]+\.fwsc',package(version),site)
index.write_text(site,encoding='utf8')
panel=re.sub('^export ', '', read(web/'fm1panel.js'),flags=re.M)
license_text='\n'.join(read(p) for p in (base/'LICENSE',base/'NOTICE',web/'fonts/OFL.txt'))
import html
for token, data in {'MANAGER':read(sim/'patch_manager.html'),'PATCH_JS':read(sim/'patch_manager.js'),'LOGO':b64(sim/'assets/schema-mark.png'),'PANEL':panel,'SCRIPT':read(sim/'controls.js'),'WASM':b64(wasm),
    'WORKLET':json.dumps(read(sim/'processor.js')),'FONT':b64(web/'fonts/BarlowSemiCondensed-600.woff2'),
    'NOTICE':html.escape(license_text)}.items():
    template=template.replace('@@'+token+'@@',data)
dest=Path('outputs/Schema-FM1.html')
sys.path.insert(0,str(root/'presets'))
from build_set import gestures,sounds,macro_names
from zipfile import ZipFile
with ZipFile('outputs/FM1-Preset-Set.zip') as bank:
    factory=[dict(slot=int(name[:3]),name=name[4:-5].replace('-',' '),data=json.loads(bank.read(name))['data']) for name in sorted(bank.namelist()) if name.endswith('.json')]
    for item in factory:item['macros']=macro_names(item['slot'])
    template=template.replace('@@FACTORY@@',json.dumps(factory,separators=(',',':')))
    orbit=json.loads(bank.read('011-Orbit-PWM.json'))['data']
dest.with_name('Schema-FM1-Orbit.html').write_text(template.replace('const gridDemo=false;', 'const gridDemo=8;').replace('@@ORBIT@@',json.dumps(orbit)),encoding='utf8')
template=template.replace('@@ORBIT@@','null')
dest.write_text(template.replace('const gridDemo=false;', "const gridDemo=location.hash.split('-')[0]==='#learn'?13:location.hash==='#cutoff'?12:location.hash==='#supersaw'?11:location.hash==='#glide'?10:false;"),encoding='utf8')
# Reuse the real front panel, firmware and audio worklet. The header has its own
# disposable patch storage and keeps the rest of the simulator out of the tab order.
hero_style = """<style>
:root{color-scheme:dark}html,body{background:transparent;overflow:hidden}body> :not(.device,.hero-bar){display:none!important}
body>.device{width:100%;margin:0;filter:none}.hero-bar{height:36px;display:flex;align-items:center;
justify-content:space-between;font:12px system-ui;color:#b9cac4}.hero-bar button{color:#98dfcf;
background:#17201e;border:1px solid #41564f;padding:4px 10px;border-radius:4px}
</style>"""
hero = template.replace('</head>',hero_style+'</head>').replace('const panelOnly=false;', 'const panelOnly=true;')
hero = hero.replace('</body>', '<script>'+read(sim/'hero.js')+'</script></body>')
hero = '\n'.join(line.rstrip() for line in hero.splitlines()).rstrip()+'\n'
dest.with_name('Schema-FM1-Header.html').write_text(hero,encoding='utf8')
print(dest,dest.stat().st_size)
timing=[dict(slot=i,name=sounds[i-4][0],gesture=gestures[i-14],macros=macro_names(i)) for i in range(22,4+len(sounds))]
ripple=template.replace('const gridDemo=false;', 'const gridDemo=9;').replace('const timingBank=null;', 'const timingBank='+json.dumps(timing)+';')
dest.with_name('Schema-FM1-Ripple.html').write_text(ripple,encoding='utf8')
demo=dest.with_name('Schema-FM1-Grid-Demo.html')
demo.write_text(template.replace('const gridDemo=false;', 'const gridDemo=true;'),encoding='utf8')
(dest.with_name('Schema-FM1-Motion.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=2;'),encoding='utf8')

(dest.with_name('Schema-FM1-Branches.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=3;'),encoding='utf8')

(dest.with_name('Schema-FM1-Layers.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=4;'),encoding='utf8')

(dest.with_name('Schema-FM1-Drivers.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=5;'),encoding='utf8')

(dest.with_name('Schema-FM1-Effects.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=6;'),encoding='utf8')

(dest.with_name('Schema-FM1-Master.html')).write_text(template.replace('const gridDemo=false;', 'const gridDemo=7;'),encoding='utf8')

# The library build obtains the boot image from the same emulated save path as SAVE.
# A fresh source checkout can recreate it with presets/package_expansion.py.
library_store=Path('work/preset-demo-store.json')
if library_store.exists():
    entries=[dict(slot=i+14,name=s[0],macros=macro_names(i+14),gesture=g) for i,(s,g) in enumerate(zip(sounds[10:],gestures))]
    library=json.dumps(dict(entries=entries,store=json.loads(read(library_store))),separators=(',',':'))
    dest.with_name('Schema-FM1-Presets.html').write_text(template.replace('const presetLibrary=null;', 'const presetLibrary='+library+';'),encoding='utf8')
