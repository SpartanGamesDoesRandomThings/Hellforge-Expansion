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
