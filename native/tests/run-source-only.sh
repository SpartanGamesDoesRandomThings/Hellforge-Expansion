#!/bin/sh
# Source-only subset of run-host.sh; full asset/catalog assertions remain in the original runner.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
c++ -std=c++17 -O1 -Itests/host tests/host/apply.cpp src/json.cpp -o "$tmp/apply"
c++ -std=c++17 -O1 tests/host/stat_ownership.cpp -o "$tmp/stat-ownership"
"$tmp/stat-ownership"
echo "Stat ownership evidence checks passed."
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
c++ -std=c++17 -O1 tests/host/audio.cpp -o "$tmp/audio"
"$tmp/audio"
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



c++ -std=c++17 -O1 tests/host/diver_scale.cpp -o "$tmp/diver-scale"
"$tmp/diver-scale"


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


echo 'Source-only host checks completed. Catalog, shipped assets and icon-loader checks were NOT run.'
