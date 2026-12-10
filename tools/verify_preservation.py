"""Verify the pinned historical originals and Studio's data-only ZIP path."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

ARCHIVE = "3e361fc8a8a9a3c8151573df7c5a209035254ca0c7085a394cc8a576a761f05e"
STUDIO = "adfa256f62710f44e2eccec7f51f97f76db531f7140e3fb32c0ca17af9130fe2"


def blob(commit, path):
    return subprocess.check_output(["git", "show", commit+":"+path])


def verify():
    manifest = json.loads(blob(ARCHIVE, "archive/manifest.json"))["files"]
    actual = subprocess.check_output(["git","ls-tree","--name-only",ARCHIVE+":archive/original"]).decode().splitlines()
    assert set(actual) == set(manifest)
    for name, entry in manifest.items():
        data = blob(ARCHIVE, "archive/original/"+name)
        assert len(data) == entry["bytes"] and hashlib.sha256(data).hexdigest() == entry["sha256"], name
        print("Verified", name)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        publisher = root/"publish_layout.py"
        publisher.write_bytes(blob(STUDIO, "dev-studio/tools/publish_layout.py"))
        layout = root/"layout.txt"
        layout.write_bytes(blob(ARCHIVE, "archive/native-0.7.9/assets/expansion-design.txt"))
        for version in ("0.9.2","0.9.3"):
            player = root/f"HellForge-Expansion-{version}.zip"
            player.write_bytes(blob(ARCHIVE, "archive/original/"+player.name))
            out = root/f"layout-{version}.zip"
            subprocess.run([sys.executable, publisher, player, layout, out], check=True)
            with zipfile.ZipFile(player) as original, zipfile.ZipFile(out) as rebuilt:
                assert original.namelist() == rebuilt.namelist() and rebuilt.testzip() is None
                targets = [name for name in rebuilt.namelist() if name.endswith("/assets/expansion-design.txt") or name=="assets/expansion-design.txt"]
                assert len(targets)==1
                for name in rebuilt.namelist():
                    assert not name.endswith("hfe_dev_studio.dll")
                    expected = layout.read_bytes() if name==targets[0] else original.read(name)
                    assert rebuilt.read(name)==expected, name
            print("Verified Studio layout bytes, player DLL and all other members for",version)


if __name__ == "__main__":
    verify()
