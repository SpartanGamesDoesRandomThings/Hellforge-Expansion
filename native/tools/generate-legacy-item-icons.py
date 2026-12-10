"""Build HFIC kind-11 masks using retained 0.7.9 HUD paths or render alpha."""
import json
import re
import struct
import xml.etree.ElementTree as ET
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def build(root=ROOT):
    reg = json.loads((root/'assets/registry.json').read_text(encoding='utf-8'))
    hud = json.loads((root/'ammo-index.json').read_text(encoding='utf-8'))['hudIcons']
    paths = {p.get('{http://schemas.microsoft.com/winfx/2006/xaml}Name'):p.get('Data')
             for p in ET.parse(root/'ammo.xaml').iter() if p.get('Data')}
    buf = (root/'assets/weapon-pages.bin').read_bytes()
    assert buf[:4] == b'HFIC'
    version, count = struct.unpack_from('<II',buf,4)
    assert version == 2
    at = 12
    portraits = {}
    for _ in range(count):
        kind,n = buf[at:at+2]
        at += 2
        name = buf[at:at+n].decode()
        at += n
        w,h,ch = struct.unpack_from('<HHB',buf,at)
        at += 5
        pixels = buf[at:at+w*h*ch]
        at += len(pixels)
        if kind == 10:
            assert ch == 4 and len(pixels) == w*h*ch
            portraits[name] = (w,h,pixels[3::4])
    assert at == len(buf)
    targets = sorted({reg['assets'][rec['asset']]['name'] for key,rec in reg['records'].items()
                      if not key.startswith('stratagems/') and rec['asset'] and
                      reg['assets'][rec['asset']]['kind'] in (0,1)})
    out = bytearray(struct.pack('<4sII',b'HFIC',2,len(targets)))
    provenance = {}
    for name in targets:
        if name in hud:
            geometry = paths[hud[name]]
            pattern = r'M(\d+),(\d+)h(\d+)v1h-(\d+)z'
            matches = list(re.finditer(pattern,geometry))
            assert ' '.join(m.group(0) for m in matches) == geometry, name
            runs = [tuple(map(int,m.groups())) for m in matches]
            w = max(x+n for x,y,n,end in runs)
            h = max(y+1 for x,y,n,end in runs)
            mask = bytearray(w*h)
            for x,y,n,end in runs:
                assert n == end
                mask[y*w+x:y*w+x+n] = b'\xff'*n
            provenance[name] = 'legacy HUD'
        else:
            w,h,mask = portraits[name]
            assert 0 in mask and max(mask) > 127, name
            provenance[name] = 'existing render alpha (not original game icon)'
        key = name.encode('ascii')
        assert len(key) < 256 and 0 < w <= 128 and 0 < h <= 128 and len(mask) == w*h
        out.extend(struct.pack('<BB',11,len(key))+key+struct.pack('<HHB',w,h,1)+mask)
    return bytes(out),provenance
if __name__ == '__main__':
    atlas, provenance = build()
    (ROOT/'assets/legacy-item-icons.bin').write_bytes(atlas)
    print(f'{len(provenance)} item silhouettes: {sum(v=="legacy HUD" for v in provenance.values())} archived HUD; remainder derived from existing render alpha.')
