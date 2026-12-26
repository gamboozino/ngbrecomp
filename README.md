![Ninja Gaiden Black Recompiled](docs/images/banner.png)

# Ninja Gaiden Black Recompiled

**A PC port of Ninja Gaiden Black by static recompilation.**

A native Linux and Windows version of *Ninja Gaiden Black* (Xbox, 2005), with an Android
one, made by statically
recompiling the game's own code to run directly on a PC — not an emulator. It draws with its own
Vulkan renderer, which takes over the game's Direct3D calls instead of emulating the Xbox GPU. It
plays at a steady 60 fps on modest hardware (including the Steam Deck) and adds PC options: higher
resolutions, widescreen and ultrawide, keyboard and mouse, rebindable controls and more.

**You need your own copy of the game.** This project contains none of the game's data (graphics,
sound, movies, text): on first start it asks for your disc image and installs the game from it. It is made for the **retail USA
release** (NTSC-U, title ID `5443000D`) and checks for it.

## Screenshots

<table>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/e9fb1579-2320-4ff9-8fc0-0ea2a724316b" alt="Ultrawide 21:9: Ryu in front of Han's Bar"></td>
  </tr>
  <tr>
    <td align="center"><sub>21:9 at 6x render resolution</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/6dc8bc0d-c5c7-418d-9432-184055bbe3e1" alt="Chapter 1"></td>
    <td><img src="https://github.com/user-attachments/assets/c4944721-b04b-4061-a42f-dbff16fbd29b" alt="A fight, the HUD hidden"></td>
  </tr>
  <tr>
    <td align="center"><sub>16:9 at 6x render resolution</sub></td>
    <td align="center"><sub>HUD hidden</sub></td>
  </tr>
</table>

## Features

- Native Linux (AppImage) and Windows (x64) builds; Steam Deck friendly
- Android (arm64), with touch controls
- Render resolution up to 10x, anisotropic filtering, MSAA, sharper shadows
- 16:9, 16:10, 21:9 and 32:9 as well as 4:3: the 3D fills the screen, the HUD goes to the screen's
  corners, optional HUD-free view, menus keep the game's own 16:9
- Keyboard and mouse with key prompts in the game, Xbox, Playstation and Nintendo button prompts,
  rebindable controls for keyboard, mouse and controller (Ninpo and Wind Run on any two buttons),
  mouse support in the menus
- Mods: replacement game files in a `mods` folder, without touching the installed game; texture packs (PNG
  or DDS files, DXT1/3/5 or BC7, in a `textures` folder; `NV2A_TEX_DUMP=<folder>` writes the game's textures to start from)
- Saves that share a slot number (copied in by hand) no longer hide each other: the older ones are moved to a
  `saves-not-shown` folder next to the saves, after a backup; nothing is deleted
- Skippable intros, movies and cutscenes (an option), unlock-all options for difficulties and costumes, optional cheats
- The arcade Ninja Gaiden on the Han's Bar cabinet and the main menu, recompiled as well
- Sound mixed on the PC: positional 3D sound, the console's room reverb, and 5.1 surround on a 5.1 or
  7.1 output
- Smooth frame pacing and low input latency; shaders prepared in the background
- Frame Rate (experimental): a hybrid of 120 FPS or the display's own rate (Variable: 144, 165 Hz... up to 240) with the
  game logic at 60, adding little or no delay
- Frame Interpolation (experimental): higher frame rates without predicting movement, but with more delay
  ([which to choose](#frame-rate-experimental))
- Keep 60 FPS (Display, off by default): the scenes the game itself drops to 30 FPS shown at 60, at the same speed

## Getting started

On every system, the first start after installing takes longer to load (the shaders are prepared then and
kept); later starts are quicker.

### Linux and Steam Deck

1. Download `NinjaGaidenBlack-x86_64.AppImage` from the releases page and make it executable
   (`chmod +x`, or Properties → Allow executing).
2. Run it. On the first start a window asks for your copy of the game: a disc image (`.iso`, a full
   Redump dump, or the `.7z`/`.zip` it came in) or a folder of extracted files with `default.xbe`.
   The game is installed once (about 6 GB).
3. On a Steam Deck, add the AppImage to Steam (Add a Non-Steam Game) to play it in Game Mode, and
   choose 16:10 in the settings.

   If it closes as soon as you press Play in Game Mode, that's a bug in the current stable Steam
   client with non-Steam games (fixed in the Steam Beta). Until the next stable release, either
   switch Steam to the Beta, or set the game's Launch Options in Steam to
   `APPIMAGE_EXTRACT_AND_RUN=1 %command%` (#11).

Needs a 64-bit Linux with glibc 2.35 or newer and a GPU with Vulkan 1.3 drivers (or older drivers that
have its dynamic rendering and synchronization2 as extensions).

**Arch Linux and its derivatives (CachyOS, Manjaro...):** a community package in the AUR,
[`ngbrecomp-bin`](https://aur.archlinux.org/packages/ngbrecomp-bin) (by sxdot, #295), installs the AppImage
from the releases here, with a menu entry and the command `ngbrecomp`, and updates it with the rest of the
system: `paru -S ngbrecomp-bin` or `yay -S ngbrecomp-bin`, or with `makepkg`:

```sh
sudo pacman -S --needed base-devel git
git clone https://aur.archlinux.org/ngbrecomp-bin.git
cd ngbrecomp-bin
makepkg -si
```

It is kept by its author, not here, so a new release can take a while to reach it.

### Windows

1. Download `NinjaGaidenBlack-windows-x64.zip` and extract it anywhere.
2. Run `NinjaGaidenBlack.exe` and choose your disc image as above.

Needs Windows 10 or 11 (64-bit) and a GPU with Vulkan 1.3 drivers (or older drivers that have its dynamic
rendering and synchronization2 as extensions).

**Antivirus warnings:** the program isn't code-signed, and a new unsigned program is sometimes
flagged by one antivirus's heuristics (McAfee quarantined it in #88; VirusTotal shows no other
detections). That's a false positive. Each release lists the SHA-256 hash of both downloads in its
notes and in `SHA256SUMS.txt`, so you can check that your download is the one published here: in
PowerShell, `Get-FileHash NinjaGaidenBlack-windows-x64.zip`; on Linux, `sha256sum -c SHA256SUMS.txt`.
If you'd rather not run a prebuilt program, you can build it yourself from your own disc
([Building from source](#building-from-source)).

### Android

Tested on a Pixel 9a (Mali, 60 fps) and a Pixel 4a (Adreno, with the bundled Turnip driver). Phones
differ a lot in their GPU drivers: if something is wrong on yours, please report it (below).

**Install:**

1. Download `NinjaGaidenBlack-android-arm64.apk` from the releases page and open it on the phone.
   Allow installing apps from your browser or file manager when Android asks.
2. Copy your disc image (`.iso`, from the retail USA disc) to the phone or its SD card, anywhere. A `.7z`
   or `.zip` has to be unpacked on a computer first: the phone has no unpacker.
3. Start the game. The first time, it asks you to choose the image with Android's file picker, then
   installs the game into its own folder (about 6 GB, a minute or two; with an SD card in, it asks
   whether to put it on the phone or on the card). It needs no storage permission. You can delete the
   image afterwards.

Plays with the on-screen touch controls (an original Xbox pad), or with any controller the phone supports:
the touch controls hide while one is connected. The pencil button at the left edge opens their editor: drag a
control to move it, pinch with two fingers (or tap − and +) to resize it, the round arrow puts all back
(tap it again to undo that), the tick closes it. The game is not paused meanwhile, so open it from the pause
menu or a quiet spot. Needs Android 10 or newer (13 or newer for full speed:
the game tells the system how long its frames take, which keeps the CPU clocks up), a GPU with Vulkan
1.3, or an older Vulkan with its dynamic rendering and synchronization2 as extensions
(on Adreno, Turnip has them).

On Adreno GPUs (Snapdragon phones) whose own driver lacks what the game needs, it uses Turnip, Mesa's
open driver for Adreno, built into the app; otherwise the phone's own. On an Adreno where both work, RECOMP
SETTINGS → Graphics → GPU Driver chooses (Phone or Turnip, from the next start); the row is not shown where only
one works. If a start with Turnip chosen ends before the game shows anything, the next start uses the phone's
driver and sets GPU Driver back to Phone. To use a driver of your own (a newer
Turnip, or PanVK on a Mali), put its `.so` file in a folder named `drivers` beside `log.txt` and add a line
`NGB_GPU_DRIVER_FILE=<file name>` to `env.txt` there (see "Options" below). `NGB_GPU_DRIVER=turnip`
uses the built-in Turnip on any Adreno (`system` the phone's own); a driver of your own comes first, then
`NGB_GPU_DRIVER`, then GPU Driver. The log says which driver is in use, and why when yours is not:
then the usual choice is made, and removing the line goes back to it.

Not there yet on Android: "Return to Main Menu" from the pause menu (it closes the game instead).

**Reporting a problem:** open an issue and give the phone's model, its chip (Snapdragon, Tensor,
Dimensity, Exynos...), the Android version, what happened, and the log: `log.txt` in
`Android/data/io.github.gamboozino.ngbrecomp/files` on the phone's storage. Some file managers can't
open that folder on recent Android; a computer can, over USB (or `adb pull
/sdcard/Android/data/io.github.gamboozino.ngbrecomp/files/log.txt`).

### macOS (unsupported)

The macOS code is a community contribution (#49) that I can't build or test, so there are no
official macOS packages and macOS bugs may go unfixed. Build the Apple Silicon app using the commands below, extract the resulting zip, and open
`Ninja Gaiden Black.app`. Choose your own disc image or extracted game folder on first start.
Current dependencies require macOS 26. Intel Macs and the xemu renderer are unsupported;
packages are signed ad hoc, without Developer ID signing or notarization.

### Where things are kept

| | Linux | Windows | macOS | Android |
|---|---|---|---|---|
| Installed game, saves | `~/.local/share/NinjaGaidenBlack` | `%LOCALAPPDATA%\NinjaGaidenBlack` | `~/Library/Application Support/NinjaGaidenBlack/saves` | `Android/data/io.github.gamboozino.ngbrecomp/files` |
| Settings (`settings.ini`, `controls.ini`) | `~/.config/NinjaGaidenBlack` | `%APPDATA%\NinjaGaidenBlack` | `~/Library/Application Support/NinjaGaidenBlack/config` | `config` in the folder above |
| Shader cache | `~/.cache/NinjaGaidenBlack` | `%LOCALAPPDATA%\NinjaGaidenBlack\shaders` | `~/Library/Application Support/NinjaGaidenBlack/cache/NinjaGaidenBlack/shaders` | `cache` in the folder above |
| Log | the terminal, or `log.txt` beside the saves when started without one | `log.txt` beside the saves (or the console it was started from) | `log.txt` beside the saves | `log.txt` beside the saves |

**Text language:** the game's text follows the system's language, Japanese on a Japanese system and English
otherwise (the disc has only these two). "Text and Subtitles" in the game's OPTIONS changes it and is kept for the
next start, as `text_language = japanese` or `english` in `settings.ini`.
The voices (English or Japanese) are the game's own choice in OPTIONS, with either text language. The arcade Ninja Gaiden starts its Japanese version when the text is Japanese.

**Options (`env.txt`):** a text file named `env.txt` beside the saves (the first row above), or next to the
program, with one option a line (`NAME=value`), for the options that have no menu, like `NV2A_TEX_DUMP` for
texture packs. Each one can also be set in the environment, which wins (and the one beside the saves wins over the
one next to the program). The log says which files were read.

**Icon:** the program's icon (the README banner's N) is the window's icon, and on Linux it is also written to
`~/.local/share/icons/hicolor` as `ninja-gaiden-black`, so a menu entry naming that icon shows it.

**Portable mode:** with a file named `portable.txt` next to `NinjaGaidenBlack.exe` (or the AppImage or Mac app),
all of these go into a `userdata` folder next to it instead. The first-run setup offers this as a
checkbox. The folder must be writable, so not inside Program Files. Delete `portable.txt` to go back.

**Setup without a window:** `NinjaGaidenBlack --prepare --game=<disc image or folder>` installs the game and exits,
for launchers and scripts: it prints `progress <0-1> <text>` lines, and `wrong-input game <reason>` for a copy that
is not the right one. A folder of extracted files is copied, not used where it is. `--game=<path>` without
`--prepare` starts the game from that path, as the path alone does.

**RecompLauncher:** started by it, the game keeps everything in the one folder the launcher gives it
(`RECOMPLAUNCHER_DATA`): the installed game, saves, settings and `mods` in `userdata`, the shader cache in `cache`,
the logs in `logs`, and the F7 and F9 recordings (`ngb-trace-<n>`, `ngb-frames`) beside them. This wins over
portable mode, and no icon files are written. On the first start there,
saves, settings, mods and texture packs from before are brought over by themselves: from the `userdata` folder beside
the program with `portable.txt` there, else from the folders in the table above. The old saves and settings stay where
they were.

### Mods

Files placed in a `mods` folder beside the saves (the first row above; `userdata/mods` in portable
mode) are read instead of the game's own: textures, models, sounds, movies, anything the game loads
from its files. Use the same path the file has in the game's folder, for example
`mods/movie/cre.sfd` for `movie/cre.sfd`. A mod replaces a whole file (no patches or scripts), the
installed game is never changed, and deleting the file goes back to the original. The log lists
each file taken from `mods` (`[MODS]`).

## Settings

Everything is in the game's own menus: **RECOMP SETTINGS** on the main menu, and the **Settings** tab
of the pause menu. Changes apply at once and are saved.

<table>
  <tr>
    <td><img src="https://github.com/user-attachments/assets/69f8a3fa-1aa2-42b0-b35a-c7531ff931d7" alt="RECOMP SETTINGS: Graphics"></td>
    <td><img src="https://github.com/user-attachments/assets/dc1825e8-dbb7-4d00-a62b-990af3bfac53" alt="RECOMP SETTINGS: Gameplay"></td>
  </tr>
</table>

- **Graphics**: render resolution (1x–10x), texture filtering (the console's, or 2x–16x
  anisotropic), anti-aliasing (MSAA), shadow resolution, Bloom (On, steady and even at any render
  resolution; Off), Lower Detail Under Load, Multithreaded Renderer (drawing on a
  thread of its own, for slower CPUs; on by default on Android, off unless chosen on a PC), Frame
  Interpolation (experimental: pictures made between the game's 60 frames a second, for displays of 120 Hz
  and up; Full Rate, Half Rate or 2x), Menu Resolution (High: the plates of the pause
  menu's Settings and Exit pages drawn sharper, or the texture pack's when it has them), Button Resolution (as on Controls); on Android, GPU Driver (Phone or Turnip) on an Adreno where both work
- **Display**: aspect ratio (4:3, 16:9, 16:10, 21:9 which also fits phones from 18:9, 32:9), window size,
  windowed / fullscreen / borderless, V-Sync (Off, Mailbox, FIFO, Adaptive), Frame Rate and VFR FPS Limit
  ([below](#frame-rate-experimental)), frame-rate counter (with extra pictures on, the game's own rate after it:
  "165 FPS (60)"), the HUD on or off, HUD Style (Normal, or Compact: smaller and closer to the corners), HUD Aspect (Stretched like the
  game's widescreen mode, or Corrected: the HUD in the shape it was drawn, where Stretched puts it), skip the
  warnings and intro movies
- **Sound**: Positional Audio (3D sounds placed left and right: Console, the default, through the sound
  chip's filters and its speaker crosstalk, as on the Xbox; Mixed, half the filters and half panned by direction,
  brighter; Clear, by level only; Off, centred), Audio Output (Auto, Stereo
  or 5.1; Auto is 5.1 on a 5.1 or 7.1 output; a change needs a restart of the game)
- **Gameplay** (each off unless chosen): the Quick Menu, an NG2-style d-pad menu for weapons, Ninpo
  and items, and whether the game pauses while it is open; **Intercept** (Black or Hurricane), the Hurricane
  Pack's guard counter Black left out: tap guard as an attack lands to turn it aside; **Essence-Only
  Charging**, Ultimate Techniques charged only by absorbing essence, not by holding attack (#120); **Skip Any
  Cutscene**, Start skipping movies and in-game cutscenes not yet watched (#139); **Responsive Menus**, Start
  taken at once at the title, in a cutscene's opening wait and in the pause menu after equipping, where the game
  ignores it for a while (#116); **Bow Crosshair**, a dot where the arrow will land while aiming a bow in first
  person, the game's own glow from an arrow's head (#228); **Shuriken Icon**, the HUD's projectile box for the
  Shuriken and the Windmill Shuriken too, their pictures without a count (#276); **Skip Death Screen**, after a death the Game Over's
  waits cut and "Continue?" answered Yes at once and the lore text after it gone on by itself, as NG2's option (#283); **Auto Chapter Screen**, the
  chapter card and the lore text after a load going on by themselves, without a button (#205). The Talisman of Rebirth is equipped or unequipped on the
  pause menu's Item page (unequipped, Ryu dies and keeps his talismans)
- **Cheats** (for the session only; locked until "Do you want to use cheats?" is answered Yes in RECOMP SETTINGS,
  and only then in the pause menu): infinite health, ninpo, essence, items, projectiles; golden scarabs; one
  hit kill (any hit that hurts an enemy or a boss kills it); auto guard (Ryu blocks every hit he could block, as
  if Block were pressed as it lands, on the ground and in a plain jump; what the game makes unblockable still lands,
  #142); instant charge (Ultimate Techniques charge at once, to the strongest the weapon has, #52).
  Its **Unlocks** page: all difficulties from the start, all costumes, and the main menu's Missions (with every
  mission), Arcade Ninja Gaiden and Movie Theater without earning them (saved); All Weapons (every melee and
  projectile weapon at Level 1 or at its highest level, the Plasma Saber in any costume), All Armlets (the armlets and bands) and All Scrolls (the Izuna Drop,
  Counter Attack and Guillotine Throw technique scrolls; the story's own can still be picked up while it is on),
  for the session: turned off, each takes back what it gave and puts back your own pickups; a save made while one
  is on keeps what it gave
- **Controls**: rebind every action (two keys or mouse buttons and a controller button each; Ninpo
  and Wind Run can take two controller buttons pressed together); camera inversion; start in third
  person; D-Pad Camera While Charging; Camera Sensitivity; Mouse Aims the Bow; Right Stick Aims the Bow; Toggle Aim Bow; Center Camera in the Air; Start+Back Reset; Button Prompts; Button
  Resolution (High: the prompts drawn sharper above 1x, in the game's style); Toggle HUD and Aim Bow, straight to a
  bow's first-person aim (not bound unless chosen). The page shows
  each binding as its key or button picture. A key or button bound to an action is taken from the
  one that had it (Pause always keeps a controller button). The bindings follow the game's own
  Button Settings: an action keeps its key or button whatever the game's Options assign

The game's own Options (sound, movie aspect, controller vibration and so on) are where they always
were.

### Frame Rate (experimental)

**Display > Frame Rate** is a hybrid: the game's own renderer draws more pictures, with the camera following your input
between the game's steps, while the game logic stays at 60 steps a second, so speed and difficulty do not change.
**Graphics > Frame Interpolation** is the other way to more pictures: it waits for the next step and shows the way
there, so it does not predict movement as Frame Rate does, but it adds more delay. Only one of the two can be on.

| Your display | Choose |
| --- | --- |
| 60 Hz | leave both off |
| 120 Hz | Frame Rate: **120 FPS** |
| 144, 165, 240 Hz, or G-Sync / FreeSync | Frame Rate: **Variable** |
| 120 Hz or more, if you prefer no prediction and accept more delay | Frame Interpolation: **Full Rate** |

| | Frame Rate: 120 FPS | Frame Rate: Variable | Frame Interpolation |
| --- | --- | --- | --- |
| Pictures a second | 120 | the display's own rate, up to 240 | a multiple of 60, up to 240 |
| Display needed | 120 Hz or more | 70 Hz or more | 120 Hz or more |
| Delay added (estimated) | none | about 4 ms | about 8 ms at 120, 12 ms at 240 |

Attacks and jumps still start on one of the 60 steps with every setting. When the PC cannot keep up, Variable shows
fewer pictures. **VFR FPS Limit** keeps Variable to the display's rate or to 120 FPS.

## Controls

On Android, an original Xbox pad is drawn over the screen: the two sticks, the d-pad, A B X Y, Black and
White, the triggers, Back, Start and the stick clicks, made from the game's own button art. It hides while a controller is connected.

A controller works as on the Xbox. The keyboard and mouse can be used at any time — the game follows
whichever was touched last, and its button prompts change to match (or stay on one set: "Button
Prompts" on the "Controls" page, Auto, Xbox, Playstation, Nintendo or PC).

On a Nintendo controller the buttons work by position, as on an Xbox pad: the bottom face button
(marked B) jumps, and two-button moves sit where the game puts them; the prompts show its own letters. On Android a Nintendo controller works by label instead (the button marked A jumps).

To bind Ninpo or Wind Run to two buttons, choose its controller slot and hold the first button, then
press the second; letting go of a single button binds just that one. Moved to other buttons, the
game's own pair for it (Y + B, X + A) no longer does it.

| Action | Keys | | Action | Keys |
|---|---|---|---|---|
| Move | W A S D | | Camera | mouse (numpad 8 4 5 6) |
| Attack | left mouse, J | | Special attack | right mouse, K |
| Jump | Space | | Projectile | E |
| Ninpo | F | | Wind run | C |
| Guard / roll | Shift | | Center camera | Q, middle mouse |
| Map | Tab | | Karma window | R |
| Pause | Esc, Enter | | Toggle camera mode | V |

After loading, the right stick (or the mouse) turns the third-person camera; click it (V) to look around
in first person. Turn off **Start in Third Person** (RECOMP SETTINGS → Controls) to start each load in
first person, as on the Xbox. **Invert Camera X / Y**
flips the stick and mouse for the third-person camera, **Invert First-Person X** first-person left and
right; first-person up and down is the game's own Options → Controller Settings → 1st Person Camera
Control. **Camera Sensitivity** (25%–300%) sets how fast the mouse, the right stick and the camera keys
turn it; over 100% the camera turns faster than the game's own top speed (the third-person camera's
left and right; its up and down stays the game's). **Mouse Aims the Bow** (on unless turned off): aiming a bow
in first person, the mouse turns the aim itself, by how far it moves, instead of the keys alone. **Right Stick
Aims the Bow** (off unless turned on): on a controller the right stick aims the bow too, not the left stick alone. Holding Start and Back (Select) is the game's own reset to
the title screen; turn off **Start+Back Reset** (Controls) if another program uses that combination.
**D-Pad Camera While Charging** (Controls, off by default) gives the d-pad to the camera while an Ultimate
Technique charges, the left stick still aiming the release (#150).

With the **Quick Menu** on (RECOMP SETTINGS → Gameplay), Up and Down on the d-pad (or the Up / Down
arrows, 1 / 2) open it on the melee weapons or the items, and Left and Right on the previous or next
melee weapon; Up and Down then change category, Left and Right choose, A / Enter equips or uses, B /
Escape closes. With Quick Menu Pause on, using an item leaves it open, so several can be used in a row. Its keys are in Controls.

In the menus the mouse points and clicks, Esc goes back and Q / E switch the pause menu's tabs.
With Skip Any Cutscene (Gameplay), movies and in-game cutscenes can be skipped with Start (or
its key), watched before or not.

Other keys: **F10** frame-rate counter, **F11** or **Alt+Enter** fullscreen.

## The arcade Ninja Gaiden

The 1988 arcade Ninja Gaiden is a separate program on the disc (`NinjaTrilogy.xbe`, and
`NinjaTomoe.xbe` for the Japanese version) that the Xbox switches to. It is recompiled too: the
packages carry `NinjaTrilogy` and `NinjaTomoe` next to the game (on Android, `libtrilogy.so` and
`libtomoe.so`: the app starts again into them, and back), and the game hands over to them from
the main menu's **ARCADE NINJA GAIDEN** and the cabinet in Han's Bar. In the arcade, Back pauses:
**B** quits back to Ninja Gaiden Black, **Y** goes to the arcade's title. It opens in the window mode
the game was in.

## Fixes to the original game

Bugs the original game has too, fixed here:

- Volcano areas: a faint, streaky band at the right edge of the screen, where the heat haze read past
  the side of the screen and repeated its last column. The haze now fades out near the edges
  (`NGB_D3D_HAZE_CLAMP=1` brings the original look back) ([#55](https://github.com/gamboozino/ngbrecomp/issues/55)).
- The Kitetsu's sheathe click played only at its middle level: the game's motion scripts check for
  that one item. It now plays at levels 1 and 3 too ([#229](https://github.com/gamboozino/ngbrecomp/issues/229)).
- The hit counter's count overlapped the word "HITS" in the US release. "HITS" now sits 6 pixels
  to the right, as in the European release ([#238](https://github.com/gamboozino/ngbrecomp/issues/238)).
- Original HUD: the box behind the Ninpo orb showed as black pixels at the orb frame's edge on bright
  backgrounds. With HUD Aspect Corrected, the Ninpo icon also sits in the middle of its frame ([#272](https://github.com/gamboozino/ngbrecomp/issues/272)).

## Known issues

- Above 1x render resolution, a faint light line can show across the dagger in the pause menu (#83).
- The Windows build has been tested under Proton and in a Windows 11 virtual machine; reports from
  real Windows PCs are especially welcome.

When reporting a graphics glitch, pressing **F7** while it is on screen records the next few seconds of
drawing to `~/ngb-trace-<n>` on Linux, or `C:\Users\<you>\ngb-trace-<n>` on Windows — attach that
folder (zipped), it shows exactly what went wrong.

## Building from source

The build needs the game's code, so it starts from your own disc image.

Requirements: clang, CMake, Ninja, Python 3, git, SDL2, GLib, glslang and SPIRV-Tools (Qt 6
Widgets for the setup window, optional). The recompiler and Xbox runtime,
[xboxrecomp](https://github.com/sp00nznet/xboxrecomp) with this port's changes, is included in
`xboxrecomp/`.

```sh
xboxrecomp/third_party/fetch.sh                # once: Vulkan headers, volk, VMA and the like
tools/pipeline.sh /path/to/your/ngb.iso        # extract, disassemble and lift to C (a few minutes)
cmake -S . -B build/linux -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja -C build/linux
build/linux/NinjaGaidenBlack
```

Packages: `packaging/appimage/build.sh` (in a Docker container, for an AppImage that runs on older
systems), `packaging/windows/build.sh` (cross-compiled from Linux with llvm-mingw),
`packaging/android/build.sh` (below), and `packaging/macos/build.sh` (native Apple Silicon). Packages
contain no game data.

64-bit ARM Linux (aarch64): the same steps, or `packaging/appimage/build.sh`, on an ARM Linux machine make
`NinjaGaidenBlack-aarch64.AppImage`. It is not supported: it builds, but has not been tested (there is no ARM
Linux machine here), and the releases have no ARM build.

For Android, after the fetch and pipeline steps above (on Linux), install the Android SDK with an NDK,
build-tools and a platform (Android Studio's SDK Manager, or `sdkmanager "ndk;27.2.12479018"
"build-tools;35.0.0" "platforms;android-35"`), and a JDK, then:

```sh
packaging/android/build.sh      # ANDROID_HOME=<sdk> if it is not ~/Android/Sdk
adb install -r build/android-release/NinjaGaidenBlack-android-arm64.apk
```

It builds SDL2 and glslang for the phone once (into `build/android-deps`), then the game, and signs the
APK with a key it makes there (`debug.keystore`): keep that file, as Android only installs an update
over an app signed with the same key.

On macOS, install the build dependencies below, then run the fetch and pipeline steps above
and package the app:

```sh
brew install cmake ninja sdl2-compat sdl3 libepoxy glib glslang molten-vk vulkan-loader qt
packaging/macos/build.sh
```

The zip is `build/macos-release/NinjaGaidenBlack-macos-arm64.zip`. Homebrew is needed only to
build; runtime libraries, including MoltenVK, are bundled. `NGB_MAC_PREFIX` overrides the build
dependency prefix (default: `brew --prefix`).

How it works, and the details of every feature: [docs/TECHNICAL.md](docs/TECHNICAL.md) and
[docs/renderer.md](docs/renderer.md). How to contribute: [CONTRIBUTING.md](CONTRIBUTING.md); the layout, tools
and test rules, also for coding agents: [AGENTS.md](AGENTS.md).

## Support

If you'd like to support the project: [GitHub Sponsors](https://github.com/sponsors/gamboozino) or [ko-fi.com/gamboozino](https://ko-fi.com/gamboozino)

## Credits

- [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) by sp00nznet: the recompiler and Xbox
  runtime this is built on (MIT)
- [xemu](https://xemu.app): the NV2A GPU model and the APU's voice processor (the files used here are
  LGPL-2.1-or-later, its shader generators GPL-2.0 or 3.0; xemu as a whole is GPL-2.0)
- TGP482's [SCDA-XBERecomp](https://github.com/TGP482/SCDA-XBERecomp) and
  [Xbox-XBERecomp](https://github.com/TGP482/Xbox-XBERecomp): the renderer's shader, vertex and
  texture code, and the sound mixer's model (MIT)
- Fonts: EB Garamond, Liberation Serif and Noto Sans (SIL Open Font License)
- The touch controls' stand-in pieces (shown only if the game's own art cannot be read): Kenney's
  [Mobile Controls](https://kenney.nl/assets/mobile-controls) (CC0)
- [Pillow](https://python-pillow.github.io): its resampling and shape drawing, ported to C for the button
  prompts and touch pieces made from the game's art (MIT-CMU)
- Banner lettering: GAIDEN and RECOMPILED in Russo One by Jovanny Lemonad (SIL Open Font License)

### Contributors

Code:

- [akirahayabusa](https://github.com/akirahayabusa): the freeze in scenes with the sun (#40), folders
  with non-ASCII names on Windows (#41), the Difficulty Selection highlight (#42); and the Hurricane
  patch (vb-zh x2.1), whose Intercept switch showed where Black had left the mechanic out (#109, #132);
  his native port (ngb-pc-native-port) showed where the heat haze reads past its picture (#55)
- [ManemanFTW](https://github.com/ManemanFTW) (Manuel Flores): the Windows start-up hang (#9) and the
  audio crackling on Windows (#34)
- [HammerD72](https://github.com/HammerD72): the audio timing fix (#32); the two spots where the game
  picks the camera view at a load, for Start in Third Person (#23); impact sparks at 21:9 (#65); Smoother
  Glow (#64); the Quick Menu (#60)
- [retro-meister](https://github.com/retro-meister): the macOS port (#49), and the community macOS builds

Testing, saves and traces:

- [Radarzo](https://github.com/Radarzo), [hj-0](https://github.com/hj-0),
  [hyperspeedgx](https://github.com/hyperspeedgx), [serguntchik](https://github.com/serguntchik),
  [PaulAndrewClift](https://github.com/PaulAndrewClift) and
  [phantuannghia95-rgb](https://github.com/phantuannghia95-rgb): seven test builds, screenshots and logs
  on Nvidia cards that tracked down the banded water (#16)
- [HammerD72](https://github.com/HammerD72): testing on Nvidia across many issues (shadows #53, water
  #16, menus and controls)
- [DAVID106-debug](https://github.com/DAVID106-debug): the missing particles and the Xbox comparison
  (#51), the high-resolution shadow flicker (#53)
- [hyperspeedgx](https://github.com/hyperspeedgx): saves across chapters 1 to 9, traces for the torch
  embers (#51) and the Chapter 5 roof (#29)
- [hj-0](https://github.com/hj-0): saves for chapters 11 to 13 and a guide to moving saves from xemu
  (#61)
- [yoyooo941-sys](https://github.com/yoyooo941-sys): the save that made the volcano strip reproducible
  (#55)
- [firepro1211](https://github.com/firepro1211) and
  [huokunlongCHAIN](https://github.com/huokunlongCHAIN): the Chapter 5 roof, including a comparison on
  the Xbox One (#29)
- [matitone71](https://github.com/matitone71): the Steam Deck Game Mode log that found the launch
  problem (#11)

To report a bug, test a build or send a change, see [CONTRIBUTING.md](CONTRIBUTING.md).

*Ninja Gaiden* is a trademark of Koei Tecmo. This project is not affiliated with or endorsed by Koei
Tecmo or Team Ninja.

## License

This project's code is free software: you can redistribute it and/or modify it under the terms of
the GNU General Public License as published by the Free Software Foundation, either version 3 of the
License, or (at your option) any later version (`GPL-3.0-or-later`; the text is in [LICENSE](LICENSE)).
Up to 0.9.24 it was GPL-2.0-or-later. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY.
The parts it is built from keep their own licenses: see [THIRD_PARTY.md](THIRD_PARTY.md).
