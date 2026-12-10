#!/usr/bin/env python3
"""Reassemble reviewed archive data without changing the original bytes."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "native/recovered-data/manifest.json"

def git_blob_sha256(data):
    return hashlib.sha256(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()

def main():
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    assert manifest["format"] == 1
    verified = []
    for item in manifest["files"]:
        data = b"".join((ROOT / part).read_bytes() for part in item["parts"])
        if len(data) != item["bytes"] or git_blob_sha256(data) != item["git_sha256"]:
            raise SystemExit("Recovered archive integrity check failed: " + item["path"])
        if item["path"].endswith(".json"):
            json.loads(data)
        target = ROOT / item["path"]
        if not item.get("verify_only", False):
            if target.exists() and target.read_bytes() != data:
                raise SystemExit("Refusing to overwrite modified data: " + item["path"])
            verified.append((target, data))
        else:
            includes = [line.strip() for line in target.read_text(encoding="utf-8").splitlines()
                        if line.lstrip().startswith("#include")]
            expected = ['#include "' + Path(part).relative_to(target.parent.relative_to(ROOT)).as_posix() + '"'
                        for part in item["parts"]]
            if includes != expected:
                raise SystemExit("Generated catalog include order mismatch")
        print("Verified:", item["path"], len(data), "bytes")
    for target, data in verified:
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            temp = target.with_name(target.name + ".restore-tmp")
            temp.write_bytes(data)
            temp.replace(target)

if __name__ == "__main__":
    main()
