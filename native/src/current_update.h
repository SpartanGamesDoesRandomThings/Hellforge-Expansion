#pragma once

namespace current_update {
inline constexpr char title[] = "HellForge Expansion 0.9.4   /   Prerelease   /   December 13, 2026";
struct Section {
    const char* heading;
    const char* lines[16];
};
inline constexpr Section sections[] = {
    {"Armor sets and sharing", {
        "Build a set from individual effects while keeping its original passive.",
        "Per-set choices take priority over global Individual Equipment Effects.",
        "Find armor by its original Light, Medium or Heavy weight, or search by name.",
        "The base passive comes first. Shared effects show their source and help.",
        "Group by passive count or use Added only to find your additions.",
        "Built-in passives alone no longer count as added effects.",
        "Share one effect with selected sets, review the changes, then choose Apply.",
        "Share a reset to restore each set's own default for that effect.",
        "Undo individual changes without disturbing the rest of the set.",
        "Adjust 35 numeric effects with sliders, step buttons or typed values.",
        "Flinch when hit and Leg injury immunity now use Off and On.",
        "Compatible Integrated Explosives armor has a delay picker.",
        "Removed duplicate armor controls from Helldiver. Global effects stay available.",
        "Restored 75 passive stock references and corrected labels and comparisons.",
    }},
    {"Movement, protection and reloads", {
        "Oxygenator separates sprint, slide speed and slide duration.",
        "Slide speed and duration each go up to 20x. Changing either adds slide boost.",
        "Reset both to remove the automatic boost and keep built-in effects.",
        "Extra Armor follows the game's normal scaling through +2.",
        "Above +2, each +1 adds 10 percentage points of direct-hit protection in solo.",
        "At +8.5, covered direct hits deal no damage. The slider stops there.",
        "Typed values and older saves still accept up to +1,000.",
        "Damage over time, drowning and forced kills can still hurt you.",
        "Limb Health remains under review. Even 20x did not prevent limb damage.",
        "Reload speed now affects the matching primary, sidearm or support slot in solo.",
        "Automatic reload is separate. Cancelling and resetting reloads works more reliably.",
        "Armor rating readouts now better reflect the active value.",
        "Knockback uses a simpler switch. Reaction status shows availability more clearly.",
        "Some reactions still depend on support in the running game.",
    }},
    {"Presets and shortcuts", {
        "Save named presets with descriptions. Blank names get a number automatically.",
        "Update, duplicate, remove, stage or apply a preset right from its row.",
        "Presets persist in Local AppData. Older settings migrate on startup.",
        "Back up presets before upgrading. Name and description boxes are now opaque.",
        "Import from Downloads, export there or share HFE1 codes via the clipboard.",
        "Preview SHODAN Live and Offline files without changing the originals.",
        "Imports distinguish full setups, enemy presets and single or combined slots.",
        "Only matched settings apply. Refresh unmatched entries as support grows.",
        "Your own edits take priority when refreshing imported settings.",
        "Bind a free keyboard, mouse or controller input to switch presets.",
        "Use one shortcut for several presets to cycle through them, one press at a time.",
        "A banner at the top shows the shortcut and active preset.",
        "Switching clears previous HFE overrides missing from the next preset.",
        "Apply an empty preset to clear all tracked HFE overrides.",
        "Changed stats separates other editors' changes. Reset all asks for confirmation",
        "and leaves other editors' saved data alone.",
    }},
    {"Interface and navigation", {
        "New illuminated corners, inner frame and column outlines separate controls.",
        "Selected controls have recessed faces and highlighted edges.",
        "On and Off switches are translucent. Step buttons spring back after a press.",
        "Adjustment arrows and Settings dividers now share a consistent style.",
        "Search boxes stay in place with a solid background. Presets hides global search.",
        "Section headers stay visible until the next section takes their place.",
        "Collapse item and stat groups while keeping the active group in view.",
        "Tuner help now explains what changes and warns when other items share a value.",
        "Fewer repeated labels make conflicts easier to spot.",
        "Values display up to three decimal places. Stock appears when values differ.",
        "Ammo controls distinguish HFE defaults from factory stock.",
        "Turning off the opaque background dims the game by 32%. Live blur is paused.",
        "Improved panel boundaries, Back and Forward navigation and search results.",
        "Settings now keeps the current changelog here under Update.",
    }},
    {"Catalogs and diagnostics", {
        "Expanded SHODAN 4.6 references, search aliases and links between related items.",
        "More entries cover primary and support weapons, backpacks and mission objects,",
        "plus structures, Terminids and Automatons. Some fields are still read-only.",
        "Added vehicle section copying, reload animation references and holster controls.",
        "Improved model size recovery and reports of saved and observed values.",
        "Developer Studio checks layouts separately and remains optional.",
        "Diagnostics starts Off. Editing and live value checks still work.",
        "Automatic scans, journals and armor, limb and reload sampling pause when Off.",
        "Use Settings > Export logs to enable local capture or export to Desktop.",
        "Existing evidence can be exported even while capture is paused.",
        "Capture limits and recovery records help with troubleshooting.",
        "Movement reports include more detail. Performance gains are unverified.",
        "Field of view and selectable ammo still need in-game verification.",
    }},
    {"Hidden arcade", {
        "In Helldriver, rescue SEAF-Chan and avoid everything else.",
        "Runner adds more scenery and gets harder as you progress.",
        "Fly through gaps in the new Pelican Extraction minigame.",
        "Choose from nine tracks in the arcade radio.",
        "Play in order, shuffle the playlist or repeat a favorite.",
        "New installations start with shuffle on and volume at 50%.",
        "Adjust arcade volume in Settings > Sounds.",
    }},
};
inline constexpr int count = sizeof(sections) / sizeof(sections[0]);
constexpr int page(int index) {
    return index < 0 ? 0 : index >= count ? count - 1 : index;
}
}
