#pragma once

namespace current_update {
inline constexpr char title[] = "HellForge Expansion 0.9.5   /   December 25, 2026";
struct Row { bool heading; const char* text; };
inline constexpr Row rows[] = {
    {true, "New in 0.9.5"},
    {false, "Hold reload in solo play to select extra ammo on the weapon wheel."},
    {false, "SHODAN imports now cover more weapon, impact, expiry and heat settings."},
    {false, "Diagnostics reduce disk writes and flag failed snapshots before export."},

    {true, "UI changes and updates"},
    {false, "Settings > Update now shows the full changelog in one scrolling list."},
    {false, "New corner lights, inner frame and column outlines separate the panels."},
    {false, "Selected controls have highlighted edges and recessed faces."},
    {false, "On and Off switches are translucent."},
    {false, "Adjustment arrows spring back after each click."},
    {false, "Settings dividers now line up across panels."},
    {false, "Search boxes stay in place and have solid backgrounds."},
    {false, "Presets hides the global search box."},
    {false, "Section headers stay visible as you scroll."},
    {false, "Item and stat groups collapse independently."},
    {false, "Help explains what changes and warns when other items share a value."},
    {false, "Values show up to three decimal places."},
    {false, "Stock values appear only when your settings differ."},
    {false, "Ammo controls distinguish HFE defaults from factory stock."},
    {false, "Turning off the opaque background dims the game by 32%. Live blur is paused."},

    {true, "Controls and known issues"},
    {false, "First-person view (FPV) is partially working. Some camera issues remain."},
    {false, "Hold reload and cycle rounds with the weapon wheel. Changes apply as you cycle."},
    {false, "Use the weapon ammo control or the free direction shown beside the wheel."},
    {false, "Field of view still needs in-game verification."},
    {false, "Limb Health did not prevent limb damage at 20x."},

    {true, "Hidden arcade"},
    {false, "Click the HellForge logo or either word in the menu title to open the arcade."},
    {false, "Helldriver rewards rescuing SEAF-Chan. Avoid everything else."},
    {false, "Runner adds new scenery and gets harder as you progress."},
    {false, "Fly through gaps in the new Pelican Extraction minigame."},
    {false, "Pick from nine tracks and play in order, shuffle or repeat."},
    {false, "New installations start with shuffle on and volume at 50%."},
    {false, "Adjust arcade volume in Settings > Sounds."},

    {true, "Fixes"},
    {false, "Switching presets now clears stale HFE overrides from the previous preset."},
    {false, "Changed stats separates HFE edits from changes made by other editors."},
    {false, "Reset all asks for confirmation and leaves other editors' saved data alone."},
    {false, "Reload speed now applies to the matching primary, sidearm or support slot in solo."},
    {false, "Reload cancellation and reset work more reliably."},
    {false, "Armor rating readouts better reflect the active value."},
    {false, "Restored 75 passive stock references and corrected labels and comparisons."},
    {false, "Improved panel boundaries, search results and Back and Forward navigation."},
    {false, "Removed repeated labels while keeping conflicts visible."},
    {false, "Improved model size recovery and reports of saved and observed values."},

    {true, "Armor sets and sharing"},
    {false, "Combine individual effects without replacing an armor set's original passive."},
    {false, "Per-set choices take priority over global Individual Equipment Effects."},
    {false, "Duplicate Helldiver armor controls are gone. Global effects remain available."},
    {false, "Find armor by name or original Light, Medium or Heavy weight."},
    {false, "The base passive comes first. Shared effects show their source and help."},
    {false, "Group by passive count or use Added only to see your additions."},
    {false, "Built-in passives alone no longer count as added effects."},
    {false, "Share one effect across selected sets, review changes, then choose Apply."},
    {false, "Share a reset to restore each set's own default for that effect."},
    {false, "Undo individual changes without disturbing the rest of the set."},
    {false, "Adjust 35 numeric effects with sliders, step buttons or typed values."},
    {false, "Flinch when hit and Leg injury immunity now use Off and On."},
    {false, "Compatible Integrated Explosives armor has a delay picker."},

    {true, "Movement and protection"},
    {false, "Oxygenator separates sprint, slide speed and slide duration."},
    {false, "Slide speed and duration each go up to 20x. Changing either adds slide boost."},
    {false, "Reset both to remove the automatic boost and keep built-in effects."},
    {false, "Extra Armor follows the game's normal scaling through +2."},
    {false, "Above +2, each +1 adds 10 percentage points of direct-hit protection in solo."},
    {false, "The slider ends at +8.5, where covered direct hits deal no damage in solo."},
    {false, "Typed values and older saves still accept up to +1,000."},
    {false, "Damage over time, drowning and forced kills can still hurt you."},
    {false, "Knockback uses a simpler switch. Reaction status shows availability."},
    {false, "Automatic reload remains separate from reload speed."},

    {true, "Presets and shortcuts"},
    {false, "Save named presets with descriptions. Blank names get a number automatically."},
    {false, "Update, duplicate, remove, stage or apply a preset from its row."},
    {false, "Presets persist in Local AppData. Older settings migrate on startup."},
    {false, "Name and description boxes are now opaque."},
    {false, "Import and export files through Downloads or share HFE1 codes via the clipboard."},
    {false, "Preview SHODAN Live and Offline files without changing the originals."},
    {false, "Imports identify full setups, enemy presets and single or combined slots."},
    {false, "Only matched settings apply. Refresh unmatched entries as support grows."},
    {false, "Your edits take priority when refreshing imported settings."},
    {false, "Bind a free keyboard, mouse or controller input to switch presets."},
    {false, "Assign several presets to one shortcut to cycle through them once per press."},
    {false, "A banner at the top shows the shortcut and active preset."},
    {false, "Apply an empty preset to clear all tracked HFE overrides."},

    {true, "Catalogs and diagnostics"},
    {false, "Expanded SHODAN 4.6 references, search aliases and links between related items."},
    {false, "Added entries for primary and support weapons, backpacks and mission objects."},
    {false, "Expanded structures, Terminids and Automatons. Some fields are read-only."},
    {false, "Added vehicle section copying, reload animation references and holster controls."},
    {false, "Developer Studio checks layouts separately and remains optional."},
    {false, "Diagnostics starts Off. Editing and live value checks still work."},
    {false, "Automatic scans, journals and armor, limb and reload sampling pause when Off."},
    {false, "Enable local capture in Settings > Export logs."},
    {false, "Export existing evidence to Desktop even when capture is paused."},
    {false, "Capture limits and recovery records help with troubleshooting."},
    {false, "Movement reports now include more detail."},
};
inline constexpr int count = sizeof(rows) / sizeof(rows[0]);
inline constexpr int scrollbarId = 94;
inline constexpr int visible = 22;
constexpr int scroll(int first, int wheel) {
    const int next = first + (wheel > 0 ? -3 : wheel < 0 ? 3 : 0);
    return next < 0 || count <= visible ? 0 : next > count-visible ? count-visible : next;
}
}
