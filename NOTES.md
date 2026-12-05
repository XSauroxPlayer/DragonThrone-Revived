# Dragon Throne: Battle of Red Cliffs (Object Software, Strategy First, 2002) on Windows 11: notes

Goal: the original game runs on Windows 10/11 from a folder, no installer, no CD, never writes to Windows (registry,
VirtualStore), in English, Italian, French, German, Spanish, Polish, Russian or Traditional Chinese at the player's
choice. Route: our own `ddraw.dll` next to the game exe, taken from the Fate of the Dragon port (`../tre regni port`, same engine, same family as `../gatto topo port`).

Dragon Throne is the sequel of Fate of the Dragon (Italian: *I Tre Regni*): same engine, different exe
(`AdSanguo.exe`, "Advanced Sanguo"), registry key "Fate of the Dragon Expansion".

## Material

| Path | Contents |
| --- | --- |
| `Dragon Throne PC.iso` | the US disc (ISO created 2002-03-05, 350,916,608 bytes); from `Dragon Throne.rar` (SHA-256 `0b3fcad15fe87c68f7a3863233eb5dce124f0bdd2be845002f09b893974ecc27`, with `Note.txt`: "keep the CD mounted ... or No CD error") |
| `extracted/iso/` | the ISO unpacked with 7-Zip |
| `extracted/cab/<file group>/` | `data1.hdr` + `data1.cab` + `data2.cab` (InstallShield 6, version 0x0100600c) unpacked with `tools/is6cab.py` |
| `decomp/` | `AdSanguo.exe`, `Mfx.dll`; `decomp/adsanguo/` = Ghidra export (`all.c`, `functions.tsv`, `strings.tsv`) |
| `ghidra_project/` | Ghidra project `DragonThrone` |

Ghidra (headless, JAVA_HOME = a JDK 21): `"<ghidra>\support\analyzeHeadless.bat" <project dir> DragonThrone -import
decomp\AdSanguo.exe -scriptPath tools\ghidra -postScript ExportDecomp.java decomp\adsanguo`.

### The disc

- `AdSanguo.exe` at the root (not in the cabinets), `autorun.exe`/`autorun.inf` (ObjectKey for the CD check),
  `Setup.exe` + `data1.hdr/cab`, `data2.cab`, `Dx8\` (DirectX 8 redistributable), `indeo\setup.exe` (Indeo
  installer, InstallShield 3, 1997), `History\HISTORICAL BACKGROUND.pdf`.
- `English\data\ENGLISH.TIB/.TXD/.TXS`, `English\Dialog\*.mp3` (245), `English\readme.txt` (= root `Readme.txt`).
- `ChineseTaiwan\data\CHINESETAIWAN.TIB/.TXD/.TXS` (+ `16Point.fnt`, `24Point.fnt`, identical to the shared ones),
  `ChineseTaiwan\DIALOG\*.mp3`: byte-identical to the English ones, plus `noice.mp3`.
- `Video\English\` = `Video\ChineseTaiwan\`: `StrategyFirst.avi` (Cinepak 640x480 15 fps), `gpmom.avi` and
  `Fod.avi` (Indeo 5, 640x300, 24 fps), all with PCM sound.

Italian: not on this disc (the Italian edition was *I Tre Regni II - La Battaglia di Red Cliffs*, 2002). The current
digital edition (Epic Games Store, 2026) has `DATA\Italian.tib/.txd/.txs` (plus French, German, Spanish, Polish,
Russian) and two font sets in zip "language packs" (`base.zoomplatform`, `russian.zoomplatform`); `tools/build.py`
takes them from `deps\epic\` (see "Languages" below). That edition's exe is our build (same time stamp
0x3c7dee66) with 2 code bytes changed by its publisher (0x4884fa nops and 0x4885dd `je`→`jmp`, next to the CD
check), an immediate at 0x51ed6a and resources; its English and Chinese text and `Res565` are identical to the
disc, its fonts change about 25 glyphs (not the Italian accented letters, which the disc fonts have: verified on
screen). Text files are UTF-16. The movies of this game have no subtitles (FUN_0053d530 only times the movie), so
Fate of the Dragon's subtitle fix is not needed. Its launcher sets HKLM `language` (ENGLISH, ITALIAN, ...): the
exe's table has ITALIAN at index 17.
- `_AutoRun\`: the autorun's own texts in 11 languages (not the game's). No Italian game text exists on this disc.

### The cabinets (file groups)

`Data` (files 34..426): `DATA\` (fonts, `ACT.LIB`, `MODEL.MDL`, `SCIENCE.*`, `snd.lib`, tables), `LEVS\` (+`multi\`),
`SCNS\` (+`multi\`), `Face\`, `Mfx.dll`, `Default.sty`, `SysInfo.cfg`, `Sanguo.log`. `Res565` and `Res555`: the same
`Res\res00..04.dll`, `spr.dll`, `adv.lib` converted for 16-bit RGB565 or RGB555 displays (the installer picks one:
`DataCom565`/`DataCom555`); the port uses `Res565`, the format its DirectDraw offers. The rest is InstallShield
support files and DirectX Media installers. The setup types are `Typical` and `Maximum`.

## The exe

- `AdSanguo.exe`: 2,908,160 bytes, PE time stamp 0x3c7dee66 (2002-02-28), MFC (static), image base 0x400000,
  MD5 e2e18f956921cfa0d536eb0efb04a7e4. An original, uncracked disc build.
- Imports: DDRAW (`DirectDrawCreate`; also loads `DDRAW.DLL`, `DINPUT.DLL`, `D3D8.DLL` by name for its DirectX
  check), WINMM, IMM32, ADVAPI32 (registry), `Mfx.dll` (the developer's media library, 2001-10 build, same exports
  as Fate of the Dragon's).
- Registry, HKLM `SOFTWARE\Object Software (Beijing) Co., Ltd.\Fate of the Dragon Expansion\1.00.000` (string
  `PTR_..._006bd718`): `Guid` (default `1111-1111-1111-1111`), `Version`, `Language`, `Publisher`, `InstallType`
  (`Maximum` → `+0xbc9` = 1), `Path`, `Exec`.
- Folders (FUN_00487b60, app object at 0x707710): exe dir + `save\` (+0x7c9), `data\` (+0x3c9), `levs\` (+0x5c9),
  `scns\` (+0x6c9), `Res\` (+0x2c9), `Dialog\` (+0x4c9), `multi\` under levs and scns; movies from +0xac9 =
  `data\` (with InstallType Maximum). Language table at 0x6bfe4c (0 MULTILANGUAGE, 1 ENGLISH, ..., 4 CHINESEPRC,
  5 CHINESETAIWAN, ...), current index at 0xc7764c.
- Movies: FUN_0051ebf0/FUN_0051ed20 build `data\<name>.avi` from a table at 0x6bef4c. English plays
  `StrategyFirst.avi`, `GPMOM.avi`, `FOD.avi`; Chinese has an empty name instead of StrategyFirst (log: `data\.avi`
  not found) and starts with GPMOM. The game asks a 640x360 rect at y 60 (Fate of the Dragon's movie size) for the
  640x300 movies.

## Windows' compatibility database

`C:\Windows\apppatch\sysmain.sdb` has an entry for `adsanguo.exe` ("Dragon Throne - Battle of Red Cliffs", Object
Software), matched by the exe's version info plus `LEVS\shu_01.dmo`, `SCNS\cao_lev1_128_128.map`,
`SCNS\multi\small30_xiangyang_128.scn` next to it. It applies the layer `WinXPSp2_GW`: DirectXVersionLie 9.0c,
WinXPSP2VersionLie, VirtualRegistry, ElevateCreateProcess, FaultTolerantHeap, LoadLibraryCWD, ... and the flag
**AdditiveRunAsHighest**: for an administrator, CreateProcess fails with "requires elevation" and ShellExecute runs it
elevated, with a fresh environment (the test variables were lost; the first test ran elevated and full screen).
`__COMPAT_LAYER=RunAsInvoker` does not override it. The exe is therefore copied as **`DragonThroneGame.exe`**
(byte-identical): no match, no layer, no elevation. The game does not depend on its own name (`GetModuleHandleA
("sanguo.exe")` at 0x46a807 returns NULL and then means the exe anyway). `tools/sdb.py` decodes sysmain.sdb
entries (read-only).

## What the port does (wrapper/src)

Patches (`game.c`, only for time stamp 0x3c7dee66 at image base 0x400000, original bytes checked first):

| Address | Original → new | Why |
| --- | --- | --- |
| 0x471340 | `sub esp,0x108` → `mov eax,1; ret` | FUN_00471340 asks FUN_00470ec0 for the DirectX version (DDRAW/DINPUT/D3D8 loaded by hand) and wants exactly 0x320 (8.0), "you need DirectX 8.0" otherwise |
| 0x4882a0 | `sub esp,0x214` → `mov eax,1; ret` | FUN_004882a0, the CD locator: a random one of `d:\YAMF.AFP`, `CMAL`, `WLMM`, `AMAK` (if 0x708a00), then every CD drive for `autorun.inf` ObjectKey = the company key; when not found it returns 0 for English (1 for the others). Its other effect, the movie path on the disc, only happens without InstallType Maximum. Called at start (result ignored) and by 0x567d33, 0x5681e4 |
| 0x4877a9 | `jne` → `jmp` | the main loop FUN_00487770 runs the game (FUN_00488d60, display mode included) only while 0x7714dc is set, by WM_ACTIVATE/WM_ACTIVATEAPP (FUN_004cb910: `DAT_007714dc = wParam`); otherwise `WaitMessage`. A window not activated at start (a test run, or a click elsewhere while it starts) stayed black for ever. Probably the cause of Fate of the Dragon's "hung once at start" too |

Registry: every key is virtual (`game.c`): Language (`[game] language`: `en` ENGLISH, `zh` CHINESETAIWAN, `it`
ITALIAN, `fr` FRENCH, `de` GERMAN, `es` SPANISH, `pl` POLISH, `ru` RUSSIAN), InstallType `Maximum`, Path, Exec,
Publisher `Strategy First` (not for Chinese); the rest goes to `[registry]` of `DragonThrone.ini`.

Publisher (FUN_00486fd0 → 0x6bd72c, table at 0x6bd71c: 0 LianBang, 2 Strategy First, others not found) picks the
edition: main menu background (FUN_00487320), logo overlay (FUN_00487120), window title (FUN_00487040), first movie
(FUN_004870b0) and the CD locator's verdict (patched anyway). Unset (-1) the game decides by language: ENGLISH (1)
gets the Strategy First menu, CHINESETAIWAN (5) background 0x32d7e with overlay 0x3578 at 280,238 (232x59, the four
medallions 赤壁之戰 under the Chinese logo), any other language the Strategy First background 0x32d82 with that same
overlay: dark dragon tails over "OF" and "CLIFFS" of the banner (seen in Italian v1.1). The digital edition's
launcher writes `publisher=Strategy First` for every language; ours does for every language but Chinese, whose own
menu was already right. With it the Strategy First movie plays first in every language.

Languages: all text sets live side by side in `DATA\`; the Language value picks one. Voices and movies are shared.
No `lang\` folder (unlike Fate of the Dragon). Every language has three files: `.txd`/`.txs` (UTF-16 strings after a
binary index) and `.tib`, a per-language table of the characters the text uses (header "Jerry H. Mao 2000.4.", 80
bytes, then 6 bytes per UTF-16 code): the game draws only the characters listed there, any other is a box, whatever
the font has (verified: È Ç ç Ê ñ ù are boxes in Spanish with both font sets, É ż Ń ń are drawn).

The digital edition's text is not always proper Unicode:
- Polish: code page 1250 bytes stored as U+00xx (ł is U+00B3, ś U+009C, ą U+00B9...). Its `base.zoomplatform`
  fonts draw Polish letters in those Latin-1 places (about 25 glyphs differ from the disc fonts); the launcher of
  that edition puts them in `DATA\` for every language but Russian. Ours keeps the disc fonts in `DATA\` and the base
  ones in `DATA\BASE\`, used for Polish only (the CreateFileA hook sends `*\16Point.fnt`, `20Point`, `24Point` there).
- Russian: code page 1251 bytes stored as U+00C0..U+00FF; `russian.zoomplatform` has its own fonts (Cyrillic in
  those places), in `DATA\RUSSIAN\`.
- Spanish: ñ Ñ ¿ went through code page 1250 (U+0144 ń, U+0143 Ń, U+017C ż); French has a few too (ŕ for à, ů for
  ù, ű for û, č for è, ś for œ, ď for ï). In Spanish, turning them back into the right letters gave boxes: its
  `.tib` has no entry for them (see above). Both left as in the digital edition; rebuilding the `.tib` would need
  its format.
- Italian and German are proper Unicode. All of them verified on screen (menu, campaign intro, first mission).

Movies (`video.c`, from the Fate of the Dragon port): the game's Mfx_VIDEO_* imports are ours (Video for Windows,
Indeo 5 through `Ir50_32.dll` registered for the process, Cinepak from Windows). Now the frame keeps its shape inside
the rect the game gives (640x300 centred in 640x360) instead of being stretched.

Audio: the Mfx.dll mixer calls (value 100 = silence in the main menu and at a mission start, 65520 elsewhere) are
ignored as in Fate of the Dragon. `SysInfo.cfg` comes with the music at 20 of 20 (offset 0x14), nothing to change.

Frame pacing: 60 fps cap from the shared `surface.c` (log: 120 screen updates per 2 s in menus and missions).

Test mode (`DT_TEST_INPUT=1`): besides the posted mouse, the game window never takes the focus or the front
(ShowWindow → SW_SHOWNOACTIVATE, SetForegroundWindow/BringWindowToTop ignored, SWP_NOACTIVATE), so tests can run
while the user plays something else. `tools/run_test.ps1` starts the game with CreateProcess (not ShellExecute).

## Resolution

Same engine as Fate of the Dragon: FUN_00489xxx modes 640x480 (movies), 800x600 (menus), 1024x768 (battles), 16 bit;
FUN_00488d60 resizes the window to exactly those. The interface is laid out by hand for these sizes. The picture is
scaled to the monitor (4:3, sharp filter).

## Testing

`tools/run_test.ps1` (posted input, screenshots, registry/VirtualStore check). Path to the first mission (800x600
coordinates; with `-Mode 1024x768` multiply by 1.28): Esc ×3 (movies; Chinese: 2 movies), `click 400,358`
(Singleplayer), `click 400,358` (New Campaign), `click 400,358` (Easy), `click 742,574` (Start, faction screen; the
faction shown varies), `click 742,574` (briefing) → mission at 1024x768 with voices `s0101.mp3`... and music
`bkgall.mp3`. Chinese menus: Singleplayer goes straight to the difficulty.
`tools/stacks.py` prints the threads' EIP and game return addresses of a running game (hangs).

Not tested yet: saving/loading inside a mission, options screen, multiplayer, Alt+Enter on the real monitor.
