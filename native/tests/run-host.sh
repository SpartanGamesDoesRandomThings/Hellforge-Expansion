#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 tools/restore-runtime-data.py
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -O1 '-D__declspec(x)=' -Isdk tests/host/coop.cpp -o "$tmp/coop"
"$tmp/coop"
echo "Co-op host table and session transitions passed."
c++ -std=c++17 -O1 '-D__declspec(x)=' -Isdk -Isrc tests/host/tuner_access.cpp -o "$tmp/tuner-access"
"$tmp/tuner-access"
# Exercise the production Apply pass filters with an unavailable grip, a
# replacement weight and a protected zero. Bound the loop even on regression.
python3 - "$tmp" <<'PY'
from pathlib import Path
import sys, subprocess
src = Path("src/console.cpp").read_text()
start = src.index("for(int pass=switching?0:1;")
end = src.index("bool unavailable=false,protectedSpawn=false;", start)
test = r'''
#include "spawn_weight.h"
#include <map>
#include <algorithm>
#include <cassert>
#include <string>
#include <vector>
struct Draft {int index;double value;bool reset,waitForGrip;};
struct Field {const char* component;};
void run(bool switching,std::string readyGrip){
    Field fields[]={{"EnemyRoster"},{"EquipmentComponentData"},{"EnemyRoster"}};
    std::map<std::string,Draft> pending={{"a",{0,0,false,false}},{"b",{1,1,false,true}},{"c",{2,5,false,false}}};
    if(switching)pending["d"]={1,0,true,false};
    std::string visited;
''' + src[start:end] + r'''
        visited+=it->first;
        if(it->first=="c"||e.reset)pending.erase(it);
    }}
    assert(visited==(switching?"dbca":readyGrip.empty()?"bca":"b"));
    assert(pending.count("a")&&pending.count("b"));
}
int main(){run(false,"");run(true,"");run(false,"b");}
'''
exe = Path(sys.argv[1])/"apply-pass"
subprocess.run(["c++","-std=c++17","-Isrc","-x","c++","-","-o",exe],input=test,text=True,check=True)
subprocess.run([exe],timeout=3,check=True)
PY
c++ -std=c++17 -O1 -Itests/host tests/host/apply.cpp src/json.cpp -o "$tmp/apply"
c++ -std=c++17 -O1 tests/host/stat_ownership.cpp -o "$tmp/stat-ownership"
"$tmp/stat-ownership"
echo "Stat ownership evidence checks passed."
c++ -std=c++17 -O1 tests/host/player_help.cpp -o "$tmp/player-help"
"$tmp/player-help"
c++ -std=c++17 -O1 tests/host/component_layout.cpp -o "$tmp/component-layout"
"$tmp/component-layout"
c++ -std=c++17 -O1 tests/host/preset_library.cpp -o "$tmp/preset-library"
"$tmp/preset-library" "$tmp"
echo "Preset library persistence and migration checks passed."
c++ -std=c++17 -O1 tests/host/movement_readback.cpp -o "$tmp/movement-readback"
"$tmp/movement-readback"
echo "Movement readback checks passed."
c++ -std=c++17 -O1 -Isrc tests/host/mod_metadata.cpp src/json.cpp -o "$tmp/mod-metadata"
"$tmp/mod-metadata"
echo "Mod metadata validation passed."
"$tmp/apply"
c++ -std=c++17 -O1 -Isrc -Itests/host tests/host/check.cpp tests/host/io.cpp src/json.cpp src/catalog.cpp src/state.cpp -o "$tmp/check"
"$tmp/check" catalog "$tmp/report.zip"
python3 - "$tmp/report.zip" <<'PY'
import json, sys, zipfile
with zipfile.ZipFile(sys.argv[1]) as archive:
    assert archive.testzip() is None
    assert archive.read("modloader.log")==b"session\n"
    assert json.loads(archive.read("expansion-report.json"))["values"]["missing-mod"]==4294967295
print("Journal, numeric round trip, configuration reset and ZIP checks passed.")
PY
c++ -std=c++17 -O1 -Isrc -Itests/host tests/host/navigation.cpp tests/host/io.cpp src/json.cpp src/catalog.cpp -o "$tmp/navigation"
"$tmp/navigation" catalog
c++ -std=c++17 -Wall -Wextra -Werror -O1 -Isrc tests/host/shodan_transfer.cpp -o "$tmp/shodan-transfer"
"$tmp/shodan-transfer"
c++ -std=c++17 -O1 tests/host/audio.cpp -o "$tmp/audio"
"$tmp/audio"
python3 tests/assets.py
python3 tests/legacy_icons.py
c++ -std=c++17 -O1 tests/host/icon_policy.cpp -o "$tmp/icon-policy"
"$tmp/icon-policy"
c++ -std=c++17 -O1 tests/host/icon_atlas.cpp -o "$tmp/icon-atlas"
"$tmp/icon-atlas"
c++ -std=c++17 -O1 -Itests/host tests/host/scale.cpp -o "$tmp/scale"
"$tmp/scale"
c++ -std=c++17 -O1 -Isdk tests/host/menu_backdrop.cpp -o "$tmp/menu-backdrop"
"$tmp/menu-backdrop"
c++ -std=c++17 -O1 tests/host/hud_scope.cpp -o "$tmp/hud-scope"
"$tmp/hud-scope"
c++ -std=c++17 -O1 tests/host/hud_menu_gate.cpp -o "$tmp/hud-menu-gate"
"$tmp/hud-menu-gate"
c++ -std=c++17 -O1 -Isdk tests/host/tactical_map.cpp -o "$tmp/tactical-map"
"$tmp/tactical-map"
c++ -std=c++17 -O1 -Itests/host tests/host/dev_design.cpp -o "$tmp/dev-design"
"$tmp/dev-design"

c++ -std=c++17 -O1 -Itests/host tests/host/input.cpp -o "$tmp/input"
"$tmp/input"

c++ -std=c++17 -O1 tests/host/list_layout.cpp -o "$tmp/layout"
"$tmp/layout"
c++ -std=c++17 -Itests/ammo -ffunction-sections -fdata-sections tests/ammo/selector.cpp -Wl,--gc-sections -o "$tmp/ammo"
"$tmp/ammo"
c++ -std=c++17 -O1 tests/host/ammo_wheel.cpp -o "$tmp/ammo-wheel"
c++ -std=c++17 -O1 -Isdk tests/host/ammo_wheel_render.cpp -o "$tmp/ammo-wheel-render"
c++ -std=c++17 -O1 -Isdk tests/host/ammo_wheel_art.cpp -o "$tmp/ammo-wheel-art"
c++ -std=c++17 -O1 tests/host/ammo_wheel_native_input.cpp -o "$tmp/ammo-wheel-native-input"
c++ -std=c++17 -O1 tests/host/ammo_wheel_slots.cpp -o "$tmp/ammo-wheel-slots"
c++ -std=c++17 -O1 tests/host/ammo_wheel_live.cpp -o "$tmp/ammo-wheel-live"
"$tmp/ammo-wheel-live"
c++ -std=c++17 -O1 tests/host/ammo_wheel_shortcuts.cpp -o "$tmp/ammo-wheel-shortcuts"
"$tmp/ammo-wheel-shortcuts"
c++ -std=c++17 -O1 tests/host/ammo_wheel_display.cpp -o "$tmp/ammo-wheel-display"
"$tmp/ammo-wheel-display"
c++ -std=c++17 -O1 -Isdk tests/host/ammo_column.cpp -o "$tmp/ammo-column"
"$tmp/ammo-column"
c++ -std=c++17 -O1 -Isdk tests/host/ammo_picker.cpp -o "$tmp/ammo-picker"
"$tmp/ammo-picker"
c++ -std=c++17 -O1 -Isrc -Isdk tests/host/ammo_picker_overlay.cpp -o "$tmp/ammo-picker-overlay"
"$tmp/ammo-picker-overlay"
"$tmp/ammo-wheel-slots"
"$tmp/ammo-wheel-native-input"
"$tmp/ammo-wheel-art"
"$tmp/ammo-wheel-render"
"$tmp/ammo-wheel"
c++ -std=c++17 -Itests/host tests/host/pane.cpp -o "$tmp/pane"
"$tmp/pane"
c++ -std=c++17 -Itests/host tests/host/runner.cpp -o "$tmp/runner"
"$tmp/runner"
c++ -std=c++17 -O1 tests/host/runner_music.cpp -o "$tmp/runner-music"
"$tmp/runner-music"
c++ -std=c++17 -O1 -Itests/host tests/host/helldriver.cpp -o "$tmp/helldriver"
"$tmp/helldriver"
c++ -std=c++17 -O1 -Itests/host tests/host/extraction.cpp -o "$tmp/extraction"
"$tmp/extraction"
c++ -std=c++17 -O1 tests/host/worn_armor.cpp src/json.cpp -o "$tmp/worn-armor"
c++ -std=c++17 -O1 tests/host/armor_effect_profiles.cpp src/json.cpp src/state.cpp -o "$tmp/armor-effect-profiles"
"$tmp/armor-effect-profiles"
c++ -std=c++17 -O1 '-D__declspec(x)=' -Itests/host/armor_sdk -Isdk -Isrc -ffunction-sections -fdata-sections tests/host/armor_runtime.cpp -Wl,--gc-sections -o "$tmp/armor-runtime"
"$tmp/armor-runtime"
c++ -std=c++17 -O1 -Wall -Werror -Isdk tests/host/armor_share.cpp -o "$tmp/armor-share"
"$tmp/armor-share"
python3 tests/host/armor_contract.py
"$tmp/worn-armor"

c++ -std=c++17 -O1 -Isdk tests/host/camera.cpp -o "$tmp/camera"
"$tmp/camera"
c++ -std=c++17 -O1 -Isrc tests/host/external_reset.cpp tests/host/io.cpp src/json.cpp -o "$tmp/external-reset"
"$tmp/external-reset" "$tmp"
echo "Targeted legacy reset and unrelated-field preservation checks passed."
c++ -std=c++17 -O1 -Isrc tests/host/session_capture.cpp src/json.cpp -o "$tmp/session-capture"
"$tmp/session-capture"
c++ -std=c++17 -O1 -DHFE_DEV_CAPTURE=1 -Isrc tests/host/session_capture.cpp src/json.cpp -o "$tmp/session-capture-dev"
"$tmp/session-capture-dev"

c++ -std=c++17 -O1 -Isrc -Itests/host tests/host/weapon_workspace.cpp tests/host/io.cpp src/json.cpp src/catalog.cpp -o "$tmp/weapon-workspace"
"$tmp/weapon-workspace" catalog

c++ -std=c++17 -O1 -Isrc -Itests/host tests/host/stoker_fuel.cpp tests/host/io.cpp src/json.cpp src/catalog.cpp -o "$tmp/stoker-fuel"
"$tmp/stoker-fuel" catalog

c++ -std=c++17 -O1 tests/host/diver_scale.cpp -o "$tmp/diver-scale"
"$tmp/diver-scale"

c++ -std=c++17 -O1 -Isrc -Itests/host tests/host/spray_profiles.cpp tests/host/io.cpp src/json.cpp src/catalog.cpp -o "$tmp/spray-profiles"
"$tmp/spray-profiles" catalog

c++ -std=c++17 -O1 tests/host/ship_action_trace.cpp -o "$tmp/ship-action-trace"
"$tmp/ship-action-trace"

# Temporary UI removal: keep dormant profile storage separate from the active menu.
python3 - <<'PY'
from pathlib import Path
import re
source = Path("src/console.cpp").read_text(encoding="utf-8")
for removed in ('"weapon_profile.inc"', 'weapon/profile/open', 'detail/record-users', 'drawWeaponProfile(', 'openWeaponProfile(', 'enter(12)', 'tab==12'):
    assert removed not in source, removed
assert re.search(r'helpText\s*\([^;\n]*description\.c_str\(\)\s*\)', source), 'Selected-item description must remain available'
assert 'auto recordIt=consumers.find(related);' in source
assert Path("src/weapon_profile.inc").is_file()
print("Retired footer controls and retained stat context checks passed.")
PY

# Regression checks for the real icon rendering path and complete shipped atlases.
python3 tests/test_atlases.py
c++ -std=c++17 -O1 -Isrc -Itests/host tests/host/icons.cpp tests/host/io.cpp src/json.cpp -o "$tmp/icons"
"$tmp/icons"
