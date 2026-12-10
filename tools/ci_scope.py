"""Conservative path-based Windows CI selection; unknown changes run everything."""
import os
import subprocess
from pathlib import PurePosixPath

# Only these known presentation-only files can skip Windows-specific checks.
UI_ONLY = {
    "dev_design.inc", "menu_backdrop.inc", "scale.inc", "search.inc",
    "navigation.inc", "pane.inc", "list_layout.inc", "menu_data.inc",
    "section_notes.h", "click_selection.h", "text_input.inc",
    "settings_navigation.h", "hud_menu_gate.h", "hud_scope.h",
    "tactical_map.h", "camera_size.h", "runner_music.h",
}
IO_DEPS = {"json.cpp", "json.h", "json_windows.cpp", "session_log_windows.h"}
ICON_DEPS = IO_DEPS | {
    "pictures.inc", "icon_atlas.h", "icon_policy.h", "item_icons.inc",
    "vehicle_ui.h", "catalog.h", "catalog.cpp", "catalog.inc",
}
def select(paths, force=False):
    result = dict(io=False, icons=False, stable=False)
    if force or not paths:
        return dict.fromkeys(result, True)
    for path in paths:
        p = PurePosixPath(path)
        name = p.name
        if path.startswith("native/src/") and name in UI_ONLY:
            continue
        if path == "native/src/console.cpp":
            # The real console is built on Windows anyway. The isolated I/O
            # and icon harnesses do not compile console.cpp. Keep the second
            # build profile because the console is shared by both profiles.
            result["stable"] = True
            continue
        if path.startswith("native/src/") and name in ICON_DEPS:
            result["io"] |= name in IO_DEPS
            result["icons"] = True
            result["stable"] = True
        elif path.startswith("native/assets/"):
            result["icons"] = True
        elif path.startswith("tools/") and "studio" in name and name.endswith(".py"):
            continue
        else:
            # Shared source, SDK, tests, build tooling, workflow or unknown paths.
            return dict.fromkeys(result, True)
    return result

def changed_paths(base, head):
    if len(base) not in (40, 64) or not all(c in "0123456789abcdef" for c in base) or not base.strip("0"):
        return None
    try:
        data = subprocess.check_output(
            ["git", "diff", "--name-only", "--no-renames", "-z", base, head, "--"],
            stderr=subprocess.STDOUT,
        )
        return [p.decode("utf-8") for p in data.split(b"\0") if p]
    except (subprocess.CalledProcessError, UnicodeError):
        return None

def main():
    force = os.environ.get("HFE_FORCE_FULL", "").lower() == "true"
    base = os.environ.get("HFE_BASE", "")
    head = os.environ["GITHUB_SHA"]
    if not base and not force and os.environ.get("GITHUB_EVENT_NAME") == "workflow_dispatch":
        try:
            base = subprocess.check_output(["git", "rev-parse", head + "^"], text=True, stderr=subprocess.STDOUT).strip()
        except subprocess.CalledProcessError:
            pass
    paths = changed_paths(base, head)
    checks = select(paths, force)
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as out:
        for key, value in checks.items():
            print(f"{key}={str(value).lower()}", file=out)
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as out:
        print("### Windows compatibility selection", file=out)
        for key, value in checks.items():
            print(f"- {key}: {'required' if value else 'deferred to full validation'}", file=out)

if __name__ == "__main__":
    main()
