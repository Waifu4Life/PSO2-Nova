# Changes in PSO2-Nova

Based on Phantasy Star Nova Recomp 0.1.0 Beta 4. Each changed source file has a notice at its top.

## Version 1.00 (2026-12-16): the first public release

- **New F10 Controls page:** Mouse Look, Mouse Sensitivity, Mouse Wheel for D-Pad Up & Down, Confirm Button (bottom or
  right face button), Controller Button Names (PlayStation, Xbox or Nintendo), then one table where every PS Vita control
  and every PSO2-Nova action has a keyboard-or-mouse input and a controller input, each changeable or clearable.
  (`overlay.cpp`, `window.c`)
- **PSO2-Nova actions:** TPS View, Item Cursor Left and Item Cursor Activation, built from the game's own PS TV inputs
  (R3, L2, R2) but placed wherever you like. (`window.c`, `hooks.c`, `overlay.cpp`)
- **Item Slot Macro Button** (controller only, L3 by default): hold it and press R (1), Cross (2), Circle (3),
  Triangle (4), Square (5), D-pad Left / Up / Right / Down (6–9) or L (0) to use that item slot, as the number keys do. While it is held, those buttons don't do
  their normal action. (`window.c`, `overlay.cpp`)
- **Map Zoom** (M by default, no controller button until you set one): touches the map, as the Vita's touch screen
  did, to zoom it in and out. (`window.c`, `hooks.c`)
- **Real mouse look:** the mouse now turns the field camera directly, by how far it moves, instead of pretending to
  be the right stick (whose speed-up curve made it feel capped and slow). New hook `psn_mouse_look` on the camera's
  turn update `fn_8188385e`. (`hooks.c`, `pack.toml`: needs a full recompile)
- **On-screen stats:** a **Minimal** level (the frame rate alone, "60 FPS") between Off and FPS, in F10 > Performance,
  the menu bar and F1's cycle; new rows **Stats Position** (any corner) and **Stats Colour** (black, white, green, blue,
  red, yellow; black on a light panel). (`metrics.c`, `overlay.cpp`)
- **Nintendo button icons:** the game's button pictures (menus, prompts, battle palettes) could already be PlayStation or
  Xbox; a Nintendo controller now gets its own: A right, B bottom, Y left, X top, L / R / ZL / ZR, LS / RS. New F10
  Controls row **In-Game Button Icons** (Auto, PlayStation, Xbox, Nintendo). (`buttons.c`, `overlay.cpp`)
- **Camera distance and field of view:** new Controls actions **Camera Zoom In / Out** (Page Up / Page Down; on a
  controller, always the Item Slot Macro Button held with the right stick up / down, shown as "--" on the Controls page) move the field camera closer or further
  (0.5× to 2.5×, kept in settings). F10 shows **Camera distance** and **Field of view** sliders for Nova. New hooks
  `psn_cam_distance` and `psn_cam_fov` change only the values the camera code loads, never the game's own.
  (`hooks.c`, `pack.toml`: needs a full recompile; `window.c`, `overlay.cpp`, `hooks.h`)
- **Cold Sleep crew names in English:** the crew woken from Cold Sleep kept their Japanese names: the English build
  translated only the story cast's rows of `NpcBaseParameter.csv` (`key50..`). It now translates every row, and
  `names.json` has the 323 crew names (romanized here; no official English exists for most). (`build_text.py`,
  `names.json`)
- **Quest briefings in full:** more than 100 quests showed only the client, the party or the time limit, where the
  Japanese also explains the mission. 114 briefings are now translated in full from the Japanese. (`messages.json`,
  `reference-widths.json`)
- **Better English wording:** about 4,970 English messages were corrected: the whole main story, the crew's side events
  and epilogues, the story recaps, loading tips, crew requests, quest briefings, operator chatter and material
  descriptions. Lines that made no sense were translated again from the Japanese. Each name now has one spelling (Delta
  Valiant, Vice Captain Raven, Steel Wastelands, Large Spire, Jhad Banther and the other enemies). "Gran" stays: it is the
  game's own word. Not read line by line: the camp conversations, the newer operator chatter and most menus, where only
  clear errors found by pattern were fixed. `reference-widths.json` has the new lines' widths, taken from the Japanese
  boxes where the old English lines were narrower. (`messages.json`, `reference-widths.json`)
- **My Sets:** the Equipment menu has a fifth entry, **My Sets**, that opens a pop-up of six sets. A set
  keeps the six weapon slots (each weapon with its Photon Arts or techniques) and the shield, in `MySets\sets.bin`.
  Costumes aren't items in this game and the sub palettes hold item counts, so neither is in a set. Each set shows when it
  was saved and can have a name of its own (**Rename**, typed on the keyboard); saving over a set keeps its name.
  **Delete** asks for a second press within four seconds. A set loads only when
  all of its weapons and its shield are carried; otherwise its row says what is missing, **Load** is greyed out and
  nothing is touched (the game's own routine would leave the old weapon in the slot with the set's arts on it). Load
  writes the set into the save's record of what is equipped (`*0x82493eac + 0x3a068`) and runs the game's own routines on
  its main thread: `fn_81429e3e` (equip the six slots from the save), `fn_818f6c94`, then `fn_812dc40c` for the shield.
  What is carried is the save's table of 200 items at `+0x30`; an item is matched by its own number and its kind. The
  entry is added to the menu's layout `widgetequip.lua` by the English build (new `build_menus`, with `lua51.py` to read
  and write the game's Lua 5.1 scripts); its label is the game's unused message 40001, now "My Sets". New hook
  `psn_mysets_menu` on the top list's handler `fn_814e4190`, which ignores any entry past the fourth; closing the pop-up
  gives the list back with the game's `fn_814e474e`. (`build_text.py`, `lua51.py`, `messages.json`, `hooks.c`,
  `pack.toml`: needs a full recompile; `overlay.cpp`, `overlay.h`)
- **Your Music:** your own songs during quests, where Nova plays nothing outside its battles. Put MP3, FLAC, M4A / AAC,
  WAV or WMA files in the `Music` folder beside the game. **Random** plays them all shuffled; **Per quest** plays a
  quest's own folder, `Music\Quests\<quest number>` (six digits, `010010 First Landing Battle`, so the story's quests
  sort ahead of the Danger quests'); an empty one plays the songs outside `Quests`, or every song when there are none
  there. Your songs play on
  through the quest's fights: the game's battle music is silenced, except for the fights F10 says to keep (**With
  bosses**, the default: the bosses and Gigantes; **Every battle** keeps them all). Your songs start at 20% volume. Any other music
  of the game's (the camp, a kept battle, the results, cutscenes, movies) fades your songs out while it sounds; they
  come back where they stopped the moment it ends. The game's files are never changed: the engine reads the archive's
  file list and its music bank (`BGM.acb`: 46 named ATRAC9 tracks) from your copy, sees which track each read of the
  music goes to and keeps its bytes (the game copies its music before playing it), and the ATRAC9 player then knows
  which track every voice is playing by matching those bytes. New Controls
  action **Your Music On / Off** (N; on a controller, the Item Slot Macro Button with Start), which also gives the game
  its battle music back. F10's Game page: on / off, Random / Per quest, the game's battle music, volume, what is
  playing, and a button that opens the folder. Windows' own Media Foundation decodes the songs.
  `localization/make_music_folders.py` makes the quest folders with their English titles.
  (`packs/PCSG00351/music.c`, `music_mf.c`, `music_dec.h`; `io.c`: a read watch for a game's own files; `ngs.c`: a
  game's say over each ATRAC9 voice's volume; `window.c`, `overlay.cpp`, `pack.toml`; `runtime/build.py`: links Media
  Foundation)
- **Map Zoom closes the full-screen map:** holding Map Zoom makes the map full screen, and only a touch put it back. After
  such a hold, the next press taps the middle of the screen instead, which puts the map back. (`window.c`)
- **English text drawn cleanly:** the game draws each piece of a message as four black outline copies and then the white
  copy, one piece after another. The English patch cuts its text into pieces wherever they fall, splitting letters, so
  each piece's outline landed on the white edge of the piece before it: the "g" of "Regarding" cut, the "k" of "took"
  split. The same happens on a real Vita. Such draws now draw every outline first, then all the white, from a reordered
  copy of their vertices (the game's own buffer is untouched). Setting `text_outline_order = 0` turns it off.
  (`gfx_dispatch.c`)
- **Diagnostic:** `RECOMP_FAULT_TRACE=1` logs which game code rewrites a texture the renderer holds, with its callers.
  Off by default. (`platform_win32.c`)
- **F10 menu scales past 1080p:** it used to stop growing at 1080p's size, so on a 4K screen (with Windows' DPI override
  set to Application) it was tiny; it now keeps the same share of the screen. (`overlay.cpp`)
- **Item slots can be held:** a slot key (or the macro) now touches the slot for as long as you hold it, instead of a
  fixed 0.1 s tap, so Techniques can be charged. (`window.c`)
- **Removed:** the touch-screen and gyro rows and the controller's touch cursor, the fixed PS TV buttons ("Other shoulder
  pair"), "L and R buttons", "Item cursor", "Play with" (input now follows the device you use), "Mouse aim" and F8, the
  reference tables, and the first-run touch tutorial. Alt + mouse click and a DualShock/DualSense touchpad still touch the
  screen. (`overlay.cpp`, `window.c`)

## First test build (2026-12-10), included in 1.00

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
