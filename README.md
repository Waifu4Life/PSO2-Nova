# PSO2-Nova

**Version 1.00, based on Phantasy Star Nova Recomp 0.1.0 Beta 4**

PSO2-Nova plays the Japanese PS Vita release of *Phantasy Star Nova* on a Windows PC, in English, from your own game files, and brings it closer to *Phantasy Star Online 2* in controls and features. You extract the release, run one setup program and point it at your copy of the game. Setup builds the game on your PC and creates **Phantasy Star Nova.exe**.

**No game files are included.** You need your own copy of the game: see [What you need](#what-you-need).

PSO2-Nova is an unofficial fork of [Phantasy Star Nova Recomp](https://github.com/aggc01/phantasy-star-nova-recomp) by aggc01, which is based on [Project Nativ](https://github.com/TheLostPantheon/nativ). It is not made or endorsed by SEGA, or by the authors of those projects. Please report problems with PSO2-Nova to PSO2-Nova, not to them.

**On this page:** [What PSO2-Nova adds](#what-pso2-nova-adds) · [What you need](#what-you-need) · [Setup](#setup) · [Controls](#controls) · [My Sets](#my-sets) · [Your Music](#your-music) · [Saves and settings](#saves-settings-and-logs) · [If setup stops](#if-setup-stops) · [Credits](#credits-and-licenses)

## What PSO2-Nova adds

These are the changes from Phantasy Star Nova Recomp 0.1.0 Beta 4. The technical details are in [CHANGES.md](CHANGES.md).

### Equipment
- **My Sets:** a new entry in the game's Equipment menu that saves and loads six equipment sets. Each set keeps your six weapon slots, with their Photon Arts and techniques, and your shield. You can name, overwrite and delete sets.

### Controls
- **One Controls page for everything:** every PS Vita button and every PSO2-Nova action can have its own key or mouse button and its own controller button, in **F10 → Controls**.
- **Real mouse look:** the mouse turns the camera by exactly how far you move it, with no speed limit.
- **All ten item slots on a controller:** hold the **Item Slot Macro Button** and press a button to use that slot. Number keys 1–9 and 0 do the same on a keyboard. Hold the key or button to charge a technique.
- **The touch screen's actions on keys and buttons:** over-the-shoulder (TPS) view, map zoom, and moving and using the item cursor.
- **Confirm with either button:** Circle as in Japan, or Cross. The save screen and the F10 menu follow your choice.
- **PlayStation, Xbox and Nintendo button pictures** in the game's menus, prompts and battle palettes, matched to your controller.
- **L and R no longer press other buttons by accident,** as they did in Beta 4.

### Camera and screen
- **Camera distance:** move the camera closer or further away while you play, from 0.5× to 2.5×.
- **Field of view:** a slider in F10.
- **On-screen stats your way:** a Minimal level that shows only the frame rate, in any corner and in six colours.
- **A readable F10 menu on 4K screens:** it now grows with the screen.

### Your Music
- **Your own songs during quests,** where Nova is silent outside its battles. Play them shuffled, or give every quest its own folder. See [Your Music](#your-music).

### English
- **Corrected wording:** about 4,970 messages were fixed or translated again from the Japanese. That covers the whole main story, the crew's side events, story recaps, loading tips, crew requests, radio chatter and material descriptions. Names are now spelled the same way everywhere.
- **Full quest briefings:** 114 briefings now explain the mission, as the Japanese does. Most of them had shown only the client, the party or the time limit.
- **English crew names:** all 323 crew members woken from Cold Sleep have their names in English letters.
- **Clean letters:** the dark cuts through English text are gone.

### Fixes
- **The freeze after the prologue** is fixed: the loading screen after its last cutscene no longer hangs.
- **The full-screen map can be closed** without a touch screen.

### Setup
- **More kinds of game copies work:** VPK files, extracted folders, game card dumps and fan-translated copies, as well as PKG files.

Everything else comes from the original project: high internal resolutions, 60 FPS, the English localization and movie subtitles, save backups, PS Vita save import, and bloom and brightness sliders.

**Known limits**
- Some lines and screens are still in Japanese, and the tutorial pictures still show PlayStation buttons.
- The camp conversations, the newer radio chatter and most menus were only checked for clear mistakes, so a few odd lines may remain.
- The frame rate stops at 60 FPS, and there is no widescreen. The original project added both in its 0.2.0 Beta, which PSO2-Nova doesn't include yet.
- Programs that limit the frame rate, such as the NVIDIA App or RivaTuner, can make the game very slow. Turn them off for this game.

## Supported game versions

| What | Supported version |
| --- | --- |
| Game | *Phantasy Star Nova*, Japan, PS Vita. Title ID `PCSG00351`, content ID `JP0177-PCSG00351_00-NOVAAPPLICATION0` |
| Base game | version **1.00** |
| Update | version **1.05**, the official update for `PCSG00351` |
| Sony system software | PS Vita **3.74**, the file `PSVUPDAT.PUP` |
| Font | included: Noto Sans ExtraCondensed Medium (you can choose another, see step 4) |

Other versions and other title IDs are not supported. Setup checks the original game archives, and it tells you if one has been changed. Use the unmodified base game and update.

**A fan-translated copy** (the English "v1.05 [NoNpDrm]" copy, whose translation is in a `rePatch\PCSG00351` folder) also works. Its game code and other files are the official ones, and setup still checks them. The one update archive the fan translation replaced is turned back into the official 1.05 archive from your base game, and this release's English is built in its place. None of the fan's text is left. A few parts cannot come back from a fan copy: one UI texture the fan translation deleted (some screens can show noise), and eight untranslated lines that show the base game's older Japanese wording. If the base game also comes from the fan copy, its movies are the fan's lower-quality re-encode, with their subtitles erased before the English ones are drawn. An unmodified base game (a VPK of your game card, for example) keeps the original movies.

## What you need

- 64-bit Windows 10 or 11 and a graphics driver with Vulkan support.
- **About 14 GB of free space** on the drive where you extract the release. Setup compiles the game on your PC, so it takes a while, and the first run is the longest.
- Your game, in **one of these layouts**:
  - **Two PKG files**: the base-game package (version 1.00) and the official update package (version 1.05).
  - **One ZIP file** that holds both PKG files. Make it with Windows ("Send to > Compressed (zipped) folder"), 7-Zip or similar, with the default Store or Deflate compression and **no password**. Other files in the ZIP, and add-on (DLC) packages, are ignored.
  - **One ZIP file of extracted folders** (`app\PCSG00351` and `patch\PCSG00351`). Setup unpacks it into `NovaData` while it builds and deletes the copy afterwards, so it needs that much more free space. You can also extract it yourself and choose the folder that holds `app` and `patch` with the **Folder…** button next to the game field.
  - **A VPK or an extracted game folder** of the base game 1.00 (for example a dump of your game card), plus the update 1.05 as a PKG, VPK or folder. A card dump made on the console from memory (Vitamin and similar tools) holds the base program as the console loaded it, not the original file. Setup accepts that one difference, because update 1.05 brings its own program, which must be the original. The base game's data must still be unmodified, and the dump tool's own module (`steroid.suprx`) is left out.
- Your game's **license**: the `work.bin` (or a `.rif`) for *Phantasy Star Nova*. Most PKG files do not carry one. If the base-game PKG already has a license inside it, setup uses that and you can leave the field empty. A decrypted VPK or folder needs no license; an encrypted one uses the `sce_sys\package\work.bin` inside it.
- **Vita system software 3.74** as `PSVUPDAT.PUP`. Setup uses it to prepare five system modules the game needs. [PlayStation's download page](https://www.playstation.com/en-us/support/hardware/psvita/system-software/)

The English font comes with the release: **Noto Sans ExtraCondensed Medium** (SIL Open Font License, in `localization\fonts`).

## Setup

1. **Extract** the whole release to a folder you can write to, such as `C:\Games\PSO2-Nova`. Do not run setup from inside the zip.
2. Open **Setup Phantasy Star Nova.exe**.
3. Choose your game files (see the table below), your **Game license**, and `PSVUPDAT.PUP`.
4. **English font (optional).** Leave it empty for the included font. **Use Segoe UI** picks Windows' own font, and **Browse…** takes any `.ttf` or `.otf`. Each font gets its own size, so the text fits the game's boxes. If you copied Glenth Regular (`glenthregular.ttf`) into `localization\fonts` for an earlier release, it stays your font.
5. Click **Build and install** and leave the window open. Setup reads the package headers first, before it builds anything. If a package is the wrong game or version, damaged, or missing, or if the license does not match, it stops and names the file. Each stage is listed as it runs.
6. When setup says it is complete, click **Play**, or open **Phantasy Star Nova.exe** from the release folder. Use that file from now on.

### Choosing your game files

| You have | **Game PKG, ZIP or VPK** | **Update PKG or VPK (optional)** | **Game license (if required)** |
| --- | --- | --- | --- |
| A base-game PKG and an update PKG | the base-game PKG | the update PKG | your `work.bin` or `.rif`, unless the base PKG has one inside |
| One ZIP with both PKGs | the ZIP | leave empty | the same |
| A base-game VPK (or extracted folder) and the update | the VPK (**Browse…**), or the folder (**Folder…**) | the update PKG, VPK or folder | leave empty |
| A fan-translated copy (ZIP or folder with `app`, `patch` and `rePatch`) | the fan copy | leave empty | leave empty: the copy's own `work.bin` is used |
| Your own base game, plus a fan-translated copy for the update | your VPK, PKG or folder | the fan copy | leave empty for a VPK or folder |

Setup tells the packages apart by reading their headers (a VPK or folder by its `sce_sys\param.sfo`), not their names, so a package chosen in the wrong field is still found. It needs exactly one *Phantasy Star Nova* base game 1.00 and one update 1.05: a second matching package, a different game, or a different version is reported by file name. Your files are only read. A PKG inside a ZIP, or the game in a VPK, is unpacked to `NovaData\scratch` while it is imported and deleted right after, so the drive needs room for that (the 14 GB above covers it). Whatever you select is remembered in `NovaData\setup-inputs.json` when setup starts, so after a stop, or after you extract a new release over the old folder, the window opens with the same files chosen. A remembered file that has moved stays in its field with a red "Not found" note: browse to it again or clear the field. A support report never includes these paths.

**Command line.** Setup also runs from a command prompt, which shows the same messages:

```
"Setup Phantasy Star Nova.exe" --game "D:\Nova\Phantasy Star Nova (Japan).pkg" --update "D:\Nova\Nova update 1.05.pkg" --license "D:\Nova\work.bin" --firmware "D:\Nova\PSVUPDAT.PUP"
"Setup Phantasy Star Nova.exe" --game "D:\Nova\Nova both packages.zip" --license "D:\Nova\work.bin" --firmware "D:\Nova\PSVUPDAT.PUP"
"Setup Phantasy Star Nova.exe" --game "D:\Nova\Phantasy Star Nova.vpk" --update "D:\Nova\Nova update 1.05.pkg" --firmware "D:\Nova\PSVUPDAT.PUP"
```

Add `--font "C:\path\to\font.ttf"` for another English font. An option you leave out is taken from your last setup when that file is still there (the update and license only together with the same game); add `--ignore-remembered` to use only what you type. Extracted game folders (`--game` with `app\PCSG00351` and `patch\PCSG00351` inside, or a `--game` folder and an `--update` folder) work too, in the window (**Folder…**) and from the command line, and PKGs, VPKs and folders can be mixed.

Windows or your antivirus may ask about the program you just built, because it was made on your PC and is not signed. Allow it. If the game does not start because a file went missing or was quarantined, restore or allow the file and run setup again. Setup rebuilds anything that is gone.

## Playing

The first launch uses English at 4× internal resolution and a 60 FPS target. Press **F10** at any time to open the overlay, where you can change the controls, picture, sound and language. To go back to the Japanese game, open **F10 → Game → Language**, choose **Original**, and restart the game.

**Character names** can be typed on the keyboard, or entered with the controller on the on-screen grid.

## Controls

Change any of these in **F10 → Controls**. The game follows the device you used last, so you can swap between a controller and keyboard and mouse at any time. The **Controller Button Names** setting on that page shows your controller's own names.

### The game's buttons

| PS Vita control | Keyboard and mouse | Controller (Xbox names) |
| --- | --- | --- |
| Left stick (move) | W A S D | Left stick |
| Right stick (camera) | Mouse | Right stick |
| Cross | Space | A |
| Circle (confirms by default) | E | B |
| Square | Left mouse button | X |
| Triangle | Right mouse button | Y |
| L | Q | LT |
| R | Left Shift | RT |
| D-pad | Arrow keys | D-pad |
| Start | Esc | Menu |
| Select | Tab | View |

### PSO2-Nova's actions

| Action | Keyboard and mouse | Controller (Xbox names) |
| --- | --- | --- |
| Use item slots 1–10 | 1–9, 0 | Item Slot Macro Button + a button (below) |
| Item Slot Macro Button | – | Left stick click |
| TPS View (over the shoulder) | P | Right stick click |
| Item Cursor Left | G | D-pad left |
| Item Cursor Activation (use the item) | H | LB |
| Map Zoom | M | none until you set one |
| Camera Zoom In / Out | Page Up / Page Down | Item Slot Macro Button + right stick up / down |
| Your Music On / Off | N | Item Slot Macro Button + Menu |
| On-screen stats | F1 | – |
| F10 menu | F10 | Guide, or View + Menu |

**The Item Slot Macro Button:** hold it, then press

| RT | A | B | Y | X | D-pad left | D-pad up | D-pad right | D-pad down | LT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| slot 1 | slot 2 | slot 3 | slot 4 | slot 5 | slot 6 | slot 7 | slot 8 | slot 9 | slot 10 |

Hold **Alt** to free the mouse cursor and click as a finger on the touch screen. A DualShock 4's or DualSense's touchpad touches the screen too.

## My Sets

Open the game's **Equipment** menu and choose **My Sets**. Each of the six sets has these buttons:

- **Save** keeps what you have equipped now: the six weapon slots, each with its Photon Arts or techniques, and the shield. Saving over a set keeps its name.
- **Load** equips the set. You must be carrying all of its weapons and its shield. If something is missing, the set says what, and nothing is changed.
- **Rename** lets you type a name on the keyboard.
- **Delete** asks you to press it a second time.

Costumes and the item palettes aren't part of a set. The sets are kept in `NovaData\Player\MySets`.

## Your Music

1. Put your songs in the **Music** folder beside the game. MP3, FLAC, M4A / AAC, WAV and WMA files work. **F10 → Game** has a button that opens the folder.
2. Start a quest. Your songs play until the quest ends.

In **F10 → Game** you can choose:

- **Random** plays all your songs, shuffled. **Per quest** plays the songs in that quest's own folder, such as `Music\Quests\010010 First Landing Battle`. If that folder is empty, it plays your other songs.
- **The game's battle music:** keep it only for bosses and Gigantes (the default), or for every battle. Your songs fade out while it plays.
- **Volume,** which starts at 20%.

Your songs also fade out for cutscenes, movies, the camp and the results screen. Press **N** to turn them off and on. Your game files are never changed. No songs are included.

## Saves, settings and logs

Everything that is yours lives in **`NovaData\Player`** inside the release folder:

| What | Where |
| --- | --- |
| Saves | `NovaData\Player\savedata0` |
| My Sets | `NovaData\Player\MySets` |
| Your songs | `Music` |
| Save backups and deleted saves | `NovaData\Player\save_backups`, `NovaData\Player\deleted_saves` |
| Settings | `NovaData\Player\settings.ini` |
| Graphics debug captures (F12) | `NovaData\Player\captures` |
| Last two game logs | `NovaData\Player\session.log`, `NovaData\Player\session.prev.log` |
| What happened at each game start and exit | `NovaData\Player\launch.json`, `launch.prev.json` (no file paths in them) |
| Setup logs | `NovaData\installs\<build-id>\logs` (the **Open setup logs** button opens them) |
| The latest setup attempt | `NovaData\setup-attempt.json` |
| Support reports you exported | `NovaData\Reports` |

Your game files are only read, never changed. The saves use the game's own save format. To move to another PC, copy the `NovaData\Player` folder, and `Music` if you use it.

## Resuming, updating and rolling back

**Resuming:** run **Setup Phantasy Star Nova.exe** again to continue an interrupted setup. Finished stages are skipped.

**Updating:** download the new PSO2-Nova release, close the game, extract the release over your old folder and run Setup again. Your saves, settings, sets and songs are kept. The game is rebuilt beside your working build and switched on only when it is complete, so a setup that stops leaves you with the build you were playing. This needs room for a second build, about 14 GB.

Don't extract a release of the original Phantasy Star Nova Recomp over PSO2-Nova: it would replace this project's changes. Its automatic updates are turned off here for the same reason.

**Rolling back:** Setup keeps your previous build. If a new one misbehaves, close the game and click **Roll back** in Setup. Click it again to return.

## If the game or setup has a problem: support reports

Click **Export support report** in Setup, at any time, even before the first successful install. The window also offers it when setup fails, and the game's launcher offers it when the game fails to start, crashes or closes abnormally (a normal quit stays quiet). Setup writes a ZIP to `NovaData\Reports` and shows where it is. **Nothing is sent anywhere**: you decide whether to share the file.

The report holds a readable summary (release and build numbers, Windows and graphics card, your graphics and input settings), what the latest setup attempt did and where it stopped, whether the game last ended normally, crashed or was interrupted, and short excerpts of the setup and game logs. Your user name, folder paths, the names of the files you chose and any license values are replaced with markers such as `<path>`, and setup refuses to write a report that still contains them. It never holds saves, game files, packages, licenses, fonts, screenshots or memory dumps.

From a command prompt: `"Setup Phantasy Star Nova.exe" --export-report`.

## If setup stops

| Setup says | What to do |
| --- | --- |
| Only the base game was found | Choose the update PKG (or VPK or folder) in **Update PKG or VPK**, or choose a ZIP that holds both packages. |
| The base game was not found | Choose the base-game PKG or VPK (version 1.00) in **Game PKG, ZIP or VPK**, or a ZIP that holds it. |
| A package is another game, an add-on, or reports another version | Use the Japanese base game 1.00 and update 1.05 for `PCSG00351`. The message names the file. |
| More than one package matches | Keep one base and one update. The message lists the files, including the names of the PKGs inside a ZIP. |
| A package is damaged or incomplete | Copy or download that file again. If it is inside a ZIP, make the ZIP again. |
| The ZIP is password protected, or uses a compression method setup cannot read | Make the ZIP again with Store or Deflate and no password. |
| The base package does not contain a game license | Choose your game's `work.bin` or `.rif` in **Game license**. |
| The license is for another game, or the wrong size | Choose the `work.bin` or `.rif` of *Phantasy Star Nova* (`PCSG00351`). |
| Importing a package failed | The package may be damaged, or the license may not belong to it. The message names the log. |
| A file differs from the supported game | Use the original, unmodified packages from your base game and update. |
| It cannot find the base game or the update in a folder | Choose the folder that contains `app\PCSG00351` and `patch\PCSG00351`, or choose the two folders separately. |
| Required files are missing or empty (folders) | Copy the listed files from your dump into the matching folder, then run setup again. |
| The firmware is not the supported file | Download `PSVUPDAT.PUP` for system software 3.74 from the PlayStation page above. |
| Not enough free space | Free up space on the release drive and run setup again. |
| The English text font was not found | Choose the font again in the Font field, or clear the field for the included font, then click **Build and install** again. If the included font itself is missing, extract the release again. |
| The new build is ready, but the game is running | Close the game and run setup again to switch to it. |
| A stage failed | The message names the log. **Open setup logs** shows the folder. |

## Credits and licenses

PSO2-Nova by Waifu4Life. It is built on **Phantasy Star Nova Recomp** by aggc01 and **Project Nativ** by TheLostPantheon, and it would not exist without them.

PSO2-Nova is free software under the GNU General Public License, version 2 or (at your option) any later version, like the projects it is based on. The license is in `engine\LICENSE`. The English text started from Arks-Layer's fan translation. Third-party software is listed in `engine\THIRD_PARTY.md`, and the toolchain and FFmpeg notices are in `engine\release\TOOLCHAIN.md`. The font's attribution is in `localization\fonts\ATTRIBUTION.md` and its license in `localization\fonts\OFL.txt`. *Phantasy Star Nova* is the property of its owners. This project does not include any game files.
