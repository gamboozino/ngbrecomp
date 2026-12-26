# Ninja Gaiden Black — technical notes

How the recompilation works and how its PC features are built, for whoever works on it. The
player-facing summary is the README; how to build and test is in AGENTS.md.

## How it runs

The game's x86 code (`default.xbe`) is disassembled and lifted to C by
[xboxrecomp](https://github.com/sp00nznet/xboxrecomp)'s pipeline (`tools/pipeline.sh`: about
11.5k functions, 2.2M lines, written to `src/recomp/gen/`, never committed -- it is made from the
player's own disc) and compiled for the host. Nothing is emulated at the CPU level. The rest of the
console is xboxrecomp's runtime:

- **Kernel**: the Xbox kernel's services (threads, files, memory, the hard disk's partitions as
  sparse image files) on the host's.
- **One virtual CPU** (`platform/vcpu.h`): the Xbox has a single CPU and a priority scheduler, and
  the game depends on it (a thread made ready above the running one runs at once). Guest threads
  share one token; waits give it up; a higher-priority thread preempts the holder -- on Linux with a
  signal, on Windows by suspending it and redirecting it into a yield (`vcpu_win_trampoline`).
- **GPU**: xemu's NV2A model runs the game's command stream (fences, vertical blanks, flips); the
  drawing is done by a renderer of the game's Direct3D calls on Vulkan (below).
- **Audio**: the game's DirectSound calls on a host mixer (below) into SDL2's output, stereo or 5.1.
- **Input**: SDL2 controllers, keyboard and mouse, as the Xbox's USB pad through an OHCI model.

The lifted code keeps the guest's registers (`g_eax`... the x87, SSE and MMX state) in one thread-local
struct, `xboxrecomp/templates/runtime/recomp_regs.h`, which the pipeline copies beside the generated
`recomp_types.h`: each guest thread has its own, as on hardware, and the old names are macros of its
members.

The arcade Ninja Gaiden (#18) is another program on the disc that the Xbox reboots into
(`XLaunchNewImage`): `NinjaTrilogy.xbe`, or `NinjaTomoe.xbe` (the Japanese build, chosen when the text is
Japanese: the game's flag 0xDB9890, from the system language or `text_language`). Each is lifted the same
way (`tools/pipeline_trilogy.sh [tomoe]`, into
`src/recomp/gen_trilogy` / `gen_tomoe`) and built as its own program from `src/trilogy/main.c`, drawn by
the GPU model's own NV2A renderer. `src/launch.c` is the reboot: the runtime hands it the launch data
page, which it saves and passes on (`RECOMP_LAUNCH_PAGE`), then it starts the other program in place
of this one -- exec on Linux and macOS, a new process on Windows -- with the window's current mode.
The arcade is a 68000 emulator written in x86 that keeps the 68000's flags with setcc/daa/das and 16-bit
mul/imul, which is what made the recompiler's overflow flag, decimal adjust and narrow multiplies matter.

## Audio

The game's 34 DirectSound calls (`tools/dsound_symbols.txt`, named by XbSymbolDatabase) and the arcade's 12
(`tools/dsound_symbols_arcade.txt`, the same in NinjaTrilogy and NinjaTomoe) are hooked as Direct3D's are
(`tools/take_dsound.py [trilogy|tomoe]`: `src/audio/dsound_hooks.c` and `dsound_hooks_arcade.c`, the recompiled
bodies kept in `dsound_orig*.c`, the arcade's left out of its generation by `src/manual_functions_arcade.json`) and taken by a host mixer (`src/audio/dsound_hle.cpp`, after SCDA-XBERecomp's,
`src/audio/NOTICE`): each sound buffer read from guest memory as it plays (PCM and Xbox ADPCM, its
loop region, pitch -- resampled to 48 kHz through eight samples about the position, Lagrange weights, since 0.9.72;
a straight line between two before --, volume and mix bins -- a bin a buffer lists twice plays twice, as the chip adds every
slot, and each bin takes its headroom, the library's one step unless the program sets it: the game sets
none, the arcade leaves it), position notifications (the arcade's double buffer: set at its next
`DirectSoundDoWork`, on its own thread), the library's 3D pass (distance, rolloff, the direction by its own octant estimate), and dsstdfx's
I3DL2 reverb on the send bin 10 with the room the game sets per area. dsstdfx's crosstalk effect on the 3D
submixes (each side takes the other's output of 11 samples before through a one pole filter: 0x7645A1, 0xF88313 in the
image's code, which the library decrypts as it loads it) runs for "Console": a capture of a console (Chapter 1's
opening) has the wider bass it gives (0.9.40 ran it with the taps misread, and its bass came out out of phase, #126).
3D sounds take Doppler as the library works it out: a pitch of 4096 log2(1 - v / 342) in 4096ths of an octave, v the
speed away from the listener times the distance factor, within +1 octave and the voice pitch's -32767..8191 (the
game passes each sound's movement over one game frame as its velocity, so it is slight). The sound chip is not emulated.
Positional Audio places a mono 3D sound through the library's own HRTF tables (0x395430 the filter per
direction, 0x383E70 the filters: 31 taps per ear, the far ear's delay in its last byte): "Console" filters it as
the chip does, each tap a small float in 2048ths (sign, 3 bits of exponent, 4 of mantissa: before 0.9.81 read as sign
and magnitude in 128ths, which gave the far ear the more bass and dulled it all; the capture's tone now within 1 dB), 9.5 dB up so its 3D sounds are as loud against the music as "Mixed"'s (#270: the chip's own level, within 2 dB of the capture, was heard as too quiet; `NGB_DSOUND_CHIP_GAIN=<dB>`, 0 for that), "Clear" (the default from 0.9.40 to 0.9.51; "Panning" before 0.9.40)
takes only each ear's level from its filter, the pair scaled to constant power (0.9.40 alone used each filter's RMS gain, +2 to +5 dB by direction, heard as boomy), "Mixed" (the default from 0.9.52 to 0.9.80; out in 0.9.83 and back in 0.9.84, heard as brighter than "Console", #270) is half Console's filters read the old way (brought to Clear's power) and half a level pan by the direction, the far ear 6 dB down for a sound straight to one side (`NGB_MIX_PAN_DB`; Clear's levels a few dB apart left sounds hard to place, #126), "Off" plays it centred. Audio Output (Sound; the arcade has it from the game, `NGB_AUDIO_OUTPUT`) is
Stereo, 5.1, or Auto: 5.1 when the default output device has six channels or more. On 5.1 the program is
told its speakers are surround (with Dolby Digital) and mixes for them, and the output is FL FR C LFE BL
BR; on stereo the centre is folded into the front pair at -3 dB, and the back pairs into their sides at -3 dB too
(at full level before 0.9.72). `NGB_AUDIO_CHANNELS=2|6` overrides it,
`NGB_AUDIO_ENGINE=apu` goes back to the recompiled library on the emulated chip (xemu's voice
processor, 0.9.29 and before: no reverb, no 5.1). `NGB_DSOUND_LOG=1` logs the calls (`=3` every Lock, `=2` every volume
change too), `NGB_DSOUND_WAV=<file>` records what plays (either engine), `NGB_DSOUND_REVERB=0` leaves the
reverb out, `NGB_DSOUND_XTALK=0` the crosstalk effect, `NGB_DSOUND_ONLY=3d` or `2d` mixes only those sounds (for
measuring; the others stop where they are).

`kill -USR1 <pid>` (Linux) prints the guest thread's host backtrace, every lifted function a named
`sub_XXXXXXXX`, and its guest registers -- use it instead of gdb, which swallows the TF single-steps
the APU and AC97 register traps depend on.

## Windows

The same code, cross-compiled with llvm-mingw against MSYS2 CLANG64 libraries
(`packaging/windows/build.sh`, `cmake/toolchains/windows-x64-llvm-mingw.cmake`). It uses the same
host backends as Linux (`XBOXRECOMP_SDL_BACKENDS`: SDL2 audio and input, no XInput, XAudio2 or
Media Foundation) and the virtual CPU (`XBOXRECOMP_WIN_VCPU`: `platform/win32_host.c`, and
`platform/win32_vcpu.h` force-included to route the Win32 waits through it). The guest's 4 GB
window is one placeholder reservation (`VirtualAlloc2`) whose regions are mapped in place. Notes:
clang targeting MinGW accepts `__declspec(thread)` but makes a plain global of it (thread-local
storage must be keyed on `_MSC_VER`); `<windows.h>` is in every file there (its `near` and `far`
macros); Windows sleeps in milliseconds, so sub-millisecond waits use a high-resolution waitable
timer (`vcpu_nap_us`). Under Proton, `XDG_CONFIG_HOME` and `SDL_AUDIODRIVER` do not reach the game.

## Android

The same code for arm64, built with the NDK (`packaging/android/build.sh`): SDL's Java activity loads the
game as `libmain.so` (`src/android_main.c` sets its folders from the environment as on Linux, under the
app's folder on shared storage, and sends the log to `log.txt` and logcat; an `env.txt` there sets
environment variables, a `settings.ini` put there replaces the settings at the next start). What differs
from Linux x86-64:

- **The CPU:** the guest's registers and the trapped device registers (the GPU's, the APU's) go through
  the arm64 paths the macOS port brought, opened to Linux arm64: the fault's write bit from the ESR record
  in the signal frame, the A64 load/store decoder (`platform/mmio_decode_a64.h`), the AAPCS64 fiber
  switch with ELF names (`src/fibers.c`). Fault handlers get a 256 KiB signal stack per guest thread
  (`compat_signal_stack`): the C library's is 16 KiB. Bionic lacks `memfd_create` before API 30 (the
  syscall), `pthread_cancel`, `explicit_bzero` and, before API 33, `backtrace`
  (`platform/android_backtrace.h`, from the unwinder).
- **The registers:** in a library loaded with `dlopen`, every thread-local access a function makes is a
  call into the dynamic linker's resolver (11% of the game thread on a Pixel 4a). On Android arm64 the
  thread's `TLS_SLOT_APP` (the thread pointer's word 2, free for apps from API 29) points at its registers
  instead, read once per function and filled on a thread's first use (`recomp_regs.h`,
  `recomp_regs_slot_asm` in `xbox_memory_layout.c`); `-Bsymbolic` keeps the library's calls to its own
  functions off the PLT. Together: the attract demo from 48 to 54 fps on that phone.
- **The clocks:** the guest threads take turns on one virtual CPU, so no core looks busy and the governor
  kept them at 0.7-1.1 GHz: 50 ms frames on a Pixel 9a. Each frame reports its time to Android's
  performance hints (API 33+, `ngb_android_frame`), which raise them: 60 fps.
- **The GPU:** xemu's renderer is asked for none of the draw features Mali and Adreno lack (as on
  macOS: the Direct3D renderer draws); DXT textures are decoded to BGRA as they are made where the GPU
  has no BC formats (`bc_`, `src/d3d/vk/backend.cpp`); the swapchain is made upright with the system
  turning it (`s_system_turns`); glslang is built with HLSL input. GLib is replaced by the slice of it the
  NV2A code uses (`xboxrecomp/src/nv2a_vk/shim/glib-lite`).
- **Input:** touch controls (`src/touch_pad.c`): an Xbox pad made from the game's own button art at run
  time (`src/game_prompts.c`; saved in `<save folder>/touch-art` with a `version.txt`, so later starts show
  them from the first frame; on a first start none are shown until they are made, and if the game's textures
  are still not read after 20 s of frames, stand-ins: Kenney's sticks and d-pad, `assets/touch`, and dark
  buttons lettered in Noto Sans), drawn by the
  presenter over the whole window (`layer_draw`, a premultiplied picture blended by one draw), read into
  the keyboard's pad state while no controller is connected and taken through the pad's bindings. Their editor
  (the edit button; `edit_touch`) moves and resizes them; those changed are kept in `touch.ini` beside
  `settings.ini`, each from the screen edge it is nearest, in screen heights. The
  prompts are the pad's until a key is pressed.
- **The first start:** the disc image is chosen with the system's file picker, which gives the app that
  one file and needs no storage permission (`NgbActivity.java`: its path where readable, else an open
  descriptor, read through it), and installed into the app's folder or, with an SD card in and chosen,
  the app's folder on the card, remembered there (`src/android_install.c`, `src/install.c`); there is no
  unpacker, so `.7z`/`.zip` must be unpacked first.
- **The GPU driver:** below Vulkan 1.3 the renderers take dynamic rendering and synchronization2 from
  their extensions (`instance.c`; `NV2A_VK_NO13=1` forces that path on the desktop, for testing). On an
  Adreno whose own driver lacks them, Turnip (Mesa's Vulkan driver for Adreno, built from Mesa's
  release by `packaging/android/build.sh`) is loaded for the app by libadrenotools (`src/android_gpu.c`,
  through `nv2a_vk_custom_loader`, decided once, by whichever of the GPU's thread and the menus asks first).
  Graphics > GPU Driver (setting 35, `gpu_driver = phone|turnip`, at the next start) is offered only on an
  Adreno where both work: the phone's own driver passes the checks and Turnip, loaded beside it, finds the GPU
  and passes them too; elsewhere the row is taken out of both menus and the choice is as before (#151: a choice
  of a driver that does not work kept the game from starting, the menu included). A start with Turnip chosen
  writes `gpu-turnip-start.txt` in the save folder before Vulkan starts and removes it after 300 of the game's
  frames and 300 pictures handed to the screen; found at the next start, the phone's driver is used and the
  setting set back. The look at Turnip on a phone that never loaded it before leaves `gpu-turnip-probe.txt`
  while it runs (and is skipped when it cannot be written): left by a crash, that version does not look again
  until it is deleted; an update tries again. In order: `NGB_GPU_DRIVER_FILE` (the player's own `.so` from
  `drivers/`, copied first into the app's private storage since nothing loads from shared storage, falling back
  to the usual choice when it fails), `NGB_GPU_DRIVER=system|turnip` (for testing; no row), then the above.
  `NGB_TEST_GPU_BOTH=1` (testing) takes an Adreno's own driver that lacks the features for one that has them,
  showing the row; its Phone still starts with Turnip. The window's surface is then made through that loader
  (`present_sdl.c`).
- **Defaults:** fullscreen, the Multithreaded Renderer on (60 fps against 42-58 without on a Pixel 9a), with
  256 KB Direct3D kick-offs (docs/renderer.md: the demo's 30-40 fps stretches on a Pixel 4a at 55-60).
  The arcade programs and Return to Main Menu's restart are not there yet (no programs to start beside
  the app).

## Presentation

The game's frame clock is the emulated display's 60 Hz vblank. Each picture the renderer finishes
(at the game's Swap, a couple of milliseconds after a vblank) is presented at once from the
renderer's thread (`present_sdl.c`, `nv2a_present_set_external`); the vblank tick presents only what
was not (a loading pause). Presented at the tick, every frame waited a whole refresh; through the
GPU-command thread, presents came out unevenly. V-Sync's Mailbox is mailbox where the system has it
(no tearing, no queue: a FIFO queue fills against the game's own clock and adds 30-50 ms), FIFO on as
few images as allowed where it has not; its FIFO is FIFO (every frame in turn: steadier where
mailbox, like Nvidia's Fast sync, now and then shows a frame twice, #17); Off is immediate. A picture larger than
the window is halved exactly (2:1 blits) while more than 2:1 is left, then brought to the window by area: each window
pixel the average of the picture pixels under it, weighted by how much of each it covers (0.9.72; a bilinear blit
before, which shimmered at ratios like 1.8:1; `NV2A_AREA_DOWNSCALE=0` goes back to it). Upscaling is a bilinear blit. `NV2A_FPS_LOG=1` logs the frame rate and
`[LAT]` lines: each picture's age when presented and the spacing of presents.

## Settings, menus and features

The settings are in the game's own menus, in its style: the main menu's RECOMP SETTINGS
(below OPTIONS) opens the Options screen on them -- Graphics, Display, Sound, Gameplay
and Cheats, each a page of rows like Video Settings', and Controls (the bindings' panel,
below), under a SETTINGS header (`src/pc_menu.c`;
the header and category words are drawn in Liberation Serif in the game's pictures' style,
`src/pause_tab.c`) -- and the pause menu has a Settings tab before Exit (A to enter its page,
left/right on the category strip at its top for Graphics, Display, Sound, Gameplay, Cheats or Controls,
up/down for the rows, left/right or A to change one -- or a click: on a value's left half back,
anywhere else on the row on -- B to leave; L and R go on to the next tab, as on the
game's own pages; `NGB_NO_SETTINGS_TAB=1` leaves the game's six tabs). They are: aspect ratio
(4:3, the game's own 4:3 mode; 16:9, its widescreen; 16:10, widescreen with the 3D drawn for
16:10; it applies at once: the 3D view's projection, the presenter and the window, whose sizes
follow the shape -- only the paused picture behind the pause menu keeps the old shape until
play resumes. The game has one layout for its HUD and menus, drawn for 4:3: in 16:9 and 16:10
they are stretched sideways, as the console did on a widescreen TV), window size (the sizes offered match the
aspect ratio), windowed/fullscreen/borderless (a frameless window over the whole display),
render resolution (1x-10x), anisotropic filtering (Off, the console's own filtering; 2x, 4x,
8x or 16x: trilinear blending between mipmaps and anisotropic filtering at that level, and
mipmaps made for the many textures the game gives none -- DXT ones decoded for it -- which stops
rock, wood and gold-leaf textures sparkling and crawling in the distance as the camera moves), anti-aliasing (MSAA Off, 2x, 4x
or 8x: the display-sized targets drawn multisampled and resolved as each pass ends; with the
new renderer only), shadow resolution (Ryu's shadow map at 2x, 4x, 8x or 10x the original
128x128, for smooth instead of blocky edges), V-Sync (Off, Mailbox, FIFO, or Adaptive:
synced, but a late frame is shown at once instead of waiting a refresh -- Vulkan's FIFO relaxed), an FPS
counter, and skipping the intros (the boot movie, which the game itself will not let you skip;
the New Game prologue and the story movies play -- the game's own Start does not end the prologue -- and
Skip Any Cutscene lets Start end them; from the next start). They are saved to `~/.config/NinjaGaidenBlack/settings.ini` as they change.
`--settings` shows the old settings screen before the game.

The text's language (#236) is the dashboard's, which the game reads at boot (XC_LANGUAGE, and the EEPROM's user
section): `xbox_XcLanguage`, set in `src/main.c` from `text_language` in settings.ini (`auto`, `english`, `japanese`;
no menu row), auto taking SDL's first preferred locale (Japanese for `ja`, else English). The 21:9 aspect takes the
window's own shape between 64:27 and 12:5 (`ngb_settings_aspect_ratio`), followed as the window changes (#233).

All Difficulties (Cheats > Unlocks, saved): New Game offers every difficulty, Ninja Dog to Master Ninja,
without clearing the one before (or dying for Ninja Dog). The game's menus ask one function (sub_001DB520, now in
`src/cheats.c`) for their unlock flags -- 7-9 are those three, read from the system data --
and with the setting on it answers yes for them; nothing is written, so the player's own record
is untouched and turning it off puts back what they have earned. Off, Ninja Dog is as the game
has it: offered after dying in chapter 1. Missions, Arcade Ninja Gaiden and Movie Theater (Cheats >
Unlocks, saved) answer yes for flags 10-12 the same way: the main menu's MISSIONS, ARCADE NINJA GAIDEN
and MOVIE THEATER, which the game shows once earned (the list's entries 2, 4 and 5); a change made in
RECOMP SETTINGS shows or hides them at once (`src/main_menu.c`). With Missions on every mission is
offered too: the Missions menu asks a byte per mission (0xDB95AC + its number, bit 0 offered, bit 1
cleared; the game offers ten as Missions is earned and the rest as missions are cleared), and its
reads (four lifted functions in `src/main_menu.c`) see bit 0 set; nothing written there either.

Intercept (Gameplay; `src/intercept.c`, #109): Hurricane Pack 1's guard counter. Black kept its
Technique scroll (item 0x26), Ryu's move and its karma, and removed one instruction: in sub_0001ACD0
(Ryu's action when a hit reaches him, `bl`), a guard whose button had been held for 1 to 13 ticks when
the hit landed set the action to 0x0D; the code still branches around where it was. Letting go starts
the count again, and pressing over and over is not penalized. The option puts it back, and lets Ryu do
it without the scroll. Black uses Black's own move for it (state 0x8EC); Hurricane switches four of
Ryu's move records and five bytes of his loaded character data (chr_dat2, at *0x4B7528) to the Hurricane
Pack's move (0x99), once a frame and only while they hold one kind's values; they are found by the
file's own list of tables, as a mod's can be in another order. While it is on, the Intercept karma (1000
each, at most 50 a battle, in battles with a countdown: sub_002EBB00) is paid on every difficulty, not
only Very Hard and Master Ninja, and the battle's results show the "Intercept" line again (sub_00208120,
from the counts Black still keeps at 0x8DB734; Black only stopped drawing it).

Auto Guard (Cheats; `src/auto_guard.c`, #142): the hit's reaction is picked in sub_0001ACD0 -- guarding
(states 3, 12, 13 of the player block's +6) blocks, and from most other states so does Block pressed that tick
(0x47A568, set by sub_00015FB0 when Ryu's move lets a guard cut in: its move data's kinds 0xB-0xD, a hit's
reaction after 10 frames, a jump after its first); a hit flagged unblockable (flags' 8) lands anyway. With the
cheat on, sub_00015FB0 notes where it asks for the button (on the ground, and in the air where the game asks it
too: a plain jump, move 0 or 0x67, not the flips and jumps at an enemy; until 1.1.4 the air was left out), and sub_0001ACD0 takes that as
Block pressed; nothing is pressed, so his moves (which also read
0x47A568 to cancel into the guard) are left alone.

Essence-Only Charging (Gameplay; `src/ut_charge.c`, #120): while Ryu is in a charging action (kind 0xB9,
the player block's +4 at 0x4968B0), sub_00023520 counts its frames in 0x5895E4 and raises the charge
level 0x5895E2 when the count reaches either of two marks (0x5895E6, 0x5895E8: about 100 and 220 frames,
from sub_00029140); the release picks the plain attack, the Ultimate Technique or the stronger one by that
level (script opcode 0x83 in sub_00016300; for the Dragon Sword actions 0x20A, 0x20D and 0x20F). Essence
absorbed while charging (sub_001E2EB0) raises the level itself and sets the count just past that level's
mark (0x65, 0xDD). With the option on, the count's steps of a few frames are taken back each frame, so only
essence raises the level.

Instant Charge (Cheats; `src/ut_charge.c`, #52): while Ryu charges, the count is put on the next mark it has
not reached (the first, then the second), so sub_00023520 raises the level itself on its next tick, with its
flash and sound, and only up to the weapon's highest level (sub_00155430, checked there): the full charge
two ticks after the charge begins. Essence-Only Charging holds nothing back while it is on.

D-Pad Camera While Charging (Controls, `dpad_camera_charging` in `controls.ini`; `src/bindings.c`, `src/ut_charge.c`, #150): while that charging action
(kind 0xB9) is on, the option gives the d-pad to the camera's right stick on the host side, before inversion
and Camera Sensitivity; it clears the d-pad buttons so no bound action or pair fires, and leaves the left stick
alone for the release's direction. The keyboard's bound d-pad keys and the Android touch pad go through the same
test. Off unless chosen.

Skip Any Cutscene (Gameplay; `src/cutscene_skip.c`, #139): sub_001DBEE0 runs the events, the in-game
cutscenes among them, once a frame, and Start skips the one playing when Start is down (bit 0x10 of the player's
buttons at 0xD219A8, 0x78 a player), the event has been watched (one byte an event from 0xDB9477, by its number at
0xDB9C6E: the chapter 1 waterfall is 0x6E, its byte 0xDB94E5) and its script has made it skippable (0x8D3A66, set
and cleared by the script's own commands in sub_001DD300). The function is taken from the generated code with
the watched test passed while the option is on; a cutscene its script never makes skippable still is not, and
the watched bytes are not written, so saves do not change. The same option lets Start end a movie
(`src/movie_skip.c`). Off unless chosen (0.9.43 alone had it on).

Skip Death Screen and Auto Chapter Screen (Gameplay; `src/death_screen.c`, #283, #205). At Ryu's death
sub_002E06E0 runs the Game Over; its menu (the object at 0x8DB138, state at 0x8DB146) shows "Continue?" once its
own 100 frames and the Game Over's count (0x424050, up to 180, then -1) are over, 6 s after the death, and a choice
waits 90 frames more. Skip Death Screen moves the count to 59 (the game's next step makes it 60, its sounds' step,
kept) and on to its end, cuts the menu's waits to a frame and answers "Continue?" Yes as it is shown (as NG2's
option; Yes is the menu's first choice): "Continue?" 0.3 s after the death and the load at once. The stage then
loads behind a lore card (0x8DB160: a 200-frame fade-in, then A once loaded, 0x8DB248 set) and shows the chapter
card (0x8DB028, put up and waited on by sub_002DF930, 0x8DAF24 set); both wait for A, X or Start. With Skip Death
Screen the lore card after the Yes goes on by itself (the chapter card only with Auto Chapter Screen too, #341); with Auto
Chapter Screen every lore card does, and the chapter card once its fade-in is over (3.3 s, or the load's end). They are pressed on with A among the player's
new presses (0xD219A8) just after the game makes them (sub_0030DE40, the rumble step after sub_0030DA60, taken).
A Talisman of Rebirth brings Ryu back before the Game Over and is left alone. Off unless chosen.

Responsive Menus (Gameplay; `src/responsive.c`, #116), presses the game ignores for a while taken at once. The
title reads no button until its frame count (0x45A7F4, while 0x45A7F8 is 1) passes 0x43B688 + 0x43B694 (40
frames of fade-in, then 60 with PRESS START up); once the prompt is drawn the count is set to the mark. A
cutscene's script often waits before making it skippable (the chapter 1 waterfall 180 frames: a wait of frames
counted down in 0x8D3A52 while 0x8D3A50 is 2), and the skip jumps the script to its end mark without running
what lies between, so the skip is not let through early: a new Start press, when the script reaches its
skippable command (3 0) a few commands on with no jump between, ends the waits before it and is kept for the skip. The event's state
is reset as sub_001DBEE0 starts each event. The pause menu's message box (sub_00212500, taken: "equipped" and
the like, 0x8DB848 the message, 0x8DB84C its 60 frames) returns busy while up and its callers set bit 0x1000 of
0xDA41E8, which keeps the menu from closing; with the option it returns 0. Equipping also leaves the list in a
state (bit 1 of 0xDA41E8) that takes the next Start to leave the list; while the message is up the bit is cleared.

Cheats, for getting past a hard spot (`src/cheats.c`, applied each frame; for the session
only, never saved, so a new start has them off): Infinite Health (Ryu's health refilled each
frame -- the game keeps it per segment at 0x58A534, maxima at 0x58A524, and 0x58A566 is their
sum; a single blow taking all of it at once still kills), Infinite Ninpo (0x58A56C/0x58A56E),
Infinite Essence (0x589570, the game's cap of 99,999) and Golden Scarabs (enough in the bag --
inventory slots at 0x5891D0, item 0x59 -- to make 50 with those already given to Muramasa,
0x589574: every one of his rewards at the next visit; his reward table, live00.afs, holds the harder
difficulties' 49th and 50th until Chapter 9, which the cheat does not wait for: sub_001868F0 in
`src/cheats.c`, #247). All Weapons puts every melee and projectile
weapon Black gives in the bag, or raises it, at its highest level (a weapon's count is its level; Lunar
and Kitetsu are one item a level, 0x12B/0x133/0x134 and 0x182/0x0CC/0x183, and a lower one held
becomes the top one), with a full stack of what it fires once a game is loaded: the Strongbow, the
bows for explosive arrows (0x0E2) and APFSDS cores (0x029), the Spear Gun, both shuriken, incendiary
shuriken and smoke bombs, and the Plasma Saber (0x0CE), otherwise only Ninja of the Future's (#268). Level 1
gives each weapon not held at its first level instead, the Wooden Sword (0x0CB) and the original's Bow (0x08D)
in place of the Unlabored Flawlessness and the Strongbow. Turned off, it takes them back: what the player had
of each before is kept, with what the game gives meanwhile (sub_00154300: a Lunar picked up goes into
the cheat's while it is on), and put back -- a weapon held is put back once Ryu holds another, nothing
under the pause menu. The slots it writes carry a mark in their fourth byte (the game leaves it alone and
saves it): a record is only applied to slots with its mark, so a save loaded meanwhile is never touched. A save
made while it is on keeps the weapons: the record is the session's, so after a restart they are the save's own.
The game guards its state with 24
checksums (sub_00164E50) and returns to the title when one changes without the flag its own
code sets (0x7F1A94 + n); a cheat that writes sets them all. Unlocks also has All
Costumes (saved): the Costume Selection at New Game offers every costume, as after clearing
the game, through the same flag function as All Difficulties (flags 1-4). The game has eight costumes (chr_ryu.afs, chr_ryua-g.afs) and its Costume Selection
lists five (0 and 4-7, the table at 0x3E9D10), the locked ones as white shapes, as here too
(`src/costume_menu.c`; until 0.9.73 the locked ones were left out, #246). After the game's five come costumes 2
(FUTURE, NG2004's Ninja of the Future) and 1 (SHINOBI, the Shinobi Shozoku), always listed: locked, as the game's
own, with the game's unused first two shapes of cos_menu.spr (0x755-0x756); unlocked, the default costume's
picture as a silhouette with the name across it (made at run time from the player's copy, `src/pause_tab.c`), or
the player's own picture, without the name, from the texture packs' folder: `costume_shinobi` and
`costume_future`, `.png` or `.dds` (DXT1/3/5, BC7, 32-bit, or 8-bit with a palette), drawn at the game's pictures' size
(256x512; larger ones halved until they fit 512x1024).
What unlocks them follows Ninja Gaiden (2004) (#316, #264), read from the system data the game keeps its records in:
SHINOBI with any clear of the story (flag 7, Hard unlocked, 0xDB9472), FUTURE with a Master Ninja clear
(sub_001DADC0 at the end of the story sets 0xDB9868 + the difficulty, 0x589755 0 Ninja Dog to 4 Master Ninja, from 1
to 0, and the clear time at 0xDB9870 + 4 x the difficulty; the Ranking's upload sets the byte back), both with All Costumes or the game's four costumes all earned (as before, #253).
Costume 3 is not offered: it is the default costume cursed. Any costume can be worn cursed, the Fiend Curse of the
2004 game, after a Very Hard or Master Ninja clear (flag 9, 0xDB9474) or with All Costumes: chosen with the right
trigger or Shift held (Doku's pain sound: chr_doku.afs, doku.wva's 33rd line, doku_j.wva's 47th with Japanese
voices, 0xDB9413 0; read on a thread of its own and played at the game's Voice Volume, 0x44D460;
`NGB_QUIET_CONFIRM=1` silences it and Ryu's below), and without the curse otherwise. The
saved game's model variant for Ryu (0x5896FC, 1 cursed) is then set as the next area starts (`sub_002FC190`, which
gives it to Ryu in a game under way; as a New Game or a mission starts, where it gives nothing, the recomp gives it
there, after the same check of the model the game makes); from Load Game's Costume only if the save loaded wears the
costume chosen, and a pick backed out of to the main menu is dropped. In chapter 15 (0xDB9AC6 15, counted from 1),
where the story's own curse is on him (Doku's at the end of chapter 14), a pick without the curse leaves it. The triggers are player 1's controller's, as read in the last half second.
The game's choice (the Legendary Black Falcon's picture) chosen cursed is costume 3, the game's own cursed Ryu (the
game would otherwise put on the Shinobi Shozoku for the first chapter). Chosen with the left trigger or Ctrl, after
any clear or with All Costumes, it is costume 0, the Legendary Black Falcon itself, from the first chapter too (the
curse wins when both are held), and at New Game (not a mission: the main menu's choice, 0xC075C0 +0x90) Ryu plays a
confirmation line: cmn.afs, ryu.wva's 72nd line, ryu_j.wva's 77th.
Debugging aids there: `NGB_CHEATS=111` turns them on at start, `NGB_POKE=addr:bytes:value,...`
writes guest memory every frame (only while the file `NGB_POKE_GATE` names exists, if set) and
`NGB_MEMDUMP=<dir>` dumps the 64 MB of guest memory each time `<dir>/dump.now` appears.

Back from OPTIONS, RECOMP SETTINGS, ARCADE or MOVIE THEATER the main menu's cursor returns to
the entry chosen (the game puts it on the place it was handed: ARCADE 4, MOVIE THEATER 5, OPTIONS and RECOMP
SETTINGS 7). With All
Difficulties' Ninja Dog the difficulty selection has five rows, a case the game never shows
there: they are spaced closer (38 instead of 44) so the first clears the header.

On a wide screen (16:9, 16:10, 21:9, 32:9) the game is in its own widescreen mode the whole time, with
its 3D drawn for the screen's shape (both of its aspect constants, 0x414AF4 and 0x414AF8, are that
shape): every menu, the HUD, chapter cards and clear screens are the game's own 16:9 ones, drawn as it
draws them for a widescreen TV, kept 16:9 (`src/d3d/vk/backend.cpp`): at 21:9 and 32:9 narrowed to the middle
16:9, at 16:10 shortened to it, a 2D screen or menu whole there with bars beyond (at the sides at
21:9, above and below at 16:10). The bars are filled with the screen's own colours: each side's edge,
16 bands of it, sampled over the screen's first 2 s and then kept still, so a menu's animation does
not move them (`EdgeSample`; `NGB_BAR_FILL=0` makes them black). A menu drawn over the paused game
(the save statue's) has the paused game around it instead. Which frames are 2D screens: a menu
running in the frame, or (the frame before was one) no 3D drawn in this frame so far. In play the 3D fills the screen and the HUD keeps its 16:9 shape but goes
to the screen's corners and sides: each frame its pieces are grouped into elements (pieces within a few
pixels of each other -- a gauge with its caps and the words under it, the health bar with the karma, a
prompt with its icon, a line of subtitles), and each element keeps to the nearer side (or the middle,
when it is about the middle), to the top when it starts near the top (the health bar, the karma
window opened below it with it), the bottom when it ends near the bottom, else the middle; only what
is drawn after the frame's 3D counts (the 3D's own screen-space mist and spray are left as drawn), and
screen effects in play -- anything covering most of the screen or reading a render target: the
underwater tint, flashes, the bloom -- fill the whole screen as drawn (`HudGroup`, `HudPlace`;
`NGB_HUD_GROUP_LOG=1` logs them, `NGB_HUD_CENTER=1` keeps the whole HUD in the middle 16:9). A screen
of panels drawn over the game (a chapter clear: an element about the middle of the screen, over a third
of its width and nearly half its height, across its middle -- an area's name is not one -- for 4 frames
running; over after 8 without) is kept whole in
the middle, as a menu: what is inside the panel's box goes with it, the HUD around it stays where it is. At 4:3 the game is in its 4:3 mode and everything is its 4:3 picture.
Display > "Menus and Screens" Corrected (setting 53, `menu_aspect`, #301) draws those 2D screens -- the menus,
the pause menu, chapter cards, clear screens, item screens, Game Over -- at 3:2 instead of 16:9: the art's own
shape, drawn in the 720x480 screen's square pixels (round icons are round there; a 4:3 TV narrowed them by 11%), as
HUD Aspect Corrected keeps the HUD's. The title screen is left 16:9 (its art is the game's 16:9 picture). The same box (`ngb_menu_box`, src/pc_menu.c) narrows their draws, places the filled bars and maps the
mouse. A menu over the paused game (the save statue's) is narrowed with the paused game left around it.
Display > "HUD Aspect" Corrected (setting 42, `NGB_HUD_FIXED=1` too) keeps that same widescreen mode and
only narrows the HUD's elements -- each about its side or corner, as "HUD Style" Compact makes them smaller
-- to their own 4:3 shape; everything else (Game Over, item messages, Ayane's letters, subtitles) is drawn
as with Stretched. (Up to 0.9.65 Corrected played in the game's 4:3 mode and switched to its widescreen
mode for the menus a frame late, so those screens changed size as they came and went, #219.) What keeps
to the bottom (the "Interact" prompt) stays as Stretched draws it: pressing Interact at Muramasa's shop,
the game holds its last picture and draws a board where it put the prompt. Only frames that drew 3D (this
one or the one before) count as play for Compact and Corrected; a piece drawn before the frame's 3D (the
karma window's figures, during a Talisman of Rebirth's revival) only when it repeats a HUD piece of the
frame before; and the karma window and health bar, kept to a top corner from the screen's edge, are never
taken by a picture or panel about the middle (the talisman's picture and flash). Movies play in the widescreen mode too, where the game follows its own Movie Display
Ratio (Options, Video Settings): 16:9 across the screen, or 4:3 with bars at the sides. (Switching to
its 4:3 mode for a 4:3 movie narrowed it twice, #28.) The mouse is mapped to the menus the same way.
`NGB_HUD_RATIO_LOG=1` logs the 2D draws not drawn texel for pixel; `NGB_MODE_LOG=1` the mode each
frame.
Aspect ratio also offers 21:9 (64:27;
window sizes 1720x720 to 5120x2160) and 32:9 (two 16:9 screens side by side, 2560x720 to 7680x2160, #74):
the 3D widened as for 16:10. The game's own choice of what to draw is left as it is; no object
has been seen appearing late at the far edges.

Bow Crosshair (Gameplay, #228): while a bow is the ranged weapon equipped (Ryu's slot `0x58A572`, by his health
block) and the first-person view is up (its routine `0x0004F800` ran this frame or the last, src/camera.c), the
renderer blends a dot over the presented picture, after the game's own drawing, as the frame counter is. It sits
where arrows land: 1.2% of the height right of and below the middle (they leave from the bow, not the camera;
#230), and in the middle for the Strongbow, whose arrows fly straight there. The dot is game.spr's sprite 85 (`demo.afs`, the glow at an explosive arrow's head), about 2% of the height across and kept
round at every aspect ratio. Off with the HUD.

Shuriken Icon (Gameplay, #276, `src/hud.c`): the HUD's projectile box (`sub_00201F80`, taken into the hand-written
code) draws only the Incendiary Shuriken, the Smoke Bomb and a bow's arrows, each from its own picture in game.spr;
the game has none for the Shuriken (item 0) or the Windmill Shuriken (0x30). With the setting on, either is drawn
as the Smoke Bomb is (sprite 0x12B), without a count, and while it is equipped the Smoke Bomb's picture (game.spr
texture 90, 64x64 P8, its sprite alone, its own palette) holds the shuriken's: the item page's art (spr.afs
`syuri.spr`, `fu_syuri.spr`), fitted into the square, with a white outline glow as the game's pictures have, in the
art's palette (16 unused entries made the glow's whites). Where the picture is comes from the sprite's definition
and the game's texture table (`0x8DBB28`) each time the box is drawn, as the pause menu loads the sprites again;
the Smoke Bomb's own goes back as soon as anything else is equipped.

The boot "Warnings" screen is always skipped (`NGB_KEEP_WARNINGS=1` shows it).

For glitches that only show in play: F7 records the next 300 frames to `~/ngb-trace-<n>/` -- a
small picture of each frame and a line per draw (its state: targets, textures, combiner stages,
blending, fog, vertex colour, clears, and `stk`: the game's return addresses on its stack, innermost
first, which say what drew it) in `draws.txt` (`NGB_TRACE_FRAMES=<n>` frames;
`NGB_TRACE_PRE=1` only the screen-space draws and the first draw after each target change;
`NGB_TRACE_NOPIC=1` no pictures, `=copy` pictures only around a copy into a 512x512 target, the
cut cross-fade's). F8 appends Ryu's position to `ngb_positions.txt`
in the save directory.

The pause menu's Exit tab has a page of its own: Return to Game (the game's Exit: the menu
closes), Return to Main Menu and Exit Game, the last two after an "Are you sure?"
Yes/No box in the game's menus' style (a near-black panel between gold rules, the game's own
letters, the chosen answer white in the violet haze of its menu items). The main menu's last entry is EXIT GAME, behind the same box. The game has no way back to its title
from play but the console's reset, so Return to Main Menu starts the program again in the
same process (Steam and the like see one game running throughout), skips the intros and
presses Start at the title; the window closes and opens again on the way.

F11 or Alt+Enter toggles fullscreen and
F10 the FPS counter (frames per second and average frame time over the last half second, the worst
too in the log; with Frame Rate or Frame Interpolation making pictures between, the pictures shown and
the game's own frames after them, "165 FPS (60)").
Compiled shaders are kept in `~/.cache/NinjaGaidenBlack/shaders` (the new renderer's in its
`d3d` folder: how each shader is made, its SPIR-V and the pipelines), and all of them are made
again in the background at the next start, before the game needs them; a seed shipped with every
package (`packaging/d3d-seed.bin`, recorded over chapters 1 to 13, the Missions and the attract demo; the
game's vertex programs in it are only places in the player's own `default.xbe`; on Android it is
`libd3dseed.so` in the APK) does the same on the very first start. It goes stale when the renderer
changes how a shader's key is made: `tools/check_shader_seed.py` compares it with a test run's cache, and
`NGB_D3D_SEED_RECORD` records a new one (docs/renderer.md). So
an effect does not stutter the frame it first appears. The AppImage also carries the pipelines
recorded while testing (`packaging/shader-seed`), built in the background at startup;
the game's vertex programs are not in it, only where each is in `default.xbe`, and they are
read from the player's own copy (`tools/strip_shader_seed.py` makes the seed from a
recorded shader cache).

(The main menu's Video Settings page has no PC row: the settings are under RECOMP SETTINGS.)

Keyboard and mouse: whichever of them or a controller was used last is the one the game listens
to (touch the other and it switches; xboxrecomp's input). The keys by default (`src/keyboard.c`;
the game's default actions in brackets):

| Keys | Pad | | Keys | Pad |
|---|---|---|---|---|
| W A S D | left stick (move) | | mouse, numpad 8 4 5 6 | right stick |
| left mouse, J | X (attack) | | right mouse, K | Y (special attack) |
| Space | A (jump) | | E | B (projectile) |
| F | Y+B (ninpo) | | C | X+A (wind run) |
| Shift | L (guard) | | Q, middle mouse | R (center camera) |
| Tab | Black (map) | | R | White (karma window) |
| Esc, Enter | START | | Backspace | BACK |
| arrows | d-pad | | Z / V | stick clicks |

Controls (the Settings tab's Controls category and RECOMP SETTINGS' CONTROLS; the game's own
Options > Controller Settings > Button Settings is left as the game has it, for the controller)
changes them: each action in play has two keys or mouse
buttons and a controller button; A (Enter, a click) waits for the new one -- Esc cancels; for the
controller, its next button, or six seconds -- and X (Delete) clears it. Ninpo and Wind Run, the game's
two-button moves, can take two controller buttons held together (the first held, a second pressed; the
first let go alone, or held 1.5 s, binds just it): the pair presses the move, each button alone its own
action (a member pressed alone waits 60 ms for the other), and, moved, the game's own pair for it (Y + B,
X + A) made by two other actions within 100 ms no longer does it. A key or button taken from another
action leaves it (Pause always keeps a controller button: one taken from it only in exchange for the
other action's). The page draws each binding as its key or button picture. They are kept in
`controls.ini` beside `settings.ini` (`src/bindings.c`); in play the keyboard and mouse press the
pad as bound and the controller's buttons are moved to their actions (`xbox_pad_remap`, weak in
xboxrecomp's input). The sticks are not moved; the menus keep their own controls, the controller
as it is, so no binding can lock them up. Play's key prompts follow the bindings.
`NGB_FIXED_KEYS=1` keeps the keys above, `NGB_NO_PAD_REMAP=1` the controller as it is,
`NGB_CONTROLS_IN_OPTIONS=1` puts the panel over the game's Button Settings too.

In the menus Esc is B (back), Q and E are L and R (the pause menu's tabs) and the mouse points;
in play the mouse is captured and its motion is the right stick. Aiming a bow (or the spear gun) the game's
first-person routine (`0x0004F800`) turns the view by the left stick, not the right one, so the mouse did
nothing there; Mouse Aims the Bow (Controls, setting 56, `mouse_bow_aim`, on by default, #218) adds the mouse's
counts since the last tick straight to the view's pitch and yaw (`+0x20`, `+0x24` of its block, 0x10000 a turn)
before the routine's own pitch limits, at 0.05 degrees a count times Camera Sensitivity and the game's zoom
factor (src/camera.c). Right Stick Aims the Bow (Controls, setting 59, `right_stick_bow_aim`, off by default, #140)
has the same routine read the right stick beside the left one, whichever is pushed further on each axis; it
comes with Invert First-Person X and Camera Sensitivity already applied, as when looking around (not on the
keyboard and mouse, whose right stick is the mouse). The game goes to that aim only when the left stick is pushed
with the bow drawn, so with the option on the bindings hand the right stick's push on as the left one's
(`bow_aim_entry`, src/bindings.c) while Projectile Weapon has been held alone for 0.2 s with a bow equipped, the
left stick idle and the aim not up yet. Aim Bow (an action, nothing bound by default, #384; `bow_aim_key`,
src/bindings.c) gets to that aim with one button by the same moves: Projectile Weapon held 0.2 s, the left stick
pushed until the first-person routine runs in its aiming mode, then Projectile Weapon kept held, the arrow drawn. A
press of the player's lets it go for 0.1 s, the shot; leaving is Guard with it still held, which puts the arrow back.
Held, or with Toggle Aim Bow (setting 69, `aim_bow_toggle`) a press to aim and another to leave; meanwhile the mouse
moving does not take over from the controller (`xbox_InputHoldPad`). `NGB_BIND_LOG=1` logs its steps. Center Camera
in the Air (setting 70, `center_camera_in_air`, off by default, #383): sub_00033160 answers 1, a turn behind Ryu, for
Center Camera held on the ground (his way of moving, player `+0x2799`, 0) and refuses it in a jump (1); on, a jump is
taken as the ground, and the camera is centered once more as he lands, as it had gone to the jump's height
(src/camera.c). The pointer is shown only in the
menus while the keyboard and mouse are in use. While the keyboard is in use the
game's button prompts are keys and mouse buttons instead -- keycaps made at run time from the game's own
button art and menu font (`src/game_prompts.c`: the L / R plate wiped, the key's legend in the game's letters;
arrows, the Windows key and the mouse drawn; nothing cut from the game is kept in the repository or a
release), `src/pause_tab.c`; until the game's textures are read, or if they cannot be, a plain dark key with the
key's name typed on it), in play the ones bound to each action, in
the menus the mouse's buttons (left to choose, right to go back), K, Space, Shift and Q/E;
`NGB_PAD_PROMPTS=1` keeps the pad's.
With a PlayStation pad in use (SDL's controller type: a DualShock 3 or 4, a DualSense, or an adapter
that says so) the prompts are its buttons (#113), made from the game's face disc (its colour and letter
taken out, the symbols drawn in their colours on it, as on the DualShock 2 of the game's time) -- Cross, Circle, Square and Triangle for
A, B, X and Y, L2 and R2 for the triggers, L1 and R1 for Black and White (the buttons they are on), over the
pause menu's L and R plates too (on a dark plate the size of the game's), and R1 drawn the size of L1 (the
game draws White's icon smaller); the Controls page names them the same way. The Controls page shows the
two-button actions (Ninpo, Wind Run) as the pad's button pictures, the game's own on an Xbox pad. With a
Nintendo pad (a Switch Pro Controller, Joy-Cons) the prompts are the game's disc with the Nintendo letters, and its face buttons work by position, as on an Xbox pad (SDL's
`SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS` off, set in `xbox_InputInit` before the controllers open): the
bottom button, marked B, is the game's A, and the prompts swap to match. Android's own controller mappings
go by label only, so there the button marked A is the game's A. The game's Button Settings
page keeps its picture of the Xbox controller. The Controls page's Button Prompts picks the set: Auto (the
device in use, as above), Xbox, Playstation, Nintendo or PC (the keys), saved in `controls.ini`
(`button_prompts`). `NGB_PAD_PROMPTS=ps` (or `nintendo`) shows that set whatever the setting, any other value
the Xbox's.
Start+Back Reset (Controls, `start_back_reset` in `controls.ini`, on by default) is the game's own reset: Start and
Back held go back to the title. Off, the game gets no Start while Back is held (`usb_gamepad_back_start_host`, the
same strip `NGB_F1_MENU` uses), so the two never reach it together (#195); Return to Main Menu still works, its
press is added after the strip.
The techniques' "hold the button" icons (sprites 0x1CE-0x1D3) are a texture of their own, six
cells with an arrow over the button: with PlayStation or PC prompts each button is redrawn as that set's,
the game's arrow kept over it (`hold_check`, #125); the keys are play's, not the menu's.

Prompts and touch pieces from the game's art (`src/game_prompts.c`): made at run time from the player's copy
(the button icons' texture, the Black and White buttons, the d-pad icon, the menus' small font, read from guest
memory once loaded); nothing cut from the game is in the repository or a release. The shapes are drawn with C
ports of Pillow's polygon, ellipse and wide-line scan conversion and its bicubic resampling (MIT-CMU,
`src/LICENSE-Pillow.txt`). The touch pieces are made on a thread of their own and cached in
`<save folder>/touch-art` (one PNG a piece, each written to a `.tmp` name and renamed, then `version.txt`
last, only when every piece was written; a missing or other `version.txt` makes them again). Android only;
`NGB_TOUCH_ART=1` does the same on the other systems, for testing. `NGB_GAME_PROMPTS_OFF=1` keeps the typed prompts
(the fallback while the art is not read); `NGB_PROMPT_DUMP=<dir>` writes every made prompt and touch piece
there as PNGs.

The icon (`src/app_icon.c`): the README banner's first N with its glow (`tools/make_icon.py` makes
`packaging/windows/ngb.ico`, the AppImage's `ngb.png` and Android's adaptive icon from it), the .ico built
into the program too (CMake: `ngb_icon_data.c`) and read from its PNG entries. It is the
window's icon (the settings screen's and the game's, `SDL_SetWindowIcon`). On Linux it is
also written as `$XDG_DATA_HOME/icons/hicolor/<size>/apps/ninja-gaiden-black.png` (default
`~/.local/share`; 256, 64, 48 and 32), again when `ninja-gaiden-black.version` beside the 256 one names
another `ICON_VERSION`; no desktop entry is written. The windows' app id (Wayland) and WM_CLASS (X11) are
`ninja-gaiden-black` (`ngb_app_id_setup`: `SDL_VIDEO_WAYLAND_WMCLASS`, `SDL_VIDEO_X11_WMCLASS`,
`SDL_APP_ID`, a value the player set kept), the AppImage entry's `StartupWMClass`, so the compositor matches
the window to that entry.
`NGB_NO_ICON=1` (or `NGB_TEST_HIDDEN`) writes no icon files, `NGB_ICON_REFRESH=1` writes them again,
`NGB_ICON_DUMP=<prefix>` writes `<prefix>_<size>.png` for 256 to 16.

Mods (#179): a file under `<save folder>/mods` with the path a game file has in the game folder (or in the
hard disk cache, `<save folder>/Cache`, where the game copies its stage files) is read instead of it. Only a
read of an existing file takes it (NtCreateFile opening to read, with no write or delete access), and a
directory search reports its size (CRI's file layer sizes files that way); writes, deletes and the cache's
own copies never touch a mod (`xbox_mod_path`, `xboxrecomp/src/kernel/kernel_path.c`; slash- and
case-blind). Game files taken from mods are listed in `<save folder>/mods-cache.txt`: once a mod is gone, the
game's own file is put back over its cached copy at the next start (the game never checks its cache again).
The quick menu's icons read `spr.afs` the same way. The log names each file taken (`[MODS]`).

Sigma's air bow (`src/sigma_air_bow.c`): Ninja Gaiden Sigma's mid-air bow shots can come over as a mod made of
Sigma's own data, and the port knows the targeting kinds and the condition they use. Ryu's actions are
`ryu.chr`'s (cmn.afs #141): its section 4 is 17 tables, found by the offsets at its start ("parts", our name;
neither game names them). Part 0 has a record for each action, part 1 the ranges of action numbers, part 3
property records by key, part 6 the scripts that pick the next action, part 7 the groups (group n = a list of
actions in part 5), part 9 per action how it picks and aims at a target (byte +9, its low 7 bits: the targeting
kind, also our name) and when (byte +2, the condition), part 14 modifiers by action or group (type 6: a hit's
damage factor), part 15 the hit records. Sigma added targeting kinds 43 (the down shot's rolls, scored as the
draw), 44 (the first release, aimed the way Ryu faces), 45 (the other releases, aimed down), its 42 for the draw
(a target ahead of Ryu and near him preferred, gathered with the objects of type 0xD9), and condition 0x24 (the
record's reach covers a character target). The four functions that read them, `sub_0002CE50` (scoring),
`sub_0002F4D0` (gathering), `sub_0002FB40` (the type 0xD9 search) and `sub_0002DB20` (the walk through an
action's records), are copies of the lifted ones with Sigma's cases put in; Black's own data never uses these
numbers, so without a mod they do what the lifted ones do. What a mod changes, from PS3 Sigma's files:

- `ryu.chr`, the actions: Sigma's air bow actions (its 1814-1827) added as Black's 1526-1539 (part 0's records,
  part 1's range; Sigma's 1130, the air fall, is Black's 937). Sigma's groups 52 and 53 of them become Black's 134
  and 135 (new part 5 lists, part 7 entries). The scripts that start them from the Projectile button in the air
  (part 6: Sigma's list 1 #46 after Black's #40, list 2 #93 and #94 after Black's #67; Sigma's 1209 is Black's
  1008, 326/327 291/292, groups 70/71 68/69, and Sigma's test of its own 1861/1862 dropped); the game zeroes a
  script stored after part 6's table at load, so the table moves to the end of the file. Sigma's part 3 records
  for the new groups and actions (keys 10, 13, 19, 22, 28: the aim, the directions), and the part 9 records of
  1526-1539, their hit class 0xD0 being Black's 0x97. The tables that grow are copied to the end of the file and
  their offsets pointed there, and the old copies cut, or the file outgrows its allocation (below).
- `ryu.chr`, the targeting kinds: in part 9 the targeting kinds and conditions stay Sigma's, except the draw:
  Sigma's 42 becomes 49. Black's 42 drops the target (Ryu's 514, 516, 557...); Sigma moved that
  one to 49 to give the draw 42, and the mod makes the opposite swap, so every number means one thing in both
  games' data and Black's eight kind-42 records stay as they are. (Sigma's gathering picks kinds by a bit mask
  that stops at 48; Black compares each kind with one number, and never tells 42 from 49 but in the cases added
  here.) 46-48 are left free: Sigma's Rachel uses them.
- `ryu.chr`, the air damage (about 0.7 of a ground shot's): part 7 gets a group 136 of 1526-1539, and part 14
  Sigma's type-6 records for its group 125 (its air bow actions), their group number changed from 125 to 136 and
  put before Black's (the first match wins). The records for Sigma's own characters (types 112-133, objects in
  Black) and those no lookup reaches are left out. Part 15 and everything after it moves down, and every offset
  the game relocates (`sub_00033D60`) with it.
- The motions: Ryu's body in the bow's motion set `rs_bw.mot` (#12, Sigma's slots 1150-1175), the bow's own in
  `bow02.mtn` (#79, slots 150, 151, 155, 156, 160, 161, 165, 166, 170, 175), the arrow's in `arw02.mtn` (#81,
  slots 150, 156, 160, 166, 175; without them the arrow flies to the world's origin), and `ryu.mtn` (#22) the
  records that point at them with Sigma's events: only 1150, 1151, 1155, 1156, 1160, 1161, 1165 and 1166, the ones
  the actions use, and 11 stock records pointed at identical earlier ones, so that it stays within its size
  (below). Records 1151 and 1161, the down shots' releases, keep Sigma's motion event "13 1 8" (the arrow to
  action 0x15).
- `itemgrp` (cmn #302, #305, #329; live00 #3, #7, #12; all the same): the arrows (group 17) get Sigma's mode 8 ->
  action 0x15, action 0x15's record (action 1's), and its entry in the group's third table, command 0x4E with its
  third byte 1: the arrow's glow, as action 1's entry starts it (Sigma's has 0, and its down shots fly without it).
- `arw01/02/03.itm` (cmn #209-211): the table of scripts by the arrow's action gets entry 0x15 = entry 1's, the
  flight; without it the arrow stops in the air. `arw03.itm`, the bomb arrow, also gets damage entry 0x15 = 600
  with hit record 0 (without it the down shot's arrow hits for nothing; Sigma's hit record 3 has no counterpart in
  Black).
- `load_img.bin`: the new sizes of `ryu.chr` and the six `itemgrp` copies.

The limits: `ryu.chr` must stay within its allocation and its room in cmn.afs (0x40800), or in Mission Mode a
weapon swap breaks the weapon's sound bank; `ryu.mtn` within 1327104 bytes, or Mission Mode loads Ryu in a
T-pose; and every AFS name record's +44 must be its entry's own size, or the air bow's motions T-pose.

Save slots (`src/save_slots.c`): the game lists its saves by the number each name starts with ("2. CHAPTER 7
004:51" is No. 2, 1 to 30) and shows one save a number, so two saves of one number (copied in by hand, or left by
saving over a slot on Linux before 0.9.10) hid each other. At each start, of a number's saves the newest stays and
the others are moved, as they are, to `<save folder>/saves-not-shown`, from where a player can bring one back by
hand. Nothing is deleted or changed, and the saves are copied to `<save folder>/save-backup/<date and time>` before
the first move. The log names each (`[SAVES]`). `NGB_SAVE_SLOTS=0` leaves them as they are.

In the game's menus (main menu, Options, the pause menu and its tabs, message boxes) the mouse
points: the game's own cursor follows it onto the item under it (a press of the pad at a time,
so the game moves it as it would), a click there chooses it, a right click is B, the wheel
up/down, the side buttons the triggers. While a controller is the device in use it does
nothing in the menus; moving it makes the keyboard and mouse the device in use again. (`NGB_MOUSE_LOG=1` shows what it finds.)

The button prompts ("Select", "Back") can be clicked: the button they show. Esc is B (back) in
the game's menus.

The main menu has no Ranking (Xbox Live's scoreboards, gone; choosing it sent the game to the
dashboard's account setup, which closed the program): it reads NEW GAME, LOAD GAME, MISSIONS,
ARCADE NINJA GAIDEN, MOVIE THEATER, OPTIONS, RECOMP SETTINGS, EXIT GAME, as NG2's title menu. And Options > General Settings no Flag
Select (the country the scoreboards wanted) -- `src/main_menu.c`; `NGB_KEEP_RANKING=1` keeps
both.

Total Play Time: saves made by builds before the clock fix hold the 999:59 cap (the PC's uptime
was counted); such a total is started again from 0 when loaded (`src/playtime.c`).

The environment still overrides the file, for testing: `NGB_WIDESCREEN=0|1`,
`NGB_FULLSCREEN=0|1`, `NGB_VSYNC=0|1`, `NV2A_SCALE=n`, `NV2A_SHOW_FPS=1`,
`NGB_NO_SETTINGS=1` (skip the screen), `NGB_AUDIO=0` (mute). `NV2A_FPS_LOG=1` prints the
FPS counter to stderr, and `NV2A_FPS_LOG=/path/to/file` appends it to that file (on a Steam Deck:
`NV2A_FPS_LOG=/home/deck/ngb-fps.txt %command%` as the launch options). `NV2A_EARLY_PRESENT=1` shows a finished frame before the title flips to it
(a refresh less latency); off by default, because on a busy frame it made the rate fall to 40-50.
`NV2A_REFRESH_HZ=n` runs the emulated display at n Hz (testing only: the game steps its logic
once a frame, so at 120 it plays at double speed).
The game measures its own GPU load: a callback it puts at the end of each frame's push buffer (0x30E060)
records how far into the frame the GPU got there, and over 94% the game lowers its quality level, which
swaps Ryu's shadow map for the round shadow under him (sub_001D5E30). The emulated GPU only reads the
push buffer while the renderer draws, so that callback reports no GPU time (`ngb_gpu_frame_reached`,
src/d3d/d3d.c); on some PCs it got there late now and then and the shadow came and went (#50).
Graphics > Lower Detail Under Load keeps the game's measurement, which on a slower PC steadied the frame
time (#114); `NGB_GPU_LOAD=1` or `0` overrides the setting.

The game draws each frame from render lists it builds as trees of nodes, all cut from one pool of
768 (src/render_list.c). When the pool is used up a node is silently left out, and the HUD, the 2D
layer and the screen effects go in last: in a fight with enough enemies, blood and sparks for 768
nodes before them, the HUD disappeared for the busiest ten or twenty frames of a multi-kill, its
sprites piling up until a quieter frame drew them all at once (#96). sub_00308BF0, the allocating
insert, gives out 4096 more nodes of ours after the game's; `NGB_NODE_POOL=0` keeps the game's limit.
The weapon-hit sparks are lines the game draws 2.7 to 3 pixels wide; `NGB_SPARK_WIDTH=0.5` (0.1 to 1)
makes them thinner, never under a pixel (#117).

The Techniques list (sub_001EAA10) draws a move's icon by its number less 2, or less 12, and jumps past the draw
on a negative result (`js` at 0x001EADC8, reached from both subtractions). The lifter had no flag state for a
jump reached from two different instructions and compiled it as never taken, so every plain move drew the
sprite before the first icon (#231). A join of result-writing instructions on one register now answers its
zero and sign from the result each published (xboxrecomp `tools/recomp/translator.py`,
`_merge_result_snapshot`); 137 other jumps in the game's code still take that fallback.

Graphics > Frame Interpolation (experimental, #226; setting 45, `frame_interpolation` in settings.ini: 0 off,
1 Full Rate, 2 Half Rate, 3 2x; `NGB_INTERP=n` over it) shows pictures made between the game's 60 frames a
second (src/d3d/gpu/threaded.cpp, on the Multithreaded Renderer's recording, which it turns on). Each frame's
commands are kept; at its present every draw is paired with the last frame's draw of the same things (shaders,
textures, vertex buffer, range, which of the frame's targets), several of one kind by nearness, and the
commands are drawn again with each pair's matrices and shader constants part of the way: worlds number by
number (turned along the arc past 60 degrees a frame, where the lerp would shrink them), the view's turn and
the camera's place apart, texture scrolls and fades too. Meshes the game moves on the CPU (Ryu's cloth), whose
two vertex buffers take turns, have their vertices kept and lerped. The replay has render targets of its own,
so an effect building on its last picture (motion blur) steps once a frame in each. A camera cut (a turn over
30 degrees or a move over 3 units in a frame), or a frame with under half its draws paired, gets none. Full
Rate makes one picture each refresh (the refresh rate over 60, rounded down, four at most), Half Rate each
second one, 2x one between frames; under 120 Hz none. The frame's own picture is held and the pictures are
shown in turn by a pacer thread (present_sdl.c), which costs up to a frame less one picture's share of
latency. `NGB_INTERP_LOG=1` logs the pairing, `NGB_INTERP_T=1.0` draws each replay as the frame was (a test:
the two pictures must be the same).

Display > Frame Rate (experimental; setting 65, `frame_rate` in settings.ini: 0 60 FPS, 1 120 FPS (Fixed), 2 Variable
(VFR); `NGB_NATIVE=n` over it) runs the game's own renderer more than once a tick (`src/native_fps.c`), with or without
the Multithreaded Renderer; it and Frame Interpolation turn each other off. The game's objects put their matrices in a
table (0x957100, 64 bytes each, the count at 0x977108) and themselves in render lists, which sub_00308CE0 walks and
sub_00308AA0 empties. Before they are emptied the lists are walked again for each extra picture, with the table's
matrices and the camera's put part of the way from the last tick to this one (t under 1) or on past it (t over 1). The
last walk is the game's own, as it frees the HUD's sprites; the table is put back after it.

The table has no names, so its matrices are paired with the last tick's by their order, a part also by its place next to
the part before it (in a somersault every part is far from where it was). They are blended along straight lines, which
keeps joints together, over 60 degrees along the arc; a body with a part that turned over 120 degrees (a landing) is not
blended. The normals have a matrix of their own that only turns, or highlights would go white. Ryu's cloth, moved on the
CPU, has its vertices blended, and the shadow its matrices. Past the tick, the camera reads the stick or mouse
again just before the picture is drawn. A camera cut gets no pictures between.

120 FPS (Fixed) shows the tick's own picture at once and one at t = 1.5 half a tick later. Variable shows as many as the
display does, up to 240, whole number a tick or not (165 Hz: two for one, three for the next), or 120 a second with VFR
FPS Limit (setting 66, `vfr_fps_limit`: 0 Match Refresh, 1 120 FPS; `NGB_VFR_CAP=<fps>` over it); from 70 Hz up.
src/d3d/gpu/vfr_pace.h puts the pictures on a grid of the display's period and gives each its t by its place in the
tick's window, 0.7 of a tick ahead (`NGB_VFR_AHEAD=0..1`), so a tick is there whole about 5 ms after it could be. The
grid never follows the time measured between presents. Pictures there is no time for are left out, or made for each second
(third...) slot only, or none, and the rest tried again after 5 s, then 10, up to a minute.

Each extra picture has render targets of its own, so motion blur steps once a tick in each; what the game draws once
(the shadow's picture, the screen copied as an item's box opens) is read from whichever picture drew it last.
`NGB_NATIVE_LOG=1` logs the pairing and the times every 300 ticks, with how much of each walk of the scene the thread ran
and how much it waited for the game's other threads ("own/extra walks", #369; the slow ones again on a line of their own, with where in the tick they were), `NGB_NATIVE_T=<t>` fixes t at 120 FPS (a test),
`NGB_FRAME_RATE_REPLAY=1` makes the pictures as 1.2.0 did, by Frame Interpolation's replay (`NGB_INTERP=4` is its
Variable); `tests/vfr_pace_test.cpp` runs the pacing alone.

Display > Keep 60 FPS (setting 58, `keep_60fps` in settings.ini, off by default; `src/keep_60fps.c`, #193). The
game's logic runs in ticks of 1/60 s, sub_0030C9D0 running MEM32(0xD21E70) of them a frame. A few scenes ask for
two a frame with a presentation interval of two (0x97767C = 5), the game's own 30 FPS at full speed: an object's
state on map 0x10 (sub_0005C640, by #193 the engines Ryu hits in Chapter 3), parts of some in-game cutscenes and two
camera moves. With the option on a frame runs one tick and the interval stays one, every tick shown; the game's
requests are left alone, so turning it off goes back to the half rate. Ryu's death before Game Over is slow
motion (each frame held two vblanks by sub_00312D90), not a half rate, and stays as it is.

## The renderer

The game is drawn by a renderer that implements its Direct3D calls on Vulkan (`src/d3d`,
`docs/renderer.md`; its shader translation, vertex and texture code come from TGP482's
[SCDA-XBERecomp](https://github.com/TGP482/SCDA-XBERecomp) /
[Xbox-XBERecomp](https://github.com/TGP482/Xbox-XBERecomp), MIT). xemu's NV2A
emulation still runs the GPU's command stream (the game's fences and vertical blanks come from
it) but draws nothing; the renderer draws on the same Vulkan device and the same window, so the
settings and the FPS counter work as before. Render resolution, texture filtering
and shadow resolution apply to it. It needs Vulkan 1.3's dynamic rendering and synchronization2
(or those as extensions of an older driver); without them the game says what is missing and ends (#47).
Push descriptors are used where the driver has them, else a descriptor set per draw (#159).

`NGB_RENDERER=xemu` draws with xemu's NV2A renderer instead, as before (on Steam:
`NGB_RENDERER=xemu %command%`). `NGB_RENDERER=mirror` keeps xemu drawing and showing the game
and renders with the new one unseen, for comparing (`NGB_D3D_DUMP=dir` writes its frames).

Texture packs (#249): a PNG named by a texture's id in the `textures` folder beside the saves
(`%LOCALAPPDATA%\NinjaGaidenBlack\textures`, `~/.local/share/NinjaGaidenBlack/textures`,
`NV2A_TEX_REPLACE=dir` for another) is drawn instead of that texture, at its own size (the same
aspect ratio, at most 8192 a side), with mipmaps made for it when it is opaque or the game's texture had its own. `NV2A_TEX_DUMP=dir` writes each texture the game uses, once,
as `<id>.png`: the names to keep when editing or upscaling them. The id is a hash of the texture's
bytes, palette, format and size, so a texture the game changes as it plays is a new one. Plain 2D
textures only: not cube maps, the water's bump maps, nor linear (screen-sized) ones. A `<id>.dds` is taken the same
way, over a PNG of the same id, with the mipmaps it has: DXT1/3/5, BC7 (a DX10 header's, format 98 or 99) or plain
32-bit. The compressed ones stay so on the GPU; one without BC formats gets them decoded (`src/d3d/vk/pack_loader.cpp`,
`src/bc7.c`). The two
renderers name textures differently; xemu's has its own packs.

Graphics > Menu Resolution (setting 67, `menu_resolution` in settings.ini: original or high; #356). The pause menu's
Settings and Exit pages are drawn by `src/pause_tab.c` into 256x128 tiles in the game's memory, which has no room for
larger ones. With High the pages are drawn at twice the size: the plates from the texture pack's pictures when it has
them, else the game's enlarged. The letters
are the game's font or the pack's in both. The tile keeps a smaller copy with a mark in its first texel, and
`ngb_texture_hd` (`src/d3d/vk/backend_textures.cpp`) draws the large picture for as long as the mark is there. RECOMP
SETTINGS' Controls panel and the "Settings" tab's own plate stay as they were (Exit's plate, made from the game's Item
and Exit plates so that it fits beside it, #385, is made from the pack's when a pack that has both is on). `NGB_PAGE_LOG=1` logs how long each drawing
of a page took.

## Bring-up tools

- `kill -USR1 <pid>` prints the guest thread's host backtrace (every lifted function
  is a named `sub_XXXXXXXX`) and its guest registers. It needs no ptrace, so use it
  instead of gdb: gdb swallows the TF single-steps that the register traps depend on.
- `RECOMP_WATCHDOG_SECS=N` dumps guest state and exits after N seconds.
- `tools/feedback.sh [secs]` runs an instrumented build, records every
  indirect-branch target it reaches, reseeds function detection and regenerates.
  Run it after the game reaches new code.
- `XBOX_LOG_LEVEL=4` and `RECOMP_KERNEL_LOG_BUDGET=100000` give a full kernel and
  file trace.
- `-DNGB_OPT_LEVEL=-O3` builds every target at another level (`-O2` by default; on the attract demo -O3
  measured no different). `-DNGB_PGO=generate` builds a profile-recording binary: a training run writes
  `$LLVM_PROFILE_FILE` when stopped with SIGINT or SIGTERM; `llvm-profdata merge` the runs and build with
  `-DNGB_PGO=<file.profdata>` (the same clang version). Measured on the attract demo: about 4% less CPU,
  not used for releases (each toolchain needs its own profile, and its compiler's choices in code the
  training never ran are untested: one read a GPU register with a `bt` the MMIO decoder lacked).

The defaults in `bringup_defaults()` (`src/main.c`) stand in for hardware that isn't
modelled yet. Each one should disappear when the real thing exists.
