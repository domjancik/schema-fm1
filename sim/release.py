"""Bind both binary artifacts to the same source snapshot and version."""
from pathlib import Path
import hashlib, json, re, sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_package import verify

manifest = Path('outputs/release.json')
wasm_path = 'work/schema.wasm'

def version_of(read):
    return re.search(rb'^#define SCHEMA_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"\r?$', read('app/version.h'), re.M)[1].decode()

def package(version):
    return f'schema-sound-1-v{version}.fwsc'

def digest(data):
    return hashlib.sha256(data).hexdigest()

def describe(read, paths, firmware):
    version = version_of(read)
    wasm = read(wasm_path)
    verify(firmware)
    if ('GLO v'+version+'\0').encode() not in wasm:
        raise ValueError('Simulator binary version mismatch')
    inputs = hashlib.sha256()
    for path in sorted(paths):
        inputs.update(path.encode()+b'\0'+read(path).replace(b'\r\n',b'\n')+b'\0')
    return dict(version=version, sources=inputs.hexdigest(), firmware=digest(firmware), wasm=digest(wasm))

def local_release(rebuild):
    read = lambda name: Path(name).read_bytes()
    version = version_of(read)
    target = manifest.parent/package(version)
    paths = [p.as_posix() for p in Path('app').iterdir() if p.is_file() and p.suffix in EXTENSIONS]
    paths += ['core.h','sim/bridge.c']
    raw = read('app/build/schema.fwsc') if rebuild else target.read_bytes()
    info = describe(read, paths, raw)
    if rebuild:
        if ('GLO v'+version+'\0').encode() not in read('app/build/schema.bin'):
            raise ValueError('Hardware binary version mismatch')
        if manifest.exists():
            prev = json.loads(manifest.read_bytes())
            if prev['version']==version and prev['sources']!=info['sources']:
                raise ValueError('Bump app/version.h before releasing changed firmware sources')
        target.write_bytes(raw)
        manifest.write_text(json.dumps(info,indent=2)+'\n',encoding='utf8')
    elif json.loads(manifest.read_bytes()) != info:
        raise ValueError('Stale build. Run make release')
    return version, raw

EXTENSIONS = {'.c','.h','.toml','.py','.tsv'}
