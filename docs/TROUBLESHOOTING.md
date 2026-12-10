# Troubleshooting

[Home](../README.md) · [Installation](INSTALLATION.md) · [FAQ](FAQ.md) · [Support](../SUPPORT.md)

These steps are for authorized local/offline HellForge sessions only.

## Before reporting a problem

1. Confirm the HFE version, HellForge SDK and local game build against the [release notes](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2).
2. Confirm you installed the named player ZIP, not a GitHub source archive. [Verify the checksum](VERIFY_DOWNLOAD.md).
3. Back up presets before changing the installation.
4. If you use multiple editors or mods, test with only HFE enabled in a fresh local session. Record the result before restoring your usual configuration.

## Common symptoms

| Symptom | First checks |
| --- | --- |
| HFE menu does not appear | Verify HFE is enabled, check version compatibility, and press F7 in a local session. Check for a conflicting shortcut. |
| A setting seems unchanged or pending | Check whether a change is staged or unconfirmed. Some supported records need a reload or respawn. |
| Settings differ from expectations | Test without other mods. Shared records may be affected by other editors; do not assume another editor's current value is an original game value. |
| Reset or preset behavior is unexpected | Back up the preset, record the affected item and field, and report expected versus observed behavior. |
| First-person shortcut does not work | Check the binding and whether the issue is on foot or in a mounted view. Some camera modes have not been fully tested. |
| Icons are missing | Fallback artwork is used for some entries. Include the tab and item name in a report. |

## Recover a working setup

Disable HFE or reinstall the last compatible, trusted player ZIP. Keep your preset backup. Removing the mod does not guarantee restoration of any persistent changes made by other tools.

## Send a useful report

For an authorized bug report, use a maintainer-approved channel. Include the exact tab, item and setting where applicable, versions, steps to reproduce, expected and actual behavior, and whether the issue occurs with other mods disabled. If available, use Settings > Export logs and review the exported file before sharing.

Do not include credentials, personal paths, account information or unrelated logs. Do not report official live-game or online-service issues here.
