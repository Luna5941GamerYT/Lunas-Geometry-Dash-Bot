# v0.3.2
- Added **TPS Changer** (custom ticks-per-second value + quick presets like 60, 120, 240, 360 TPS) synced with macro metadata framerate.
- Added custom **Speedhack** numeric input (`0.05` to `10.0`) with **Speedhack Audio** pitch scaling via FMOD channels.
- Added built-in **Noclip** toggle (`destroyPlayer` / death prevention) and **Show Trajectory** path preview in-level.

# v0.3.1
- Added a dedicated **Export Macro UI** popup with fields for **Macro File Name**, **Description**, and **Author Name**.
- Added two separate export buttons to save macros in **`.gdr`** or **`.gdr2`** format (plus `.gdr` / `.gdr2` / `.ubot.json` loading support).
- Added **Disable Inputs During Playback** toggle so accidental taps or clicks cannot ruin a macro playback run.
- Fixed macro level bugs:
  - Fixed tick desync and stuck held buttons when restarting, dying, pausing, or quitting a level.
  - Fixed checkpoint loading so held buttons reset cleanly and inputs after the checkpoint are trimmed properly.
  - Fixed invalid filename characters when exporting macros.
  - Fixed Safe Mode to protect recording and playback runs from unintended level completion.

# v0.3.0
- Replaced the 3 pause buttons with a single **UBOT** menu button.
- Added a tabbed xdBot-style popup menu (**Bot**, **Visuals**, **Settings**, **Info**).
- Added **Auto-LDM**, **Disable Shake**, **Safe Mode**, **Frame Advance**, and **Speedhack**.
- Added in-menu **Changelog** and **About** viewers plus mod logo support.
