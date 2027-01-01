# Profiles: the Bungard screen is this screen plus settings

EH3D-NODE-HMI-GUI is the generic touch screen of the EH3D node family. EH3D-NODE-BUNGARD-HMI is the same screen for one machine, the Bungard CCD drill and router. The aim is one
screen and one profile per machine, so a fix is made once. This page says where the two stand, what a profile is and what is still written only in the Bungard repository.

## What a profile is

A profile is a settings file. `profiles/bungard.cfg` holds the lines that the Bungard screen carries on top of the generic `hmi.cfg.example`: the kind of machine (`machine_kind = cnc`),
the tool bar of the machine page (`tool_bar`), the panel that moves the machine by hand (`jog_*`) and the clock of the end of a job (`clock_utc_offset_min`). Append it to `hmi.cfg`.
Every key is read by `core/hmi_config.hpp`, which is the same file in both repositories, so a generic screen with the profile reads the same settings as the Bungard screen.
Every value is a line of the file, never a constant of the code, and each safety switch starts in its conservative position.

`py -3 -I tools/check_profile_parity.py` checks it when the two repositories are side by side: the generic `hmi.cfg.example` plus the profile must be the `hmi.cfg.example` of the
Bungard screen, and every key of the profile must be one that the generic screen reads. The CI of this repository clones the other one next to it and runs the check.

## What is shared today

The files of the core (`core/`), the host tests of the core (`tests/`), the sockets of the link to the server (`main/server_link.*`), the board (`main/board*`), the image confirmation,
the `sdkconfig` files, the login of the application `hmi`, the table of refusals by code and the page of the settings of the server (`core/settings_*.hpp`, `docs/SETTINGS_CONTRACT.md`) and the texts of the eight languages (`locales/names.tsv`) are the same text in both repositories once the names of the projects are made equal. The firmware base of
EH3D-COMMON copies them. `tools/check_profile_parity.py` compares them and fails on a difference that `tools/profile_parity_baseline.json` does not list, and on a listed difference
that has been closed.

## What is still different

Nothing in the code: `main/app_main.cpp` and `main/ui.cpp` are one text in both repositories once the names of the projects are made equal. What only a CNC machine has (the panel
that moves the machine by hand, the card of the work in hand, the bar of the tool changer and the visual check of the board) is chosen at run time by `machine_kind` and `tool_bar`,
so a laser or a pick and place screen gets the plain jog pad and none of them.

| Difference | Where | Why it stays |
|---|---|---|
| The name in the bar of the pages | `EH3D_SCREEN_TITLE` in `main/CMakeLists.txt` of the Bungard screen | The screen of one machine says which one it is |
| The settings file | `hmi.cfg.example` | The Bungard one is the generic one plus `profiles/bungard.cfg` |

EH3D-NODE-BUNGARD-HMI can now be replaced by this screen with `profiles/bungard.cfg` and its title. That has not been tried on a panel, and the moves of the panel by hand, sent to the server, have never
moved a machine, so nothing of the Bungard repository is deleted before the screen of the generic repository has run on the hardware.
