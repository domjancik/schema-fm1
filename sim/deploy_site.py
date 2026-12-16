"""Deploy only the web distribution from a single committed snapshot."""
from pathlib import Path
import base64
import release
import json
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LINK = ROOT / 'work/.vercel/project.json'
SITE = 'https://schema-sound-1.vercel.app/'
INSTALLER = 'Install-Schema-FM1.html'
ASSETS = [
    'index.html', 'sound-1.css', 'Sound-1-panel.png', 'Grid-240.png',
    'Master-FX-grid.png', 'Orbit-PWM-live.png', 'FM1-Preset-Set.zip',
    'FM1-Presets-14-21.wav', 'FM1-Presets-22-26.wav', INSTALLER,
    'preset-batch-4-13.mp4', 'preset-batch-4-13.png',
    'preset-batch-14-21.mp4', 'preset-batch-14-21.png',
    'Schema-FM1.html', *[f'Schema-FM1-{name}.html' for name in
      ('Branches','Drivers','Effects','Grid-Demo','Header','Layers','Master','Motion','Orbit','Presets','Ripple')]
]

def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT)

def stage(dest, revision):
    def snapshot(path):
        return git('show', f'{revision}:{path}')
    version = release.version_of(snapshot)
    firmware = release.package(version)
    for name in [*ASSETS,firmware]:
        (dest/name).write_bytes(snapshot('outputs/'+name))
    (dest/'fmhub.json').write_bytes(snapshot('fmhub.json'))
    (dest/'outputs').mkdir()
    for name in ['Schema-Hub.png', 'Master-FX-grid.png']:
        (dest/'outputs'/name).write_bytes(snapshot('outputs/'+name))

    paths = git('ls-tree','--name-only',revision+':app').decode().splitlines()
    inputs = ['app/'+p for p in paths if Path(p).suffix in release.EXTENSIONS]
    raw = (dest/firmware).read_bytes()
    info = release.describe(snapshot,inputs+['core.h','sim/bridge.c'],raw)
    if info != json.loads(snapshot('outputs/release.json')):
        raise ValueError('Release out of date. Run make release')
    installer = (dest/INSTALLER).read_bytes()
    if any(token not in installer for token in [
            f'Firmware v{version}<'.encode(),info['firmware'].encode(),
            b'base64,'+base64.b64encode(raw)+b'"']):
        raise ValueError('Installer package or version mismatch')
    wasm = b'atob("'+base64.b64encode(snapshot(release.wasm_path))+b'")'
    for path in dest.glob('Schema-FM1*.html'):
        page = path.read_bytes()
        if (wasm not in page or f'</span>v{version}</span>'.encode() not in page or
                f'Install on USB FM-1 · v{version} ↗'.encode() not in page):
            raise ValueError('Stale simulator '+path.name)
    home = (dest/'index.html').read_text(encoding='utf8')
    if f'EXPERIMENTAL FIRMWARE / {version}<' not in home or f'href="{firmware}"' not in home:
        raise ValueError('Landing page release mismatch')
    for href in re.findall(r'(?:href|src)="([^"]+)"',(dest/'index.html').read_text(encoding='utf8')):
        if not href.startswith(('https://','#')) and not (dest/href.split('#')[0]).is_file():
            raise ValueError('Missing web asset '+href)

    return firmware

def main():
    if git('branch','--show-current').strip()!=b'main':
        return
    revision=git('rev-parse','HEAD').decode().strip()
    with tempfile.TemporaryDirectory(prefix='schema-site-',dir=ROOT/'work') as folder:
        dest=Path(folder)
        firmware=stage(dest,revision)
        if '--check' in sys.argv:
            print('Web files and matching firmware and simulator verified')
            return
        if '--production' not in sys.argv:
            raise SystemExit('Choose --check or --production')
        config = json.loads(LINK.read_text())
        if config['projectId'] != 'prj_Reme2LNhtRUv5Ltj3whuxWYJWv0b':
            raise ValueError('Unexpected Vercel project')
        (dest/'.vercel').mkdir()
        shutil.copyfile(LINK, dest/'.vercel/project.json')
        npx=shutil.which('npx.cmd') or shutil.which('npx')
        if not npx:
            raise SystemExit('Vercel deployment requires npx')
        subprocess.run([npx,'--offline','--yes','vercel@69.1.0','deploy','--prod','--yes','--cwd',str(dest)],check=True)
        for name in ['index.html','Schema-FM1-Header.html','Schema-FM1-Ripple.html',
                     'Schema-FM1.html','FM1-Preset-Set.zip',INSTALLER,firmware]:
            live=subprocess.check_output(['curl.exe' if sys.platform=='win32' else 'curl',
                  '--max-time','45','--retry','2','-fsSL',SITE+('' if name=='index.html' else name)])
            if live!=(dest/name).read_bytes():
                raise ValueError('Deployed file differs at '+name)
        print('Verified',revision[:8],SITE)

if __name__=='__main__':
    main()
