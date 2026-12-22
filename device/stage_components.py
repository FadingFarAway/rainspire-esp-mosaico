"""Create a project-owned SDK dependency tree from the local IDF cache."""
from pathlib import Path
import shutil
import sys
target = Path(sys.argv[1])
target.mkdir(exist_ok=True, parents=True)
cached = Path.home() / "Library/Caches/Espressif/ComponentManager"
for full in Path(__file__).with_name("components.lock").read_text().splitlines():
    name = full.rsplit("_", 2)[0]
    dst = target / name
    marker = dst / ".rain-source"
    if marker.exists() and marker.read_text() == full:
        continue
    src = next(cached.glob("service_*/" + full), None)
    if not src:
        sys.exit(f"Missing cached component {full}. Set RAIN_COMPONENTS to an existing component directory.")
    if dst.exists():
        sys.exit(f"Inconsistent component in {dst}. Move the local staging folder before rebuilding.")
    shutil.copytree(src, dst)
    marker.write_text(full)
