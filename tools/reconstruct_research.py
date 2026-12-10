#!/usr/bin/env python3
"""Reconstruct a migrated historical table and verify its original Git SHA-256 blob hash."""
import argparse
import hashlib
import json
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("manifest", type=Path)
p.add_argument("output", type=Path)
a = p.parse_args()
meta = json.loads(a.manifest.read_text(encoding="utf-8"))
parts = meta["parts"]
if any(Path(n).name != n or n in (".", "..") for n in parts):
    raise SystemExit("Invalid part name")
data = b"".join((a.manifest.parent / n).read_bytes() for n in parts)
digest = hashlib.sha256(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()
if len(data) != meta["original_bytes"] or digest != meta["source_git_blob_sha256"]:
    raise SystemExit("Original byte count or Git blob hash mismatch; check line endings")
with a.output.open("xb") as out:
    out.write(data)
print(f"Verified {len(data)} bytes; Git SHA-256 {digest}")
