import importlib.util
from pathlib import Path
import struct
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('legacy_icons',root/'tools/generate-legacy-item-icons.py')
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)
atlas, provenance = gen.build(root)
assert atlas == (root/'assets/legacy-item-icons.bin').read_bytes()
assert len(provenance) == 106 and sum(v == 'legacy HUD' for v in provenance.values()) == 60
buf = (root/'assets/faction-emblems.bin').read_bytes()
assert buf[:4] == b'HFIC' and struct.unpack_from('<II',buf,4) == (2,4)
at=12
names=set()
for _ in range(4):
    kind,n=buf[at:at+2]; at+=2
    name=buf[at:at+n].decode(); at+=n
    w,h,ch=struct.unpack_from('<HHB',buf,at); at+=5
    assert kind==7 and (w,h,ch)==(64,64,4)
    alpha=buf[at+3:at+w*h*ch:4]; at+=w*h*ch
    assert 0 in alpha and 255 in alpha
    names.add(name)
assert at==len(buf) and names=={'automatons','illuminate','terminids','super_earth'}
print('Legacy HUD masks, derived item masks and all four faction emblems verified.')
