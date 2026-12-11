# Historical Developer Studio source (0.7.9)

Recovered separately from the archived `dev-studio` branch. This is the original optional F9 layout editor source, not part of the player runtime. Its ABI was designed for HellForge SDK 17 and HFE 0.7.9; compatibility with current HFE 0.9.4 is not established. The historical prebuilt DLL, install manifest and image have deliberately not been restored as an installable package. Do not include these files in the normal player ZIP.

The source expects `hellforge_mod.h` and its SDK dependencies. Build and verify the optional Studio separately before distributing a new package; validate the host bridge and serialized layout ABI. Use the current repository's validated `tools/publish_studio_layout.py` for layout publishing rather than restoring the older, less defensive publisher. Preserve the supplied license and exception alongside the source. No selectable ammunition changes are included.
