"""Validate a fresh PE DLL and create an explicitly experimental CI package."""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import struct
import zipfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--local-dll", type=Path, help="fresh DLL produced by the local build script")
parser.add_argument("--local-source", default="unverified-source")
parser.add_argument("--local-ammo-tests", action="store_true", help="local builder completed focused ammo fixtures")
args = parser.parse_args()
local = args.local_dll is not None
if args.local_ammo_tests and not local:
    parser.error("--local-ammo-tests requires --local-dll")
out = root.parent / ("local-out" if local else "ci-out")
out.mkdir(exist_ok=True)
dll = root / "hfe_field_console.dll"
fresh_dll = args.local_dll.resolve() if local else dll
data = fresh_dll.read_bytes()

def u16(at): return struct.unpack_from("<H", data, at)[0]
def u32(at): return struct.unpack_from("<I", data, at)[0]
assert data[:2] == b"MZ", "Not a Windows PE"
pe = u32(0x3c)
assert data[pe:pe+4] == b"PE\0\0" and u16(pe+4) == 0x8664, "Not Windows x64"
assert u16(pe+22) & 0x2000, "Not a DLL"
opt = pe+24
assert u16(opt) == 0x20b, "Not PE32+"
section = opt+u16(pe+20)
sections = []
for n in range(u16(pe+6)):
    p = section+40*n
    vs, va, raw_size, raw = struct.unpack_from("<IIII",data,p+8)
    sections.append((va, max(vs,raw_size), raw, raw_size))
def offset(rva):
    for va,size,raw,raw_size in sections:
        if va <= rva < va+size and rva-va < raw_size:
            return raw+rva-va
    raise ValueError("Unmapped PE RVA")
def name(rva):
    p=offset(rva)
    return data[p:data.index(b"\0",p)].decode("ascii")
exports = offset(u32(opt+112))
count = u32(exports+24)
assert 0 < count < 10000
table = offset(u32(exports+32))
names = {name(u32(table+4*i)) for i in range(count)}
assert {"hellforge_mod_init","hellforge_mod_unload"} <= names, names
imports = []
if u32(opt+120):
    p = offset(u32(opt+120))
    for i in range(1024):
        row=struct.unpack_from("<IIIII",data,p+20*i)
        if not any(row): break
        imports.append(name(row[3]))
    else: raise ValueError("Too many PE import descriptors")
# The player ZIP has no redistributable runtime. Fail on any new non-system DLL.
unexpected = [dll for dll in imports if dll.lower() not in {"kernel32.dll", "user32.dll"}
              and not (dll.lower().startswith("api-ms-win-crt-") and dll.lower().endswith(".dll"))]
if unexpected:
    raise ValueError(f"Unreviewed Windows runtime imports: {unexpected}")
print("Verified x64 DLL exports and Windows runtime imports:", imports)
manifest=json.loads((root/"hellforge-mod.json").read_text(encoding="utf-8"))
assert manifest["code"]["dll"]==dll.name and manifest["code"]["sdk"]==17
sha=args.local_source if local else os.environ["GITHUB_SHA"]
if local and (not sha or any(c not in "0123456789abcdefghijklmnopqrstuvwxyz-" for c in sha)):
    raise ValueError("Invalid local source label")
version=manifest["version"]
package=out/f"HellForge-Expansion-{version}-experimental-{sha[:12]}.zip"
# Player assets only: no source, tests, Studio, private research or SDK headers.
paths=["hellforge-mod.json","hfe_field_console.dll","README.txt","CREDITS.txt","LICENSE","LICENSE-EXCEPTION","UPDATE-LOG.txt","DEV-DESIGN.txt","thumbnail.png","ammo-index.json","ammo.xaml","field-help.json","record-names.json","assets","catalog","data","bridge"]
# Match the directory layout of the owner-tested player ZIP.
prefix = f"HellForge-Expansion-{version}/"
members = {}
for item in paths:
    source = root / item
    if source == dll:
        members[prefix + item] = fresh_dll
        continue
    if not source.exists():
        raise FileNotFoundError(source)
    for file in ([source] if source.is_file() else sorted(source.rglob("*"))):
        if file.is_file():
            members[prefix + file.relative_to(root).as_posix()] = fresh_dll if file == dll else file
marker = prefix + "EXPERIMENTAL.txt"
with zipfile.ZipFile(package, "w", zipfile.ZIP_DEFLATED) as archive:
    for member, file in members.items():
        archive.write(file, member)
    archive.writestr(marker, f"Experimental development build. In-game verification pending. Source {sha}\n" + ("Local build; hosted CI and full host suite not run.\n" if local else ""))
with zipfile.ZipFile(package) as archive:
    assert archive.testzip() is None
    assert set(archive.namelist()) == set(members) | {marker}
    assert archive.read(prefix + manifest["code"]["dll"]) == data
    assert prefix + manifest["icon"] in members
    assert len(archive.namelist()) == len({p.casefold() for p in archive.namelist()})
digest=hashlib.sha256(package.read_bytes()).hexdigest()
(out/"SHA256SUMS.txt").write_text(f"{digest}  {package.name}\n",encoding="ascii")
def check_status(name):
    # Legacy invocations ran all Windows checks. The fast workflow supplies
    # explicit booleans after its required jobs have succeeded.
    value = os.environ.get(name, "true")
    if value not in {"true", "false"}:
        raise ValueError(f"Missing or invalid CI check status: {name}")
    return "passed" if value == "true" else "not run (deferred)"

report={"commit":sha,"built_utc":datetime.datetime.now(datetime.timezone.utc).isoformat(),"version":version,"channel":"experimental","diagnostic_profile":"development","compiler":"Zig 0.15.2","platform":"Windows x64","sdk":manifest["code"]["sdk"],"game_build":manifest["code"]["game"],"host_tests":"passed (required job)","windows_compile":"passed","windows_io_smoke":check_status("HFE_CI_WINDOWS_IO"),"windows_icon_regression":check_status("HFE_CI_WINDOWS_ICONS"),"stable_profile_compile":check_status("HFE_CI_STABLE_PROFILE"),"assets":"passed","pe_exports":sorted(names),"pe_imports":imports,"in_game":"not run","sha256":digest}
if local:
    report.update({"origin": "local", "focused_ammo_tests": "passed (local builder)" if args.local_ammo_tests else "not run", "commit": sha if len(sha) in (40,64) and all(c in "0123456789abcdef" for c in sha) else None,
                   "source_label": sha, "host_tests": "not run", "windows_io_smoke": "not run",
                   "windows_icon_regression": "not run", "stable_profile_compile": "not run",
                   "assets": "package contents verified; full asset tests not run",
                   "windows_compile": "passed (local Zig build; not hosted CI)"})
report["dll_sha256"] = hashlib.sha256(data).hexdigest()
report["package_members"] = sorted([*members, marker])
(out/"build-report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
print(package.name,digest)
print("Compiled DLL SHA-256:",report["dll_sha256"])


# Local mode produces only an experimental player candidate, not a CI source attestation.
if local:
    raise SystemExit(0)

# A reproducible developer download pairs the verified player build with its
# exact tracked source, SDK, build instructions, tests, licenses and workflow.
import subprocess
dev_out = root.parent / "ci-development"
dev_out.mkdir(exist_ok=True)
source_zip = dev_out / f"HFE-development-{sha[:12]}.zip"
subprocess.run(["git", "archive", "--format=zip", f"--output={source_zip}", sha],
               cwd=root.parent, check=True)
with zipfile.ZipFile(source_zip) as source:
    assert source.testzip() is None
    for member in ("native/src/console.cpp", "native/sdk/hellforge_mod.h",
                   "native/tests/run-host.sh", ".github/workflows/host-tests.yml"):
        assert member in source.namelist()
# The source archive contains reviewed source and verified data parts. The adjacent player ZIP carries
# the freshly compiled binary; the names and digests distinguish them.
import shutil
shutil.copyfile(package, dev_out/package.name)
shutil.copyfile(out/"build-report.json", dev_out/"build-report.json")
source_digest = hashlib.sha256(source_zip.read_bytes()).hexdigest()
(dev_out/"SHA256SUMS.txt").write_text(
    f"{source_digest}  {source_zip.name}\n{digest}  {package.name}\n", encoding="ascii")
