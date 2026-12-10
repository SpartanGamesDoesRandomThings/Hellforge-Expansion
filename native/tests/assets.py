import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
manifest=json.loads((root/'assets/registry.json').read_text(encoding='utf-8'))
objects={o['id']:o for p in (root/'catalog').glob('*.json') for o in json.loads(p.read_text(encoding='utf-8')).get('objects',[])}
assert manifest['build']=='25480438'
for key,r in manifest['records'].items():
    o=objects[key]
    assert o['name']==r['display'] and o['category']==r['category'], (
        f"{key}: catalog={(o['name'], o['category'])!r}, "
        f"registry={(r['display'], r['category'])!r}"
    )
    for k in [r['asset'],r['fallback']]:
        if k: assert int(manifest['assets'][k]['sprite'],16)>0
for o in objects.values():
    if o.get('faction') in ('terminids','automatons','illuminate'):
        assert manifest['records'][o['id']]['fallback']=='factions/'+o['faction']
assert manifest['records']['weapons/AR-23 Liberator']['asset']=='weapons/AR-23 Liberator'
print(f"Verified {len(manifest['records'])} record mappings and all catalog faction fallbacks.")

from struct import unpack_from
import xml.etree.ElementTree as ET
buf=(root/'assets/enemy-portraits.bin').read_bytes()
version,count=unpack_from('<II',buf,4)
assert buf[:4]==b'HFIC' and version==2
names=set()
at=12
for _ in range(count):
    kind,n=buf[at:at+2];at+=2
    names.add(buf[at:at+n].decode());at+=n
    w,h,ch=unpack_from('<HHB',buf,at);at+=5+w*h*ch
    assert kind==9 and ch==4 and 0<w<=80 and 0<h<=80
assert at==len(buf)
portraits=json.loads((root/'assets/enemy-portraits.json').read_text(encoding='utf-8'))
assert all(k in objects and v in names for k,v in portraits.items())
ui=ET.parse(root/'ammo.xaml')
ids={e.get('{http://schemas.microsoft.com/winfx/2006/xaml}Name') for e in ui.iter()}
icons=json.loads((root/'ammo-index.json').read_text(encoding='utf-8'))['hudIcons']
assert icons and set(icons.values())<=ids
print(f'{len(names)} unit portraits, {len(portraits)} entity mappings and {len(icons)} weapon silhouettes verified.')

buf=(root/'assets/equipment-icons.bin').read_bytes()
version,count=unpack_from('<II',buf,4)
assert buf[:4]==b'HFIC' and version==2
seen=set()
at=12
for _ in range(count):
    kind,n=buf[at:at+2];at+=2
    name=buf[at:at+n].decode();at+=n
    w,h,ch=unpack_from('<HHB',buf,at);at+=5
    assert (kind,name) not in seen and 0<w<=48 and 0<h<=48 and ch==4
    assert any(buf[at+3:at+w*h*ch:4])
    at+=w*h*ch;seen.add((kind,name))
assert at==len(buf)
assert seen=={(v['kind'],v['name']) for v in manifest['assets'].values() if v['kind'] in (2,5)}
print(f'{count} packaged equipment and passive sprites matched to the registry.')

buf=(root/"assets/weapon-pages.bin").read_bytes()
assert buf[:4]==b"HFIC"
version,count=unpack_from("<II",buf,4);assert version==2
entries=set();at=12
for _ in range(count):
    kind,length=buf[at:at+2];at+=2
    name=buf[at:at+length].decode();at+=length
    w,h,ch=unpack_from("<HHB",buf,at);at+=5
    assert 0<w<=64 and 0<h<=64 and ch==4 and any(buf[at+3:at+w*h*ch:4])
    at+=w*h*ch;assert (kind,name) not in entries;entries.add((kind,name))
assert at==len(buf)
for cat in ("primary","secondary","throwables","support"):
    for obj in json.loads((root/f"catalog/editor-catalog-{cat}.json").read_text(encoding='utf-8'))["objects"]:
        if not obj["id"].startswith("stratagems/"):assert (10,obj["name"]) in entries,obj["name"]
assert all((8,str(i)) in entries for i in range(1,11))
print(f"{count} weapon-page and difficulty icons validated against the shipped catalog.")

# Offensive pages expose the same canonical records rather than inventing offsets
# or changing saved identifiers when a shared record is shown in two places.
offensive = [o for o in objects.values() if o["category"] == "offensive"]
assert len(offensive) >= 20
def offensive_rows(o):
    return [r for p in o["page"] for s in p["subs"] for r in s["rows"]]
def address(r):
    return (r["component"], r["ref"], r["offset"], r["type"])
def identity(r):
    return (r["cat"], r["target"], r["key"])
families = ["Call-in", "Delivery", "Explosion", "Damage", "Effects", "Projectile", "Other"]
baseline = {
    "Orbital 120mm HE Barrage":35,"Orbital 380mm HE Barrage":35,
    "Orbital Airburst Strike":26,"Orbital EMS Strike":53,"Orbital Gas Strike":50,
    "Orbital Gatling Barrage":38,"Orbital Laser":20,"Orbital Napalm Barrage":35,
    "Orbital Precision Strike":50,"Orbital Railcannon Strike":43,"Orbital Smoke Strike":41,
    "Orbital Walking Barrage":35,"Eagle 110mm Rocket Pods":41,"Eagle 500kg Bomb":29,
    "Eagle Airstrike":41,"Eagle Cluster Bomb":17,"Eagle Gas Airstrike":41,
    "Eagle Napalm Airstrike":41,"Eagle Smoke Strike":32,"Eagle Strafing Run":42,
}
for o in offensive:
    rows = offensive_rows(o)
    sections = [p["title"] for p in o["page"]]
    assert sections[:2] == ["Call-in", "Delivery"], o["name"]
    assert sections == sorted(set(sections), key=families.index), o["name"]
    assert len(rows) == len({identity(r) for r in rows}), o["name"]
    assert len(rows) >= baseline.get(o["name"],0), o["name"]
    icon = manifest["assets"][manifest["records"][o["id"]]["asset"]]
    assert (icon["kind"],icon["name"]) in seen, o["name"]
    def linked(source):
        return source["name"].startswith(o["name"] + " (") or any(
            r["component"] == "ExplosionSettings" and any(k.startswith("st|" + o["name"] + "|") for k in (r.get("hd2r") or []))
            for r in offensive_rows(source))
    for r in rows:
        if r["cat"] == "explosions":
            source = objects["explosions/" + r["target"]]
            assert linked(source)
            assert r in offensive_rows(source) and r["shared"], (o["name"], r["key"])
            assert sum(address(x) == address(r) for x in rows) == 1
    for source in objects.values():
        if source["category"] != "explosions" or not linked(source):
            continue
        for r in offensive_rows(source):
            if r["component"] in ("ExplosionSettings","DamageInfo") or (
                r["component"] == "ProjectileSettings" and r["key"].startswith("shrapnel.")
            ):
                assert address(r) in {address(x) for x in rows}, (o["name"], source["name"], r["key"])
airburst = objects["stratagems/Orbital Airburst Strike"]
airburst_rows = offensive_rows(airburst)
for record in ("379", "106"):
    assert {"explosion.inner_radius","explosion.outer_radius","explosion.shockwave_radius",
            "explosion.shrapnel_count"} <= {r["key"] for r in airburst_rows
                if r["component"] == "ExplosionSettings" and r["ref"] == record}
assert {"shrapnel.lifetime","shrapnel.lifetime_variance","shrapnel.arming_distance"} <= {
    r["key"] for r in airburst_rows if r["component"] == "ProjectileSettings" and r["ref"] == "11"}
assert len([r for r in airburst_rows if r["cat"] == "explosions"]) >= 11
print(f"Verified offensive section hierarchy, artwork and shared record coverage for {len(offensive)} stratagems.")

# Every explicitly linked projectile, damage and status record must be available
# on its offensive page, with source identity and metadata intact.
record_categories = {"projectiles", "damage", "statuses"}
record_by_identity = {}
for source in objects.values():
    if source["category"] in record_categories:
        for row in offensive_rows(source):
            record_by_identity.setdefault(identity(row), []).append(row)
for o in offensive:
    rows = offensive_rows(o)
    addresses = {address(r) for r in rows}
    prefix = "st|" + o["name"] + "|"
    def linked_record(source):
        return any(k.startswith(prefix) for r in offensive_rows(source)
                   for k in (r.get("hd2r") or []))
    for source in objects.values():
        if source["category"] in record_categories and linked_record(source):
            assert all(address(r) in addresses for r in offensive_rows(source)), (o["name"], source["name"])
    for row in rows:
        if row["cat"] in record_categories:
            assert row["shared"] and row in record_by_identity[identity(row)]
            assert sum(address(x) == address(row) for x in rows) == 1
    for p in o["page"]:
        for s in p["subs"]:
            if p["title"] == "Projectile":
                assert len({r["ref"] for r in s["rows"]}) == 1, (o["name"], s["title"])
            if p["title"] == "Effects" and s["title"].endswith("status slots"):
                assert all(r["component"] == "DamageInfo" and "status_" in r["key"] for r in s["rows"])
assert sum(len(offensive_rows(o)) for o in offensive) >= 1471
assert {"11","158"} <= {r["ref"] for r in airburst_rows if r["component"] == "ProjectileSettings"}
assert {"190","261","388"} <= {r["ref"] for r in airburst_rows if r["component"] == "DamageInfo"}
print("Verified offensive projectile, damage and status record coverage and stage separation.")

# Defensive workspace: preserve all stock identities, expose only explicit shared mappings,
# and isolate pre-existing recoil aliases without adding duplicate physical addresses.
defensive = [o for o in objects.values() if o["category"] == "defensive"]
defensive_baseline = {"A/AC-8 Autocannon Sentry":75,"A/ARC-3 Tesla Tower":38,"A/FLAM-40 Flame Sentry":38,"A/G-16 Gatling Sentry":65,"A/GM-17 Gas Mortar Sentry":75,"A/LAS-98 Laser Sentry":58,"A/M-12 Mortar Sentry":75,"A/M-23 EMS Mortar Sentry":66,"A/MG-43 Machine Gun Sentry":63,"A/MLS-4X Rocket Sentry":75,"E/AT-12 Anti-Tank Emplacement":58,"E/GL-21 Grenadier Battlement":22,"E/MG-101 HMG Emplacement":46,"FX-12 Shield Generator Relay":22,"MD-17 Anti-Tank Mines":23,"MD-6 Anti-Personnel Minefield":23,"MD-8 Gas Mines":23,"MD-I4 Incendiary Mines":26}
defensive_added = {"A/AC-8 Autocannon Sentry":20,"A/ARC-3 Tesla Tower":6,"A/FLAM-40 Flame Sentry":20,"A/G-16 Gatling Sentry":11,"A/GM-17 Gas Mortar Sentry":30,"A/LAS-98 Laser Sentry":15,"A/M-12 Mortar Sentry":19,"A/M-23 EMS Mortar Sentry":50,"A/MG-43 Machine Gun Sentry":11,"A/MLS-4X Rocket Sentry":19,"E/AT-12 Anti-Tank Emplacement":20,"E/GL-21 Grenadier Battlement":54,"E/MG-101 HMG Emplacement":10,"FX-12 Shield Generator Relay":0,"MD-17 Anti-Tank Mines":9,"MD-6 Anti-Personnel Minefield":9,"MD-8 Gas Mines":20,"MD-I4 Incendiary Mines":16}
defensive_families = ["Call-in","Deployment","Targeting","Handling","Ammunition","Shield","Health & Armor","Explosion","Damage","Effects","Projectile","Beam / Arc","Other","Compatibility aliases"]
assert {o["name"] for o in defensive} == set(defensive_baseline)
for o in defensive:
    rr = offensive_rows(o)
    assert len(rr) == defensive_baseline[o["name"]] + defensive_added[o["name"]]
    assert len(rr) == len({identity(r) for r in rr})
    titles = [p["title"] for p in o["page"]]
    assert titles[0] == "Call-in" and titles == sorted(set(titles), key=defensive_families.index)
    legacy = [r for p in o["page"] if p["title"] == "Compatibility aliases" for s in p["subs"] for r in s["rows"]]
    main = [r for p in o["page"] if p["title"] != "Compatibility aliases" for s in p["subs"] for r in s["rows"]]
    assert len(main) == len({address(r) for r in main})
    assert all(r["key"].startswith("weapon.recoil_") and address(r) in {address(x) for x in main} for r in legacy)
    assert len(legacy) in (0,4)
    icon = manifest["assets"][manifest["records"][o["id"]]["asset"]]
    assert (icon["kind"], icon["name"]) in seen
    prefix = "st|" + o["name"] + "|"
    addresses = {address(r) for r in rr}
    for source in objects.values():
        if source["category"] not in {"explosions","projectiles","damage","statuses"}: continue
        sr = offensive_rows(source)
        if source["category"] == "explosions":
            linked = source["name"].startswith(o["name"] + " (") or any(r["component"] == "ExplosionSettings" and any(k.startswith(prefix) for k in (r.get("hd2r") or [])) for r in sr)
            sr = [r for r in sr if r["component"] in ("ExplosionSettings","DamageInfo") or (r["component"]=="ProjectileSettings" and r["key"].startswith("shrapnel."))]
        else:
            linked = any(k.startswith(prefix) for r in sr for k in (r.get("hd2r") or []))
        if linked:
            assert all(address(r) in addresses for r in sr), (o["name"],source["name"])
    for r in rr:
        if r["cat"] in {"projectiles","damage","statuses"}:
            assert r["shared"] and r in record_by_identity[identity(r)]
        if r["cat"] == "explosions":
            assert r["shared"] and r in offensive_rows(objects["explosions/"+r["target"]])
    if o["name"] == "FX-12 Shield Generator Relay":
        assert "Shield" in titles and "Projectile" not in titles
assert sum(len(offensive_rows(o)) for o in defensive) == 1210
assert sum(len(s["rows"]) for o in defensive for p in o["page"] if p["title"] == "Compatibility aliases" for s in p["subs"]) == 20
print("Verified 18 defensive pages, canonical linked records, family sections, legacy aliases and artwork.")

# Battlement is linked through its deployed entity, not a direct stratagem HD2R alias.
battlement = objects["stratagems/E/GL-21 Grenadier Battlement"]
cover = objects["enemies/expandable_cover_grenade_launcher"]
launcher = objects["stratagems/GL-21 Grenade Launcher"]
shared_records = {("ProjectileSettings","280"),("DamageInfo","32"),("ExplosionSettings","361"),("DamageInfo","375")}
assert shared_records <= {(r["component"],r["ref"]) for r in offensive_rows(cover) if r["shared"]}
assert shared_records <= {(r["component"],r["ref"]) for r in offensive_rows(launcher) if r["shared"]}
for source_id in ("projectiles/280","damage/32","damage/375","explosions/GL-21 Grenade Launcher (impact)"):
    assert {address(r) for r in offensive_rows(objects[source_id])} <= {address(r) for r in offensive_rows(battlement)}
battlement_rows = offensive_rows(battlement)
selector = next(r for r in battlement_rows if r["key"] == "attack.primary.projectile")
fire_rate = next(r for r in battlement_rows if r["key"] == "weapon.fire_rate")
assert selector["component"] == fire_rate["component"] == "ProjectileWeaponComponentData"
assert selector["ref"] == fire_rate["ref"] and selector["ref"] != next(r for r in offensive_rows(launcher) if r["key"] == "attack.primary.projectile")["ref"]
assert selector["offset"] == 0 and selector["type"] == "u32" and selector["pick"] == "projectile" and selector["applies"] == "respawn"
assert selector["cat"] == "stratagems" and selector["target"] == battlement["name"] and not selector["shared"] and not selector["verified"] and not selector.get("hd2r")
print("Verified Grenadier Battlement shared projectile and damage records and separate SDK-mapped selector.")
