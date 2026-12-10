# Icon restoration — acceptance criteria
User reports 0.7.x had better icons; retain 0.9.x organization and FPV. Native 0.7.9 is a reference, not the new code baseline.

Audit results from recovered packages: both 0.7.9 and 0.9.2 have booster-icons.bin (1,311,268 bytes), enemy-portraits.bin (2,000,803), faction-emblems.bin (65,616), registry.json (394,828), and pictures.inc (0.7.9: 5,504 bytes; 0.9.2: 6,924 bytes). 0.9.2 also has equipment-icons.bin (1,164,518) and weapon-pages.bin (844,224). File sizes alone are not proof of identity or rendering quality.

Compare mappings, rendering and layout against owner screenshots. Restore missing or downgraded icons selectively; verify categories, enemy portraits, equipment and fallback behavior. Do not transplant the old menu wholesale or remove new FPV controls. Require before/after screenshots and host/asset tests, then owner in-game confirmation.
