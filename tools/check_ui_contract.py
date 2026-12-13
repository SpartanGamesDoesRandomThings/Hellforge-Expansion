"""Check preservation against an owner-designated Git baseline."""
import json
import re
import subprocess
from pathlib import Path

BASE = "b1314b604942e6b7248215d736eaf792807dd3ea"
ROOT = Path(__file__).resolve().parents[1]
MANIFEST = "native/recovered-data/manifest.json"

def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args])

def source(ref, path):
    return git("show", f"{ref}:{path}") if ref else (ROOT / path).read_bytes()

def documents(ref):
    paths = set((git("ls-tree", "-r", "--name-only", ref) if ref else git("ls-files")).decode().splitlines())
    manifest = json.loads(source(ref, MANIFEST))
    parts = {row["path"]: row["parts"] for row in manifest["files"]}
    def read(path):
        return b"".join(source(ref,p) for p in parts[path]) if path in parts else source(ref,path)
    catalogs = sorted(p for p in paths | set(parts) if p.startswith("native/catalog/editor-catalog") and p.endswith(".json"))
    return paths, [json.loads(read(p)) for p in catalogs], json.loads(read("native/field-help.json")), parts

def catalog_index(docs):
    objects, rows = set(), set()
    def walk(node, place, obj):
        if isinstance(node,list):
            for item in node: walk(item,place,obj)
        elif isinstance(node,dict):
            if "rows" in node or "subs" in node:
                place = place + (str(node.get("key") or node.get("title") or ""),)
            if "key" in node and "target" in node and "label" in node:
                rows.add((obj,str(node.get("cat")),str(node["target"]),str(node["key"]),place))
            for key,val in node.items():
                if key in ("page","rows","subs"): walk(val,place,obj)
    for doc in docs:
        for obj in doc.get("objects",[]) or []:
            identity = str(obj["id"])
            objects.add((identity,str(obj.get("category")),str(obj.get("group")),str(obj.get("subtitle"))))
            walk(obj.get("page",[]),(),identity)
    return objects,rows

SETTING = re.compile(r'"((?:[^"\\]|\\.)*)",\s*"((?:extended|passives|perk)\.[^"]+)"')
def builtin_keys(ref,parts):
    return {pair for p in parts.get("native/src/catalog.inc",["native/src/catalog.inc"])
            for pair in SETTING.findall(source(ref,p).decode("utf-8"))}

EXAMPLES = re.compile(r"\b(?:higher|lower|increase[sd]?|decrease[sd]?|example|for instance|such as|default|neutral|reset)\b|\b\d+(?:\.\d+)?\s*(?:×|x|%|seconds?|s\b)",re.I)
def help_losses(old,new):
    return {k for k,v in old.items() if isinstance(v,str) and v.strip()
            and (not isinstance(new.get(k),str) or not new[k].strip()
                 or (EXAMPLES.search(v) and not EXAMPLES.search(new[k])))}

def workspace_order(ref):
    text=source(ref,"native/src/navigation.inc").decode()
    block=re.search(r"workspaces\[\]\s*=\s*\{([^}]+)\}",text)
    if not block: raise ValueError("Workspace declaration not found")
    return re.findall(r'"([^"]+)"',block.group(1))

def ordered_subsequence(old,new):
    cursor=iter(new)
    return all(any(value==candidate for candidate in cursor) for value in old)

def route_rules(ref):
    text=source(ref,"native/src/navigation.inc").decode()
    block=text.split("static Route routeOf(",1)[1].split("static bool naturalLess(",1)[0]
    # Preserve existing routing decisions and their order while permitting new rules.
    return [re.sub(r"\s+","",line) for line in block.splitlines()
            if re.search(r"\breturn\s*\{",line)]

def integration_losses():
    anchors={
        "native/src/files.inc": ('armor_effect_profiles::key(source.key)', 'effect.section="Additional armor effects"',
                                 "rows.push_back(effect)", "player_help::armorEffect(source.key)"),
        "native/src/console.cpp": ('return "Additional armor effects"', 'helpText(d,x,907,d->width-x-24,description.c_str())',
                                   'auto recordIt=consumers.find(related);'),
        "native/src/options.cpp": ('applyArmor(enabled)', 'refreshArmorProfile(enabled)', 'armorEffectReport()'),
    }
    return [f"{path}: {anchor}" for path,values in anchors.items()
            for anchor in values if anchor not in source(None,path).decode()]

def test_commands(ref):
    text=source(ref,"native/tests/run-host.sh").decode()
    return set(re.findall(r'(?m)^\s*"\$tmp/([^"]+)"',text)) | set(re.findall(r'(?m)^\s*python3\s+(tests/[^\s]+)',text))

def lost(label,previous,current,failures):
    missing=previous-current
    if missing: failures.append(f"{label}: {len(missing)} missing; examples: {sorted(map(str,missing))[:8]}")

def main():
    old_paths,old_docs,old_help,old_parts=documents(BASE)
    new_paths,new_docs,new_help,new_parts=documents(None)
    old_objects,old_rows=catalog_index(old_docs)
    new_objects,new_rows=catalog_index(new_docs)
    old_keys=builtin_keys(BASE,old_parts)
    if not old_objects or not old_rows or not old_help or not old_keys:
        raise RuntimeError("Pinned baseline unexpectedly empty")
    failures=[]
    lost("Native source/test files",{p for p in old_paths if p.startswith(("native/src/","native/tests/"))},new_paths,failures)
    lost("Catalog objects and grouping",old_objects,new_objects,failures)
    lost("Catalog row identities and placement",old_rows,new_rows,failures)
    lost("Built-in settings",old_keys,builtin_keys(None,new_parts),failures)
    missing=help_losses(old_help,new_help)
    if missing: failures.append(f"Lost help or explanatory markers: {len(missing)}; examples: {sorted(missing)[:8]}")
    lost("Existing test invocations",test_commands(BASE),test_commands(None),failures)
    if workspace_order(BASE)!=workspace_order(None): failures.append("Top-level workspace order changed")
    if not ordered_subsequence(route_rules(BASE),route_rules(None)): failures.append("Existing navigation routing changed or reordered")
    missing=integration_losses()
    if missing: failures.append("Missing dynamic armor/help integration anchors: "+str(missing))
    if failures:
        raise SystemExit("UI preservation failed:\n"+"\n".join(failures)+"\nRestore or obtain owner approval for a documented migration.")
    print(f"UI preservation passed: {len(old_objects)} objects, {len(old_rows)} row placements, {len(old_keys)} built-in identities, {len(old_help)} help entries.")

if __name__=="__main__":
    main()
