# ATV Offroad Fury — Native PC Recompilation

A native Windows x64 recompilation of **ATV Offroad Fury (USA, v3.01)** for the PlayStation 2, built from the disc image in `disc/`.
The game's Emotion Engine code is translated to C++ ahead of time and compiled into a normal Windows program. No PS2 emulator or BIOS is used.

![ATV Offroad Fury MAXXIS Nationals race](screenshots/13-national-race-riding.jpg)

## What a fresh clone does not include

A fresh clone contains the source, scripts, launchers, licenses, screenshots, and verification logs. It does not contain:

- `disc\`: the game disc image and extracted files. Put your own USA v3.01 image at `disc\ATV Offroad Fury (USA) (v3.01).iso`.
- `ATV-Offroad-Fury-PC\ps2run.exe` and the three runtime DLLs. Build them with `bash scripts/rebuild.sh`.
- `ATV-Offroad-Fury-PC\game\`: settings, RetroAchievements login, memory card, saves, save states, and logs. The game creates these on first run.
- Build outputs and downloaded files under `upstream\ps2-native-recomp\`: `build\`, `generated\`, `games\`, the binary dependencies in `third_party\`, and `tools\portable\`. The build scripts create or download these.

`ps2run.exe` and the translated game code contain data from the disc, so they stay local.

## Play

Double-click one of these in this folder:

| Launcher | What it does |
| --- | --- |
| **`Play ATV Offroad Fury (4x).bat`** | **Recommended.** 4x internal resolution (2556 x 1792), 4:3, in a window. |
| `Play ATV Offroad Fury.bat` | Original PS2 resolution (639 x 448), 4:3, in a window. |

The same launchers are also in `ATV-Offroad-Fury-PC\`. Keep the `disc` folder beside `ATV-Offroad-Fury-PC`: the game reads
`disc\ATV Offroad Fury (USA) (v3.01).iso` directly. Nothing else needs to be installed. The launcher also adds the project's
portable `clang++` folder to `PATH` as a fallback, because the runtime needs a C++ compiler only if the game reaches code
that was not translated at build time.

### Controls

A game controller works through SDL2. The keyboard defaults are:

| PS2 control | Keyboard / mouse |
| --- | --- |
| D-pad | Arrow keys |
| Left stick (steer) | `W` `A` `S` `D` |
| Right stick | `I` `J` `K` `L` |
| Cross (accelerate / select) | `Space` or `Enter` |
| Circle | `E` or middle mouse button |
| Square (brake) | Left mouse button |
| Triangle (reverse) | Right mouse button |
| L1 / R1 | `Left Shift` / `F` |
| L2 / R2 | `Q` / `R` |
| L3 / R3 | `X` / `C` |
| Start / Select | `Esc` / `Tab` or `Backspace` |

- `F1` opens the quick menu: change keys, window size, game resolution, picture style, widescreen, stretch to window, quick save
  and load, and RetroAchievements.
- Window size and game resolution are separate. For example, choose a 1440 x 900 window with 1280 x 720 game resolution.
  The window size row has common laptop and desktop sizes (1024 x 768 up to 3840 x 2160, including 1280 x 720, 1366 x 768,
  1440 x 900, 1600 x 900, 1920 x 1080, 2560 x 1440 and ultrawide sizes). The game resolution row has 1x, 2x, 3x and 4x
  (640 x 480, 1280 x 720, 1920 x 1080, 2560 x 1440). Both apply at once and are saved to `game\keys.ini`. The window can
  still be resized by dragging its border.
- **Stretch to window** is on by default. The game fills the whole window at any size or shape, so dragging the border leaves
  no black bars. Turn it off in the quick menu (or set `stretch = off` in `keys.ini`) to keep the 4:3 or 16:9 picture shape in
  the middle of the window, with black bars when the window has another shape.
- `F2` changes the picture style, `F5` quick save, `F8` quick load, `F9` problem report, `F11` full screen.
- Settings are saved in `ATV-Offroad-Fury-PC\game\keys.ini`.
- The memory card is the file `ATV-Offroad-Fury-PC\game\atv1.ps2`. Quick saves, logs and settings also stay in `game\`.

#### Controller button glyphs

The on-screen button prompts follow the controller in port 1. Until a controller button is pressed, the game shows its original
PlayStation shapes. The first button press switches the prompts for the detected controller:

| Controller | Button glyphs |
| --- | --- |
| Xbox 360, Xbox One / Series, Amazon Luna, Google Stadia, NVIDIA Shield, generic ABXY pads | Colored Xbox `A` `B` `X` `Y` buttons |
| PlayStation 3 / 4 / 5 | Original PlayStation shapes (Cross, Circle, Square, Triangle) |
| Nintendo Switch Pro Controller, Joy-Con and pairs | Dark Switch buttons with `B` `A` `Y` `X` at the same physical positions |

Unplugging the port 1 controller returns the prompts to the PlayStation shapes. The glyphs also cover the pressed/highlighted
button state. `PS2_PAD_GLYPHS=xbox|nintendo|playstation|off` fixes or disables the glyph choice and skips automatic detection
(useful for testing). Controllers with an unknown SDL type are matched by name; anything else uses the Xbox alphabet.
The separate pre-rendered loading/help card (`LD_CNTRL.TGA`, the DualShock diagram shown while a track loads) is one bitmap
and is not changed by the glyph override. The dimmed Cross icon in the options controller setup (`XDIM.TGA`) is also unchanged.

#### RetroAchievements (optional)

[RetroAchievements](https://retroachievements.org) support is built in with the official `rcheevos` library. It stays idle until
an account is added. Open the quick menu (`F1`), choose **RetroAchievements**, then **User name** and **Password**, and type
them on the keyboard. Enter saves the text and starts sign-in; Esc cancels. The values go into
`ATV-Offroad-Fury-PC\game\keys.ini`. You can also edit that file and refocus the window:

```ini
ra_enabled = on
ra_username = YourName
ra_password = YourPassword
```

A web API token works instead of the password: set `ra_token` and leave `ra_password` empty. Other lines:
`ra_hardcore = on` (hardcore mode, off by default; leaderboards need it), `ra_notifications = off` (hide achievement
toasts, on by default), and `ra_hash` (32 hexadecimal characters, only needed when the disc is not recognized or for a single-file pack). The Password
row hides the typed text. Passwords and tokens are sent only to RetroAchievements and are never written to logs. Keep
`keys.ini` private because it holds them in text.

What it does while you play:

- Identifies the disc image (`ATV Offroad Fury (USA)` hashes to `c1e53c4cbf9f3970b121d5cc180709b3`) and loads its achievements,
  leaderboards and rich presence. If the server has no set for the game, the status says "No achievements for this game".
- Shows a notification at the top right when an achievement unlocks (points and hardcore/softcore shown), when the game or a
  subset is completed, for leaderboard results, and for connection or sign-in problems.
- Shows challenge and progress indicators and leaderboard trackers at the top left while they are active.
- Keeps the achievement list up to date. `F1` -> RetroAchievements shows your account and points, status, game, progress,
  rich presence, the on/off switches, User name and Password rows (type on the keyboard; Enter saves to `keys.ini`),
  Sign in again, and an Achievements page with every achievement and its description, progress and points. `ra_hardcore`
  turned on during a game is used when the game starts again; turning it off is live.
- Sends unlocks and leaderboard entries to the server. If the network drops, `rcheevos` keeps them and sends them when the
  connection returns. `PS2_RA_LOG=1` (or `PS2_RA_LOG=verbose`) writes RetroAchievements diagnostics to the log.

Leaderboards need hardcore mode: set `ra_hardcore = on`. Softcore (the default) still unlocks achievements and shows
notifications, progress and challenge trackers, and rich presence. Turning hardcore on during a run waits for the next game
start, so progress reached in softcore is not counted as hardcore. Online RetroAchievements needs the Windows build (WinHTTP).

## What was verified

All test runs below ended with exit code 0 and reported **no missed/untranslated code**.

| Check | Result |
| --- | --- |
| Recompilation (`port.sh`) | 123 code units translated to C++, 103 VU1 programs compiled in, 1 discovery round (3,600 frames) with 0 new entry points. |
| Standalone 4x run | 3,900 frames from power-on to Training gameplay at 2556 x 1792; runs without the build tree. |
| Windowed 4x launcher | Actual `.bat` launcher used. Window title observed: `ATV Offroad Fury ... 59.4 fps CPU 14% GPU 4% RAM 512 MB audio 141 ms`. D3D12 on the NVIDIA RTX 5060 Laptop GPU. Audio: 13.78 s delivered in 14.15 s, queue ran dry 0 times, 0 samples dropped. |
| Training control test | 6,300 frames. Cross accelerated, left stick steered, the rider jumped and left the track; HUD, tachometer and checkpoint display updated. A follow-up run showed the "GO BACK!" wrong-way prompt. |
| National event test | 6,300 frames. Main Menu -> MAXXIS Nationals -> Track Selection (Presidio Park) -> Rider & ATV -> loading screen -> race with 5 riders, lap counter, position (5th) and timer. AI riders moved; throttle and steering worked. |
| Discovery run | Power-on logos, safety alert, title, main menu, Training Track loading and rider control; 0 new code entry points found. |
| Controller glyph test | Every SDL controller type, name fallbacks, the glyph switch only on the first button press and the return to PlayStation shapes on unplug (`ps2padglyphtest`). 4x runs with `PS2_PAD_GLYPHS=xbox` and `PS2_PAD_GLYPHS=nintendo` drew the Xbox and Switch prompts on the Main Menu, Track Selection, Rider & ATV and Waypoint Editor footers (A/B/X/Y and B/A/Y/X at the matching positions, including Square). |
| Window size and game resolution menu | `ps2videopresettest` checks the common window size list, the separate game resolution list (1x to 4x), stepping and wrapping, and the quick menu rows. `ps2keymapwidescreentest` checks the `window` line in `keys.ini`. A headless windowed run started at 1440 x 900 and 1x, switched the menu live to 1536 x 864 and 2x (1280 x 720), and wrote both lines to `keys.ini`. |
| Stretch to window | `ps2videopresettest` checks the picture fills the whole window for 16:9 and 4:3 at any window shape with stretch on (no black border), and stays 4:3 or 16:9 centered with stretch off. `ps2keymapwidescreentest` checks the `stretch` line. A scripted package run switched Stretch off and back on and wrote `stretch = on` to `keys.ini`. |
| RetroAchievements | `ps2retroachievementstest` (77 checks, fake server, no network) covers the real disc hash (`c1e53c4cbf9f3970b121d5cc180709b3`), password and token sign-in, game load, unlock and game-start notifications, progress/challenge/leaderboard HUD lines, leaderboard scoreboard toast, rich presence, achievement list data, hardcore off live and on at next start, retry, delayed replies (stale replies after a retry or turn-off are dropped), notifications off, stale error cleanup, and sign-in/no-game errors. `ps2keymapwidescreentest` and `ps2videopresettest` cover the `ra_*` lines and the quick menu pages and overlays. A headless windowed run with the default file logged "Account not set in keys.ini" and exited 0; a scripted virtual controller run of the package opened the RetroAchievements page, changed Hardcore and Notifications, entered and cancelled the User name and Password rows (the log showed no values, and they left `keys.ini` unchanged), and wrote both switches to `keys.ini`. |

### Not yet tested

- A live RetroAchievements account and the real RetroAchievements server (sign-in, game recognition on the server, unlocks,
  leaderboards and rich presence were tested only against a fake server; the disc hash itself was checked against the real ISO).
- Typing the RetroAchievements user name and password on a physical keyboard in a real window (the rows, edit mode and cancel
  path ran with scripted controller input, and the `keys.ini` rewrite was tested; the headless test cannot inject SDL text input).
- A physical Xbox, PlayStation, Switch, Luna, Stadia and Shield controllers (glyph selection was tested with SDL's virtual controllers
  and the controller-type/name table; a physical pad was not connected during this test).
- Finishing a full event, championship or Pro-Career.
- Saving and loading through the game's memory card menus (the card file is created and read by the runtime).
- Split-screen/multiplayer.
- Every track, ATV, rider and menu.
- Long sessions. The recompiler is early-stage software: if the game reaches code that was not translated at build time, the
  runtime tries to translate it during play; the first visit can pause for a few seconds. None of the runs above needed this.

The Widescreen row stretches the 4:3 picture to 16:9; no 16:9 game patch was added. With Stretch to window on (the default),
the picture fills any window shape. Only the USA v3.01 disc (`SCUS_971.04`) was used and tested.

## How it was built

- **Game program:** `SCUS_971.04` from the USA v3.01 disc (3,009,532 bytes, SHA-256
  `9c8eaf9fb17f69a5ad02f5b35ae8880caad3b9659ab384e6cb70437c8877ed80`). It has a full symbol table: 11,278 entries and
  3,846 function symbols.
- **Recompiler and runtime:** [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) at commit
  `041bc897304148e6a39578b00655781008d6cdef` (2026-12-17), MIT license. It builds on
  [ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp).
- **Method:** Emotion Engine (R5900) machine code is translated ahead of time into C++ in 123 units and compiled to
  `ps2run.exe`. 103 VU1 vector programs are compiled in as native code. The runtime reproduces the rest of the PS2: GS
  graphics through WebGPU (Direct3D 12 / Vulkan), SPU2 audio, IOP, disc, memory card and controllers.
- **Build command:**
  ```bash
  cd upstream/ps2-native-recomp
  bash scripts/port.sh atv1 "../../disc/ATV Offroad Fury (USA) (v3.01).iso" --native-only
  ```
- **Disc image:** `disc/ATV Offroad Fury (USA) (v3.01).iso`, 882,343,936 bytes, SHA-256
  `1623b2632264cf65af99b23e24c7fe1906b74c81e7a76bf3cd7af803426ef733`. Unpacked from the ZIP supplied by the user.
- **Third-party pieces:** wgpu-native v29.0.1.1 (MIT/Apache-2.0), SDL2 2.32.10 (zlib), Microsoft DirectX Shader Compiler
  v1.9.2609 (`dxcompiler.dll`, `dxil.dll`), rcheevos 12.5.0 (MIT, RetroAchievements achievements library, in
  `upstream\ps2-native-recomp\third_party\rcheevos\`).
- **Portable build tools in the project:** `upstream\ps2-native-recomp\tools\portable\` contains a complete toolchain
  downloaded by the recompiler's `scripts\portable.ps1`: llvm-mingw 20260908 (clang 23.1.1, UCRT x64), CMake 4.4.4, Ninja
  1.13.2, Python 3.13.16, MinGit 2.56.0.2 and BusyBox FRP-6075 (about 1 GB). It can rebuild the game on a PC with no build
  tools installed. Run `upstream\ps2-native-recomp\tools\portable\shell.cmd` to open a shell that uses only these tools.
- **Other tools:** the initial build on this PC used its already-installed LLVM-mingw clang 23.1.7, CMake 4.5.1, Ninja
  1.13.2, Python 3.13 and Git. The recompiler's setup downloaded its runtime dependencies (wgpu-native, SDL2, DXC) into
  `upstream/ps2-native-recomp/third_party/`. Pillow was used once during testing to convert PPM captures and was then
  removed. No software was installed system-wide.

## Folder layout

| Path | Contents |
| --- | --- |
| `Play ATV Offroad Fury (4x).bat`, `Play ATV Offroad Fury.bat` | Top-level launchers. |
| `ATV-Offroad-Fury-PC\` | Standalone playable program: `ps2run.exe`, SDL2, DXC DLLs, launchers, licenses, and the `game\` data/save folder. |
| `disc\` | Extracted ISO, plus `extracted\SCUS_971.04` and `SYSTEM.CNF`. |
| `upstream\ps2-native-recomp\` | Recompiler/runtime source, generated C++ (`generated\atv1`), build (`build\native-atv1`), recorded VU programs, downloaded dependencies, and the portable toolchain in `tools\portable\`. |
| `scripts\` | `rebuild.sh` (recompile and refresh the package) and `verify.sh` (headless 4x smoke test). |
| `screenshots\` | Captures from the verification runs. |
| `verification\` | Build, toolchain and run logs, including the 4x window test and observed window title. |

## Rebuild and verify

From this folder in Git Bash:

```bash
bash scripts/rebuild.sh
bash scripts/verify.sh
```

- `rebuild.sh` runs `upstream/ps2-native-recomp/scripts/port.sh` and copies the new `ps2run.exe` and its three DLLs into
  `ATV-Offroad-Fury-PC\`. Running it again is incremental.
- `verify.sh` runs the packaged program headless at 4x from power-on into Training gameplay for 3,900 frames with scripted
  input. It checks exit code 0, a 2556 x 1792 capture, and no missed code, then removes its temporary files. It takes about
  one minute.
- If this PC has no build tools, open `upstream\ps2-native-recomp\tools\portable\shell.cmd` and run the same two scripts
  from that window. The manual rebuild command is:
  ```bash
  cd upstream/ps2-native-recomp
  bash scripts/port.sh atv1 "../../disc/ATV Offroad Fury (USA) (v3.01).iso" --native-only
  ```

The generated code and `ps2run.exe` contain translated game code: keep them on this PC and do not share them. The tool source
in `upstream/ps2-native-recomp` contains no game data.

## Credits and licenses

- ps2-native-recomp and the runtime: MIT (`ATV-Offroad-Fury-PC\licenses\ps2-native-recomp-MIT.txt`).
- Play! (BSD-2-Clause): the VLC tables in the IPU MPEG decoder (`ATV-Offroad-Fury-PC\licenses\Play-IPU-NOTICE.txt`).
- rcheevos: MIT (`ATV-Offroad-Fury-PC\licenses\rcheevos-MIT.txt`). RetroAchievements is a service of RetroAchievements.org.
- wgpu-native: MIT / Apache-2.0. SDL2: zlib. DXC: LLVM/UIUC and Microsoft terms. License texts are in
  `ATV-Offroad-Fury-PC\licenses\`.
- ATV Offroad Fury is a trademark of its owners. This project is not affiliated with or endorsed by them. Use it only with a
  disc image you own.
