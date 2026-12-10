"""Review an exported Studio layout and optionally open a develop pull request."""
import argparse
import base64
import difflib
import json
import math
import re
import shlex
import subprocess
import sys
import uuid
from pathlib import Path

ASSET = "native/assets/expansion-design.txt"


def validate(data):
    lines = data.decode("utf-8").splitlines()
    header = lines[0].split() if lines else []
    if (len(header) != 5 or header[0] != "HFE_DESIGN_4" or
            any(flag not in ("0", "1") for flag in header[1:4]) or
            not 0 <= int(header[4]) <= 2147483647):
        raise ValueError("Invalid Studio v4 header")
    seen = set()
    for number, line in enumerate(lines[1:], 2):
        if not line.strip():
            continue
        cols = shlex.split(line, comments=False)
        if len(cols) < 3 or not cols[1] or len(cols[1].encode()) >= 512:
            raise ValueError(f"Invalid ID at line {number}")
        if cols[0] == "O" and len(cols) == 3 and cols[2]:
            # Historical flow rows use display names and can repeat.
            continue
        elif cols[0] in ("I", "T") and len(cols) == 23:
            identity = tuple(cols[:2])
            bounds = [(-6000,6000),(-2160,2160),(-6000,6000),(-2160,2160),
                      (6,96),(0,100),(0,24),(0,100)]
            for raw, (low, high) in zip(cols[2:10], bounds):
                n = float(raw)
                if not math.isfinite(n) or not low <= n <= high:
                    raise ValueError(f"Invalid geometry at line {number}")
            if any(not 0 <= int(raw) <= 0xffffffff for raw in cols[10:18]):
                raise ValueError(f"Invalid color at line {number}")
            if any(not 0 <= int(raw) <= limit for raw, limit in zip(cols[18:22], (1,2,1,2))):
                raise ValueError(f"Invalid style at line {number}")
            if len(cols[22].encode()) > 160:
                raise ValueError(f"Label too long at line {number}")
        else:
            raise ValueError(f"Unsupported layout entry at line {number}")
        if identity in seen:
            raise ValueError(f"Duplicate layout entry at line {number}")
        seen.add(identity)


def publish(layout, base, repo, write, api):
    if not re.fullmatch(r"(?:[a-f0-9]{40}|[a-f0-9]{64})", base):
        raise ValueError("Supply the full develop commit used to create the layout")
    if not re.fullmatch(r"[\w.-]+/[\w.-]+", repo):
        raise ValueError("Invalid owner/repository")
    validate(layout)
    def check_base():
        if api("git/ref/heads/develop")["object"]["sha"] != base:
            raise ValueError("Develop has moved. Review the newer layout before publishing.")
    check_base()
    current = api(f"contents/{ASSET}?ref={base}")
    before = base64.b64decode(current["content"])
    if before == layout:
        print("Layout already matches develop.")
        return
    print("".join(difflib.unified_diff(before.decode().splitlines(True),
                                       layout.decode().splitlines(True),
                                       fromfile=ASSET, tofile=ASSET)))
    if not write:
        return
    tree = api(f"git/commits/{base}")["tree"]["sha"]
    blob = api("git/blobs", {"encoding":"base64","content":base64.b64encode(layout).decode()})
    updated = api("git/trees", {"base_tree":tree,"tree":[{"path":ASSET,"mode":"100644","type":"blob","sha":blob["sha"]}]})
    commit = api("git/commits", {"tree":updated["sha"],"parents":[base],"message":"Update Studio layout"})
    check_base()
    branch = "studio-design/layout-" + uuid.uuid4().hex[:12]
    api("git/refs", {"ref":"refs/heads/"+branch,"sha":commit["sha"]})
    print(f"Created {branch}", flush=True)
    print(api("pulls", {"base":"develop","head":branch,"title":"Update Studio layout",
                        "body":f"Studio v4 layout exported against {base}. Changes only {ASSET}."})["html_url"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("layout", type=Path)
    parser.add_argument("--base", required=True)
    parser.add_argument("--repo", required=True, help="GitHub owner/repository")
    parser.add_argument("--publish", action="store_true", help="Create a review branch and pull request after preview")
    args = parser.parse_args()
    def api(path, payload=None):
        cmd = ["gh","api",f"repos/{args.repo}/{path}"]
        if payload is not None:
            cmd.extend(["--method","POST","--input","-"])
        result = subprocess.run(cmd, input=json.dumps(payload) if payload is not None else None,
                                capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stderr.strip())
        return json.loads(result.stdout)
    publish(args.layout.read_bytes(), args.base, args.repo, args.publish, api)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError) as error:
        sys.exit(str(error))
