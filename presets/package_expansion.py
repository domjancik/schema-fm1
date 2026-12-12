"""Build the preset library and playable demo using the current simulator firmware."""
import subprocess
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from build_set import OUT, sounds

root = Path(__file__).resolve().parents[1]
if Path.cwd() != root:
    raise SystemExit("Run from the project root.")
subprocess.run([sys.executable, "presets/build_set.py"], check=True)
with ZipFile("outputs/FM1-Preset-Set.zip", "w", ZIP_DEFLATED) as archive:
    for slot in range(4, 4+len(sounds)):
        patch, = OUT.glob(f"{slot:03d}-*.json")
        archive.write(patch, patch.name)
    archive.write(OUT/"Preset-guide.md", "Preset-guide.md")
subprocess.run(["node", "presets/render_expansion.js"], check=True)
subprocess.run([sys.executable, "sim/build.py", "--pack"], check=True)
