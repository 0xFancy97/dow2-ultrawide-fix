Makes the UI work properly on screens wider than 16:9 in **Dawn of War II - Anniversary Edition**, **Chaos Rising** and **Retribution**. The HUD sits at the real screen edges, and menus and loading screens are no longer cut off. None of the game's own files are changed.

## Install

1. Close the game.
2. Download `dow2-ultrawide-fix.zip` below and copy `version.dll` into the folder that contains `DOW2.exe`:
   - Dawn of War II and Chaos Rising: `C:\Program Files (x86)\Steam\steamapps\common\Dawn of War 2`
   - Retribution: `C:\Program Files (x86)\Steam\steamapps\common\Dawn of War II - Retribution`
3. Open `configuration.lua` in Notepad, find `horizontalmonitorcount` and set its value to `1`:
   - Dawn of War II and Chaos Rising: `Documents\My Games\Dawn of War 2\Settings`
   - Retribution: `Documents\My Games\Dawn of War II - Retribution\Settings`
4. Start the game as normal.

To check it worked, open `dow2-ultrawide.log` in the game folder. It should say `Fix applied in memory.`

**Uninstall:** delete `version.dll` and `dow2-ultrawide.log` from the game folder.

## Before you install

- **Multiplayer: use at your own risk.** The fix only changes where parts of the UI are drawn, but it does so by changing the running game, and it has not been tested online.
- Tested at 2560x1080 on Steam. Other ultrawide sizes should work, but have not been tried in the real games.
- The DLL is not code-signed, so your antivirus may warn you about it. The full source is in this repo.

See the [README](https://github.com/0xFancy97/dow2-ultrawide-fix#readme) for troubleshooting, how it works and credits.
