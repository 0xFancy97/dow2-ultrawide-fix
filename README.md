# Dawn of War II ultrawide fix

Makes the UI work properly on screens wider than 16:9 in **Warhammer 40,000: Dawn of War II - Anniversary Edition**, **Chaos Rising** and **Retribution**.

- The in-game HUD sits at the real screen edges instead of floating in the middle.
- Menus, campaign screens and loading screens no longer have parts cut off.

It is a single file you drop into the game folder. None of the game's own files are changed. Full-screen menus stay 16:9 and centred.

## Install

1. Close the game.
2. Download `dow2-ultrawide-fix.zip` from the [releases page](https://github.com/0xFancy97/dow2-ultrawide-fix/releases) and copy `version.dll` into the folder that contains `DOW2.exe`. By default these are:
   - Dawn of War II and Chaos Rising: `C:\Program Files (x86)\Steam\steamapps\common\Dawn of War 2`
   - Retribution: `C:\Program Files (x86)\Steam\steamapps\common\Dawn of War II - Retribution`
3. Open `configuration.lua` in Notepad:
   - Dawn of War II and Chaos Rising: `Documents\My Games\Dawn of War 2\Settings`
   - Retribution: `Documents\My Games\Dawn of War II - Retribution\Settings`

   Find `horizontalmonitorcount` and set its value to `1`:

   ```lua
   {
       setting = "horizontalmonitorcount",
       value = 1,
   },
   ```

4. Start the game as normal.

You need both the DLL and the setting.

**Uninstall:** delete `version.dll` and `dow2-ultrawide.log` from the game folder.

## Checking that it works

Each time the game starts, the fix writes `dow2-ultrawide.log` next to the DLL:

| Log | Meaning |
|---|---|
| `Fix applied in memory.` | It is working. If the UI still looks wrong, check `horizontalmonitorcount` |
| `DOW2.exe already contains the fix.` | `DOW2.exe` itself was already patched with this fix, so there was nothing to do |
| `This version of DOW2.exe is not supported.` | Your game version is different, so nothing was changed |
| No log file | The DLL was not loaded. Check that it is in the same folder as `DOW2.exe` |

## Good to know

- **Tested** at 2560x1080 in all three games on Steam. Other ultrawide sizes should work, but have not been tried in the real games.
- **Multiplayer: use at your own risk.** The fix only changes where parts of the UI are drawn, but it does so by changing the running game, and it has not been tested online.
- **Antivirus warnings are possible.** The DLL is not code-signed. The full source is here, and releases are built from it by GitHub Actions.
- **Other mods that use `version.dll`** cannot be installed alongside this one.
- **For a bigger HUD at 1080p,** raise `uiscale` in `configuration.lua` from 100 to 111. The game ignores anything higher at that resolution.

## Recommended: DOW2CoreFix

These games can hang on processors that report more than 12 cores to Windows. [DOW2CoreFix](https://github.com/maximumgame/DOW2CoreFix) by **maximumgame** fixes this by limiting the number of cores the game sees. It is a separate download and works alongside this fix.

## How it works

The game lays out its UI in a strip `screen width / horizontalmonitorcount` wide, then centres it. A value of 2 or 3 makes everything visible, but squeezes the HUD into the middle.

With a value of 1, the HUD anchors to the real screen edges. However, some screens then move items to the screen edges, outside the 16:9 area those screens are drawn in, so the items are cut off. In Dawn of War II and Chaos Rising this affects squad selection and loading. In Retribution it affects the main menu, loading, army painter, inventory and star map. The fix stops that movement at the edge of the drawn area. Nothing changes at 16:9 or narrower.

Windows looks in the game folder first when the game asks for `version.dll`, so it loads this one. The fix checks that the game's code is exactly what it expects, changes it in memory, and passes all normal `version.dll` calls on to Windows. `DOW2.exe` on disk is left alone, which matters for Retribution: Steam checks that file's signature and replaces it if it has been modified.

## Building

Install [Zig](https://ziglang.org/) 0.17.1 and run `build.cmd`. Pushing a tag such as `v1.0.0` makes GitHub Actions publish a release.

## Licence

[MIT](LICENSE). This covers the fix only, not the games or the other projects linked below.

## Credits

The fix was written for this project and contains no code from other mods. It builds on what the community had already worked out:

- **SoulEater**, for sharing the `horizontalmonitorcount` workaround for ultrawide screens, and **kizarvex**, for reporting the cut-off squad selection screen: [Steam discussion](https://steamcommunity.com/app/15620/discussions/0/3391798553494337746)

### Related work, not included

Recommended alongside this fix:

- **maximumgame**, author of [DOW2CoreFix](https://github.com/maximumgame/DOW2CoreFix)

For a different problem, the HUD being too small on screens taller than 1200 pixels, such as 1440p and 4K:

- **GalCiv**, creator of the DOW2 High Resolution UI Scaling Patch: [ModDB](https://www.moddb.com/mods/dow2-modding-tools-game-fixes/downloads/dow2-high-resolution-ui-scaling-patch-vanilla-cr-and-retribution), [PCGamingWiki](https://community.pcgamingwiki.com/files/file/2627-dawn-of-war-2-vanillachaos-risingretribution-high-resolution-ui-scaling-patch/)
- **ThirteenAG**, author of the [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) that patch uses
- **u/yellowmonkeyzx93**, for sharing the patch and instructions [on r/dawnofwar](https://www.reddit.com/r/dawnofwar/comments/1321gld/dow2_retribution_high_resolution_ui_scaling_patch/), with thanks there to **Kharos**, **Indrid** and **SoulEater** for finding the right files and testing
- **u/just-a-tac-guy**, for sharing [updated steps](https://www.reddit.com/r/dawnofwar/s/7q8DYydnzD) that got the patch working for them in 2025, including raising `uiscale`

Warhammer 40,000: Dawn of War II belongs to its respective owners. This is an unofficial fan project.
