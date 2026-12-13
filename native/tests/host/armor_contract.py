"""Lock saved picker indices to the owner-tested 63be202 mappings."""
import json
import re
from pathlib import Path

root = Path(__file__).resolve().parents[2]
expected = json.loads(Path(__file__).with_name("armor_choices.json").read_text(encoding="utf8"))
source = (root/"src/effects.inc").read_text(encoding="utf8")
rows = re.findall(r'\{"([^"]+)",\s*0x([0-9A-F]+)u,\s*(\d+),\s*(\d+),\s*\{([^}]+)\}\}',source)
assert len(rows) >= len(expected)
assert len(set(row[0] for row in rows)) == len(rows)
assert len(set(row[1] for row in rows)) == len(rows)
for i, (name, key, operation, choices) in enumerate(expected):
    actual, raw, op, count, numbers = rows[i]
    values = list(map(float,numbers.split(",")))
    assert (actual,raw,int(op)) == (name,key,operation), (i,name,actual)
    assert len(values) == int(count) <= 20, name
    assert values[:len(choices)] == choices, f"Changed saved selection meaning for {name}"
catalog = (root/"src/catalog.inc").read_text(encoding="utf8")
for part in re.findall(r'#include "([^"]+)"', catalog):
    catalog += (root/"src"/part).read_text(encoding="utf8")
dynamic = (root/"src/files.inc").read_text(encoding="utf8")
for name, *_ in rows:
    count = catalog.count('"Helldiver","'+name+'"') + dynamic.count('{"'+name+'","')
    assert count == 1, f"{count} Helldiver sources for {name}"
print(f"Verified {len(expected)} saved armor mappings and {len(rows)} unique equipment controls.")
