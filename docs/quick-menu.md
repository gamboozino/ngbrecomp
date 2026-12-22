# Quick menu maintenance

Quick Menu 0.13 uses an NG2-style category menu, ordered from top to bottom:
Ninpo, Ranged Weapons, Melee Weapons and Consumables. The spear gun stays
under Melee Weapons. All art
and sounds come from Black; the camera fixes are a separate modification.

With the menu closed, Up always opens Melee Weapons and Down always opens
Consumables, regardless of the last category used. The same applies to the
actions' keyboard bindings (Up/1 and Down/2 by default). Left/Right (including
rebound Previous/Next actions) open Melee Weapons on the card before or the next
one at once (held, they keep stepping, as inside the menu); in play the game
does nothing with the d-pad. Once open, Up/Down changes
category (stopping at the first and last) and Left/Right the card, a press going round; held, Up goes to Melee
Weapons and Down to Consumables, and Left/Right step on to the first or last card
and stop there; A confirms and B cancels. A weapon or Ninpo confirmed closes the menu
once the game has loaded it (it stays up, taking no input, through the load); a
consumable used with Quick Menu Pause on leaves it open, so several can be used in a row (#200). Each category lists its entries in the pause menu's order (the
game's: the inventory's slots, sorted by each descriptor's byte 0x26, 0x0017E560). Up and Down stop at the first and last category (the folded card and arrow past
the end not drawn); `NGB_QUICK_WRAP=1` goes round instead. Each category opens on the equipped weapon
or the last item used, as every Ninja Gaiden's own. Keyboard defaults are Up/Down (also 1/2), Left/Right, Enter and
Escape/Backspace. The six actions are rebindable in Controls. Existing
profiles keep their original four bindings; new confirm/cancel actions get
their defaults. The old `quick_weapons` / `quick_items` keys now mean
Category Up / Category Down. Do not migrate them by overwriting user choices.

With Quick Menu Pause on, opening is allowed during an action, as NG2's: the
menu comes up at once, and the native inventory gate `0x00166BD0` is checked
every guest frame; until it allows selection -- however long that is: a combo
finishing -- the world continues, no pause is acquired and the menu reads no
input at all, every button (A and B, the d-pad, the keyboard's keys) the game's,
so the combo goes on. Once ready, gameplay is held and the menu takes its
controls. With it off, the menu opens only once the gate allows selection: a
press waits 250 ms for it, then is dropped. Open, it leaves gameplay live, and
another action can make it wait again. A press while waiting is
discarded, including one held across the transition. A bow aimed in the
first-person view (Ryu's action kind 0x73, and 0x74 a shot from it), where the
game allows no menu for as long as it lasts (#76), opens none (the first-person
look, which leaves his action alone, allows one), and a menu waiting closes as
it comes up (an attack
cancelled into aiming). So does an Essence or Ultimate Technique, as NG2's: from
the charge's start through the lunge and the technique (`src/ut_charge.c`: a
release out of a charge that had a level); a hold-Y attack let go uncharged is
any attack. The bow held (Ryu's motion, +0x2788, 1311-1313) opens none
either, cancelled into from an attack or not, as NG2's; a tap's draw and shot
(1300-1305, 1314-1319) and the bow lowered (1306-1310) are any attack. A Ninpo's
charge opens none and closes a menu waiting (motion 1500, the charge before 1501's
release; 1504 to its frame 160 and 1516 to its 176, where their records start the
release's effects: the game's frame of the motion, u16 at +0x1E0 of Ryu's
character data, from 1); its release, and the Fire Wheels' short cast (1502), are any
attack. A cutscene's closing cross-fade (0xC0611C bit 0) opens none.
An in-game cutscene starting (the event runner's state, 0x8D3A50) closes it too,
and so does Ryu taken by a script: out of the player's hands (0xD6A10A 0) by
the script command 82.10C (`sub_002DE280`, kept in `src/quick_select.c`: a
trigger box's name card, even mid-roll, a door, a lift), or walked by it
(action 0) or opening a chest or a door (kind 0x4E, 0x67), the camera turned
to it. Not every cutscene clears that flag: the event check stays. Some attacks clear that flag too, in their own actions and
the recovery's idles: a menu waits through them. The world held for a moment (0xDB9AD5: a killing blow's
freeze) does not close a menu waiting. With Quick Menu Pause on, the menu opens during it and pauses once it
clears; with it off, the menu opens only with it clear, and the waiting and the blocks above are left out (the
menu follows the game's own gate, as before). With the pause off, a menu the game allows no pause for closes after
1 second, or it would leave the cards on screen with nothing working (#76). With it on, the menu waits with no limit,
as NG2's: through a long grab (Alma's) or a knock-down, pausing the moment it ends, so a restorative can be used
before the next blow (#360).
Host confirmation stays pending until the guest rechecks the gate; a stale
live-mode request leaves the menu open. Audio keeps its existing service.

The lower-left cross has a large selected card, smaller left/right entries
and folded category panels above/below. The 384 x 312 premultiplied layer
uses Black's `saveload.spr` etched panel, `mis_menu.spr` silver frame and
grey `cos_menu.spr` Costume Selection arrows. Weapon/item textures retain
their full native glow; quantities use native data. Selected weapon/item
names, level text, the waiting-for-action message and empty-category labels
are not displayed. An empty category keeps its blank card and normal
navigation/cancel behavior; confirmation requires an owned entry.
No NG2 artwork is used.

The native paper inside each card is tinted to 44.89% of its original RGB
brightness (two successive 33% reductions), preserving its alpha. Frames,
icons, arrows and quantities are drawn afterward with their own colours.
The runtime tint changes no game asset file.

RECOMP SETTINGS -> Gameplay -> **Quick Menu** offers Off, 25%, 50%, 75%, 100%, 125%, 150%:
off by default, and otherwise the menu's size. It saves as `quick_menu_scale`
in settings.ini (a percentage, 0 for Off; missing or invalid values are Off;
a size saved before, in tens, is the nearest quarter). Off disables opening,
rendering, pause and modal input capture. Pending commands/open requests are
discarded and an owned pause reference is released, including when disabled
while open. Re-enabling does not turn an already held direction into an
opener. **Quick Menu Pause** is beside it (`quick_menu_freeze`, on by default).
The presenter scales the entire layer
uniformly around its lower-left anchor, including cards, icons, arrows and
quantities. The background effect still covers the game picture. Changing
scale does not resize render targets or alter the game's render resolution.

The menu slides up into place as it fades in (200 ms, eased out), and drops
back down as it fades out once closed (150 ms): up to 80 of the layer's pixels
below its place, scaled with it. Closed, it is drawn on from its last state
until it has faded; input and the pause end at once. The fade is applied to the
premultiplied layer on the CPU (`quick_ui.c`, `ngb_quick_motion`); the slide is
the presenter's viewport. The background effect follows the pause behind the
menu, as NG2's, measured in a recording of its own: a light blur (sigma 4 at
720 lines: the Gaussian at half its steps) down to 0.58 of the brightness, in
and out over 10 frames each (167 ms), in a straight line.

It takes the frame out of focus in steps -- the frame, then it at a half, a
quarter and an eighth its size (filtered blits), then a Gaussian blur at 640 x 360
-- the strength a place along those five: the step there drawn over the frame
whole and the next over that by the rest, each as dim as the strength has it
(the shares and the dimming are the blend's constant colour). The small steps are
drawn back large through a cubic B-spline (four linear taps), not linearly: at
1440 lines that is four times each way, and linear left the small picture's grid
as a staircase along bright edges such as a blade. The
blur grows with the darkness, with no sharp picture showing through it.

The blur goes under the HUD, in the game's own picture. After a frame with no 3D
(a load's held picture, all 2D), it goes at the draw count of the last frame
that had 3D. Through a weapon's load the strength is kept (and the load marked
held): no background is put over a frame with no 3D -- the held picture has it
already -- while the first frame after the load, drawn knowing only the frame
before's state, is blurred under its HUD like any other.
The blur's place is near the frame before's last 3D draw by count, or sooner, at
the first small 2D draw (under a quarter of the screen: not the game's
full-screen colour and glow, which can come amid the 3D) this frame with the
same box as one of the HUD pieces (after the 3D) seen in the last two
seconds -- not the frame before's alone: a weapon's load's own frames, its held
picture or the long wait's, are not play's, and the first frame after it
matched none of theirs. With the game going, the counts vary, and a frame
with fewer draws before its last 3D had the blur after some
of its HUD (the health bar's fill dimmed, the projectile's count blurred, for
a frame).
By the count it goes only at a 2D draw into the picture, the first within 8
of the count: after the 3D the game makes its glow from the picture into
small targets, then draws it over the screen, then the HUD. A frame with a 3D
draw more than the frame before had the blur before the glow was made (the
glow made from the dimmed picture: a dull frame now and then as the menu
went), and the first frame after a load, with fewer, had it after the glow
was drawn (dimmed with the world).

Only when Quick Menu Pause has unlocked does a GPU pass lightly blur and
dim the background. Waiting for an action and Pause Off bypass that pass.
The menu is drawn afterward and stays sharp. The pass blits the current
display copy to at most 1920 wide, averages it into a 640 x 360 image (each
small pixel the whole area it covers, so nothing shimmers), blurs that with a
Gaussian across and down, and draws it back as above. It never reads the frame back to the CPU or waits for the whole
GPU to idle.

## Integration points

- `quick_select.c`: the replacement of the game's pause-check function
  `0x00166960`. The original check remains in that file. Its addresses refer
  to the retail Xbox game's virtual memory, not to the host EXE's layout.
  The installer verifies the retail XBE sections; the mod also checks its
  task-table and inventory assumptions before opening. Unknown layouts or
  renderers leave the quick menu disabled.
- `quick_ui.c` / `quick_select.h`: host input snapshots, carousel state and
  a small transparent premultiplied layer. The event thread polls physical
  controllers independently of Black's logical controller-slot assignment.
- `d3d/vk/quick_menu.inc`: the GPU layer pass. `backend.cpp` owns its image
  and sampler, and invokes it once on the completed display copy. It also
  owns the pause-only background scratch image. These passes use
  the renderer's upload ring, frame fences, pipeline and shader helpers.
  It does not read back the game picture or wait for the whole GPU to idle.
- `bindings.c/h`: six appended actions, preserving the existing action IDs
  and setting names. Keyboard and controller gameplay filtering consumes
  only the physical controls assigned to quick actions while the menu owns
  them. Existing combat bindings are retained when quick actions are rebound.
- `launcher.c/h` stores the percentage and shares its stepping/validation
  between both settings menus. In `ingame_menu.c`'s `ngb_pc_setting`, 19 is
  Quick Menu Pause and 20 the Quick Menu size (18 is Bloom).
- `main.c`: polls the host input; `ingame_menu.c` forwards SDL events. `cheats.c` invokes
  the guest state guard at frame end. `pc_menu.c`, `pause_tab.c`,
  `launcher.c/h`, and `ingame_menu.c` expose the settings (the Gameplay page).
- `manual_functions.json` and CMake register the replacement and sources.

The saved pause key remains `quick_menu_freeze` for existing profiles; its
display name is **Quick Menu Pause**. Do not renumber persisted controls or
change this key as part of an upstream update.

## Pause and inventory contract

Selection with pause enabled, after the action gate unlocks, owns one reference on the native pause-depth
counter (`0xDB5A68`). Black's main loop suspends its gameplay tasks while
input, rendering and music keep their normal cadence. Closing releases only
that reference. No nested yield loop holds gameplay or a captured picture.

Weapon changes enter the native inventory resource transition `0x002FD820`,
queue the equip through `0x002EAA20`, and leave through `0x00166B90`. That
exit drains pending resources and restores world and player state. Selection
with pause disabled stays live; committing an equipment change still uses
this short native transition to protect shared model/world resources.
Projectile weapons and Ninpo use the same native transition, with the slot
read from Black's descriptor (classes 1/2/3, slots 0/1/2). No slot is inferred
from the UI category, including the mission spear-gun variant. Bow ammunition
comes from the native required-component list; an ownership count of one
must not appear as one arrow. Healing still excludes permanent upgrades.

Healing effects and inventory debit use the game's own routines. Successful
health/ninpo refill uses recovery sound `0xA1` / `0xA6` at volume `0x40`.
These are the inventory gauge's recovery effects. A successful weapon
selection or item use also plays confirmation sound 5. Opening the menu plays the cursor's
sound 1 and cancelling it (B, or F1) its back sound 3, the back sound as the pause
menu's Settings and Exit pages; opened by Left or Right it plays only the
card's navigation sound. Item recovery audio
follows confirmation by 100 ms, dispatched on a later guest frame without
delaying the effect or blocking gameplay/music. A rapid subsequent command
flushes the pending recovery before confirming the next selection; leaving
gameplay clears it. Weapon confirmation plays as the button is pressed, just
before the resource transition (NG2's; the effects play on through the load), and
choosing the weapon already equipped closes the menu as a cancel does, with the
confirmation alone (closed through the command's path, Ryu's run went back to its
first step). That transition quiets everything for its load, and a quick-menu swap
undoes it before the load's wait on the game's objects (up to a second and more on
the first swap), as NG2 plays on through a weapon change: the sound effects' stop
(0x001E38E0) is skipped, so a looping effect neither cuts out nor clicks; the
game's four streams (0x0031EE10) are let go again; the music streams' duck to 0.4
(0x0031F0A0) is held at full; and the picture of the screen shown under the HUD
while the world is away (0xBB4CA0, its opacity over black: faded to half over the
load, then to nothing over twenty frames after it, so the load and the world's
return were seen dimmed) is held whole, then dropped for the world at once. With
Quick Menu Pause the picture already holds the menu's blur and dimming (they are
made in the game's own picture, under the HUD), so the background effect is not
drawn over it while the menu is held for the load, and is taken up again, fading
out, as the menu closes. The exit's screen colour (0x003238C0: black at half,
fading out over 20 frames, 0xBB5660 on), a dark world coming back after the load,
is finished at once. 0x001E38E0 and 0x00168E50 (the last call before that wait, where
the rest is undone) are hand-written in `quick_select.c` for it. Confirming the
already equipped weapon also plays the tone without reloading its assets.
Each actual carousel step queues navigation sound 1 for the guest thread,
including held-button repeat. Opening, blocked movement with a single entry,
cancellation and failed use do not play confirmation/recovery audio.
Assets, including the Costume Selection arrow, are decoded from the player's
Black `spr.afs`; no game assets belong in a release or source archive.
The opacity-based picture bounds determine size and alignment only. Draw
the complete decoded texture: the faint glow around bottles extends beyond
those bounds and would otherwise end at a visible rectangular crop.

## Regression checks

When the quick menu or the code around it changes:

1. Use copied saves, a headless window, `SDL_AUDIODRIVER=dummy` and `NGB_AUDIO=0`
   (AGENTS.md). The menu reads the physical controller and the keyboard, so drive it
   with keys on the test display (Up/1, Down/2, Left/Right, Enter, Escape), not
   `RECOMP_PAD_LIVE`.
2. Verify both pause modes before/during/after selection: 60 Hz frame service,
   gameplay, held attacks/jump/projectile and movement, and no simulation catch-up.
3. Open during jumps, attacks and dashes: the action finishes before category
   changes, equip/use and optional pause unlock, and an early confirmation does not
   fire later. Equip melee/projectile weapons and Ninpo repeatedly; the model is
   visible and collision intact. Health/ninpo use plays the native sound and takes
   exactly one item. Check the title/loading/cutscene/native-menu guards and rebinding.
4. Inspect the composition at 4:3, 16:9, 16:10, 21:9 and 32:9, low and high render scales:
   blur/dimming only once the action ends with Pause On, never while waiting or with
   Pause Off, the menu sharp. Every Quick Menu size and Off, saved and reloaded. Off
   must not leave a hidden pause, draw, consume gameplay controls or run a pending
   confirmation.
