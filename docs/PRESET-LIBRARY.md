# Presets

Save preset uses the first free Preset number when the name is blank. Select an existing preset to update it, or choose Add new for a separate snapshot. A save includes pending edits. Stage previews a preset in the pending changes list. Apply commits those changes.

The library uses the Windows Local AppData known folder under `HellForge Expansion Settings/Preset Library`. If known folders are unavailable it falls back to the previous session settings path. Old HFE folders are copied once, keeping originals and existing destinations. A remembered name and applied changes are separate from the saved file. If a file is missing, review the current changes and save a new snapshot. This cannot recover a lost description or settings that are no longer present.

* Export to Downloads creates a .hd2rpreset.json file. Put a received file in Downloads, then choose Import from Downloads. Name collisions create separate copies.
* Copy preset code places an HFE1 code on the clipboard. Paste it into a message. The recipient chooses Import clipboard code. Large codes may exceed chat limits, so use file export for those. Both sharing paths omit the archived SHODAN source.
* Import from Downloads → SHODAN (non-HFE) scans the known Live and Offline folders. Select a source to review the counts, then choose Convert to HFE preset. Only verified mappings are included. A zero-match conversion is an archive. HFE retains the source locally and checks it for new mappings during Stage, Save and sharing. Save to persist the refreshed values. Existing edits take priority. Originals remain untouched.
* Bind presets to the same available function key in the desired order. With the menu closed, each press advances from the last applied preset and wraps. Missing files are skipped. Finish pending changes first. Switching replaces tracked HFE tuner overrides. Missing settings are reset before incoming settings are applied. An empty HFE snapshot clears those overrides. Unsupported archives cannot trigger a reset. If a reset fails, finish the pending changes before switching again.
* Full presets shows SHODAN configurations and regular presets. Enemy presets lists separate enemy files. The source filename identifies a file, not who saved or used it. Combined slots groups nonempty entries by slot number across weapons. Single weapons lets you import individual slots. These are alternative views of the source files.

Each row has Stage, Duplicate, Remove, Set key bind and Remove key bind. Removal asks for confirmation. Removing a binding leaves the other presets on that key intact. Reset all changes is on Changed stats and still requires confirmation.

## Windows playtest

Save an empty snapshot, one with eight edits to item A and another with one edit to item B. Switch A → B → empty using Stage and Apply, then repeat by shortcut. Verify A resets on the first switch and B resets on the second. Close and reopen the menu, then restart the game. Check both names and values. Bind both to one key, verify each press advances once, then rename one and remove its binding. Exchange both a file and a code, including a name collision. Confirm a SHODAN preview matches the staged values and that the source is unchanged.
