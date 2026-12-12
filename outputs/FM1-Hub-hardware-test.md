# Schéma Sound-1 0.11.1 · FM-1 hardware test

12 December 2026. All three Firmware Hub install paths passed on one physical M-VAVE FM-1. The instrument finished on the pinned Schéma 0.11.1 build with slot 15 selected.

## Install results

The local fm1-base updater ran on Windows over USB MIDI. For each row it checked the starting identity, validated the destination package, completed the flash and waited for the rebooted application to answer with its expected identity.

| Starting firmware | Installed firmware | USB identity after reboot | Result |
|---|---|---|---|
| Schéma (initial identity `FM-1_8400`) | Stock V15 | `FM-1_015` | Passed |
| Stock V15 | Schéma 0.11.1 | `FM-1_8400` | Passed |
| Schéma 0.11.1 | CHIMERA Vocal 1.1.1 | `FM-1_042010101` | Passed |
| CHIMERA Vocal 1.1.1 | Schéma 0.11.1 | `FM-1_8400` | Passed |

## Patch recovery

Before flashing, two USB reads agreed on all 128 stored patches, the active slot and its live patch. The live patch matched saved slot 15. An importable private ZIP preserved the bank and live patch.

After the final install, 20 stored slots required restoration (1, 2 and 4–21). Each was written and read back. Slot 15 was reselected. A final independent read matched every stored patch payload and the live edit buffer byte for byte against the backup and confirmed the active slot.

## Tested packages

| Package | SHA-256 |
|---|---|
| [Stock V15, pinned M-VAVE SDK file](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/sdk/firmware/FM-1_015.fwsc) | `db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a` |
| [CHIMERA Vocal 1.1.1, maker release](https://github.com/shan-sherif/fm-1-chimera-vocal/releases/tag/v1.1.1) | `b5fb87460a01cd5df180a8258e53030e03ea6ba00c8c9aef379057c6f049b5e0` |
| [Schéma Sound-1 0.11.1](schema-sound-1-v0.11.1.fwsc) | `29b2b9ce1377fa103b793193a65ab2c683cc2a58e2f28d5fa863d2a28381729f` |

## Coverage

The package digest identifies the exact Schéma release. Its USB identity is shared across builds. The unit returned no usable flash-chip ID, so this run establishes coverage for one unit of unknown flash variant. The run exercised automatic reboots and the local USB updater. Manual cold boot, the GLO version display, physical audio, browser installation and persistence of global settings or sequences were outside the test.
