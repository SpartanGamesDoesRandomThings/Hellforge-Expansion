# Review a Studio layout for develop

Use the full commit ID of the develop checkout used for the export. With Python 3 and GitHub CLI signed in to the development repository, preview the changed layout from outside the game.

    python tools/publish_studio_layout.py expansion-dev-design-v4.txt --repo SpartanGamesDoesRandomThings/Hellforge-Expansion-DEV --base FULL_COMMIT_ID

Review the diff. To create a fresh studio-design branch and open a pull request, repeat the command with `--publish`. The publisher rejects stale bases and writes only the bundled layout asset. The serialized layout bytes stay intact, including repeated names in historical ordering lists. GitHub authentication stays in the CLI. The native DLL, gameplay bindings and player settings are outside this layout format.

The separate Studio 0.7.9 ZIP helper on the dev-studio branch can package a reviewed layout with an existing player DLL. The Historical package and Studio verification workflow checks all archived original digests, replaces the layout in both original 0.9.x player ZIPs, and compares every member. F7/F9 interaction, visual placement and actual gameplay need a Windows game session.
