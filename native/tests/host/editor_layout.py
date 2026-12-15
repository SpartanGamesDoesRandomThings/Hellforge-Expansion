"""F7 integration checks complement the actual pane replay and catalog tests."""
from pathlib import Path
src=Path(__file__).resolve().parents[2]/"src"
console=(src/"console.cpp").read_text()
restore=(src/"restore.inc").read_text()
assert restore.index("combinePages();") < restore.index("faction_batch::append") < restore.index("indexRoutes();")
assert console.index('placeInOrder("items/') < console.index("faction_batch::pinFirst") < console.index("page=matches?filtered[0]")
assert 'return "Weapon slot & grip"' in console
assert 'std::rotate(sections.begin(),equipment,equipment+1)' in console
assert 'expandFactionDrafts();' in console and 'stageFaction(' not in console[console.index('static int draw('):]
for token in ('"batch/"','"vehicle/copy-stat"','"Stage","stage"'):
    assert token not in console,token
assert 'rowId+"/copy-stat"' in console and 'rowId+"/paste-class"' in console
assert 'if(faction_batch::isControl(*f))' in console
assert 'weaponAccess(r,live,change,reset)' in (src/'stock.inc').read_text()
print("F7 faction list, section, tuner and equipment routing checked.")

# Check the physical aliases in both shipping sources, independent of labels.
import json
import re
generated = "".join(p.read_text() for p in sorted((src/"catalog_parts").glob("part_*.inc")))
legacy, pages = generated.split("static const Page pages[]={")
legacy = legacy.splitlines()[1:]
categories = re.findall(r'"([^"]+)"',pages.split("static const char*const cats[]={")[1].split("};")[0])
owners = {}
for kind in ("rosters","compositions"):
    data = json.loads((src.parent/"catalog"/f"editor-catalog-{kind}.json").read_text())
    for obj in data["objects"]:
        for section in obj["page"]:
            for part in section["subs"]:
                for row in part["rows"]:
                    key = row["component"], int(row["ref"]), row["offset"], row["type"]
                    assert key not in owners and not row.get("choice"), key
                    owners[key] = obj["id"]
aliases = set()
matched = 0
for first, count, cat in re.findall(r'\{"[^"\n]*",(\d+),(\d+),(\d+)\}',pages.split("};")[0]):
    if categories[int(cat)] not in ("Compositions","Rosters"):
        continue
    ids = set()
    for line in legacy[int(first):int(first)+int(count)]:
        component, ref, offset, scalar = re.match(r'\{".*?","(.*?)",(\d+)ULL,(\d+),HF_TYPE_(\w+)',line).groups()
        address = component,int(ref),int(offset),scalar.lower()
        ids.add(owners[address])
        aliases.add(address)
    assert len(ids)==1, ids
    matched += 1
assert (matched,len(aliases),len(owners))==(177,1947,8713)
print("All 1,947 legacy spawn aliases resolve to unique typed catalog records.")
