# Verify PE metadata without loading, packaging or publishing the DLL.
import argparse
import json
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('dll', type=Path)
args = parser.parse_args()
data = args.dll.read_bytes()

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
assert manifest["code"]["dll"]=="hfe_field_console.dll" and manifest["code"]["sdk"]==17
