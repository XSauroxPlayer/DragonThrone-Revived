# Dragon Throne Revived

*[Leggi in italiano](README.it.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

![The first Wu mission](docs/screenshot.png)

**Dragon Throne: Battle of Red Cliffs** (Object Software, published by Strategy First in 2002), the real-time
strategy sequel to Fate of the Dragon, running on Windows 10 and 11 in English, Italian or Traditional Chinese. On today's
Windows the game stops at its DirectX and CD checks, Windows itself asks administrator rights for it, its DirectDraw
640x480 to 1024x768 16-bit screens are no longer offered and its Indeo 5 movies have no codec. This project gives it
its own `ddraw.dll`, which fixes all of this without installing anything.

The game's files are unchanged. The fix is a DLL next to them, a small launcher and a settings file.

## Play

1. Download `DragonThrone-Revived.zip` from the [Releases](../../releases) page and unzip it.
2. Run `Dragon Throne\DragonThrone.exe` and choose **English**, **Italiano** or **繁體中文** (Traditional Chinese).

You don't need to install anything, mount an image or have the CD. Tick "Don't ask again" to skip the choice;
`DragonThrone.exe --ask` brings it back.

The game runs in a borderless full-screen window. Its picture (800x600 in the menus, 1024x768 in battle, the
largest the game has) is scaled to your monitor with the original 4:3 shape and sharp pixels. Alt+Enter switches
to a window and back. Keep the folder somewhere you can write to (not Program Files): settings, campaign progress
(`Default.sty`), saves and what the game kept in the registry stay in the folder.

## What it fixes

- **The screen.** The new `ddraw.dll` implements the DirectDraw the game uses (IDirectDraw 1, 2 and 4, 16-bit
  surfaces) in software. It draws the picture with Direct3D 11 (GDI as a fallback), scaled with a sharp-bilinear
  filter, and maps the mouse back to the game's screen.
- **Administrator rights.** Windows' own compatibility database knows `AdSanguo.exe` and gives it a Windows XP
  layer that asks for elevation, fakes the Windows and DirectX versions and virtualizes the registry. The exe is
  shipped unchanged as `DragonThroneGame.exe`, so none of that applies: the game runs as a normal program.
- **DirectX and CD checks.** The game wanted exactly DirectX 8.0 and looked for the disc in every drive. Both are
  skipped in memory, for the known build of `AdSanguo.exe` only, after checking the original bytes.
- **A black window at start.** The game only ran while its window was the active one: started behind another
  window, it waited for ever. It now always runs, also after switching to other windows.
- **The movies.** They are Indeo 5 and Cinepak AVIs, played by the game through DirectShow into its DirectDraw
  screen, which no longer works. The DLL plays them itself (Video for Windows with the Indeo 5 codec `Ir50_32.dll`,
  registered for the game alone), with sound and their original shape, and Esc skips them as before.
- **Speed.** The game draws as fast as it can: frames are limited to 60 a second (`fps` in the settings).
- **Silent menus.** The game's audio library sets the CD-audio volume through the old Windows mixer, down to
  nothing in the main menu and at the start of a mission. On Windows 10/11 that is the volume of the whole game in
  the volume mixer. Those mixer calls are now ignored.
- **Registry.** The game read its install path and language from `HKLM`. The DLL answers those reads itself, and
  what the game writes goes to `[registry]` in `DragonThrone.ini`. Nothing is written to the Windows registry.
- **Languages.** The disc has English and Traditional Chinese text (the voices and movies are the same). The
  Italian text of the game's Italian edition comes from its current digital edition, which uses the same files. All
  three are in the folder and the launcher picks one.

## Settings

`DragonThrone.ini`, next to the game:

| Section | Key | Values (default first) | Effect |
| --- | --- | --- | --- |
| `[game]` | `language` | `en`, `it`, `zh` | the language (the launcher writes it) |
| `[launcher]` | `ask` | `1`, `0` | the launcher asks the language at every start |
| `[display]` | `mode` | `fullscreen`, `window` | fullscreen is a borderless window covering the monitor |
| `[display]` | `filter` | `sharp`, `smooth`, `nearest` | scaling: crisp even pixels, bilinear, or plain pixel repetition |
| `[display]` | `integer_scale` | `0`, `1` | scale by whole numbers only (black borders) |
| `[display]` | `renderer` | `gpu`, `gdi` | Direct3D 11, or GDI if the graphics card gives trouble |
| `[display]` | `fps` | `60`, any number, `0` | frames a second at most (0: no limit) |
| `[mouse]` | `capture` | `1`, `0` | in full screen, keep the cursor inside the picture while the game is in front |
| `[debug]` | `log` | `1`, `0`, `2`, `3` | `ddraw_log.txt`: 0 none, 1 setup and problems, 2 everything, 3 also files opened |

## Building

Needs Python 3, 7-Zip and Visual Studio 2022 with C++. The game is not in this
repository:

- `Dragon Throne PC.iso`: the US disc (2002). `tools\build.py` unpacks it with 7-Zip and its InstallShield 6
  cabinets with `tools\is6cab.py`. See `NOTES.md` for what comes from where.
- `deps\Ir50_32.dll`: the Indeo 5.04 video codec, which many games of the time carried on their discs. The release
  zip includes it, so the game plays with nothing else installed; the build stops if it is missing.
- `deps\italian\Italian.tib`, `Italian.txd`, `Italian.txs`: the Italian text, from the `DATA` folder of an
  installed digital copy of the game (Epic Games Store). The build stops if they are missing.

```
powershell -ExecutionPolicy Bypass -File tools/make_dist.ps1
```

It runs `build.bat` (the DLL and the launcher), then `tools\build.py` (the game folder, as the installer's
"Maximum" setup leaves it), and writes `dist\Dragon Throne\` and `dist\DragonThrone-Revived.zip`.
`python tools/build.py` alone makes the test folder `game\`. Settings, progress and logs already there are kept.

| Path | Contents |
| --- | --- |
| `wrapper\src\` | the `ddraw.dll` sources (C): `ddraw.c` DirectDraw; `surface.c` surfaces and frame pacing; `present.c` the window, Direct3D 11 / GDI presentation, mouse; `game.c` patches, registry, languages, Indeo 5; `video.c` the movie player |
| `launcher\` | `DragonThrone.exe`, the language choice |
| `wrapper\DragonThrone.ini` | the default settings |
| `tools\` | `build.py`, `is6cab.py` (InstallShield 6 cabinets), `make_dist.ps1`, `run_test.ps1` (automated test runs), `stacks.py` (where a running game is), `sdb.py` (Windows' compatibility database), `audio_meter.ps1` (how loud the game plays), `fn.py`, `flow.py`, `calls.py`, `disasm.py`, `xref.py` (reading the decompiled code), `ghidra\` export script |
| `NOTES.md` | how the game and the port work, and the findings behind each fix |

## Testing

`tools\run_test.ps1` starts the game in a window, presses keys and clicks at given seconds (clicks in the game's
coordinates; `-Mode` gives its screen size), saves screenshots, closes it, checks that nothing was written to the
registry or outside the folder, and prints the log:

```
pwsh -File tools/run_test.ps1 -Seconds 45 -Shots 3 -Language en -Events "4:Escape;6:Escape;8:Escape;13:click 400,358"
```

It refuses to start while `DragonThroneGame.exe` is running. Posted clicks drive the game's cursor and buttons
(`DT_TEST_INPUT=1`), so the real mouse and keyboard are never touched, and the test window never takes the focus.
Environment variables read by `ddraw.dll`:

| Variable | Effect |
| --- | --- |
| `DT_LANGUAGE=en\|it\|zh` | language, overrides `[game] language` |
| `DT_MODE=window\|fullscreen` | overrides `[display] mode` |
| `DT_CAPTURE=0\|1` | overrides `[mouse] capture` |
| `DT_LOG_LEVEL=n` | log level, overrides `[debug] log`; 2 adds screen update statistics every 2 s |
| `DT_LOG=path` | log file instead of `ddraw_log.txt` |
| `DT_SHOTS=n` | save the shown frame every n seconds in `shots\` (32-bit BMP) |
| `DT_TEST_INPUT=1` | the game's mouse follows posted messages only, and its window is never activated (test runs) |

## License

The code in this repository is under the [MIT License](LICENSE). Dragon Throne and its data belong to their rights
holders.

## Support

This project is free. If it is useful to you, you can [buy me a coffee on Ko-fi](https://ko-fi.com/xsauroxplayer).
