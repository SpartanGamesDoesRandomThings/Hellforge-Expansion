# Regression gates

The existing Native host tests workflow runs on native changes pushed to main, develop and feature branches, and on pull requests into main/develop. Windows packaging depends on the host checks; the added Windows icon test also runs before packaging. Do not treat a green workflow as gameplay validation.

| Gate | Coverage |
| --- | --- |
| Host search/navigation | Existing real catalog routing, Stalwart vs. Meltagun, case-insensitive multi-word search, exact numeric global references, local vs. global help matches |
| Host and Windows icon drawing | Actual pictures.inc with a fake drawing host: HFIC versions 1/2, pixel offsets, cached image reuse, corrupt/truncated inputs, actual bundled weapon and faction art, mapped portraits, unknown item fallback, transient image creation failures |
| Strict atlas validation | Every required shipped atlas, malformed header/size/count/duplicates/trailing bytes, representative visible weapon, difficulty and faction icons, logo dimensions; optional game cache not required |
| Existing tests | Journal and configuration reset, navigation, audio, layout and input, Studio design, camera mocks, ammo, armor and workspace checks |
| Windows package | Fresh DLL compilation, Win32 I/O, assets, x64 exports and experimental ZIP integrity |

Local commands from the repository root:
```sh
sh native/tests/run-host.sh
python3 native/tests/test_atlases.py
```

For each bug fix, add a focused failing test or fixture that reproduces the bug before the fix where feasible. Verify it passes after the fix. Do not remove or weaken assertions to make CI green. For a purely visual or runtime problem that cannot be reproduced in a mock, record a repeatable local/offline gameplay checklist and require owner verification before stable promotion.

Known gaps: actual GPU rendering/appearance, loader compatibility in-game, complete preset CRUD and migrations, runtime camera transitions and all real user input scenarios. These are not certified by host tests. Require the Native host tests and Windows x64 native build status checks in repository branch rules for main/develop once the checks are verified; branch protection is not modified by this change. No release promotion is automated.
