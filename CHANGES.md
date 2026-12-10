# Changes in PSO2-Nova

Based on Phantasy Star Nova Recomp 0.1.0 Beta 4. Each changed source file has a notice at its top.

## Version 1 (2026-12-10)

- **Freeze after the prologue:** the game's texture memory is 160 MB instead of 96 MB, so the loading screen after the
  prologue's last cutscene no longer hangs. (`hooks.c`, `pack.toml`)
- **L2/R2:** L and R no longer also press Nova's PS TV L2/R2. F10 > Controls > "Other shoulder pair" > "PS TV buttons" makes
  the second shoulder pair L2 (use the item) and R2 (rotate the Subpalette). (`display.c`, `window.c`, `overlay.cpp`,
  `settings.c`)
- **Item cursor:** Beta 4's option works together with the above: a real L2 always reaches the game. With "PS TV buttons",
  the left stick click is L3 and not the item cursor. (`hooks.c`, `window.c`)
- **Confirm button:** the save dialog, F10 menu, its questions and the name editor follow the Confirm button setting.
  (`overlay.cpp`)
- **Setup:** accepts VPKs, fan-translated `[NoNpDrm]` copies, and game card dumps whose base program was dumped from memory.
  (`setup.py`, `setup_sources.py`, `setup_ui.py`)
- **Fork:** own name and version; the original project's update feed is off. (`setup_ui.py`, `setup_reports.py`,
  `play_nova.c`, `update.json`, `release.json`, `version.txt`, `README.md`)
