/*
 * pause_tab.c -- Settings, a seventh tab in the pause menu.
 *
 * The pause menu (Start in game) is menu 1 of the game's menu engine (see
 * src/pc_menu.c for the engine): page 0 is its row of tabs -- Weapon,
 * Ninpo, Item, Info, Map, Exit, rows 0-5 -- and choosing one opens that
 * tab's own page, whose rows the engine moves over and whose handler draws
 * it. The tab row itself is drawn by sub_0020CDA0 from two lists of sprite
 * ids (the plates and the glowing label of the chosen one) at x positions
 * from a table, sub_00182240 saying how many there are.
 *
 * Here the tab row gets a seventh tab, Settings, before Exit: a row like
 * Exit's but doing nothing when chosen (so the engine opens no page of its
 * own for it). On it, A gives its page the pad -- the recomp's settings
 * (src/ingame_menu.c's ngb_pc_setting) in three categories, Graphics,
 * Display and Startup, on a strip at the top as the game's own tabs have
 * theirs: left and right on the strip choose one, up and down move between
 * it and the category's rows, left, right or A change a row -- and B gives
 * it back; meanwhile the game sees no pad (src/ingame_menu.c,
 * ngb_pause_tab_key). NGB_NO_SETTINGS_TAB=1 leaves the six tabs. Its
 * sprites are ours: the plate is the game's own Exit plate, read from the
 * player's copy at run time, with the lettering taken off and "Settings"
 * put on in a similar typeface (EB Garamond, SIL Open Font License, built
 * in); the page is
 * drawn into a texture of ours in the menu's colours, in the game's own
 * menu letters (Liberation Serif, the same licence, until they are loaded). The game draws them all as it draws its own: through its
 * sprite list, sized and faded with the rest of the menu.
 *
 * The five functions after this are the lifted ones (listed in
 * src/manual_functions.json, so the pipeline leaves them out) with each
 * change marked "Settings:". When the textures cannot be made -- the Exit
 * plate not where it was, or not in a format read here -- the menu is the
 * game's own, six tabs.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xbox_memory_layout.h"   /* xbox_HeapAlloc, xbox_ContiguousAlloc */
#include "launcher.h"                 /* ngb_vsync_name, ngb_vsync_step */

/* Rounding inline: built for any x86-64 (no SSE4.1), lroundf, floorf and floor were calls into the C library, made
 * for each texel of the page (and the letters' rasterizing), and drawing it took two frames */
static inline long ngb_lroundf(float x) { return (long)(x >= 0 ? x + 0.5f : x - 0.5f); }
static inline float ngb_floorf(float x) { float t = (float)(long)x; return t > x ? t - 1 : t; }
static inline float ngb_ceilf(float x) { float t = (float)(long)x; return t < x ? t + 1 : t; }
static inline int ngb_ifloor(double x) { int t = (int)x; return t > x ? t - 1 : t; }
static inline int ngb_iceil(double x) { int t = (int)x; return t < x ? t + 1 : t; }
#define STBTT_ifloor(x) ngb_ifloor(x)
#define STBTT_iceil(x) ngb_iceil(x)
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define lroundf(x) ngb_lroundf(x)
#define floorf(x) ngb_floorf(x)
#define ceilf(x) ngb_ceilf(x)

extern const unsigned char ngb_font_tab[], ngb_font_body[], ngb_font_label[];
extern const unsigned int ngb_font_tab_len, ngb_font_body_len;

int ngb_pc_setting(int which);
int ngb_settings_size_count(int aspect);              /* src/launcher.c */
void ngb_settings_size_at(int aspect, int i, int *w, int *h);   /* src/launcher.c */
void ngb_pc_set_setting(int which, int value);
int ngb_pc_setting_default(int which);   /* src/ingame_menu.c */

#define PT_TAB      5             /* the tab's row: before Exit, which is 6 then */
#define PT_SPRITE   0x7F00        /* our sprite ids: plate, glow, page */
#define PT_TEX      0x516         /* our texture numbers (the game's end at 0x515) */
#define PT_N        3
#define DLG_SPRITE  (PT_SPRITE + 8)   /* the Are you sure? box: anywhere, not only the pause menu */
#define DLG_TEX     (PT_TEX + 8)

#define MENU_TABLES 0x42A280      /* the menu engine's pages, by menu */
#define PAUSE_PAGES 0x428E78      /* the pause menu's */
#define EXIT_PLATE  0x177         /* the Exit tab's plate sprite */

#define PAGE_W 450                /* the page, in the menu's 720x480: right */
#define PAGE_H 450                /* of the blade, under the tab row (only */
#define PAGE_X 250                /* its top 280 used) */
#define PAGE_Y 118
#define PAGE_TW 1024              /* its texture */
#define PAGE_TH 1024

/* ---------- the settings ---------- */

/* The settings, numbered as ngb_pc_setting has them. */
enum { S_RENDER, S_TEXTURE, S_SHADOW, S_DISPLAY, S_VSYNC, S_FPS, S_WINDOW, S_ASPECT,
       S_SKIP, S_LAUNCHER, S_MSAA, S_HEALTH, S_NINPO, S_ESSENCE, S_ALLDIFF, S_SCARABS, S_ALLCOST, S_EXTRACOST,
       S_GLOW, S_QUICKFREEZE, S_QUICKSCALE, S_INFITEMS, S_INFAMMO, S_POSAUDIO, S_HUD, S_AUDIOOUT,
       S_MISSIONS, S_ARCADE, S_MOVIES, S_LOADDETAIL, S_RTHREAD, S_INTERCEPT, S_ALLWEAP,
       S_ESSCHARGE, S_CUTSKIP, S_GPUDRV /* (Android, where both drivers work) */, S_RESPONSIVE, S_ALLARM, S_ALLSCROLL,
       S_ONEHIT, S_INSTANT /* Cheats' Instant Charge (src/ut_charge.c, #52; Cheats' Unlocks row was 40) */,
       S_HUDSTYLE, S_HUDASPECT, S_TALISMAN, S_CROSSHAIR, S_INTERP,
       S_UNUSED46 /* (taken, with no row: cheats_unlocked, src/ingame_menu.c) */, S_SHURIKEN,
       S_FOV = 51, S_BOSSNAMES, S_MENUASPECT,   /* Display's Field of View, Boss Names, Menus and Screens (#301) */
       S_SKIPDEATH, S_AUTOCHAPTER,          /* Gameplay's Skip Death Screen, Auto Chapter Screen (src/death_screen.c) */
       S_AUTOGUARD = 57,                    /* Cheats' Auto Guard (src/auto_guard.c, #142) */
       S_KEEP60 = 58,                       /* Display's Keep 60 FPS (src/keep_60fps.c, #193) */
       S_MUSICVOL = 60, S_SEVOL, S_VOICEVOL,   /* the game's own volumes (ngb_volume; 48-50 are the touch controls') */
       S_TEXPACK = 63,                      /* Graphics' Texture Packs (texpack.c, #344) */
       S_DEFAULTS, S_LOCKCHEATS,            /* not settings: a page's Default Settings, Cheats' Lock Cheats (A only) */
       S_COUNT };
#define IS_ACTION(s) ((s) == S_DEFAULTS || (s) == S_LOCKCHEATS)
#define IS_VOL(s) ((s) >= S_MUSICVOL && (s) <= S_VOICEVOL)

static const char *const s_label[S_COUNT] = {
    "Render Resolution", "Anisotropic Filtering", "Shadow Resolution",
    "Display", "V-Sync", "FPS Counter", "Window Size", "Aspect Ratio",
    "Skip Intros", "Settings at Startup", "Anti-Aliasing (MSAA)",
    "Infinite Health", "Infinite Ninpo", "Infinite Essence", "All Difficulties",
    "Golden Scarabs", "All Costumes", "Extra Costume", "Bloom", "Quick Menu Pause",
    "Quick Menu", "Infinite Items", "Infinite Projectiles", "Positional Audio", "HUD",
    "Audio Output", "Missions", "Arcade Ninja Gaiden", "Movie Theater", "Lower Detail Under Load",
    "Multithreaded Renderer", "Intercept", "All Weapons", "Essence-Only Charging", "Skip Any Cutscene", "GPU Driver",
    "Responsive Menus", "All Armlets", "All Scrolls",
    "One Hit Kill", "", "HUD Style", "HUD Aspect", "Talisman of Rebirth",
    "Bow Crosshair", "Frame Interpolation", "", "Shuriken Icon",
    [S_FOV] = "Field of View", [S_BOSSNAMES] = "Boss Names", [S_MENUASPECT] = "Menus and Screens",
    [S_SKIPDEATH] = "Skip Death Screen", [S_AUTOCHAPTER] = "Auto Chapter Screen",
    [S_AUTOGUARD] = "Auto Guard", [S_INSTANT] = "Instant Charge",
    [S_KEEP60] = "Keep 60 FPS",
    [S_MUSICVOL] = "Music Volume", [S_SEVOL] = "Sound Effects Volume", [S_VOICEVOL] = "Voice Volume",
    [S_TEXPACK] = "Texture Packs",
    [S_DEFAULTS] = "Default Settings", [S_LOCKCHEATS] = "Lock Cheats",
};
static const char *const s_help[S_COUNT] = {
    "Draws the game at a multiple of the console's resolution.",
    "Keeps textures sharp at an angle. Off: the console's filtering.",
    "The detail of the characters' shadows; 1x is the console's.",
    "A window, the whole screen, or a window without a frame.",
    "No tearing. Mailbox: least delay. FIFO: steadiest. Adaptive: a late frame goes at once.",
    "Frames per second, in the corner of the screen.",
    "The size of the window when not full screen.",
    "The shape of the picture and the window sizes offered.",
    "Starts at the title screen. From the next start.",
    "The settings screen before the game. From the next start.",
    "Smooths the edges of the 3D: 2x to 8x samples a pixel.",
    "Ryu's health stays full. For this session only.",
    "Ninpo is always ready. For this session only.",
    "As much essence as can be held. For this session only.",
    "Every difficulty at New Game, Ninja Dog to Master Ninja.",
    "All 50: Muramasa gives every reward. For this session only.",
    "Every costume at the Costume Selection, and three it never offers.",
    "Costumes in the game it never offers. From the next area.",
    "The game's glow around bright things, steady and even at any resolution.",
    "The game pauses while the quick menu is open (once Ryu's action ends).",
    "A d-pad menu of weapons, Ninpo and items (Up and Down open it), at this size.",
    "Healing items, talismans and jewels are not used up. For this session only.",
    "Shuriken, smoke bombs, arrows and spears are not used up. For this session only.",
    "Sounds placed around you. Console: as on the Xbox. Mixed: brighter, easier to place. Clear: by level only.",
    "The health and Ninpo bar, weapons and the rest drawn over play. Off: a clear screen.",
    "Speakers. Auto: 5.1 when the output device has 5.1 or 7.1 channels, else stereo. Needs a restart of the game.",
    "MISSIONS in the main menu without earning it.",
    "ARCADE NINJA GAIDEN in the main menu without earning it.",
    "MOVIE THEATER in the main menu without earning it.",
    "Eases off detail when busy, as on the Xbox; Ryu's shadow may flicker.",
    "Drawing on a thread of its own, for slower CPUs. Needs restart.",
    "Tap guard as a hit lands to turn it aside (the Hurricane Pack's move Black left out).",
    "Every weapon, at Level 1 or at its highest level, with its ammunition. Turned off, they are taken back.",
    "Holding attack no longer charges an Ultimate Technique: only absorbing essence does.",
    "Start skips any movie or in-game cutscene, watched before or not. Off: as on the Xbox.",
    "Phone: the phone's own Vulkan driver. Turnip: Mesa's, built into the app. Needs a restart of the game.",
    "Start at the title, in a cutscene's opening wait and after equipping in the pause menu works at once.",
    "Every armlet and band. Turned off, they are taken back.",
    "The Izuna Drop, Counter Attack and Guillotine Throw scrolls. Turned off, they are taken back.",
    "Any hit that hurts an enemy or a boss kills it. For this session only.",
    "",
    "Compact: the health bar, weapon and karma window smaller and nearer the screen's corners.",
    "Corrected: the HUD in its own shape on a wide screen, not stretched across it.",
    "Off: a Talisman of Rebirth is never used; at no health Ryu dies, the talismans kept.",
    "On: a dot in the middle of the screen while aiming a bow in first person.",
    "Experimental. Pictures between the game's frames, on a 120 Hz or faster display.",
    "",
    "On: the HUD shows the Shuriken or Windmill Shuriken when one is equipped.",
    [S_FOV] = "How much the camera shows in play, from top to bottom. 50 is the game's own (Original); the cutscenes keep it.",
    [S_BOSSNAMES] = "The boss's name by its health bar in a boss fight: over its middle or at its left.",
    [S_MENUASPECT] = "Corrected: the menus, chapter cards and other full screens in their own 3:2 shape on a wide screen, the sides filled.",
    [S_SKIPDEATH] = "After dying, Continue is chosen at once and the stage starts again, as NG2's option.",
    [S_AUTOCHAPTER] = "The chapter card and the text after loading go on by themselves, without a button.",
    [S_AUTOGUARD] = "Ryu blocks every hit he could block, as if Block were pressed. For this session only.",
    [S_INSTANT] = "Ultimate Techniques charge at once, to the strongest the weapon has. For this session only.",
    [S_KEEP60] = "On: the scenes the game shows at 30 FPS, such as the airship engines' sparks, shown at 60. The game's speed is the same.",
    [S_MUSICVOL] = "Sets the music volume.",       /* (the game's own words, OPTIONS' Audio Settings) */
    [S_SEVOL] = "Sets the sound effects volume.",
    [S_VOICEVOL] = "Sets the voice volume.",
    [S_TEXPACK] = "Uses custom textures from the textures folder. Off: the game's original textures.",
    [S_DEFAULTS] = "Every setting on this page as it was at the first start.",
    [S_LOCKCHEATS] = "Turns every cheat and unlock off, and hides Cheats until \"Do you want to use cheats?\" "
                     "in RECOMP SETTINGS is answered Yes again.",
};

/* The categories: the strip's words, their rows. */
#define CATS 6
#define CAT_ROWS 19
#define CAT_CTL 5                 /* Controls: the bindings' list (src/bindings.c), not settings */
#define CAT_CHEAT 4
/* Gameplay: optional changes to how the game plays (off unless chosen; docs/quick-menu.md) */
static const char *const s_cat_name[CATS] = { "Graphics", "Display", "Sound", "Gameplay", "Cheats", "Controls" };
static signed char s_cat_rows[CATS][CAT_ROWS] = {   /* (GPU Driver taken out where not offered: ngb_pause_tab_init) */
#ifdef __ANDROID__
    { S_RENDER, S_TEXTURE, S_MSAA, S_SHADOW, S_GLOW, S_LOADDETAIL, S_RTHREAD, S_GPUDRV, S_TEXPACK, S_DEFAULTS, -1 },
#else
    { S_RENDER, S_TEXTURE, S_MSAA, S_SHADOW, S_GLOW, S_LOADDETAIL, S_RTHREAD, S_TEXPACK, S_DEFAULTS, -1 },   /* -1 ends a page shorter than CAT_ROWS */
#endif
    { S_ASPECT, S_WINDOW, S_DISPLAY, S_VSYNC, S_INTERP, S_KEEP60, S_FOV, S_FPS, S_HUD, S_HUDSTYLE, S_HUDASPECT, S_MENUASPECT, S_SKIP,   /* (Boss Names: not yet) */
      S_DEFAULTS, -1 },
    { S_MUSICVOL, S_SEVOL, S_VOICEVOL, S_POSAUDIO, S_AUDIOOUT, S_DEFAULTS, -1 },
    /* (no Talisman of Rebirth: equipped from the item page, src/talisman.c) */
    { S_QUICKSCALE, S_QUICKFREEZE, S_INTERCEPT, S_ESSCHARGE, S_CUTSKIP, S_RESPONSIVE, S_CROSSHAIR, S_SHURIKEN,
      S_SKIPDEATH, S_AUTOCHAPTER, S_DEFAULTS, -1 },
    /* (the unlocks on Cheats' own page, which scrolls: no page of their own) */
    { S_HEALTH, S_NINPO, S_ESSENCE, S_SCARABS, S_INFITEMS, S_INFAMMO, S_ONEHIT, S_AUTOGUARD, S_INSTANT,
      S_ALLDIFF, S_ALLCOST, S_MISSIONS, S_ARCADE, S_MOVIES, S_ALLWEAP, S_ALLARM, S_ALLSCROLL, S_DEFAULTS, -1 },   /* (Lock Cheats: RECOMP SETTINGS' only) */
    { -1 },
};

#include "bindings.h"
#include "input/xinput_xbox.h"   /* (XBOX_BUTTON_*: the buttons the prompts picture) */
/* The list's rows: first the settings (#274: below the actions they went unseen) -- On/Off rows: Invert Camera
 * X and Y (the third-person camera, #26), Invert First-Person X (#33, #63; its up/down is the game's own 1st
 * Person Camera Control), Start in Third Person (#23), D-Pad Camera While Charging (#150), then Camera
 * Sensitivity -- the camera's together --, Mouse Aims the Bow (On/Off, setting 56: the mouse's, after its speed),
 * Right Stick Aims the Bow (On/Off, setting 59, #140);
 * Start+Back Reset (On/Off too), Button Prompts and Button Resolution; then the actions, from CTL_BIND0 (action = row -
 * CTL_BIND0); then Default Controls */
#define CTL_INVX 0
#define CTL_MOUSE 5               /* Camera Sensitivity: a value, Left / Right (#67); 4 is D-Pad Camera While Charging (#150) */
#define CTL_BOWAIM 6              /* Mouse Aims the Bow (#218): an On/Off row, settings.ini's (src/camera.c) */
#define CTL_STICKAIM 7            /* Right Stick Aims the Bow (#140): an On/Off row, settings.ini's (src/camera.c) */
#define CTL_RESET 8               /* Start+Back Reset (#195): an On/Off row after the camera's */
#define CTL_PROMPTS 9             /* Button Prompts: Auto, Xbox, PlayStation, Nintendo, PC (#113, #170) */
#define CTL_RES 10                /* Button Resolution: Original, High (src/bindings.c) */
#define CTL_BIND0 11              /* the first action's row */
#define CTL_DEF  (CTL_BIND0 + A_COUNT)
#define CTL_ROWS (CTL_DEF + 1)
#define CTL_IS_BIND(r) ((r) >= CTL_BIND0 && (r) < CTL_DEF)
#define CTL_TOGGLE(r) (((r) >= CTL_INVX && (r) <= CTL_INVX + 4) || (r) == CTL_RESET || (r) == CTL_BOWAIM || (r) == CTL_STICKAIM)
#define CTL_TOGGLE_K(r) ((r) == CTL_RESET ? 5 : (r) == CTL_BOWAIM ? 6 : (r) == CTL_STICKAIM ? 7 : (r) - CTL_INVX)   /* (its place in the two lists below) */
static const char *const s_ctl_toggle_name[8] = {
    "Invert Camera X", "Invert Camera Y", "Invert First-Person X", "Start in Third Person",
    "D-Pad Camera While Charging", "Start+Back Reset", "Mouse Aims the Bow", "Right Stick Aims the Bow",
};
static const char *const s_ctl_toggle_help[8] = {
    "Turns the third-person camera the other way left and right (play only).",
    "Turns the third-person camera the other way up and down (play only).",
    "Turns the first-person view the other way left and right (play only).",
    "After loading, the right stick turns the camera instead of looking in first person.",
    "While charging an Ultimate Technique the d-pad turns the camera; the left stick still aims the release.",
    "Holding Start and Back (Select) goes back to the title screen. Off: the game ignores it.",
    "Aiming a bow in first person, the mouse turns the aim directly, at Camera Sensitivity. Off: only the keys aim.",
    "Aiming a bow in first person, the right stick aims too. Off: only the left stick aims.",
};
static int ctl_toggle_get(int r)
{
    int k = CTL_TOGGLE_K(r);
    return k == 7 ? ngb_pc_setting(59) : k == 6 ? ngb_pc_setting(56) : k == 5 ? ngb_bind_soft_reset() : k == 4 ? ngb_bind_dpad_camera() : k == 3 ? ngb_bind_third_person_start()
         : k == 2 ? ngb_bind_invert(1, 0) : ngb_bind_invert(0, k);
}
static void ctl_toggle_flip(int r)
{
    int k = CTL_TOGGLE_K(r);
    if (k == 7)
        ngb_pc_set_setting(59, !ngb_pc_setting(59));
    else if (k == 6)
        ngb_pc_set_setting(56, !ngb_pc_setting(56));
    else if (k == 5)
        ngb_bind_set_soft_reset(!ngb_bind_soft_reset());
    else if (k == 4)
        ngb_bind_set_dpad_camera(!ngb_bind_dpad_camera());
    else if (k == 3)
        ngb_bind_set_third_person_start(!ngb_bind_third_person_start());
    else if (k == 2)
        ngb_bind_set_invert(1, 0, !ngb_bind_invert(1, 0));
    else
        ngb_bind_set_invert(0, k, !ngb_bind_invert(0, k));
}

static int cat_count(int c)
{
    if (c == CAT_CTL)
        return CTL_ROWS;
    int n = 0;
    while (n < CAT_ROWS && s_cat_rows[c][n] >= 0)
        n++;
    return n;
}

static void value_text(int row, char *out, size_t n)
{
    int v = ngb_pc_setting(row);
    switch (row) {
    case S_MUSICVOL:
    case S_SEVOL:
    case S_VOICEVOL: snprintf(out, n, "%d", v); break;
    case S_DEFAULTS:
    case S_LOCKCHEATS: snprintf(out, n, "%s", ""); break;
    case S_FOV: if (v) snprintf(out, n, "%d", v); else snprintf(out, n, "50 (Original)"); break;
    case S_BOSSNAMES: snprintf(out, n, "%s", v == 2 ? "Left" : v ? "Centered" : "Off"); break;
    case S_RENDER:  snprintf(out, n, "%dx %dx%d", v, 720 * v, 480 * v); break;   /* the game's 720x480 times it (#105) */
    case S_TEXTURE:
    case S_MSAA:    if (v > 1) snprintf(out, n, "%dx", v); else snprintf(out, n, "Off"); break;
    case S_SHADOW:  snprintf(out, n, v == 1 ? "1x (console)" : "%dx", v); break;
    case S_DISPLAY: snprintf(out, n, "%s", v == 2 ? "Borderless" : v ? "Fullscreen" : "Windowed"); break;
    case S_VSYNC:   snprintf(out, n, "%s", ngb_vsync_name(v)); break;
    case S_WINDOW: {
        int w = 0, h = 0;
        ngb_settings_size_at(v / 8, v % 8, &w, &h);
        snprintf(out, n, "%d x %d", w, h);
        break;
    }
    case S_ASPECT:  snprintf(out, n, "%s", v == 4 ? "32:9" : v == 3 ? "21:9" : v == 2 ? "16:10" : v ? "16:9" : "4:3"); break;
    case S_QUICKSCALE: if (v) snprintf(out, n, "%d%%", v); else snprintf(out, n, "Off"); break;
    case S_POSAUDIO: snprintf(out, n, "%s", v == 3 ? "Mixed" : v == 2 ? "Clear" : v ? "Console" : "Off"); break;
    case S_AUDIOOUT: snprintf(out, n, "%s", v == 2 ? "5.1" : v ? "Stereo" : "Auto"); break;
    case S_INTERCEPT: snprintf(out, n, "%s", v == 2 ? "Hurricane" : v ? "Black" : "Off"); break;
    case S_HUDSTYLE: snprintf(out, n, "%s", v ? "Compact" : "Original"); break;
    case S_GPUDRV: snprintf(out, n, "%s", v == 1 ? "Turnip" : "Phone"); break;
    case S_GLOW: snprintf(out, n, "%s", v == 3 ? "Off" : "On"); break;
    case S_INTERP: snprintf(out, n, "%s", v == 3 ? "2x" : v == 2 ? "Half Rate" : v ? "Full Rate" : "Off"); break;
    case S_HUDASPECT:
    case S_MENUASPECT: snprintf(out, n, "%s", v ? "Corrected" : "Stretched"); break;
    case S_ALLWEAP: snprintf(out, n, "%s", v == 2 ? "Max Level" : v ? "Level 1" : "Off"); break;
    case S_SKIP:
    case S_ALLDIFF:
    case S_ALLCOST:
    case S_MISSIONS:
    case S_ARCADE:
    case S_MOVIES:
    case S_LAUNCHER: snprintf(out, n, "%s", v ? "Yes" : "No"); break;
    default:        snprintf(out, n, "%s", v ? "On" : "Off"); break;
    }
}

static void change(int row, int step)
{
    int v = ngb_pc_setting(row);
    switch (row) {
    case S_MUSICVOL:
    case S_SEVOL:
    case S_VOICEVOL:
        ngb_pc_set_setting(row, v + 5 * step);        /* (0 to 100 in fives, no wrap) */
        break;
    case S_FOV: {                                     /* 50 (the game's: 0), 55 ... 100 */
        int d = (v ? v : 50) + 5 * step;
        d = d < 50 ? 100 : d > 100 ? 50 : d;
        ngb_pc_set_setting(S_FOV, d == 50 ? 0 : d);
        break;
    }
    case S_BOSSNAMES:
        ngb_pc_set_setting(S_BOSSNAMES, (v + (step > 0 ? 1 : 2)) % 3);
        break;
    case S_GPUDRV:
        ngb_pc_set_setting(S_GPUDRV, v != 1);
        break;
    case S_RENDER:
        v += step;
        ngb_pc_set_setting(0, v < 1 ? 10 : v > 10 ? 1 : v);
        break;
    case S_TEXTURE: {
        static const int steps[] = { 0, 2, 4, 8, 16 };
        int i = 0;
        while (i < 4 && steps[i] != v)
            i++;
        ngb_pc_set_setting(1, steps[(i + step + 5) % 5]);
        break;
    }
    case S_MSAA: {
        static const int steps[] = { 1, 2, 4, 8 };
        int i = 0;
        while (i < 3 && steps[i] != v)
            i++;
        ngb_pc_set_setting(S_MSAA, steps[(i + step + 4) % 4]);
        break;
    }
    case S_SHADOW: {
        static const int steps[] = { 1, 2, 4, 8, 10 };
        int i = 0;
        while (i < 4 && steps[i] != v)
            i++;
        ngb_pc_set_setting(2, steps[(i + step + 5) % 5]);
        break;
    }
    case S_DISPLAY:
        ngb_pc_set_setting(row, (v + (step > 0 ? 1 : 2)) % 3);
        break;
    case S_VSYNC:
        ngb_pc_set_setting(row, ngb_vsync_step(v, step));
        break;
    case S_QUICKSCALE:
        ngb_pc_set_setting(row, ngb_quick_scale_step(v, step));
        break;
    case S_POSAUDIO:
        ngb_pc_set_setting(row, ngb_positional_step(v, step));
        break;
    case S_GLOW:
        ngb_pc_set_setting(row, ngb_glow_step(v, step));
        break;
    case S_AUDIOOUT:
    case S_INTERCEPT:
    case S_ALLWEAP:                                   /* Off, Level 1, Max Level */
        ngb_pc_set_setting(row, (v + (step > 0 ? 1 : 2)) % 3);
        break;
    case S_INTERP:
        ngb_pc_set_setting(row, (v + (step > 0 ? 1 : 3)) % 4);
        break;
    case S_ASPECT:
        ngb_pc_set_setting(row, (v + (step > 0 ? 1 : ASPECT_COUNT - 1)) % ASPECT_COUNT);
        break;
    case S_WINDOW: {
        int n = ngb_settings_size_count(v / 8);
        ngb_pc_set_setting(row, v / 8 * 8 + (v % 8 + step + n) % n);
        break;
    }
    default:
        ngb_pc_set_setting(row, !v);
        break;
    }
}

/* ---------- pictures: RGBA (0xAARRGGBB) to and from the guest ---------- */

/* The console's texture layout: x and y bits interleaved, x first, the
 * longer side's left over at the top. */
static void swizzle_masks(unsigned w, unsigned h, uint32_t *mx, uint32_t *my)
{
    uint32_t bit = 1, m = 1;
    *mx = *my = 0;
    for (;;) {
        int more = 0;
        if (bit < w) { *mx |= m; m <<= 1; more = 1; }
        if (bit < h) { *my |= m; m <<= 1; more = 1; }
        if (!more)
            break;
        bit <<= 1;
    }
}

static uint32_t deposit(uint32_t v, uint32_t mask)
{
    uint32_t r = 0;
    for (uint32_t b = 1; mask; b <<= 1) {
        uint32_t low = mask & -mask;
        if (v & b)
            r |= low;
        mask &= mask - 1;
    }
    return r;
}

/* A texture of the game's (P8 or A8R8G8B8, swizzled) as RGBA; NULL if it
 * is neither. */
static uint32_t *read_texture(uint32_t hdr, uint32_t pal_hdr, int *w, int *h)
{
    uint32_t fmt = MEM32(hdr + 0xC), data = MEM32(hdr + 4) | 0x80000000u;
    unsigned kind = fmt >> 8 & 0xFF, lw = fmt >> 20 & 0xF, lh = fmt >> 24 & 0xF;
    uint32_t mx, my, *px;
    if ((kind != 0x0B && kind != 0x06) || lw > 10 || lh > 10)
        return NULL;
    if (kind == 0x0B && !pal_hdr)
        return NULL;
    *w = 1 << lw;
    *h = 1 << lh;
    px = malloc(sizeof *px * *w * *h);
    swizzle_masks(*w, *h, &mx, &my);
    for (int y = 0; y < *h; y++)
        for (int x = 0; x < *w; x++) {
            uint32_t o = deposit(x, mx) | deposit(y, my);
            if (kind == 0x0B) {
                uint32_t pal = MEM32(pal_hdr + 4) | 0x80000000u;
                px[y * *w + x] = MEM32(pal + 4 * MEM8(data + o));
            } else {
                px[y * *w + x] = MEM32(data + 4 * o);
            }
        }
    return px;
}

typedef struct {
    uint32_t hdr, data;           /* guest: the texture's header and texels */
    int w, h;
} GuestTex;

static GuestTex s_tex[PT_N];
static uint32_t s_dlg_def, s_dlg_entry;   /* guest: the box's sprite definition, texture entry */
static uint32_t s_entries;        /* guest: per texture {header, palette} */
static uint32_t s_defs;           /* guest: per sprite the game's definition */
static int s_ready = -1;          /* -1 not tried, 0 failed, 1 made */
static int s_enabled;             /* the engine's tables have the tab */

static int make_texture(GuestTex *t, int w, int h, uint32_t fmt_low)
{
    unsigned lw = 0, lh = 0;
    while ((1 << lw) < w) lw++;
    while ((1 << lh) < h) lh++;
    t->w = w;
    t->h = h;
    t->data = xbox_ContiguousAlloc((uint32_t)(4 * w * h), 4096);
    t->hdr = xbox_HeapAlloc(0x14, 16);
    if (!t->data || !t->hdr) {
        /* (none made, not half: a header kept with no texels, the next upload wrote them at address 0, over the
         *  game's own memory, and it crashed) */
        if (t->hdr)
            xbox_HeapFree(t->hdr);
        t->data = t->hdr = 0;
        return 0;
    }
    MEM32(t->hdr) = 0x40001;                         /* a texture, one reference */
    MEM32(t->hdr + 4) = t->data & 0x0FFFFFFF;        /* physical */
    MEM32(t->hdr + 8) = 0;
    MEM32(t->hdr + 0xC) = (lh << 24) | (lw << 20) | (1 << 16) | (0x06 << 8) | fmt_low;
    MEM32(t->hdr + 0x10) = 0;
    return 1;
}

static void upload(const GuestTex *t, const uint32_t *px)
{
    uint32_t mx, my;
    swizzle_masks(t->w, t->h, &mx, &my);
    /* (each column's place found once, not for every texel: a page of 1024 x 1024 took most of a frame, and it is
     * drawn again at each move of the cursor) */
    static uint32_t ox[4096];
    if (t->w > 4096)
        return;
    /* (and the renderer told of the write at once: it watches the texture's pages for writes, and found out by
     * a fault on each of the thousand of them) */
    extern void (*xbox_GuestDmaWriteHook)(void *host, size_t len);   /* xboxrecomp kernel_file.c */
    if (xbox_GuestDmaWriteHook)
        xbox_GuestDmaWriteHook((void *)XBOX_PTR(t->data), (size_t)4 * t->w * t->h);
    for (int x = 0; x < t->w; x++)
        ox[x] = 4 * deposit(x, mx);
    for (int y = 0; y < t->h; y++) {
        uint32_t oy = 4 * deposit(y, my);
        const uint32_t *row = px + (size_t)y * t->w;
        for (int x = 0; x < t->w; x++)
            MEM32(t->data + (ox[x] | oy)) = row[x];
    }
}

/* ---------- lettering ---------- */

static stbtt_fontinfo s_font_tab, s_font_body;

/* Or the game's own menu letters (once loaded): each byte a
 * sprite (the table at 0x430C48) cut from the font's textures, white with a
 * dark shadow; here only their white -- how much each texel is letter --
 * drawn larger, the capital px * 0.66 tall as the typeface's would be, each
 * letter as wide as its cell (the game spaces its text by them). */
#define GLYPH_MAP 0x430C48
static int s_game_font;
static struct { uint32_t tex; int w, h; float *ink; } s_gf[4];
static int s_ngf;
static float s_cap_top, s_cap_h;   /* the capital H, in texels from its cell's top */

uint32_t ngb_sprite_def(uint32_t id);

static int glyph_tex(uint32_t tex)
{
    for (int i = 0; i < s_ngf; i++)
        if (s_gf[i].tex == tex)
            return i;
    if (s_ngf == 4)
        return -1;
    uint32_t hdr = MEM32(0x8DBB28 + tex * 8), pal = MEM32(0x8DBB2C + tex * 8);
    int w, h;
    uint32_t *px = hdr ? read_texture(hdr, pal, &w, &h) : NULL;
    if (!px)
        return -1;
    float *ink = malloc(sizeof *ink * w * h);
    for (int i = 0; i < w * h; i++) {
        uint32_t c = px[i];
        float l = ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3.0f;
        float t = (l - 70) / 130;
        ink[i] = (c >> 24) / 255.0f * (t < 0 ? 0 : t > 1 ? 1 : t);
    }
    free(px);
    s_gf[s_ngf].tex = tex; s_gf[s_ngf].w = w; s_gf[s_ngf].h = h; s_gf[s_ngf].ink = ink;
    return s_ngf++;
}

/* Byte c's glyph: its texture (index into s_gf) and cell in texels. */
static int glyph(int c, float cell[4])
{
    uint32_t id = MEM32(GLYPH_MAP + 4 * (c & 255));
    uint32_t def = id ? ngb_sprite_def(id) : 0;
    if (!def)
        return -1;
    int t = glyph_tex(MEM32(def + 0x10));
    if (t < 0)
        return -1;
    cell[0] = MEMF(def) * s_gf[t].w;
    cell[1] = MEMF(def + 4) * s_gf[t].h;
    cell[2] = MEMF(def + 8) * s_gf[t].w;
    cell[3] = MEMF(def + 12) * s_gf[t].h;
    return t;
}

/* Once the font is there: the capital's place in its cell. */
static int game_font_ready(void)
{
    float c[4];
    int t = glyph('H', c);
    if (t < 0)
        return 0;
    int x0 = (int)c[0], x1 = (int)c[2], y0 = (int)c[1], y1 = (int)c[3], top = -1, bot = -1;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            if (s_gf[t].ink[y * s_gf[t].w + x] > 0.5f) {
                if (top < 0) top = y;
                bot = y + 1;
            }
    if (top < 0)
        return 0;
    s_cap_top = (float)(top - y0);
    s_cap_h = (float)(bot - top);
    return 1;
}

static float sample_ink(int t, float x, float y)
{
    int w = s_gf[t].w, h = s_gf[t].h;
    x -= 0.5f; y -= 0.5f;
    int X = (int)floorf(x), Y = (int)floorf(y);
    float fx = x - X, fy = y - Y, v = 0;
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            int xx = X + i, yy = Y + j;
            if (xx < 0 || yy < 0 || xx >= w || yy >= h)
                continue;
            v += s_gf[t].ink[yy * w + xx] * (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
        }
    return v;
}

/* One character of the typeface (coverage into m when m is given); its advance. */
static float ttf_char(uint8_t *m, int w, int h, const stbtt_fontinfo *f, int cp, float px, float sx,
                      float x, float base)
{
    float scale = stbtt_ScaleForPixelHeight(f, px);
    int adv, lsb, x1, y1, x2, y2;
    stbtt_GetCodepointHMetrics(f, cp, &adv, &lsb);
    stbtt_GetCodepointBitmapBox(f, cp, scale * sx, scale, &x1, &y1, &x2, &y2);
    int gw = x2 - x1, gh = y2 - y1;
    static uint8_t g[160 * 160];
    if (m && gw > 0 && gh > 0 && gw <= 160 && gh <= 160) {
        stbtt_MakeCodepointBitmap(f, g, gw, gh, gw, scale * sx, scale, cp);
        for (int yy = 0; yy < gh; yy++)
            for (int xx = 0; xx < gw; xx++) {
                int X = (int)floorf(x) + x1 + xx, Y = (int)lroundf(base) + y1 + yy;
                if (X >= 0 && Y >= 0 && X < w && Y < h && g[yy * gw + xx] > m[Y * w + X])
                    m[Y * w + X] = g[yy * gw + xx];
            }
    }
    return adv * scale * sx;
}

static float game_text(uint8_t *m, int w, int h, const char *s, float px, float sx,
                       float x, float base)
{
    float k = px * 0.66f / s_cap_h, x0 = x;     /* output pixels a texel */
    for (; *s; s++) {
        float c[4];
        if (*s == '&') {                         /* the game's letters have none (its cell is a quote mark) */
            x += ttf_char(m, w, h, &s_font_body, '&', px * 0.92f, sx, x, base);
            continue;
        }
        int t = glyph((unsigned char)*s, c);
        if (t < 0)
            continue;
        float cw = c[2] - c[0], ch = c[3] - c[1];
        float top = base - (s_cap_top + s_cap_h) * k;
        if (m && *s != ' ')                      /* (its cell is not blank) */
            for (int Y = (int)floorf(top); Y < (int)ceilf(top + ch * k); Y++)
                for (int X = (int)floorf(x); X < (int)ceilf(x + cw * k * sx); X++) {
                    if (X < 0 || Y < 0 || X >= w || Y >= h)
                        continue;
                    float u = c[0] + (X + 0.5f - x) / (k * sx), v = c[1] + (Y + 0.5f - top) / k;
                    if (u < c[0] || u > c[2] || v < c[1] || v > c[3])
                        continue;
                    float a = sample_ink(t, u, v);
                    uint8_t b = (uint8_t)lroundf(fminf(a, 1.0f) * 255);
                    if (b > m[Y * w + X])
                        m[Y * w + X] = b;
                }
        x += cw * k * sx * (*s == ' ' ? 0.5f : 1.0f);
    }
    return x - x0;
}

/* Coverage of text into m (w x h, 0-255, max), the baseline at (x, base),
 * px tall, squeezed sideways by sx. Returns the advance. */
static float draw_text(uint8_t *m, int w, int h, const stbtt_fontinfo *f,
                       const char *s, float px, float sx, float x, float base)
{
    if (s_game_font)
        return game_text(m, w, h, s, px, sx, x, base);
    float scale = stbtt_ScaleForPixelHeight(f, px), x0 = x;
    uint8_t g[160 * 160];
    for (; *s; s++) {
        int adv, lsb, x1, y1, x2, y2, cp = (unsigned char)*s;
        float fx = x - floorf(x);
        stbtt_GetCodepointHMetrics(f, cp, &adv, &lsb);
        stbtt_GetCodepointBitmapBoxSubpixel(f, cp, scale * sx, scale, fx, 0,
                                            &x1, &y1, &x2, &y2);
        int gw = x2 - x1, gh = y2 - y1;
        if (gw > 0 && gh > 0 && gw <= 160 && gh <= 160) {
            stbtt_MakeCodepointBitmapSubpixel(f, g, gw, gh, gw, scale * sx, scale,
                                              fx, 0, cp);
            for (int yy = 0; yy < gh; yy++)
                for (int xx = 0; xx < gw; xx++) {
                    int X = (int)floorf(x) + x1 + xx, Y = (int)lroundf(base) + y1 + yy;
                    if (X >= 0 && Y >= 0 && X < w && Y < h && g[yy * gw + xx] > m[Y * w + X])
                        m[Y * w + X] = g[yy * gw + xx];
                }
        }
        x += adv * scale * sx;
        if (s[1])
            x += stbtt_GetCodepointKernAdvance(f, cp, (unsigned char)s[1]) * scale * sx;
    }
    return x - x0;
}

static float text_width(const stbtt_fontinfo *f, const char *s, float px, float sx)
{
    if (s_game_font)
        return game_text(NULL, 0, 0, s, px, sx, 0, 0);
    float scale = stbtt_ScaleForPixelHeight(f, px), x = 0;
    for (; *s; s++) {
        int adv, lsb;
        stbtt_GetCodepointHMetrics(f, (unsigned char)*s, &adv, &lsb);
        x += adv * scale * sx;
        if (s[1])
            x += stbtt_GetCodepointKernAdvance(f, (unsigned char)*s, (unsigned char)s[1]) * scale * sx;
    }
    return x;
}

/* The tab's word in the plates' style: a tall capital, the rest smaller, a
 * little condensed, fitted into box (w x h) centred on (cx, cy). */
static void tab_word(uint8_t *m, int mw, int mh, float cx, float cy, float bw, float bh)
{
    static uint8_t tmp[400 * 160];
    const float cap = 58, rest = 40, sx = 0.82f, base = 110;
    memset(tmp, 0, sizeof tmp);
    {   /* always the typeface: it looks like the other plates' lettering */
        int game = s_game_font;
        s_game_font = 0;
        float a = draw_text(tmp, 400, 160, &s_font_tab, "S", cap, sx, 6, base);
        draw_text(tmp, 400, 160, &s_font_tab, "ettings", rest, sx, 6 + a - 2, base);
        s_game_font = game;
    }
    int x0 = 400, y0 = 160, x1 = -1, y1 = -1;
    for (int y = 0; y < 160; y++)
        for (int x = 0; x < 400; x++)
            if (tmp[y * 400 + x]) {
                if (x < x0) x0 = x;
                if (y < y0) y0 = y;
                if (x > x1) x1 = x;
                if (y > y1) y1 = y;
            }
    if (x1 < 0)
        return;
    float tw = (float)(x1 - x0 + 1), th = (float)(y1 - y0 + 1);
    float k = fminf(fminf(bw / tw, bh / th), 1.0f);
    int ow = (int)(tw * k), oh = (int)(th * k);
    int ox = (int)lroundf(cx - ow / 2.0f), oy = (int)lroundf(cy - oh / 2.0f);
    /* Area-average resample into place. */
    for (int y = 0; y < oh; y++)
        for (int x = 0; x < ow; x++) {
            float sx0 = x0 + x / k, sy0 = y0 + y / k, sum = 0, n = 0;
            for (float yy = sy0; yy < sy0 + 1 / k; yy += 0.5f)
                for (float xx = sx0; xx < sx0 + 1 / k; xx += 0.5f) {
                    int X = (int)xx, Y = (int)yy;
                    if (X <= x1 && Y <= y1) { sum += tmp[Y * 400 + X]; n++; }
                }
            int X = ox + x, Y = oy + y;
            if (n && X >= 0 && Y >= 0 && X < mw && Y < mh)
                m[Y * mw + X] = (uint8_t)(sum / n);
        }
}

static inline uint32_t mix(uint32_t c, uint32_t rgb, float a)
{
    int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    r += (int)lroundf(((int)(rgb >> 16 & 255) - r) * a);
    g += (int)lroundf(((int)(rgb >> 8 & 255) - g) * a);
    b += (int)lroundf(((int)(rgb & 255) - b) * a);
    return (c & 0xFF000000u) | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
}

static inline float luma(uint32_t c)
{
    return ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) / 3.0f;
}

/* The Exit plate with its word taken off and "Settings" put on, dark with a light edge below, as the game's
 * are. The face is brushed metal, each row of it one tone drifting a little from left to right: what a row's
 * bare metal is comes from the two ends of the face, clear of the word, and the word's texels -- the dark
 * letters and the light edge under them -- take that tone at their place, with the right end's grain. (Before,
 * the tone was the row's own 80th percentile: in the row under the baseline, a third of it the E's light edge,
 * that was the edge's, so the metal counted as lettering and the whole row was painted light: a line under
 * "Settings".) */
static void make_plate(uint32_t *px, int w, int h)
{
    const int fx0 = w * 28 / 128, fx1 = w * 99 / 128;   /* the word's columns: clear of the rim and its corners */
    const int a0 = w * 24 / 128, a1 = w * 28 / 128, b0 = w * 99 / 128, b1 = w * 104 / 128;   /* the bare ends */
    const int y0 = 6 * h / 64, y1 = 42 * h / 64;   /* the word's rows (the rim's dark corners are not letters) */
    if (w > 256 || h > 128 || a1 <= a0 || b1 <= b0)
        return;
    static float bg[128][256];
    static uint8_t dark[128][256];
    static uint32_t was[128 * 256];
    memcpy(was, px, sizeof(uint32_t) * (size_t)w * h);
    const float ca = (a0 + a1) / 2.0f, cb = (b0 + b1) / 2.0f;
    float ma[128][3], mb[128][3];
    memset(dark, 0, sizeof dark);
    for (int y = y0; y < y1; y++) {
        float la = 0, lb = 0;
        for (int c = 0; c < 3; c++)
            ma[y][c] = mb[y][c] = 0;
        for (int x = a0; x < a1; x++) {
            la += luma(was[y * w + x]) / (a1 - a0);
            for (int c = 0; c < 3; c++)
                ma[y][c] += (was[y * w + x] >> (16 - 8 * c) & 255) / (float)(a1 - a0);
        }
        for (int x = b0; x < b1; x++) {
            lb += luma(was[y * w + x]) / (b1 - b0);
            for (int c = 0; c < 3; c++)
                mb[y][c] += (was[y * w + x] >> (16 - 8 * c) & 255) / (float)(b1 - b0);
        }
        for (int x = fx0; x < fx1; x++) {
            float t = (x - ca) / (cb - ca);
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            bg[y][x] = la + (lb - la) * t;
            dark[y][x] = luma(was[y * w + x]) < bg[y][x] - 35;
        }
    }
    for (int y = y0; y < y1; y++)
        for (int x = fx0; x < fx1; x++) {
            int word = 0;                                          /* a letter's texel, or one beside it: their soft rim */
            for (int v = y - 1 < y0 ? y0 : y - 1; v <= y + 1 && v < y1 && !word; v++)
                for (int u = x - 1 < fx0 ? fx0 : x - 1; u <= x + 1 && u < fx1; u++)
                    if (dark[v][u]) {
                        word = 1;
                        break;
                    }
            if (!word && luma(was[y * w + x]) > bg[y][x] + 18)     /* the light edge: by a letter, below or right */
                for (int v = y - 2 < y0 ? y0 : y - 2; v <= y && !word; v++)
                    for (int u = x - 3 < fx0 ? fx0 : x - 3; u <= x + 1 && u < fx1; u++)
                        if (dark[v][u]) {
                            word = 1;
                            break;
                        }
            if (!word)
                continue;
            float t = (x - ca) / (cb - ca);
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            int n = b1 - b0, k = x % (2 * n);
            k = k < n ? k : 2 * n - 1 - k;                         /* the right end's grain, mirrored along */
            uint32_t g = was[y * w + b0 + k], out = px[y * w + x] & 0xFF000000u;
            for (int c = 0; c < 3; c++) {
                float grain = (g >> (16 - 8 * c) & 255) - mb[y][c];   /* (grain only: the rim's corner is by that end) */
                grain = grain < -10 ? -10 : grain > 10 ? 10 : grain;
                float v = ma[y][c] + (mb[y][c] - ma[y][c]) * t + grain;
                out |= (uint32_t)(v < 0 ? 0 : v > 255 ? 255 : lroundf(v)) << (16 - 8 * c);
            }
            px[y * w + x] = out;
        }
    static uint8_t m[256 * 128];
    memset(m, 0, sizeof m);
    tab_word(m, w, h, w / 2.0f + 1, h * 25.0f / 64, w * 88.0f / 128, h * 38.0f / 64);
    for (int y = h - 1; y > 0; y--)            /* the light edge, then the word */
        for (int x = w - 1; x > 0; x--) {
            float a = m[(y - 1) * w + x - 1] / 255.0f * 0.5f;
            if (a > 0)
                px[y * w + x] = mix(px[y * w + x], 0xF5F5FA, a);
        }
    for (int i = 0; i < w * h; i++)
        if (m[i])
            px[i] = mix(px[i], 0x14141A, m[i] / 255.0f);
}

static void box_blur(float *v, int w, int h, int r)
{
    float *t = malloc(sizeof *t * w * h);
    for (int pass = 0; pass < 3; pass++) {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                float s = 0; int n = 0;
                for (int k = -r; k <= r; k++)
                    if (x + k >= 0 && x + k < w) { s += v[y * w + x + k]; n++; }
                t[y * w + x] = s / n;
            }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                float s = 0; int n = 0;
                for (int k = -r; k <= r; k++)
                    if (y + k >= 0 && y + k < h) { s += t[(y + k) * w + x]; n++; }
                v[y * w + x] = s / n;
            }
    }
    free(t);
}

/* The chosen tab's glowing word: near white, in a violet haze. */
static void make_glow(uint32_t *px, int w, int h)
{
    static uint8_t m[256 * 128];
    float *halo = malloc(sizeof *halo * w * h);
    memset(m, 0, sizeof m);
    /* where the plate has its dark word (make_plate), so none of it shows round the glow */
    tab_word(m, w, h, w / 2.0f + 1, h * 25.0f / 64, w * 88.0f / 128, h * 38.0f / 64);
    for (int i = 0; i < w * h; i++)
        halo[i] = m[i] / 255.0f;
    box_blur(halo, w, h, 2);
    /* as the game's: white letters in a strong violet glow (measured from its Exit) */
    for (int i = 0; i < w * h; i++) {
        float core = m[i] / 255.0f, a = fminf(halo[i] * 3.5f, 1.0f) * 0.95f;
        if (core > a) a = core;
        uint32_t c = mix(0x8986F4, 0xFFFFFF, fminf(core * 1.4f, 1.0f));
        px[i] = (uint32_t)lroundf(a * 255) << 24 | (c & 0xFFFFFF);
    }
    free(halo);
}

/* ---------- the page ---------- */

static struct {
    int page, focused, row, vals[S_COUNT];   /* page: 0 Settings, 1 Exit */
} s_drawn = { -1, -1, -1, { 0 } };

/* The page as last drawn, for its slide in (page_anim): its rows (from the list's top, L_PITCH apart), the chosen
 * visible row (-1 if none), the strip over them or not, and how far right the rows go (past it, the description, left
 * where it is) */
static struct {
    const uint32_t *px;
    int rows, chosen, strip;
    float x1;
} s_anim_src;
/* the strip's band of texel rows, down to the foot of the shadow it casts (stopped at the Up scroll arrow, its
 * shadow's last rows stayed where they were as the strip came in; the arrow, there once a row is chosen, is not
 * up while the strip or the rows slide), and the strip there without its words (they fade in as it comes) */
#define AN_STRIP_Y0 ((int)(MY(STRIP_YM - 2) * ((float)PAGE_TW / PAGE_W)))
#define AN_STRIP_Y1 ((int)(MY(STRIP_YM + 41) * ((float)PAGE_TW / PAGE_W)))
#define AN_STRIP_MAX_H 96
static uint32_t s_strip_bare[PAGE_TW * AN_STRIP_MAX_H];
static unsigned s_strip_bare_gen;      /* (counted at each copy: the slide's texture of it made again) */

static void page_fill(uint32_t *px, float x, float y, float w, float h,
                      uint32_t rgb, float a0, float a1)
{
    const float k = (float)PAGE_TW / PAGE_W;
    int X0 = (int)(x * k), Y0 = (int)(y * k), X1 = (int)((x + w) * k), Y1 = (int)((y + h) * k);
    for (int Y = Y0; Y < Y1 && Y < PAGE_TH; Y++)
        for (int X = X0; X < X1 && X < PAGE_TW; X++) {
            float t = (float)(X - X0) / (X1 - X0), a = a0 + (a1 - a0) * t;
            uint32_t c = px[Y * PAGE_TW + X];
            float ca = (c >> 24) / 255.0f, oa = a + ca * (1 - a);
            uint32_t rgbmix = oa > 0 ? mix(c, rgb, a / oa) : rgb;
            px[Y * PAGE_TW + X] = (uint32_t)lroundf(oa * 255) << 24 | (rgbmix & 0xFFFFFF);
        }
}

/* Text on the page; squeezed sideways down to min_sx before it is made smaller to fit (1: only smaller) */
static float s_text_wide = 1.0f;       /* letters wider than the font's (the pause pages': as wide as the game's) */
static int s_text_shadow;              /* texels: a black copy of the letters that far down and right, under them */
static void page_text_sx(uint32_t *px, uint8_t *m, const char *s, float x, float base,
                         float size, uint32_t rgb, int align, float min_sx)
{
    const float k = (float)PAGE_TW / PAGE_W;
    float sx = min_sx >= 1.0f ? s_text_wide : 1.0f, w = text_width(&s_font_body, s, size * k, 1.0f) * sx;
    float room = (align == 2 ? x : align == 1 ? 2 * fminf(x, PAGE_W - x) : PAGE_W - x) - 4;
    if (w > room * k && min_sx < 1.0f) {       /* narrower first */
        sx = fmaxf(min_sx, room * k / w);
        w *= sx;
    }
    if (w > room * k) {                         /* narrowed to fit the page */
        size *= room * k / w;
        w = room * k;
    }
    float X = x * k - (align == 1 ? w / 2 : align == 2 ? w : 0);
    /* Only the box the line is in is cleared and gone over (the mask is clear outside what the lines before
     * used: draw_page clears it whole once): the whole page for each of a page's thirty lines took 13 ms, a
     * frame late at every move of the cursor. */
    int R0 = (int)floorf((base - 1.5f * size) * k) - 2, R1 = (int)ceilf((base + 0.75f * size) * k) + 4;
    int C0 = (int)floorf(X) - 8, C1 = (int)ceilf(X + w) + 12;
    R0 = R0 < 1 ? 1 : R0;
    R1 = R1 > PAGE_TH ? PAGE_TH : R1;
    C0 = C0 < 1 ? 1 : C0;
    C1 = C1 > PAGE_TW ? PAGE_TW : C1;
    if (R0 >= R1 || C0 >= C1)
        return;
    for (int Y = R0 - 1; Y < R1; Y++)
        memset(m + Y * PAGE_TW + C0 - 1, 0, (size_t)(C1 - C0 + 1));
    draw_text(m, PAGE_TW, PAGE_TH, &s_font_body, s, size * k, sx, X, base * k);
    if (s_text_shadow > 0) {                   /* (page_text_sh: its black copy from the same letters, moved) */
        const int sd = s_text_shadow;
        for (int pass = 0; pass < 2; pass++) { /* its soft edge, then its letters */
            const int o = sd + (pass ? 0 : 1);
            const float f = pass ? 1.0f : 0.6f;
            for (int Y = R0 - 1 + o; Y < R1 + o && Y < PAGE_TH; Y++)
                for (int Xp = C0 - 1 + o; Xp < C1 + o && Xp < PAGE_TW; Xp++) {
                    uint8_t v = m[(Y - o) * PAGE_TW + Xp - o];
                    if (v) {
                        uint32_t c = px[Y * PAGE_TW + Xp];
                        float ca = (c >> 24) / 255.0f, a = v / 255.0f * f;
                        float oa = a + ca * (1 - a);
                        uint32_t mm = oa > 0 ? mix(c, 0x000000, a / oa) : 0;
                        px[Y * PAGE_TW + Xp] = (uint32_t)lroundf(oa * 255) << 24 | (mm & 0xFFFFFF);
                    }
                }
        }
    }
    /* A soft dark edge under the letters, as the game's text has. */
    for (int Y = R0; Y < R1; Y++)
        for (int Xp = C0; Xp < C1; Xp++) {
            uint8_t v = m[(Y - 1) * PAGE_TW + Xp - 1];
            if (v) {
                uint32_t c = px[Y * PAGE_TW + Xp];
                float ca = (c >> 24) / 255.0f, a = v / 255.0f * 0.6f;
                float oa = a + ca * (1 - a);
                uint32_t mm = oa > 0 ? mix(c, 0x000000, a / oa) : 0;
                px[Y * PAGE_TW + Xp] = (uint32_t)lroundf(oa * 255) << 24 | (mm & 0xFFFFFF);
            }
        }
    for (int Y = R0 - 1; Y < R1; Y++)
        for (int i = Y * PAGE_TW + C0 - 1; i < Y * PAGE_TW + C1; i++)
            if (m[i]) {
                uint32_t c = px[i];
                float ca = (c >> 24) / 255.0f, a = m[i] / 255.0f, oa = a + ca * (1 - a);
                uint32_t mm = mix(c, rgb, a / oa);
                px[i] = (uint32_t)lroundf(oa * 255) << 24 | (mm & 0xFFFFFF);
            }
}

static void page_text(uint32_t *px, uint8_t *m, const char *s, float x, float base,
                      float size, uint32_t rgb, int align)
{
    page_text_sx(px, m, s, x, base, size, rgb, align, 1.0f);
}

#define ROW_H  27
/* The settings' rows on the game's plates: SET_SHOWN of them, scrolled to keep the chosen one in
 * sight (more above or below: the game's arrow plates) */
#define SET_SHOWN 7
#define SET_X1M 522                     /* the rows' right (the menu's units: the description right of them) */
#define SET_VAL_XM 422                  /* the values' centre, the arrows 64 either side */
#define SET_VAL_W 112                   /* their room: smaller to fit it */
static int s_set_top[CATS];
static int set_top(int cat, int n, int row)
{
    int *t = &s_set_top[cat];
    if (row >= 0 && row < *t)
        *t = row;
    if (row >= *t + SET_SHOWN)
        *t = row - SET_SHOWN + 1;
    if (*t > n - SET_SHOWN)
        *t = n - SET_SHOWN;
    if (*t < 0)
        *t = 0;
    return *t;
}

/* The strip's words: where each starts and ends, in page units. */
static float s_cat_x[CATS][2];
/* Cheats on the strip only once they are unlocked: "Do you want to use cheats?" Yes in RECOMP SETTINGS
 * (src/pc_menu.c), or one already on (ngb_cheats_unlocked). Until then the pause menu has no Cheats at all. */
int ngb_cheats_unlocked(void);        /* src/ingame_menu.c */
static int cat_shown(int c) { return c != CAT_CHEAT || ngb_cheats_unlocked(); }

/* row -1 is the strip. */
/* ---------- Controls ---------- */

/* The list: a heading, then CTL_SHOWN rows of it scrolled to keep the chosen
 * one in sight; each an action, its two keys or mouse buttons and its
 * controller button. A (a click) waits for the new one, X (Delete) clears. */
#define CTL_Y0 74
#define CTL_SHOWN 6
#define CTL_NAME_X 14
static int s_ctl_col, s_ctl_top;

static void ctl_scroll(int row)
{
    if (row < 0)
        return;
    if (row < s_ctl_top)
        s_ctl_top = row;
    if (row >= s_ctl_top + CTL_SHOWN)
        s_ctl_top = row - CTL_SHOWN + 1;
}

/* Text no wider than maxw (page units), smaller if it would be. */
static void page_text_fit(uint32_t *px, uint8_t *m, const char *t, float x, float base, float size,
                          uint32_t rgb, int align, float maxw)
{
    const float k = (float)PAGE_TW / PAGE_W;
    float w = text_width(&s_font_body, t, size * k, 1.0f) / k;
    if (w > maxw)
        size *= maxw / w;
    page_text(px, m, t, x, base, size, rgb, align);
}

static int picture_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, const char *name,
                        float at[4]);
static void key_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, int in);
static int s_plates_options;            /* the page drawn is over the Options menu (ov_draw), not the pause menu */
static void page_upload(const uint32_t *px);   /* the page drawn, to its texture's tiles */
static int pgt_ready(void);
static int sl_ready(void);
static void sel_glow(int focused);   /* the chosen row's blue, and the category's (below) */
/* The chosen category's name on the strip, while the page has the pad: as the game's sub-page's name while its
 * list is chosen, white letters over the game's own violet haze (sprite HEAD_GLOW), the haze pulsing with the
 * row's blue (its letters do not). The letters are a sprite of ours over the page (GH_SPRITE + 1), from s_head
 * (page units: the box's left and top) and s_head_w x s_head_h texels of its texture; s_head_cx the word's middle. */
static float s_head[2], s_head_cx, s_head_tw;
static int s_head_on, s_head_w, s_head_h;
#define GH_TW 512                     /* the haze in its top half, the letters in its bottom one */
#define GH_TH 256
static uint32_t s_gh_px[GH_TW * GH_TH];
static int gh_ready(void);
static void gh_upload(void);

/* ---------- the game's pieces on the page ----------
 *
 * The settings' page is drawn with the pause menu's own pieces, as its Weapon page has them: each row on the
 * lists' plate (sprite 0x187, its plain part, stretched; 0x186, its end with the ornament), the categories on the
 * strip the sub-pages' names are on (0x183, 0x185 stretched, 0x184), and 0x1F1, the plate with the arrow under a
 * list longer than it shows (turned over above it). Their texels are read once (the pause menu has them loaded
 * while its pages are drawn) and laid onto the page's texture. */
static uint32_t sprite_def(uint32_t id);
typedef struct { uint32_t id; uint32_t *px; int w, h; float u0, v0, u1, v1; } Piece;

int ngb_spr_sprite(const char *name, uint32_t **px, int *w, int *h, float uv[4]);   /* src/quick_ui.c */
#define FILE_PIECE 0x10000                /* | n: option.spr's sprite n, read from the player's spr.afs */

static const Piece *piece_read(uint32_t id)
{
    static Piece cache[16];
    static int file_failed;
    for (int i = 0; i < 16; i++)
        if (cache[i].id == id && cache[i].px)
            return &cache[i];
    if (id & FILE_PIECE) {                             /* (a menu's piece that is not loaded where it is drawn) */
        char name[32];
        float uv[4];
        uint32_t *fp;
        int fw, fh;
        snprintf(name, sizeof name, "option.spr#%u", id & 0xFFFF);
        if (file_failed || !ngb_spr_sprite(name, &fp, &fw, &fh, uv)) {
            file_failed = 1;
            return NULL;
        }
        for (int i = 0; i < 16; i++)
            if (!cache[i].px) {
                cache[i] = (Piece){ id, fp, fw, fh, uv[0], uv[1], uv[2], uv[3] };
                return &cache[i];
            }
        free(fp);
        return NULL;
    }
    uint32_t d = sprite_def(id);
    if (!d)
        return NULL;
    uint32_t ti = MEM32(d + 0x10), hdr = ti < PT_TEX ? MEM32(0x8DBB28 + ti * 8) : 0;   /* (the game's textures only) */
    int w, h;
    uint32_t *px = hdr ? read_texture(hdr, MEM32(0x8DBB2C + ti * 8), &w, &h) : NULL;
    if (!px)
        return NULL;
    int ink = 0;                                       /* (not filled in yet: read again next time) */
    for (int i = 0; i < w * h && !ink; i++)
        ink = (px[i] >> 24) != 0;
    if (!ink) {
        free(px);
        return NULL;
    }
    for (int i = 0; i < 16; i++)
        if (!cache[i].px) {
            cache[i] = (Piece){ id, px, w, h, MEMF(d), MEMF(d + 4), MEMF(d + 8), MEMF(d + 12) };
            return &cache[i];
        }
    free(px);
    return NULL;
}

/* A piece; one not readable yet (its menu's textures not loaded) tried again at every 30th ask, not every frame */
static const Piece *piece(uint32_t id)
{
    static uint32_t miss_id[8], miss_n[8];
    const int m = (int)(id % 8);
    if (miss_id[m] == id && ++miss_n[m] % 30)
        return NULL;
    const Piece *p = piece_read(id);
    miss_id[m] = p ? (miss_id[m] == id ? 0 : miss_id[m]) : id;
    return p;
}

/* The piece's texels from (u0, v0) to (u1, v1) -- its own, as fractions of them -- over the page's (x, y, w, h)
 * (page units), bilinear, brightness bright; flip turns it upside down. */
static float s_tint[3] = { 1, 1, 1 };   /* page_piece's colour, times its own */
static void page_piece(uint32_t *px, uint32_t id, float x, float y, float w, float h,
                       float fu0, float fv0, float fu1, float fv1, float bright, int flip)
{
    const Piece *g = piece(id);
    if (!g || w <= 0 || h <= 0)
        return;
    const float k = (float)PAGE_TW / PAGE_W;
    const float u0 = g->u0 + (g->u1 - g->u0) * fu0, u1 = g->u0 + (g->u1 - g->u0) * fu1;
    const float v0 = g->v0 + (g->v1 - g->v0) * fv0, v1 = g->v0 + (g->v1 - g->v0) * fv1;
    int X0 = (int)floorf(x * k), X1 = (int)ceilf((x + w) * k), Y0 = (int)floorf(y * k), Y1 = (int)ceilf((y + h) * k);
    if (X0 < 0) X0 = 0;
    if (Y0 < 0) Y0 = 0;
    if (X1 > PAGE_TW) X1 = PAGE_TW;
    if (Y1 > PAGE_TH) Y1 = PAGE_TH;
    /* (each column's texels and weight worked out once, not for every texel) */
    static int cx0[PAGE_TW], cx1[PAGE_TW];
    static float cax[PAGE_TW];
    static uint8_t cin[PAGE_TW];
    for (int X = X0; X < X1; X++) {
        float fx = ((X + 0.5f) / k - x) / w;
        cin[X] = fx >= 0 && fx <= 1;
        float tx = (u0 + (u1 - u0) * fx) * g->w - 0.5f;
        int ix = (int)floorf(tx);
        cax[X] = tx - ix;
        cx0[X] = ix < 0 ? 0 : ix >= g->w ? g->w - 1 : ix;
        cx1[X] = ix + 1 < 0 ? 0 : ix + 1 >= g->w ? g->w - 1 : ix + 1;
    }
    const float tint[3] = { bright * s_tint[0], bright * s_tint[1], bright * s_tint[2] };
    for (int Y = Y0; Y < Y1; Y++) {
        float fy = ((Y + 0.5f) / k - y) / h;
        if (fy < 0 || fy > 1)
            continue;
        if (flip)
            fy = 1 - fy;
        float ty = (v0 + (v1 - v0) * fy) * g->h - 0.5f;
        const int iy = (int)floorf(ty);
        const float ay = ty - iy;
        const int sy0 = iy < 0 ? 0 : iy >= g->h ? g->h - 1 : iy, sy1 = iy + 1 < 0 ? 0 : iy + 1 >= g->h ? g->h - 1 : iy + 1;
        const uint32_t *r0 = g->px + (size_t)sy0 * g->w, *r1 = g->px + (size_t)sy1 * g->w;
        uint32_t *dst = px + (size_t)Y * PAGE_TW;
        for (int X = X0; X < X1; X++) {
            if (!cin[X])
                continue;
            const float ax = cax[X];
            const uint32_t c4[4] = { r0[cx0[X]], r0[cx1[X]], r1[cx0[X]], r1[cx1[X]] };
            const float wg[4] = { (1 - ax) * (1 - ay), ax * (1 - ay), (1 - ax) * ay, ax * ay };
            float acc[4] = { 0, 0, 0, 0 };
            for (int q = 0; q < 4; q++) {
                const uint32_t c = c4[q];
                const float a = (c >> 24) * (1 / 255.0f) * wg[q];
                acc[0] += a;
                acc[1] += (c >> 16 & 255) * a;
                acc[2] += (c >> 8 & 255) * a;
                acc[3] += (c & 255) * a;
            }
            if (acc[0] <= 0.002f)
                continue;
            const float a = acc[0] > 1 ? 1 : acc[0], inv = 1 / acc[0];
            uint32_t rgb = 0;
            for (int c = 0; c < 3; c++) {
                float v = acc[1 + c] * inv * tint[c];
                rgb = rgb << 8 | (uint32_t)(v > 255 ? 255 : v);
            }
            const uint32_t d = dst[X];
            if (!(d >> 24)) {                          /* (onto nothing: as it is) */
                dst[X] = (uint32_t)lroundf(a * 255) << 24 | rgb;
                continue;
            }
            float da = (d >> 24) / 255.0f, oa = a + da * (1 - a);
            uint32_t mm = mix(d, rgb, a / oa);
            dst[X] = (uint32_t)lroundf(oa * 255) << 24 | (mm & 0xFFFFFF);
        }
    }
}

/* ---------- the pause menu's pages, laid out as the game's ----------
 *
 * The page's texture is drawn larger, from (PG_X, PG_Y) at PG_S, over the tab's whole page as the game's own pages
 * have it (the Weapon page: its sub-pages' strip at the top, its list on the left, the arrow plate under the list in
 * its middle, the description low on the right). The places below are the menu's units (720 x 480), measured from
 * the Weapon page, turned into the page's by MX, MY and MU. The pieces are drawn at the game's own size: its strip
 * (0x187, its plain part, stretched; 0x186 its end with the ornament), its rows' plates (0x183 the left end, 0x185
 * stretched, 0x184 the right end), 0x1F1 the arrow plate. Over the Options menu (RECOMP SETTINGS' Controls panel,
 * ov_draw) the rows are that menu's value bars instead (0x246, its end 0x247). */
#define PG_X 16
#define PG_Y 118
#define PG_S (664.0f / PAGE_W)
#define MX(x) (((x) - PG_X) / PG_S)
#define MY(y) (((y) - PG_Y) / PG_S)
#define MU(v) ((v) / PG_S)
#define L_X0 66                       /* the list's rows: their left */
#define L_Y0 174                      /* the first's top */
#define L_PITCH 30
#define L_TEXT_X 109                  /* their names: clear of the plate's hooked end, as the game's */
#define L_TEXT 14.5f                  /* the letters, in the page's units: capitals 13.5 of the menu's tall, as the game's */
#define STRIP_X0M 16                  /* the strip, as the Weapon page's: from under the ornament, faded in */
#define STRIP_X1M 650
#define STRIP_YM 120
#define DESC_X 548                    /* the description, low on the right (page_desc) */
#define DESC_X1 672                   /* (inside the page: it ends at menu 680, PAGE_W; past it a line was made smaller) */
#define DESC_BOTTOM 360                 /* its last line's base, over the information line */

/* Plates there are: the pause menu's (its pages up), or else the Options menu's value bar */
static int plate_kind(void)
{
    /* (each menu's own only: the other's textures are not loaded, or stale, while it is up) */
    if (s_plates_options)
        return piece(0x246) && piece(0x247) ? 2 : 0;
    return piece(0x183) && piece(0x184) && piece(0x185) ? 1 : 0;
}

static int piece_ok(uint32_t id) { (void)id; return plate_kind() != 0; }

/* The chosen row's (or cell's) inside, page units: the pulsing blue drawn there under the page each frame (sel_glow) */
static float s_glow[4];
static int s_glow_on;
/* ... and its shape there: how much of each texel (GLM_W x GLM_H over s_glow) is the plate's inside */
#define GLM_W 256                     /* (fewer texels than the page has pixels there: every one reached) */
#define GLM_H 32
static uint8_t s_glow_mask[GLM_W * GLM_H];
static int s_glow_dirty;

/* The blue over all of the cell (x0, y0)-(x1, y1), page units: Controls' chosen key or button */
static void glow_cell(float x0, float y0, float x1, float y1)
{
    s_glow[0] = x0; s_glow[1] = y0; s_glow[2] = x1; s_glow[3] = y1;
    memset(s_glow_mask, 255, sizeof s_glow_mask);
    s_glow_on = 1;
    s_glow_dirty = 1;
}

/* A row's plate from x0 to x1 (page units), its top at y; chosen (bright over 1): larger, as the game's, its inside
 * left clear for the blue */
/* The pause menu's rows as the game's lists draw them (measured on its Map and Weapon pages, 16:9): the plate's
 * pieces at 0.78 of their texels' width and 0.81 of their height (25 of the menu's units tall, 30 apart), the name's
 * base 23 under the row's top. The chosen one 1.25 times larger: about its middle up and down, and sideways about
 * a point 22.6 into it, so its hooked end goes out a little to the left and its right end far to the right; its
 * name 1.25 times larger, where it was. The rows above it go up 3, those below down 1, making room for it. */
#define PL_SX 0.78f
#define PL_SY 0.81f
#define PL_SEL 1.25f
#define PL_PIVOT 22.6f
#define L_BASE 23.0f
#define SEL_X0(x0) ((x0) - MU(PL_PIVOT) * (PL_SEL - 1))
#define SEL_X1(x0, x1) ((x0) + MU(PL_PIVOT) + ((x1) - (x0) - MU(PL_PIVOT)) * PL_SEL)
static float row_dy(int i, int chosen)
{
    return chosen < 0 || s_plates_options ? 0 : i < chosen ? -MU(3) : i > chosen ? MU(1) : 0;
}
/* A chosen row's name: larger, and lowered by as much as it grows about its capitals' middle (a capital's about
 * 0.62 of the size), so it stays in the middle of its larger plate. (The Options menu's: a little larger only,
 * its bars not made larger.) */
#define SEL_TEXT (s_plates_options ? 1.1f : PL_SEL)
#define SEL_DROP(size) (s_plates_options ? (size) * 0.1f * 0.35f + MU(1.5f) : (size) * (PL_SEL - 1) * 0.31f)
/* and on the Options menu moved right as far as its plate's inside goes (its end piece 15% wider, the inside
 * starting about 0.8 into it); on the pause menu's, where the game's is: as good as where it was */
#define SEL_DX (s_plates_options ? MU(63) * 0.15f * 0.8f + MU(2) : -MU(1.4f))

/* The chosen plate, drawn alone (its inside found without its neighbours' frames in it), then laid over the page */
static uint32_t s_plate_px[PAGE_TW * PAGE_TH];

static void page_plate(uint32_t *px, float x0, float x1, float y, float bright)
{
    if (plate_kind() == 2) {                           /* (the Options bar: rows 0-35 of 64, its end 18 texels) */
        const float s = 0.75f, end = 18 * s;
        page_piece(px, 0x246, x0, y - 1, x1 - end - x0 + 1, 36 * s, 0, 0, 1, 36 / 64.0f, bright, 0);
        page_piece(px, 0x247, x1 - end, y - 1, end, 36 * s, 0, 0, 1, 36 / 64.0f, bright, 0);
        return;
    }
    const int sel = bright > 1.0f;
    const float sx = PL_SX * (sel ? PL_SEL : 1), sy = PL_SY * (sel ? PL_SEL : 1);
    const float l = MU(63) * sx, r = MU(64) * sx, h = MU(32) * sy;
    y += (MU(32) - h) / 2 + MU(0.8f);                  /* (about the row's middle, as at the texels' size; and
                                                        *  0.8 lower, where the game's are) */
    uint32_t *const page = px;
    int BX0 = 0, BY0 = 0, BX1 = 0, BY1 = 0;            /* (the chosen plate's box, texels) */
    if (sel) {                                         /* drawn alone first: larger than a row, it goes over its */
        const float k = (float)PAGE_TW / PAGE_W;       /* neighbours, and their frames are not its inside's walls */
        BX0 = (int)(x0 * k) - 1, BX1 = (int)ceilf(x1 * k) + 1, BY0 = (int)(y * k) - 1, BY1 = (int)ceilf((y + h) * k) + 1;
        BX0 = BX0 < 0 ? 0 : BX0;
        BY0 = BY0 < 0 ? 0 : BY0;
        BX1 = BX1 > PAGE_TW ? PAGE_TW : BX1;
        BY1 = BY1 > PAGE_TH ? PAGE_TH : BY1;
        for (int Y = BY0; Y < BY1; Y++)
            memset(s_plate_px + (size_t)Y * PAGE_TW + BX0, 0, sizeof *px * (size_t)(BX1 > BX0 ? BX1 - BX0 : 0));
        px = s_plate_px;
        s_glow[0] = x0 + l * 0.04f;                    /* (the plate's whole box: the fill below stops at its frame) */
        s_glow[1] = y + h * 0.03f;
        s_glow[2] = x1 - r * 0.04f;
        s_glow[3] = y + h * 0.97f;
        s_glow_on = 1;
    } else {
        /* (as dark inside as the game's, nearly black, and from frame to frame: under the frame's inner edge all
         *  round, else the page showed red between them) */
        page_fill(px, x0 + l * 0.48f, y + h * (2.0f / 32), x1 - x0 - l * 0.48f - r * 0.28f, h * (27.0f / 32),
                  0x080203, 0.93f, 0.93f);
    }
    /* the three pieces edge to edge (overlapped, their edges showed as lines), the middle from its inside only */
    page_piece(px, 0x183, x0, y, l, h, 0, 0, 1, 1, 1.0f, 0);
    page_piece(px, 0x185, x0 + l, y, x1 - x0 - l - r, h, 0.2f, 0, 0.8f, 1, 1.0f, 0);
    page_piece(px, 0x184, x1 - r, y, r, h, 0, 0, 1, 1, 1.0f, 0);
    if (sel) {                                         /* its inside let through, for the blue under it: the blue's shape */
        /* (the inside: within the plate's outline -- along each line and each column, between its first and last
         * texel of the plate -- and not its silver frame; the plate's middle is see-through, so not by its alpha) */
        const float k = (float)PAGE_TW / PAGE_W;
        const float gx0 = s_glow[0], gy0 = s_glow[1], gx1 = s_glow[2], gy1 = s_glow[3];
        int X0 = (int)(gx0 * k), X1 = (int)(gx1 * k), Y0 = (int)(gy0 * k), Y1 = (int)(gy1 * k);
        X0 = X0 < 0 ? 0 : X0; Y0 = Y0 < 0 ? 0 : Y0;
        X1 = X1 > PAGE_TW ? PAGE_TW : X1; Y1 = Y1 > PAGE_TH ? PAGE_TH : Y1;
        memset(s_glow_mask, 0, sizeof s_glow_mask);
        s_glow_dirty = 1;
        static uint16_t hits[GLM_W * GLM_H], all[GLM_W * GLM_H];
        memset(hits, 0, sizeof hits);
        memset(all, 0, sizeof all);
        if (X1 - X0 < 2 || Y1 - Y0 < 2 || X1 - X0 > 1100 || Y1 - Y0 > 200) {
            for (int Y = BY0; Y < BY1; Y++)            /* (no inside found: the plate over the page as it is) */
                for (int X = BX0; X < BX1; X++)
                    if (s_plate_px[(size_t)Y * PAGE_TW + X] >> 24)
                        page[(size_t)Y * PAGE_TW + X] = s_plate_px[(size_t)Y * PAGE_TW + X];
            return;
        }
        /* (filled from the plate's middle outwards up to its frame: its ends' hooks and caps kept out) */
        static int stack[1100 * 200];
        static uint8_t seen[1100 * 200];
        const int W = X1 - X0, H = Y1 - Y0;
        memset(seen, 0, (size_t)W * H);
        /* (the plate's inside is a hole in it, closed all round: its own see-through texels, the gloss line in it
         *  half so; the plate is left as it is, its gloss over the blue as the game's) */
        #define OPAQ(X, Y) ((X) >= X0 && (X) < X1 && (Y) >= Y0 && (Y) < Y1 && (px[(Y) * PAGE_TW + (X)] >> 24) > 150)
        /* (a texel next to the frame counts as frame: drawn larger, a thin line or a diagonal of it blends through) */
        #define WALL(X, Y) (OPAQ(X, Y) || OPAQ((X) - 1, Y) || OPAQ((X) + 1, Y) || OPAQ(X, (Y) - 1) || OPAQ(X, (Y) + 1) || \
                            OPAQ((X) - 1, (Y) - 1) || OPAQ((X) + 1, (Y) - 1) || OPAQ((X) - 1, (Y) + 1) || OPAQ((X) + 1, (Y) + 1))
        int sp = 0;
        for (int dx = -W / 4; dx <= W / 4; dx += 8) {     /* (seeds along the middle line, off the frame) */
            int X = X0 + W / 2 + dx, Y = Y0 + H / 2;
            if (!WALL(X, Y) && !seen[(Y - Y0) * W + X - X0]) {
                seen[(Y - Y0) * W + X - X0] = 1;
                stack[sp++] = (Y - Y0) * W + X - X0;
            }
        }
        while (sp > 0) {
            int at = stack[--sp], X = X0 + at % W, Y = Y0 + at / W;
            int mx = (int)((X / k - gx0) / (gx1 - gx0) * GLM_W), my = (int)((Y / k - gy0) / (gy1 - gy0) * GLM_H);
            if (mx >= 0 && mx < GLM_W && my >= 0 && my < GLM_H)
                hits[my * GLM_W + mx]++;
            const int nx[4] = { X - 1, X + 1, X, X }, ny[4] = { Y, Y, Y - 1, Y + 1 };
            for (int q = 0; q < 4; q++) {
                if (nx[q] < X0 || nx[q] >= X1 || ny[q] < Y0 || ny[q] >= Y1)
                    continue;
                int n = (ny[q] - Y0) * W + nx[q] - X0;
                if (!seen[n] && !WALL(nx[q], ny[q]) && sp < (int)(sizeof stack / sizeof stack[0])) {
                    seen[n] = 1;
                    stack[sp++] = n;
                }
            }
        }
        #undef WALL
        #undef OPAQ
        /* laid over the page: its inside (and the texels by it) as it is, see-through but for its gloss, so the
         * neighbours' frames under it do not show in the blue; elsewhere over what is there */
        for (int Y = BY0; Y < BY1; Y++)
            for (int X = BX0; X < BX1; X++) {
                uint32_t c = s_plate_px[(size_t)Y * PAGE_TW + X], u = page[(size_t)Y * PAGE_TW + X];
                int in = 0;
                for (int dy = -2; dy <= 2 && !in; dy++)
                    for (int dx = -2; dx <= 2 && !in; dx++) {
                        int qx = X + dx, qy = Y + dy;
                        in = qx >= X0 && qx < X1 && qy >= Y0 && qy < Y1 && seen[(qy - Y0) * W + qx - X0];
                    }
                if (in || (c >> 24) == 255) {
                    page[(size_t)Y * PAGE_TW + X] = c;
                    continue;
                }
                float ta = (c >> 24) / 255.0f, ua = (u >> 24) / 255.0f, oa = ta + ua * (1 - ta);
                uint32_t o = 0;
                if (oa > 0)
                    for (int sh = 0; sh < 24; sh += 8)
                        o |= (uint32_t)lroundf((((c >> sh) & 255) * ta + ((u >> sh) & 255) * ua * (1 - ta)) / oa) << sh;
                page[(size_t)Y * PAGE_TW + X] = (uint32_t)lroundf(oa * 255) << 24 | o;
            }
        for (int Y = Y0; Y < Y1; Y++)                  /* (each mask texel: how much of it the inside is) */
            for (int X = X0; X < X1; X++) {
                int mx = (int)((X / k - gx0) / (gx1 - gx0) * GLM_W), my = (int)((Y / k - gy0) / (gy1 - gy0) * GLM_H);
                if (mx >= 0 && mx < GLM_W && my >= 0 && my < GLM_H)
                    all[my * GLM_W + mx]++;
            }
        static uint8_t cov[GLM_W * GLM_H];
        for (int i = 0; i < GLM_W * GLM_H; i++)
            cov[i] = all[i] ? (uint8_t)(255 * hits[i] / all[i]) : 0;
        /* grown by a mask texel all round, under the frame (it is drawn over the blue): the texels by the frame
         * left out above, and the mask's coarser grid, left a thin line of the page between the blue and the frame */
        for (int my = 0; my < GLM_H; my++)
            for (int mx = 0; mx < GLM_W; mx++) {
                uint8_t v = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        int qx = mx + dx, qy = my + dy;
                        if (qx >= 0 && qx < GLM_W && qy >= 0 && qy < GLM_H && cov[qy * GLM_W + qx] > v)
                            v = cov[qy * GLM_W + qx];
                    }
                s_glow_mask[my * GLM_W + mx] = v;
            }
    }
}

/* The strip's left end faded in from x0 to x1 (page units): it runs on under the ornament there, as the game's */
static void page_fade_left(uint32_t *px, float x0, float x1, float y0, float y1)
{
    const float k = (float)PAGE_TW / PAGE_W;
    int X0 = (int)(x0 * k), X1 = (int)(x1 * k), Y0 = (int)(y0 * k), Y1 = (int)(y1 * k);
    if (X0 < 0) X0 = 0;
    if (Y0 < 0) Y0 = 0;
    for (int Y = Y0; Y < Y1 && Y < PAGE_TH; Y++)
        for (int X = X0; X < X1 && X < PAGE_TW; X++) {
            float t = (float)(X - X0) / (X1 - X0);
            uint32_t c = px[Y * PAGE_TW + X];
            px[Y * PAGE_TW + X] = (uint32_t)lroundf((c >> 24) * t * t) << 24 | (c & 0xFFFFFF);
        }
}

/* The strip from x0 to x1 (page units), its top at y: the plain part stretched, the end with the ornament */
static void page_strip(uint32_t *px, float x0, float x1, float y, float bright)
{
    /* (its top 40 of 64 rows: the plate, then the shadow it casts under it, as the game draws it) */
    const float e = MU(64), h = MU(40);
    /* (meeting the end exactly: run into it, the see-through inside was laid twice there, a dark line) */
    page_piece(px, 0x187, x0, y, x1 - e - x0, h, 0, 0, 1, 40 / 64.0f, bright, 0);
    page_piece(px, 0x186, x1 - e, y, e, h, 0, 0, 1, 40 / 64.0f, bright, 0);
}

/* The arrow plate (0x1F1: the plate in its top 17 rows, 25 columns) at the game's size, centred on cx, its top at
 * y (page units); up turned over */
static void page_more(uint32_t *px, float cx, float y, int up)
{
    if (!s_plates_options && piece(0x1F1)) {
        page_piece(px, 0x1F1, cx - MU(12.5f), y, MU(25), MU(17), 0, 0, 25 / 32.0f, 17 / 32.0f, 1.0f, up);
        return;
    }
    for (int i = 0; i < 16; i++) {                     /* (not loaded: a silver triangle, as the scroll marks') */
        float t = (i + 0.5f) / 16, hw = 9 * (up ? t : 1 - t);
        page_fill(px, cx - hw, y + 3 + i * 0.6875f, 2 * hw, 0.6875f, 0xD8D8D8, 0.95f, 0.95f);
    }
}

/* The arrow plates drawn, kept for the mouse (page units: up, down; 0 none) */
static float s_more[2], s_more_x;
static void page_more_at(uint32_t *px, float cx, float y, int up)
{
    page_more(px, cx, y, up);
    s_more[!up] = y + MU(8.5f);
    s_more_x = cx;
}

/* Letters as the game's lists have them: over a dark edge. maxw 0: as they are */
static float s_sh_wide;                /* page_text_sh's letters this wide instead (0: the page's) */
static void page_text_sh(uint32_t *px, uint8_t *m, const char *t, float x, float base, float size, uint32_t rgb,
                         int align, float maxw)
{
    const float d = MU(1.2f);
    if (maxw <= 0)
        maxw = 4096;
    s_text_wide = s_sh_wide > 0 ? s_sh_wide : s_plates_options ? 1.0f : 1.06f;
    /* (the shadow from the letters' own mask, d to the nearest texel: the letters rasterized once, not twice) */
    s_text_shadow = (int)lroundf(d * ((float)PAGE_TW / PAGE_W));
    page_text_fit(px, m, t, x, base, size, rgb, align, maxw / s_text_wide);
    s_text_shadow = 0;
    s_text_wide = 1.0f;
}

/* A description, as the game's: wrapped to w, from its first line's base at y, lines apart (page units); \n breaks */
static int page_text_wrap(uint32_t *px, uint8_t *m, const char *t, float x, float y, float w, float size,
                           float line, int lines)
{
    const float k = (float)PAGE_TW / PAGE_W;
    char buf[256];
    int n = 0;
    while (*t && n < lines) {
        int len = 0, fit = 0;
        for (;;) {                                     /* the most words that fit */
            int e = len;
            while (t[e] == ' ')
                e++;
            while (t[e] && t[e] != ' ' && t[e] != '\n')
                e++;
            if (e >= (int)sizeof buf)
                break;
            memcpy(buf, t, (size_t)e);
            buf[e] = 0;
            if (fit && text_width(&s_font_body, buf, size * k, 1.0f) * (s_plates_options ? 1.0f : 1.06f) / k > w)
                break;
            len = e;
            fit = 1;
            if (!t[e] || t[e] == '\n')
                break;
        }
        memcpy(buf, t, (size_t)len);
        buf[len] = 0;
        if (px)                                        /* (NULL: the lines counted only) */
            page_text_sh(px, m, buf, x, y + n * line, size, 0xFFFFFF, 0, w);
        n++;
        t += len;
        while (*t == ' ' || *t == '\n')
            t++;
    }
    return n + (*t ? 1 : 0);                          /* (more than lines: one over) */
}

/* A description, low on the right as the game's: as large as fits between the list's top and the information line,
 * its last line by the bottom */
static void page_desc(uint32_t *px, uint8_t *m, const char *t)
{
    const float w = MX(DESC_X1) - MX(DESC_X), bottom = MY(DESC_BOTTOM), top = MY(L_Y0 + 12);
    float size = 10.5f;                                /* (one size for all, smaller only for one too long) */
    int n;
    for (;;) {
        n = page_text_wrap(NULL, NULL, t, 0, 0, w, size, size * 1.45f, 64);
        if (top + (n - 1) * size * 1.45f <= bottom || size <= 8.5f)
            break;
        size -= 0.5f;
    }
    float y = bottom - (n - 1) * size * 1.45f;
    page_text_wrap(px, m, t, MX(DESC_X), y < top ? top : y, w, size, size * 1.45f, 64);
}

/* A value's bar, as the game's Options menu has for its volumes: a silver frame pointed at both ends, its inside
 * dark, filled red as far as the value goes (frac 0-1), the value in blue on it. From x0 to x1 (page units), its
 * middle at cy, h tall. */
#define SLIDER_PIECE (FILE_PIECE | 34)   /* the Options menu's bar: 0x25D there, option.spr's 34th */
static void page_slider(uint32_t *px, uint8_t *m, float x0, float x1, float cy, float h, float frac, const char *t,
                        float size)
{
    if (piece(SLIDER_PIECE)) {                         /* the game's own: its frame, its inside red as far as the value */
        const float bh = (x1 - x0) * 23 / 160, y0 = cy - bh / 2;   /* (its 160 x 23 texels, as drawn) */
        const float u0 = 0.075f, u1 = 0.92f, v0 = 0.17f, v1 = 0.74f;
        frac = frac < 0 ? 0 : frac > 1 ? 1 : frac;
        page_piece(px, SLIDER_PIECE, x0, y0, x1 - x0, bh, 0, 0, 1, 1, 1.0f, 0);
        if (frac > 0)                                  /* (the game's dark red, lighter along its top) */
            for (int i = 0; i < 8; i++) {
                float t = (i + 0.5f) / 8;
                page_fill(px, x0 + (x1 - x0) * u0, y0 + bh * (v0 + (v1 - v0) * i / 8), (x1 - x0) * (u1 - u0) * frac,
                          bh * (v1 - v0) / 8 + 0.05f, t < 0.3f ? 0x8C1414 : 0x640808, 0.95f, 0.95f);
            }
        page_text_sh(px, m, t, (x0 + x1) / 2, cy + size * 0.33f, size, 0x46A0FF, 1, 0);
        return;
    }
    const float y0 = cy - h / 2, tip = h * 0.45f, step = h / 24;
    for (int i = 0; i < 24; i++) {                     /* the frame, its ends pointed */
        float v = (i + 0.5f) / 24, in = tip * fabsf(v - 0.5f) * 2;
        page_fill(px, x0 + in, y0 + i * step, x1 - x0 - 2 * in, step + 0.05f, 0xC8C8CC, 0.95f, 0.95f);
    }
    const float e = h * 0.14f, ix0 = x0 + tip, ix1 = x1 - tip;
    page_fill(px, ix0 - e, y0 + e, ix1 - ix0 + 2 * e, h - 2 * e, 0x0A0A0C, 1.0f, 1.0f);
    if (frac > 0)
        page_fill(px, ix0, y0 + 2 * e, (ix1 - ix0) * (frac > 1 ? 1 : frac), h - 4 * e, 0x8C0A0A, 0.95f, 0.75f);
    page_text_sh(px, m, t, (x0 + x1) / 2, cy + size * 0.33f, size, 0x46A0FF, 1, 0);
}

/* Controls' list, where it is drawn: over the Options menu as it was (page units), or on the pause menu's page */
typedef struct {
    float y0, row_h, name_x, name_w, cx[3], w[3], x1, bind_x1, val_x, text, small, head_y, help_x, help_y, help_w;
    int help_align;
    float arrow_x, more_up_y, more_down_y;
} CtlGeo;
static const CtlGeo s_geo_ov = {
    CTL_Y0, ROW_H, CTL_NAME_X + 6, 186, { 252, 343, 420 }, { 88, 88, 56 }, 446, 200, 428, 18, 15, CTL_Y0 - 8,
    223, CTL_Y0 + CTL_SHOWN * ROW_H + 16, 416, 1, 14, CTL_Y0 - 18, CTL_Y0 + CTL_SHOWN * ROW_H + 1,
};
static const CtlGeo s_geo_pz = {
    MY(L_Y0), MU(L_PITCH), MX(L_TEXT_X), MU(250), { MX(448), MX(532), MX(604) }, { MU(80), MU(80), MU(52) },
    MX(650), MX(650), MX(622), L_TEXT, 10.5f, MY(168), MX((L_X0 + 650) / 2), MY(L_Y0 + CTL_SHOWN * L_PITCH + 36), MU(560), 1,
    MX((L_X0 + 650) / 2), MY(L_Y0 - 19), MY(L_Y0 + CTL_SHOWN * L_PITCH + 4),
};

static void draw_controls(uint32_t *px, uint8_t *m, int focused, int row)
{
    const CtlGeo *g = s_plates_options ? &s_geo_ov : &s_geo_pz;
    const int plates = piece_ok(0);
    const float vx = plates ? g->val_x : 441;          /* the values' right */
    /* (grey until a row has the cursor: on the pause menu's strip, the list is not yet the one chosen) */
    const uint32_t dim = focused && (s_plates_options || row >= 0) ? 0xE6E6EB : 0xA0A0A8;
    if (!s_plates_options)                             /* (no headings: the keys and buttons say what they are) */
        s_glow_on = 0;
    if (s_plates_options)
        page_fill(px, 4, CTL_Y0 - 3, 440, 1, 0xB4B9D2, 0.35f, 0.0f);
    int capturing = ngb_bind_capturing();
    const int chosen = focused && row >= s_ctl_top && row < s_ctl_top + CTL_SHOWN ? row - s_ctl_top : -1;
    if (plates)                                        /* the plates first, the chosen one last: larger than a row, it */
        for (int pass = 0; pass < 2; pass++)           /* was under its neighbours' (their frames across it) */
            for (int i = 0; i < CTL_SHOWN && s_ctl_top + i < CTL_ROWS; i++) {
                int r = s_ctl_top + i, sel = focused && r == row;
                if (sel != pass)
                    continue;
                float y = g->y0 + i * g->row_h + row_dy(i, chosen), x0 = s_plates_options ? 0 : MX(L_X0);
                float x1 = CTL_IS_BIND(r) ? g->bind_x1 : g->x1;
                page_plate(px, sel && !s_plates_options ? SEL_X0(x0) : x0, x1, s_plates_options ? y + 2 : y,
                           sel ? 1.25f : 1.0f);
            }
    for (int i = 0; i < CTL_SHOWN && s_ctl_top + i < CTL_ROWS; i++) {
        int r = s_ctl_top + i, sel = focused && r == row;
        float y = g->y0 + i * g->row_h + (plates ? row_dy(i, chosen) : 0);
        float base = y + (plates && !s_plates_options ? MU(L_BASE) : g->row_h * 0.66f);
        float x0 = s_plates_options ? 0 : MX(L_X0), x1 = CTL_IS_BIND(r) ? g->bind_x1 : g->x1;
        (void)x0;
        (void)x1;
        if (!plates && sel) {
            page_fill(px, 0, y + 2, 10, ROW_H - 4, 0xE6E4FF, 0.95f, 0.85f);
            page_fill(px, 10, y + 2, 440, ROW_H - 4, 0x6E64DC, 0.85f, 0.05f);
        }
        const char *name = NULL;
        char v[48];
        v[0] = 0;
        if (CTL_TOGGLE(r)) {                           /* the camera's On/Off rows */
            name = s_ctl_toggle_name[CTL_TOGGLE_K(r)];
            snprintf(v, sizeof v, "%s", ctl_toggle_get(r) ? "On" : "Off");
        } else if (r == CTL_MOUSE) {
            name = "Camera Sensitivity";
            snprintf(v, sizeof v, "%d%%", ngb_bind_mouse_sensitivity());
        } else if (r == CTL_PROMPTS) {
            name = "Button Prompts";
            snprintf(v, sizeof v, "%s", ngb_bind_prompts_name(ngb_bind_prompts()));
        } else if (r == CTL_RES) {
            name = "Button Resolution";
            snprintf(v, sizeof v, "%s", ngb_bind_prompt_high() ? "High" : "Original");
        } else if (r == CTL_DEF) {
            name = "Default Controls";
        }
        if (name) {
            const float nx = g->name_x + (sel ? SEL_DX : 0);
            float nw = 260;
            if (sel && v[0] && r != CTL_MOUSE) {       /* (made smaller before it runs into the value's "<") */
                const float k = (float)PAGE_TW / PAGE_W, gap = s_plates_options ? 8 : MU(10);
                const float vw = text_width(&s_font_body, v, g->small * k, 1.0f) * 1.06f / k;
                const float aw = text_width(&s_font_body, "<>", g->small * k, 1.0f) * 1.06f / k;
                nw = vx - vw - aw - 3 * gap - (s_plates_options ? 14 : MU(14)) - nx;
            }
            page_text_sh(px, m, name, nx, base + (sel ? SEL_DROP(g->text) : 0), sel ? g->text * SEL_TEXT : g->text,
                         sel ? (s_plates_options ? 0xF5EB5A : 0xFFFFFF) : dim, 0, nw > 40 ? nw : 40);
            if (r == CTL_MOUSE) {                      /* a bar, as the game's volumes: its ends' values beside it */
                const float end = s_plates_options ? 34 : MU(36), bw = s_plates_options ? 96 : MU(112);
                const float bx1 = vx - end, bx0 = bx1 - bw, cy = base - g->small * 0.35f;
                page_slider(px, m, bx0, bx1, cy, g->row_h * 0.5f, (ngb_bind_mouse_sensitivity() - 25) / 275.0f, v,
                            g->small * 0.95f);

            } else if (v[0] && !sel) {
                page_text_sh(px, m, v, vx, base, g->small, 0xC8C8D0, 2, s_plates_options ? 0 : MU(150));
            } else if (v[0]) {                         /* (Left / Right change it: arrows clear of the value) */
                const float k = (float)PAGE_TW / PAGE_W, gap = s_plates_options ? 8 : MU(10);
                const float vw = text_width(&s_font_body, v, g->small * k, 1.0f) * 1.06f / k;
                const float aw = text_width(&s_font_body, ">", g->small * k, 1.0f) * 1.06f / k;
                const float vc = vx - aw - gap - vw / 2;   /* the value's middle: its right arrow at vx */
                page_text_sh(px, m, v, vc, base, g->small, 0xFFFFFF, 1, s_plates_options ? 0 : MU(150));
                page_text_sh(px, m, "<", vc - vw / 2 - gap, base, g->small, 0xFFFFFF, 2, 0);
                page_text_sh(px, m, ">", vx, base, g->small, 0xFFFFFF, 2, 0);
            }
            continue;
        }
        r -= CTL_BIND0;                                /* an action's row: from here r is the action */
        page_text_sh(px, m, ngb_bind_name(r), g->name_x + (sel ? SEL_DX : 0), base + (sel ? SEL_DROP(g->text) : 0), sel ? g->text * SEL_TEXT : g->text,
                     sel ? (s_plates_options ? 0xF5EB5A : 0xFFFFFF) : dim, 0, plates && s_plates_options ? 150 : g->name_w);
        for (int c = 0; c < 3; c++) {
            char nm[64];
            int fixed = c == 2 && ngb_bind_pad_fixed(r), on = sel && c == s_ctl_col;
            const char *combo = c == 2 && !ngb_bind_get(r, 2) ? ngb_bind_pad_combo(r) : NULL;   /* the game's own two buttons */
            float cx = g->cx[c], w = g->w[c], cy0 = y + g->row_h * 0.12f, ch = g->row_h * 0.76f;
            if (plates && !s_plates_options) {         /* (inside the smaller plate: its middle MU(16) down) */
                cy0 = y + MU(16 - 9.5f);
                ch = MU(19);
            }
            if (plates && !s_plates_options) {         /* (no boxes: the chosen one's the pulsing blue, as a row's) */
                if (on)
                    glow_cell(cx - w / 2, cy0, cx + w / 2, cy0 + ch);
            } else if (plates)                         /* (the chosen one in the game's lit plate's colour) */
                page_fill(px, cx - w / 2, cy0, w, ch, on ? 0x8A7A52 : 0x14141C, on ? 0.9f : 0.7f, on ? 0.9f : 0.7f);
            else
                page_fill(px, cx - w / 2, cy0, w, ch, on ? 0x6E64DC : 0x14141C, on ? 0.9f : 0.55f, on ? 0.9f : 0.55f);
            const float k = (float)PAGE_TW / PAGE_W, iy0 = (cy0 + g->row_h * 0.07f) * k, iy1 = (cy0 + ch - g->row_h * 0.07f) * k;
            const float iw = (iy1 - iy0) / k * 0.5f;   /* a picture's half width, as tall as the cell's inside */
            int in = ngb_bind_get(r, c), set = ngb_pad_set_pad();
            float at[4];
            if (on && capturing)
                snprintf(nm, sizeof nm, c == 2 ? (ngb_bind_pad_pair(r) ? "Press 1 or 2" : "Press a button") : "Press a key");
            else if (fixed || (c == 2 && (in & BIND_PAD))) {   /* the controller's buttons as pictures, its set's */
                int second = fixed ? -1 : BIND_PAD_SECOND(in);
                int first = fixed ? (r >= A_CAM_UP ? P_COUNT + 1 : P_COUNT) : (in & 0xFF);
                if (second >= 0) {                     /* two together */
                    picture_icon(px, PAGE_TW, PAGE_TH, (cx - 2 * iw - 2) * k, iy0, (cx - 2) * k, iy1,
                                 ngb_pad_picture_p(set, first), at);
                    picture_icon(px, PAGE_TW, PAGE_TH, (cx + 2) * k, iy0, (cx + 2 * iw + 2) * k, iy1,
                                 ngb_pad_picture_p(set, second), at);
                } else {
                    picture_icon(px, PAGE_TW, PAGE_TH, (cx - iw) * k, iy0, (cx + iw) * k, iy1,
                                 ngb_pad_picture_p(set, first), at);
                }
                continue;
            } else if (c < 2 && in) {                  /* a key or mouse button: its keycap, as play's prompts */
                key_icon(px, PAGE_TW, PAGE_TH, (cx - w / 2 + 3) * k, iy0, (cx + w / 2 - 3) * k, iy1, in);
                continue;
            } else if (combo) {                        /* the game's own two buttons, dimmer (none bound here) */
                int wr = ngb_bind_pad_combo_slot(r) == 8;   /* Wind Run's X + A, else Ninpo's Y + B */
                picture_icon(px, PAGE_TW, PAGE_TH, (cx - 2 * iw - 2) * k, iy0, (cx - 2) * k, iy1,
                             ngb_pad_picture_p(set, wr ? P_X : P_Y), at);
                picture_icon(px, PAGE_TW, PAGE_TH, (cx + 2) * k, iy0, (cx + 2 * iw + 2) * k, iy1,
                             ngb_pad_picture_p(set, wr ? P_A : P_B), at);
                continue;
            } else
                ngb_bind_input_name(ngb_bind_get(r, c), nm, sizeof nm);
            page_text_fit(px, m, nm, cx, base, g->small,
                          on && capturing ? 0xF5EB5A : on ? 0xFFFFFF : fixed || combo ? 0x6E6E78 : 0xC8C8D0, 1, w - 6);
        }
    }
    if (plates) {                                      /* the game's arrow plates: more above, more below */
        if (!s_plates_options)
            s_more[0] = s_more[1] = 0;
        const int list = s_plates_options || (focused && row >= 0);   /* (the pause menu's: once a row is chosen) */
        if (s_ctl_top > 0 && list)
            (s_plates_options ? page_more : page_more_at)(px, g->arrow_x, g->more_up_y, 1);
        if (s_ctl_top + CTL_SHOWN < CTL_ROWS && list)
            (s_plates_options ? page_more : page_more_at)(px, g->arrow_x, g->more_down_y, 0);
    } else {
        float bar_h = CTL_SHOWN * ROW_H, th = bar_h * CTL_SHOWN / CTL_ROWS, ty = bar_h * s_ctl_top / CTL_ROWS;
        page_fill(px, 446, CTL_Y0 + 2, 2, bar_h - 4, 0x50505A, 0.6f, 0.6f);
        page_fill(px, 446, CTL_Y0 + 2 + ty, 2, th - 4, 0xC8C4FF, 0.9f, 0.9f);
    }
    const char *help = NULL;
    if (focused && row >= 0 && capturing)
        help = s_ctl_col != 2 ? "Press a key or mouse button (Esc cancels)."
             : ngb_bind_pad_pair(row - CTL_BIND0) ? "Press a button, or two together for a pair (wait to cancel)."
             : "Press the controller's button (wait to cancel).";
    else if (focused && row == CTL_DEF)
        help = "Every action as it was.";
    else if (focused && CTL_TOGGLE(row))
        help = s_ctl_toggle_help[CTL_TOGGLE_K(row)];
    else if (focused && row == CTL_MOUSE)
        help = "How fast the right stick and the mouse turn the camera (play only).";
    else if (focused && row == CTL_PROMPTS)
        help = "The buttons the prompts show. Auto: whichever controller or keyboard is in use.";
    else if (focused && row == CTL_RES)
        help = "Original: as sharp as the game's own buttons. High: drawn sharper, the Xbox buttons too.";
    else if (focused && row >= 0)
        help = s_ctl_col == 2 && ngb_bind_pad_fixed(row - CTL_BIND0) ? ngb_bind_help(row - CTL_BIND0)
             : ngb_pad_prompts_ps() ? "Cross: change   Square / Delete: clear   (play only; the menus keep theirs)"
             : ngb_pad_prompts_nintendo() && ngb_bind_nintendo_position()
             ? "B: change   Y / Delete: clear   (play only; the menus keep theirs)"
             : "A: change   X / Delete: clear   (play only; the menus keep theirs)";
    if (focused && help)
        page_text_sh(px, m, help, g->help_x, g->help_y, s_plates_options ? 14 : 11.5f, 0xFFFFFF, g->help_align, g->help_w);
}

/* A value's bar on a settings row, centred on vc (page units), its line's base at base: lo and hi beside it */
static void page_vol_bar(uint32_t *px, uint8_t *m, float vc, float base, int v, int lo, int hi)
{
    char t[8];
    snprintf(t, sizeof t, "%d", v);
    const float w = MU(104), cy = base - L_TEXT * 0.3f;
    page_slider(px, m, vc - w / 2, vc + w / 2, cy, MU(16), (float)(v - lo) / (hi - lo), t, L_TEXT * 0.72f);
}

/* The page under the Settings tab: the categories' strip, then the chosen one's rows (SET_SHOWN of them, scrolled),
 * the chosen row's description low on the right */
static void draw_page(int focused, int cat, int row)
{
    static uint32_t px[PAGE_TW * PAGE_TH];
    static uint8_t m[PAGE_TW * PAGE_TH];
    const float k = (float)PAGE_TW / PAGE_W;
    memset(px, 0, sizeof px);
    memset(m, 0, sizeof m);   /* (page_text clears only each line's box) */

    const int plates = piece_ok(0) && piece(0x187) && piece(0x186);
    s_glow_on = 0;
    s_more[0] = s_more[1] = 0;
    /* The strip as drawn last, kept: drawn again only when what it shows changes (the category, the cursor on the
     * page or not, the categories shown), not at each move along the rows */
    #define SC_ROWS 80                                 /* (its texel rows: above the rows' plates) */
    static struct {
        int valid, key[8];
        uint32_t px[PAGE_TW * SC_ROWS];
        float cat_x[CATS][2], head[2], head_cx, head_tw;
        int head_on, head_w, head_h;
    } sc;
    int sc_key[8] = { cat, focused, s_plates_options, plates, plate_kind(), s_game_font, 0, (int)(s_cap_h * 1000) };
    for (int c = 0; c < CATS; c++)
        sc_key[6] |= cat_shown(c) << c;
    sc_key[6] |= (focused && gh_ready()) << 16;
    if (sc.valid && !memcmp(sc.key, sc_key, sizeof sc_key)) {
        memcpy(px, sc.px, sizeof sc.px);
        memcpy(s_cat_x, sc.cat_x, sizeof s_cat_x);
        s_head[0] = sc.head[0];
        s_head[1] = sc.head[1];
        s_head_cx = sc.head_cx;
        s_head_tw = sc.head_tw;
        s_head_on = sc.head_on;
        s_head_w = sc.head_w;
        s_head_h = sc.head_h;
        goto strip_done;
    }
    /* The words at the size of the game's (the Weapon page's), or smaller until they fit with a fair gap */
    const float x0 = MX(86 + 16), room = MX(STRIP_X1M - 60) - x0;
    /* (as the game's sub-pages' names, measured on its Info page: its menu font a texel to a menu unit tall and
     *  0.7 of one wide, the names 19.6 of the menu's units apart; smaller only if they would not fit) */
    #define STRIP_SX 0.7f
    float x = x0, words = 0, gap = MU(19.6f);
    float fs = s_game_font && s_cap_h > 0 ? s_cap_h / (0.66f * PG_S) : 13.5f;
    int shown = 0;
    for (;;) {
        words = 0;
        shown = 0;
        for (int c = 0; c < CATS; c++)
            if (cat_shown(c)) {
                words += text_width(&s_font_body, s_cat_name[c], fs * k, STRIP_SX) / k;
                shown++;
            }
        if (words + gap * (shown - 1) <= room || fs <= 10)
            break;
        fs -= 0.5f;
    }
    /* The strip as long as its words, as the game's: its frame 24.7 of the menu's units past the last name's last
     * letter (its Info page's after Kunai Scrolls), the frame 40 before the strip's end. (The letter's ink, not its
     * cell: the cells run on past it.) */
    float ink = 0;
    {
        static uint8_t im[1024 * 96];
        int last = -1;
        for (int c = 0; c < CATS; c++)
            if (cat_shown(c))
                last = c;
        memset(im, 0, sizeof im);
        if (last >= 0)
            draw_text(im, 1024, 96, &s_font_body, s_cat_name[last], fs * k, STRIP_SX, 2, 72);
        for (int X = 1023; X >= 0 && !ink; X--)
            for (int Y = 0; Y < 96; Y++)
                if (im[Y * 1024 + X] > 64) {
                    ink = (X + 1 - 2) / k;
                    break;
                }
        if (last >= 0 && !ink)
            ink = text_width(&s_font_body, s_cat_name[last], fs * k, STRIP_SX) / k;
        if (last >= 0)
            ink -= text_width(&s_font_body, s_cat_name[last], fs * k, STRIP_SX) / k;   /* (from the cells' end) */
    }
    const float sx1 = fminf(MX(STRIP_X1M), x0 + words + gap * (shown - 1) + ink + MU(24.7f + 40));
    if (plates) {
        /* (dimmed while the page has not the cursor, as the game's: 0.67 of its brightness, measured on its Info
         *  page's ornament) */
        page_strip(px, MX(STRIP_X0M), sx1, MY(STRIP_YM), s_plates_options || focused ? 1.0f : 0.67f);
        page_fade_left(px, MX(STRIP_X0M), MX(STRIP_X0M + 56), MY(STRIP_YM), MY(STRIP_YM + 41));
    }
    else
        page_fill(px, MX(STRIP_X0M), MY(STRIP_YM + 4), sx1 - MX(STRIP_X0M), MU(24), 0x14141C, 0.8f, 0.8f);
    const int strip_h = AN_STRIP_Y1 - AN_STRIP_Y0;
    if (strip_h > 0 && strip_h <= AN_STRIP_MAX_H)
        memcpy(s_strip_bare, px + (size_t)AN_STRIP_Y0 * PAGE_TW, sizeof *px * PAGE_TW * (size_t)strip_h);
    s_strip_bare_gen++;
    /* (the baseline: the game's letters' cells from 125.5 down, their capitals' foot that far in) */
    const float sbase = s_game_font && s_cap_h > 0 ? MY(125.5f + (s_cap_top + s_cap_h) * fs * 0.66f * PG_S / s_cap_h)
                                                   : MY(STRIP_YM + 22);
    s_head_on = 0;
    for (int c = 0; c < CATS; c++) {
        if (!cat_shown(c)) {
            s_cat_x[c][0] = s_cat_x[c][1] = -1;     /* (no place for the mouse either) */
            continue;
        }
        float w = text_width(&s_font_body, s_cat_name[c], fs * k, STRIP_SX) / k;
        const int on = c == cat;
        if (on && focused && gh_ready()) {             /* glowing, its own sprites (s_head) */
            /* (measured on the game's Weapon page: the haze about 20 of the menu's units past the letters, the
             *  strip's height; the letters squeezed as the others) */
            const int pad = (int)(MU(22) * k), bh = (int)(MU(32) * k), ascent = (int)(MU(21) * k);
            const float tw = text_width(&s_font_body, s_cat_name[c], fs * k, STRIP_SX);
            const int bw = (int)tw + 2 * pad < GH_TW ? (int)tw + 2 * pad : GH_TW;
            static uint8_t gm[GH_TW * 128];
            memset(gm, 0, sizeof gm);
            draw_text(gm, GH_TW, 128, &s_font_body, s_cat_name[c], fs * k, STRIP_SX, (float)pad, (float)ascent);
            memset(s_gh_px, 0, sizeof s_gh_px);
            for (int y = 0; y < bh; y++)
                for (int X = 0; X < bw; X++) {
                    const int i = y * GH_TW + X;
                    const float core = gm[i] / 255.0f;
                    if (core > 0) {                    /* (the letters, over a thin dark edge as the page's) */
                        const uint32_t col = 0xFFFFFF;
                        s_gh_px[(128 + y) * GH_TW + X] = (uint32_t)lroundf(core * 255) << 24 | col;
                    } else if (y > 0 && X > 0 && gm[i - GH_TW - 1]) {
                        s_gh_px[(128 + y) * GH_TW + X] = (uint32_t)lroundf(gm[i - GH_TW - 1] * 0.6f) << 24;
                    }
                }
            s_head[0] = x - pad / k;
            s_head_cx = x + tw / k / 2;
            s_head_tw = tw / k;
            s_head[1] = sbase - ascent / k;
            s_head_w = bw;
            s_head_h = bh;
            s_head_on = 1;
            gh_upload();
        } else {
            /* (the game's greys, measured: lighter while its list has the cursor, the chosen one white then; on its
             *  tab, the one it has a little lighter than the rest) */
            s_sh_wide = STRIP_SX;
            page_text_sh(px, m, s_cat_name[c], x, sbase, fs,
                         focused ? (on ? 0xFFFFFF : 0x7F7F7F) : on ? 0x7A7A7A : 0x4C4C4C, 0, 0);
            s_sh_wide = 0;
        }
        s_cat_x[c][0] = x - gap / 2;
        s_cat_x[c][1] = x + w + gap / 2;
        x += w + gap;
    }

    memcpy(sc.px, px, sizeof sc.px);
    memcpy(sc.key, sc_key, sizeof sc_key);
    memcpy(sc.cat_x, s_cat_x, sizeof s_cat_x);
    sc.head[0] = s_head[0];
    sc.head[1] = s_head[1];
    sc.head_cx = s_head_cx;
    sc.head_tw = s_head_tw;
    sc.head_on = s_head_on;
    sc.head_w = s_head_w;
    sc.head_h = s_head_h;
    sc.valid = 1;
strip_done:
    s_anim_src.px = px;
    s_anim_src.strip = 1;
    if (cat == CAT_CTL) {
        draw_controls(px, m, focused, row);
        s_anim_src.rows = CTL_SHOWN;
        s_anim_src.chosen = focused && row >= s_ctl_top && row < s_ctl_top + CTL_SHOWN ? row - s_ctl_top : -1;
        s_anim_src.x1 = PAGE_W;
        page_upload(px);
        return;
    }
    s_anim_src.rows = SET_SHOWN;
    s_anim_src.x1 = MX(DESC_X - 2);
    int n = cat_count(cat), top = set_top(cat, n, focused ? row : -1);
    const int chosen = focused && row >= top && row < top + SET_SHOWN ? row : -1;
    s_anim_src.chosen = chosen >= 0 ? chosen - top : -1;
    if (plates)                                        /* the plates first, the chosen one last (as Controls') */
        for (int pass = 0; pass < 2; pass++)
            for (int i = top; i < n && i < top + SET_SHOWN; i++) {
                int sel = focused && i == row;
                if (sel == pass)
                    page_plate(px, sel ? SEL_X0(MX(L_X0)) : MX(L_X0),
                               sel ? fminf(SEL_X1(MX(L_X0), MX(SET_X1M)), MX(SET_X1M + 24)) : MX(SET_X1M),
                               MY(L_Y0) + (i - top) * MU(L_PITCH) + row_dy(i, chosen), sel ? 1.25f : 1.0f);
            }
    for (int i = top; i < n && i < top + SET_SHOWN; i++) {
        int set = s_cat_rows[cat][i];
        float y = MY(L_Y0) + (i - top) * MU(L_PITCH), base = y + (plates ? MU(L_BASE) + row_dy(i, chosen) : MU(L_PITCH) * 0.66f);
        int sel = focused && i == row;
        char val[48];
        if (!plates && sel)
            page_fill(px, MX(L_X0), y + 2, MX(SET_X1M) - MX(L_X0), MU(L_PITCH) - 4, 0x6E64DC, 0.85f, 0.05f);
        value_text(set, val, sizeof val);
        const float vc = MX(SET_VAL_XM) + (sel ? MU(12) : 0);   /* (the chosen plate is further right) */
        const float nx = MX(L_TEXT_X) + (sel ? SEL_DX : 0);
        float ax = 0, nw = MX(SET_VAL_XM - SET_VAL_W / 2 - 14) + (sel ? MU(12) : 0) - nx;   /* (the name's room) */
        if (sel && !IS_ACTION(set) && !IS_VOL(set) && set != S_FOV) {   /* (out past a long value) */
            const float k = (float)PAGE_TW / PAGE_W;
            float vw = text_width(&s_font_body, val, L_TEXT * 0.92f * k, 1.0f) * 1.06f / k;
            vw = vw > MU(SET_VAL_W) ? MU(SET_VAL_W) : vw;
            ax = vw / 2 + MU(12) > MU(64) ? vw / 2 + MU(12) : MU(64);
            if (vc - ax - MU(24) - nx < nw)            /* (the name made smaller before it runs into the "<") */
                nw = vc - ax - MU(24) - nx;
        }
        page_text_sh(px, m, s_label[set], nx, base + (sel ? SEL_DROP(L_TEXT) : 0),
                     sel ? L_TEXT * SEL_TEXT : L_TEXT, sel ? 0xFFFFFF : focused && row >= 0 ? 0xE6E6EB : 0xA0A0A8, 0, nw);
                                                       /* (grey until a row has the cursor, not on the strip) */
        if (IS_VOL(set)) {                             /* the Options menu's bar, its ends' values beside it */
            page_vol_bar(px, m, vc, base, ngb_pc_setting(set), 0, 100);
            continue;
        }
        if (set == S_FOV) {                            /* (the same: 50, the game's own, to 100) */
            page_vol_bar(px, m, vc, base, ngb_pc_setting(set) ? ngb_pc_setting(set) : 50, 50, 100);
            continue;
        }
        page_text_sh(px, m, val, vc, base, L_TEXT * 0.92f, sel ? 0xFFFFFF : 0xB4B4BC, 1, MU(SET_VAL_W));
        if (ax > 0) {
            page_text_sh(px, m, "<", vc - ax, base, L_TEXT, 0xFFFFFF, 1, 0);
            page_text_sh(px, m, ">", vc + ax, base, L_TEXT, 0xFFFFFF, 1, 0);
        }
    }
    const float mid = MX((L_X0 + SET_X1M) / 2);       /* more above, more below: the game's arrow plates, mid-list, */
    const int list = focused && row >= 0;             /* once a row is chosen (as the game's) */
    if (top > 0 && list)
        page_more_at(px, mid, MY(L_Y0 - 19), 1);
    if (top + SET_SHOWN < n && list)
        page_more_at(px, mid, MY(L_Y0 + SET_SHOWN * L_PITCH + 4), 0);
    if (focused && row >= 0 && row < n)
        page_desc(px, m, s_help[s_cat_rows[cat][row]]);
    page_upload(px);
}


/* ---------- RECOMP SETTINGS' pictures ---------- */

/* While the main menu's RECOMP SETTINGS has the Options menu (src/pc_menu.c)
 * its pictures say so: the header ("OPTIONS", sprite 0x23D) reads SETTINGS
 * and the category words (sprites 0x248-0x24D, slices of one texture) are
 * Graphics Settings, Display Settings, Sound Settings, Gameplay, Cheats and Controls. Each is a texture of
 * ours put in the game's texture's place, the words drawn in the game's
 * pictures' style -- the size, the condensing and the colour of each row of
 * the letters measured from them, the shadow under them -- Liberation Serif
 * (SIL Open Font License). Put back once the main menu is. */
int ngb_recomp_menu_active(void);   /* src/pc_menu.c */
void ngb_recomp_menu_seen(void);
static uint32_t sprite_def(uint32_t id);

#define RP_HEADER 0x23D
#define RP_LABEL0 0x248
#define RP_LABELS 6
#define RP_WORDS 6
static const char *const s_rp_word[RP_WORDS] = { "GRAPHICS SETTINGS", "DISPLAY SETTINGS", "SOUND SETTINGS",
                                                 "GAMEPLAY", "CHEATS", "CONTROLS" };

static struct {
    GuestTex t;
    int made;
    uint32_t orig;                /* the game's header pointer in the texture table */
} s_rp[2];                        /* 0 the header, 1 the words */
static float s_rp_uv[RP_LABELS][2], s_rp_orig_uv[RP_LABELS][2];
static stbtt_fontinfo s_font_bold;

/* The letters of the picture px (w x h) between columns x0 and x1: the
 * rows of their capitals (bright texels), the colour of each row, and their
 * width. */
typedef struct { int top, bot, left, right; uint32_t row[128]; } Style;

static void measure(const uint32_t *px, int w, int h, int x0, int x1, Style *st)
{
    st->top = h; st->bot = -1; st->left = w; st->right = -1;
    for (int y = 0; y < h && y < 128; y++) {
        int r = 0, g = 0, b = 0, n = 0;
        for (int x = x0; x < x1; x++) {
            uint32_t c = px[y * w + x];
            if ((c >> 24) > 200 && luma(c) > 110) {
                r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; n++;
                if (y < st->top) st->top = y;
                if (y > st->bot) st->bot = y;
                if (x < st->left) st->left = x;
                if (x > st->right) st->right = x;
            }
        }
        st->row[y] = n ? (uint32_t)(r / n) << 16 | (uint32_t)(g / n) << 8 | (uint32_t)(b / n) : 0;
    }
    /* Rows with few letter texels take their neighbours' colour. */
    for (int y = st->top; y <= st->bot && y < 128; y++)
        if (!st->row[y] && y > st->top)
            st->row[y] = st->row[y - 1];
}

/* The font size whose capital H is cap texels tall. */
static float cap_px(const stbtt_fontinfo *f, float cap)
{
    int x0, y0, x1, y1;
    stbtt_GetCodepointBox(f, 'H', &x0, &y0, &x1, &y1);
    return cap / ((y1 - y0) * stbtt_ScaleForPixelHeight(f, 1.0f));
}

/* word into px (w x h, cleared where it goes) at x, in st's rows and colours:
 * a soft dark shadow down and right, then the letters. Returns its width. */
static int styled_word(uint32_t *px, int w, int h, const stbtt_fontinfo *f, const char *word,
                       float sx, int x, const Style *st, int shadow)
{
    float cap = (float)(st->bot - st->top + 1), size = cap_px(f, cap);
    int game = s_game_font;
    s_game_font = 0;
    int ww = (int)ceilf(text_width(f, word, size, sx)) + 2;
    uint8_t *m = calloc((size_t)w * h, 1);
    draw_text(m, w, h, f, word, size, sx, (float)x, (float)st->bot + 1);
    s_game_font = game;
    float *sh = malloc(sizeof *sh * w * h);
    for (int y = 0; y < h; y++)
        for (int X = 0; X < w; X++) {
            int sx0 = X - shadow, sy0 = y - shadow;
            sh[y * w + X] = sx0 >= 0 && sy0 >= 0 ? m[sy0 * w + sx0] / 255.0f : 0;
        }
    box_blur(sh, w, h, shadow > 1 ? 2 : 1);
    for (int y = 0; y < h; y++)
        for (int X = x - 2; X < x + ww + shadow + 3 && X < w; X++) {
            if (X < 0)
                continue;
            float a = m[y * w + X] / 255.0f, s2 = fminf(sh[y * w + X] * 1.6f, 1.0f) * 0.9f;
            int ry = y < st->top ? st->top : y > st->bot ? st->bot : y;
            uint32_t col = st->row[ry] ? st->row[ry] : 0xE0E0E0;
            float oa = a + s2 * (1 - a);
            uint32_t c = oa > 0 ? mix(0x000000, col, a / oa) : 0;
            px[y * w + X] = (uint32_t)lroundf(oa * 255) << 24 | (c & 0xFFFFFF);
        }
    free(sh);
    free(m);
    return ww;
}

/* The squeeze that makes the font's word as wide as the picture's. */
static float squeeze(const stbtt_fontinfo *f, const char *word, const Style *st)
{
    float size = cap_px(f, (float)(st->bot - st->top + 1));
    int game = s_game_font;
    s_game_font = 0;
    float natural = text_width(f, word, size, 1.0f);
    s_game_font = game;
    float k = natural > 0 ? (st->right - st->left + 1) / natural : 1.0f;
    return k < 0.6f ? 0.6f : k > 1.2f ? 1.2f : k;
}

static int rp_make_header(uint32_t hdr, uint32_t pal)
{
    int w, h;
    uint32_t *ref = read_texture(hdr, pal, &w, &h);
    if (!ref || h > 128)
        return free(ref), 0;
    Style st;
    measure(ref, w, h, 0, w, &st);
    if (st.bot <= st.top)
        return free(ref), 0;
    float sx = squeeze(&s_font_bold, "OPTIONS", &st);
    float size = cap_px(&s_font_bold, (float)(st.bot - st.top + 1));
    int game = s_game_font;
    s_game_font = 0;
    float tw = text_width(&s_font_bold, "SETTINGS", size, sx);
    s_game_font = game;
    float room = (st.right - st.left + 1) * 1.04f;    /* OPTIONS' width: clear of the ornaments */
    if (tw > room)
        sx *= room / tw, tw = room;
    int x = (int)lroundf((st.left + st.right) / 2.0f - tw / 2);
    uint32_t *px = calloc((size_t)w * h, sizeof *px);
    styled_word(px, w, h, &s_font_bold, "SETTINGS", sx, x, &st, 2);
    int ok = make_texture(&s_rp[0].t, w, h, MEM32(hdr + 0xC) & 0xFF);
    if (ok)
        upload(&s_rp[0].t, px);
    free(px);
    free(ref);
    return ok;
}

static int rp_make_words(uint32_t hdr, uint32_t pal)
{
    int w, h;
    uint32_t *ref = read_texture(hdr, pal, &w, &h);
    uint32_t dexit = sprite_def(RP_LABEL0 + 5);
    if (!ref || h > 128 || !dexit)
        return free(ref), 0;
    Style st;                                          /* from the game's EXIT */
    measure(ref, w, h, (int)(MEMF(dexit) * w), (int)(MEMF(dexit + 8) * w), &st);
    if (st.bot <= st.top)
        return free(ref), 0;
    float sx = squeeze(&s_font_body, "EXIT", &st);
    uint32_t *px = calloc((size_t)w * h, sizeof *px);
    int x = 4;
    for (int i = 0; i < RP_WORDS; i++) {
        int ww = styled_word(px, w, h, &s_font_body, s_rp_word[i], sx, x, &st, 1);
        s_rp_uv[i][0] = (float)x / w;
        s_rp_uv[i][1] = (float)(x + ww + 2) / w;
        x += ww + 12;
    }
    for (int i = RP_WORDS; i < RP_LABELS; i++) {       /* the game's other: nothing */
        s_rp_uv[i][0] = (float)(w - 6) / w;
        s_rp_uv[i][1] = (float)(w - 2) / w;
    }
    int ok = x < w - 8 && make_texture(&s_rp[1].t, w, h, MEM32(hdr + 0xC) & 0xFF);
    if (ok)
        upload(&s_rp[1].t, px);
    free(px);
    free(ref);
    return ok;
}

/* The category column (sub_0021B380) draws six rows, each its plates then
 * its word: ours are five, so what comes after our last word (0x24C) until
 * the game's sixth (0x24D) is not drawn. */
static int rp_skip(uint32_t id)
{
    static int after;
    if (RP_WORDS >= RP_LABELS)                        /* six: the game's six rows, all drawn */
        return 0;
    if (id == RP_LABEL0 + RP_WORDS - 1) {
        after = 1;
        return 0;
    }
    if (!after || id < 0x242 || id > RP_LABEL0 + 5)
        return 0;
    if (id == RP_LABEL0 + 5)
        after = 0;
    return 1;
}

/* Each sprite the game queues while RECOMP SETTINGS is open: ours in place. */
static void rp_check(uint32_t id)
{
    if (id != RP_HEADER && (id < RP_LABEL0 || id >= RP_LABEL0 + RP_LABELS))
        return;
    ngb_recomp_menu_seen();
    if (!s_font_bold.data && !stbtt_InitFont(&s_font_bold, ngb_font_label, 0))
        return;
    if (!s_font_body.data && !stbtt_InitFont(&s_font_body, ngb_font_body, 0))
        return;
    int k = id == RP_HEADER ? 0 : 1;
    uint32_t def = sprite_def(id);
    if (!def)
        return;
    uint32_t entry = 0x8DBB28 + MEM32(def + 0x10) * 8;
    if (s_rp[k].made < 0)
        return;                                        /* could not: the game's */
    if (!s_rp[k].made) {
        int ok = k == 0 ? rp_make_header(MEM32(entry), MEM32(entry + 4))
                        : rp_make_words(MEM32(entry), MEM32(entry + 4));
        s_rp[k].made = ok ? 1 : -1;
        if (!ok) {
            fprintf(stderr, "[RECOMP] the Options %s picture is not one read here: the game's\n",
                    k ? "category" : "header");
            return;
        }
    }
    if (MEM32(entry) != s_rp[k].t.hdr) {
        s_rp[k].orig = MEM32(entry);
        MEM32(entry) = s_rp[k].t.hdr;
    }
    if (k == 1)
        for (int i = 0; i < RP_LABELS; i++) {
            uint32_t d = sprite_def(RP_LABEL0 + i);
            if (d && MEMF(d) != s_rp_uv[i][0]) {
                s_rp_orig_uv[i][0] = MEMF(d);
                s_rp_orig_uv[i][1] = MEMF(d + 8);
                MEMF(d) = s_rp_uv[i][0];
                MEMF(d + 8) = s_rp_uv[i][1];
            }
        }
}

void ngb_recomp_pictures_off(void)
{
    for (int k = 0; k < 2; k++) {
        uint32_t def = sprite_def(k ? RP_LABEL0 : RP_HEADER);
        if (s_rp[k].made <= 0 || !def)
            continue;
        uint32_t entry = 0x8DBB28 + MEM32(def + 0x10) * 8;
        if (MEM32(entry) == s_rp[k].t.hdr)
            MEM32(entry) = s_rp[k].orig;
    }
    for (int i = 0; i < RP_LABELS; i++) {
        uint32_t d = sprite_def(RP_LABEL0 + i);
        if (d && MEMF(d) == s_rp_uv[i][0] && s_rp[1].made > 0) {
            MEMF(d) = s_rp_orig_uv[i][0];
            MEMF(d + 8) = s_rp_orig_uv[i][1];
        }
    }
}

/* ---------- keyboard prompts ---------- */

/* While the keyboard and mouse are in use (xboxrecomp's
 * xbox_InputKeyboardActive), the game's button icons -- one 128x32 texture,
 * X Y B A L R in 21x23 cells (sprites 5-10) -- are keys and mouse buttons
 * instead: keycaps made from the game's own art (src/game_prompts.c), drawn
 * at KS times the texture's size. In play the keys and buttons bound to the
 * actions (src/bindings.c); in the menus the mouse buttons (choose, back), K,
 * Space, Shift and Q. A key the set has no picture of: a blank key with the
 * key's name. Until the game's art is read, or if it cannot be, every prompt
 * is typed: the key's or button's name on a plain dark key (typed_icon). */
int xbox_InputKeyboardActive(void);
int ngb_menu_up(void);

#include <SDL_scancode.h>
#include <SDL_timer.h>
#include "game_prompts.h"         /* the prompts made from the game's own art */

#define KC_W 128
#define KC_H 32
#define KC_CELL_W 21
#define KC_CELL_H 23
#define KS 4                      /* the icons drawn at 4x the game's texture */

/* The picture's name for an input (src/bindings.h), or NULL: none in the set -- also for keys a picture would
 * show the same as another's (Mouse 4 and 5, the right-hand Shift, Ctrl, Alt and Windows keys, the keypad's):
 * key_icon writes their names on a blank key instead. */
static const char *key_picture(int in)
{
    static char name[40];
    if (in & BIND_MOUSE) {
        int b = in & 0xFF;
        return b == 1 ? "Mouse_Left_Key_Dark" : b == 2 ? "Mouse_Middle_Key_Dark" : b == 3 ? "Mouse_Right_Key_Dark"
                                                                                       : NULL;
    }
    if (in >= SDL_SCANCODE_A && in <= SDL_SCANCODE_Z) {
        snprintf(name, sizeof name, "%c_Key_Dark", 'A' + (in - SDL_SCANCODE_A));
        return name;
    }
    if (in >= SDL_SCANCODE_1 && in <= SDL_SCANCODE_0) {
        snprintf(name, sizeof name, "%d_Key_Dark", in == SDL_SCANCODE_0 ? 0 : 1 + (in - SDL_SCANCODE_1));
        return name;
    }
    if (in >= SDL_SCANCODE_F1 && in <= SDL_SCANCODE_F12) {
        snprintf(name, sizeof name, "F%d_Key_Dark", 1 + (in - SDL_SCANCODE_F1));
        return name;
    }
    switch (in) {
    case SDL_SCANCODE_SPACE:        return "Space_Key_Dark";
    case SDL_SCANCODE_LSHIFT:       return "Shift_Key_Dark";
    case SDL_SCANCODE_LCTRL:        return "Ctrl_Key_Dark";
    case SDL_SCANCODE_LALT:         return "Alt_Key_Dark";
    case SDL_SCANCODE_TAB:          return "Tab_Key_Dark";
    case SDL_SCANCODE_ESCAPE:       return "Esc_Key_Dark";
    case SDL_SCANCODE_RETURN:       return "Enter_Key_Dark";
    case SDL_SCANCODE_BACKSPACE:    return "Backspace_Key_Dark";
    case SDL_SCANCODE_CAPSLOCK:     return "Caps_Lock_Key_Dark";
    case SDL_SCANCODE_DELETE:       return "Del_Key_Dark";
    case SDL_SCANCODE_INSERT:       return "Insert_Key_Dark";
    case SDL_SCANCODE_HOME:         return "Home_Key_Dark";
    case SDL_SCANCODE_END:          return "End_Key_Dark";
    case SDL_SCANCODE_PAGEUP:       return "Page_Up_Key_Dark";
    case SDL_SCANCODE_PAGEDOWN:     return "Page_Down_Key_Dark";
    case SDL_SCANCODE_UP:           return "Arrow_Up_Key_Dark";
    case SDL_SCANCODE_DOWN:         return "Arrow_Down_Key_Dark";
    case SDL_SCANCODE_LEFT:         return "Arrow_Left_Key_Dark";
    case SDL_SCANCODE_RIGHT:        return "Arrow_Right_Key_Dark";
    case SDL_SCANCODE_MINUS:        return "Minus_Key_Dark";
    case SDL_SCANCODE_KP_PLUS:      return "Plus_Key_Dark";
    case SDL_SCANCODE_LEFTBRACKET:  return "Bracket_Left_Key_Dark";
    case SDL_SCANCODE_RIGHTBRACKET: return "Bracket_Right_Key_Dark";
    case SDL_SCANCODE_SEMICOLON:    return "Semicolon_Key_Dark";
    case SDL_SCANCODE_APOSTROPHE:   return "Quote_Key_Dark";
    case SDL_SCANCODE_SLASH:        return "Slash_Key_Dark";
    case SDL_SCANCODE_GRAVE:        return "Tilda_Key_Dark";
    case SDL_SCANCODE_COMMA:        return "Mark_Left_Key_Dark";
    case SDL_SCANCODE_PERIOD:       return "Mark_Right_Key_Dark";
    case SDL_SCANCODE_NUMLOCKCLEAR: return "Num_Lock_Key_Dark";
    case SDL_SCANCODE_PRINTSCREEN:  return "Print_Screen_Key_Dark";
    case SDL_SCANCODE_LGUI:         return "Win_Key_Dark";
    default:                        return NULL;
    }
}

/* What the pictures are made from: 1 once the game's own art is read (src/game_prompts.c: the prompts made
 * from it), 0 the typed ones meanwhile. Part of each generation below, so what was typed is made again. */
static unsigned pic_gen(void)
{
    return ngb_bind_generation() * 2u + (unsigned)ngb_gp_ready();
}

static int picture_into(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, uint8_t *img,
                        int iw, int ih, int whole, float at[4]);

/* A plain dark key over the box (ox, oy, w, h), its corners rounded, over what is there: the typed prompts'
 * (until the game's art is read) */
static void typed_key(uint32_t *px, int pw, int ph, float ox, float oy, float w, float h)
{
    float r = fminf(w, h) * 0.2f, cx = ox + w / 2, cy = oy + h / 2, edge = fmaxf(1.0f, fminf(w, h) * 0.05f);
    for (int Y = (int)floorf(oy); Y < (int)ceilf(oy + h) && Y < ph; Y++)
        for (int X = (int)floorf(ox); X < (int)ceilf(ox + w) && X < pw; X++) {
            if (X < 0 || Y < 0)
                continue;
            float dx = fmaxf(0, fabsf(X + 0.5f - cx) - (w / 2 - r)), dy = fmaxf(0, fabsf(Y + 0.5f - cy) - (h / 2 - r));
            float sd = sqrtf(dx * dx + dy * dy) - r;            /* (negative inside) */
            float a = fminf(1, fmaxf(0, 0.5f - sd));
            if (a <= 0)
                continue;
            uint32_t c = -sd < edge ? 0x5A5A64 : 0x26262B;      /* a lighter rim */
            uint32_t d = px[Y * pw + X];
            float da = (d >> 24) / 255.0f, oa = a + da * (1 - a);
            uint32_t m = oa > 0 ? mix(d, c, a / oa) : c;
            px[Y * pw + X] = (uint32_t)lroundf(oa * 255) << 24 | (m & 0xFFFFFF);
        }
}

/* The typed prompts' short names: a key's or button's full name ("Mouse Left", "Backspace", "Left Shift") is
 * unreadable at a prompt's size, so the usual abbreviations; the names already short stay. */
static const char *typed_short(const char *label)
{
    static const struct { const char *from, *to; } k[] = {
        { "Mouse Left", "LMB" }, { "Mouse Right", "RMB" }, { "Mouse Middle", "MMB" }, { "Mouse 4", "M4" },
        { "Mouse 5", "M5" }, { "Return", "Enter" }, { "Keypad Enter", "Enter" }, { "Backspace", "Bksp" },
        { "Escape", "Esc" }, { "Left Shift", "Shift" }, { "Right Shift", "Shift" }, { "Left Ctrl", "Ctrl" },
        { "Right Ctrl", "Ctrl" }, { "Left Alt", "Alt" }, { "Right Alt", "Alt" }, { "Left GUI", "Win" },
        { "Right GUI", "Win" }, { "CapsLock", "Caps" }, { "Delete", "Del" }, { "Insert", "Ins" },
        { "PageUp", "PgUp" }, { "PageDown", "PgDn" }, { "Numlock", "Num" }, { "PrintScreen", "PrtSc" },
        { "ScrollLock", "ScrLk" }, { "Pause", "Pause" }, { "Application", "Menu" }, { "Select", "Sel" },
        { "L Stick", "LS" }, { "R Stick", "RS" }, { "D-Pad Up", "Up" }, { "D-Pad Down", "Down" },
        { "D-Pad Left", "Left" }, { "D-Pad Right", "Right" },
    };
    static char kp[16];
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++)
        if (!strcmp(label, k[i].from))
            return k[i].to;
    if (!strncmp(label, "Keypad ", 7) && strlen(label + 7) <= 2) {   /* "Keypad 8": "KP8" */
        snprintf(kp, sizeof kp, "KP%s", label + 7);
        return kp;
    }
    return label;
}

/* A PlayStation face button's symbol for its typed name (0 none): 1 Cross, 2 Circle, 3 Square, 4 Triangle */
static int typed_symbol_kind(const char *label)
{
    return !strcmp(label, "Cross") ? 1 : !strcmp(label, "Circle") ? 2 : !strcmp(label, "Square") ? 3
         : !strcmp(label, "Triangle") ? 4 : 0;
}

static float seg_dist(float px_, float py_, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px_ - ax, wy = py_ - ay;
    float t = fmaxf(0, fminf(1, (wx * vx + wy * vy) / (vx * vx + vy * vy)));
    float dx = wx - t * vx, dy = wy - t * vy;
    return sqrtf(dx * dx + dy * dy);
}

/* The symbol drawn as a stroke in its colour (as on the pad) over the key at (ox, oy, dw, dh): far more
 * legible than its name at a prompt's size */
static void typed_symbol(uint32_t *px, int pw, int ph, float ox, float oy, float dw, float dh, int kind)
{
    static const uint32_t col[5] = { 0, 0x8CB8F0, 0xF07878, 0xE89CD0, 0x48D8A8 };
    float side = fminf(dw, dh), cx = ox + dw / 2, cy = oy + dh / 2, r = side * 0.27f, t = fmaxf(1.2f, side * 0.085f);
    float tri[3][2] = { { cx, cy - r * 1.02f }, { cx + r * 1.05f, cy + r * 0.78f }, { cx - r * 1.05f, cy + r * 0.78f } };
    float q = r * 0.82f, c = r * 0.8f;
    for (int Y = (int)floorf(oy); Y < (int)ceilf(oy + dh) && Y < ph; Y++)
        for (int X = (int)floorf(ox); X < (int)ceilf(ox + dw) && X < pw; X++) {
            if (X < 0 || Y < 0)
                continue;
            float x = X + 0.5f, y = Y + 0.5f, d;
            if (kind == 1)
                d = fminf(seg_dist(x, y, cx - c, cy - c, cx + c, cy + c), seg_dist(x, y, cx - c, cy + c, cx + c, cy - c));
            else if (kind == 2)
                d = fabsf(sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r);
            else if (kind == 3)
                d = fabsf(fmaxf(fabsf(x - cx), fabsf(y - cy)) - q);
            else
                d = fminf(fminf(seg_dist(x, y, tri[0][0], tri[0][1], tri[1][0], tri[1][1]),
                                seg_dist(x, y, tri[1][0], tri[1][1], tri[2][0], tri[2][1])),
                          seg_dist(x, y, tri[2][0], tri[2][1], tri[0][0], tri[0][1]));
            float a = fminf(1, fmaxf(0, t / 2 + 0.5f - d));
            if (a > 0)
                px[Y * pw + X] = (px[Y * pw + X] & 0xFF000000u) | (mix(px[Y * pw + X], col[kind], a) & 0xFFFFFF);
        }
}

/* label in the set's light grey over the key at (ox, oy, dw, dh), as large as fits: its short name, squeezed
 * sideways before it is made smaller, and never below a size still read at a prompt's size (a long name may
 * then reach nearer the key's edges); a PlayStation face button its symbol */
static void typed_label(uint32_t *px, int pw, int ph, float ox, float oy, float dw, float dh, const char *label)
{
    int sym = typed_symbol_kind(label);
    if (sym) {
        typed_symbol(px, pw, ph, ox, oy, dw, dh, sym);
        return;
    }
    label = typed_short(label);
    if (!s_font_bold.data && !stbtt_InitFont(&s_font_bold, ngb_font_label, 0))
        return;
    int game = s_game_font;
    s_game_font = 0;
    float side = fminf(dw, dh), size = side * 0.6f, sx = 1.0f, room = dw * 0.8f;
    float tw = text_width(&s_font_bold, label, size, 1.0f);
    if (tw > room) {                                   /* narrower first, down to 0.72 */
        sx = fmaxf(0.72f, room / tw);
        tw *= sx;
    }
    if (tw > room) {                                   /* then smaller, down to 0.42 of the key */
        float k = fmaxf(0.42f / 0.6f, room / tw);
        size *= k;
        tw *= k;
    }
    if (tw > dw * 0.92f) {                             /* (a long name at the smallest: narrower again) */
        sx *= dw * 0.92f / tw;
        tw = dw * 0.92f;
    }
    int bx = (int)floorf(ox) - 2, by = (int)floorf(oy) - 2, bw = (int)ceilf(dw) + 4, bh = (int)ceilf(dh) + 4;
    uint8_t *m = bw > 0 && bh > 0 ? calloc((size_t)bw * bh, 1) : NULL;   /* (the key's box only) */
    if (m)
        draw_text(m, bw, bh, &s_font_bold, label, size, sx, ox - bx + (dw - tw) / 2,
                  oy - by + dh * 0.47f + size * 0.36f);
    s_game_font = game;
    for (int y = 0; m && y < bh; y++)
        for (int x = 0; x < bw; x++) {
            int X = bx + x, Y = by + y;
            uint8_t v = m[y * bw + x];
            if (v && X >= 0 && Y >= 0 && X < pw && Y < ph)
                px[Y * pw + X] = (px[Y * pw + X] & 0xFF000000u) | (mix(px[Y * pw + X], 0xE4E4E4, v / 255.0f) & 0xFFFFFF);
        }
    free(m);
}

/* A typed prompt: label on a plain key over the box (x0, y0)-(x1, y1), square (wider for a longer label),
 * centred; where it went in at, as picture_icon */
static void typed_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, const char *label,
                       float at[4])
{
    float bw = x1 - x0, bh = y1 - y0, side = fminf(bw, bh) * 0.9f, w = side;
    size_t n = typed_symbol_kind(label) ? 1 : strlen(typed_short(label));
    if (n > 2)
        w = fminf(bw, side * (n > 3 ? 1.6f : 1.3f));
    at[0] = (x0 + x1 - w) / 2;
    at[1] = (y0 + y1 - side) / 2;
    at[2] = w;
    at[3] = side;
    typed_key(px, pw, ph, at[0], at[1], w, side);
    typed_label(px, pw, ph, at[0], at[1], w, side, label);
}

/* A controller button's typed name from its picture's name (src/bindings.c's: "PS3_Cross", "Switch_LT",
 * "360_Left_Stick_Click"...), as the Controls page names the buttons */
static void picture_label(const char *name, char *out, size_t n)
{
    static const struct { const char *pre, *from, *to; } k[] = {
        { "Switch_", "LB", "L" }, { "Switch_", "RB", "R" }, { "Switch_", "LT", "ZL" }, { "Switch_", "RT", "ZR" },
        { "Switch_", "Plus", "+" }, { "Switch_", "Minus", "-" },
        { "PS3_", "Left_Stick_Click", "L3" }, { "PS3_", "Right_Stick_Click", "R3" },
        { "", "Left_Stick_Click", "LS" }, { "", "Right_Stick_Click", "RS" },
        { "", "Left_Stick", "L Stick" }, { "", "Right_Stick", "R Stick" },
        { "", "Dpad_Up", "Up" }, { "", "Dpad_Down", "Down" }, { "", "Dpad_Left", "Left" }, { "", "Dpad_Right", "Right" },
    };
    const char *u = strchr(name, '_'), *b = u ? u + 1 : name;
    for (size_t i = 0; i < sizeof k / sizeof k[0]; i++)
        if (!strncmp(name, k[i].pre, strlen(k[i].pre)) && !strcmp(b, k[i].from)) {
            snprintf(out, n, "%s", k[i].to);
            return;
        }
    snprintf(out, n, "%s", b);
}

/* A prompt picture into px (pw wide) over the box (x0, y0)-(x1, y1): the one made from the game's art (src/
 * game_prompts.c), its shape kept, centred, box filtered (straight alpha, over what is there); where it went in
 * at (ox, oy, w, h). A controller's button the game's art has not given (yet): typed. 0: no picture (a key's:
 * key_icon types it). */
static int picture_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, const char *name,
                        float at[4])
{
    const NgbPic *g = name ? ngb_gp_prompt(name) : NULL;
    if (g)
        return picture_into(px, pw, ph, x0, y0, x1, y1, g->px, g->w, g->h, 1, at);
    if (!name || strstr(name, "_Key_Dark") || !strcmp(name, "Blank_Black_Normal"))
        return 0;
    char label[32];
    picture_label(name, label, sizeof label);
    typed_icon(px, pw, ph, x0, y0, x1, y1, label, at);
    return 1;
}

/* A picture (iw x ih, RGBA) into px as picture_icon puts it; whole: its clear margin kept (made ones are
 * the game's cells), else cut off. Not freed: the made pictures are kept. */
static int picture_into(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, uint8_t *img,
                        int iw, int ih, int whole, float at[4])
{
    /* the picture without its clear margin, as large as fits, its shape kept */
    int bx0 = iw, by0 = ih, bx1 = -1, by1 = -1;
    if (whole) {
        bx0 = by0 = 0;
        bx1 = iw - 1;
        by1 = ih - 1;
    }
    for (int v = 0; !whole && v < ih; v++)
        for (int u = 0; u < iw; u++)
            if (img[4 * (v * iw + u) + 3] > 8) {
                if (u < bx0) bx0 = u;
                if (u > bx1) bx1 = u;
                if (v < by0) by0 = v;
                if (v > by1) by1 = v;
            }
    if (bx1 < bx0)
        return 0;
    float bw = (float)(bx1 - bx0 + 1), bh = (float)(by1 - by0 + 1);
    float k = fminf((x1 - x0) / bw, (y1 - y0) / bh), dw = bw * k, dh = bh * k;
    float ox = (x0 + x1 - dw) / 2, oy = (y0 + y1 - dh) / 2;
    at[0] = ox; at[1] = oy; at[2] = dw; at[3] = dh;
    for (int Y = (int)oy; Y < (int)ceilf(oy + dh) && Y < ph; Y++)
        for (int X = (int)ox; X < (int)ceilf(ox + dw) && X < pw; X++) {
            if (X < 0 || Y < 0)
                continue;
            float u0 = bx0 + (X - ox) / k, u1 = bx0 + (X + 1 - ox) / k;
            float v0 = by0 + (Y - oy) / k, v1 = by0 + (Y + 1 - oy) / k;
            float acc[4] = { 0 }, nn = 0;
            for (int v = (int)floorf(v0); v < (int)ceilf(v1); v++)
                for (int u = (int)floorf(u0); u < (int)ceilf(u1); u++) {
                    nn++;
                    if (u < 0 || v < 0 || u >= iw || v >= ih)
                        continue;
                    const uint8_t *q = &img[4 * (v * iw + u)];
                    float a = q[3] / 255.0f;
                    acc[0] += q[0] * a; acc[1] += q[1] * a; acc[2] += q[2] * a; acc[3] += a;
                }
            if (!nn || acc[3] <= 0)
                continue;
            float a = acc[3] / nn;
            uint32_t c = (uint32_t)lroundf(acc[0] / acc[3]) << 16 | (uint32_t)lroundf(acc[1] / acc[3]) << 8 |
                         (uint32_t)lroundf(acc[2] / acc[3]);
            uint32_t d = px[Y * pw + X];
            float da = (d >> 24) / 255.0f, oa = a + da * (1 - a);
            uint32_t m = oa > 0 ? mix(d, c, a / oa) : c;
            px[Y * pw + X] = (uint32_t)lroundf(oa * 255) << 24 | (m & 0xFFFFFF);
        }
    return 1;
}

/* The input's picture into px (pw wide) over the box (x0, y0)-(x1, y1), square, centred (picture_icon); a
 * key the set lacks, a blank key with its name: in the game's letters where they have it, else typed; and
 * every key typed until the game's art is read. */
static void key_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, int in)
{
    float at[4];
    if (picture_icon(px, pw, ph, x0, y0, x1, y1, key_picture(in), at))
        return;
    char label[64];
    ngb_bind_input_name(in, label, sizeof label);
    if (ngb_gp_ready()) {                              /* the key's name in the game's own letters */
        const NgbPic *g = ngb_gp_key_label(label);
        if (g && picture_into(px, pw, ph, x0, y0, x1, y1, g->px, g->w, g->h, 1, at))
            return;
        if (picture_icon(px, pw, ph, x0, y0, x1, y1, "Blank_Black_Normal", at)) {   /* the game's blank key */
            typed_label(px, pw, ph, at[0], at[1], at[2], at[3], label);
            return;
        }
    }
    typed_icon(px, pw, ph, x0, y0, x1, y1, label, at);
}

static GuestTex s_kc[2];                  /* 0 in play, 1 in the menus */
static int s_kc_made;                     /* 0 not yet, 1 made, -1 could not */
static uint32_t s_kc_orig;                /* the game's texture header in the table */
static unsigned s_kc_gen;                 /* the bindings play's icons were made from */

static int kc_make(uint32_t fmt_low)
{
    static const int play_b[6] = { 2, 3, 1, 0, 6, 7 };   /* X Y B A L R */
    int play[6];
    for (int i = 0; i < 6; i++)
        play[i] = ngb_bind_prompt(play_b[i]);
    s_kc_gen = pic_gen();
    /* in the menus the mouse: a left click chooses (where it points), a right click goes back */
    static const int menu[6] = { BIND_MOUSE | 1, SDL_SCANCODE_K, BIND_MOUSE | 3, SDL_SCANCODE_SPACE,
                                 SDL_SCANCODE_LSHIFT, SDL_SCANCODE_Q };
    for (int t = 0; t < 2; t++) {
        uint32_t *px = calloc(KC_W * KS * KC_H * KS, sizeof *px);
        for (int i = 0; i < 6; i++) {
            int in = t ? menu[i] : play[i];
            float x = (float)(i * KC_CELL_W * KS);
            if (in)
                key_icon(px, KC_W * KS, KC_H * KS, x, 0, x + KC_CELL_W * KS, KC_CELL_H * KS, in);
        }
        int ok = s_kc[t].hdr || make_texture(&s_kc[t], KC_W * KS, KC_H * KS, fmt_low);
        if (ok)
            upload(&s_kc[t], px);
        free(px);
        if (!ok)
            return 0;
    }
    return 1;
}

/* The tab row's first and last plates as last drawn (x0 y0 x1 y1, the
 * menu's 720x480), for the L and R plates' keys (kc_tab_keys). */
static float s_tab_first[4], s_tab_last[4];
static float s_tab_bright = 1, s_tab_alpha = 1;   /* the L plate's (sprite 0x16F): dimmed as an item is used (#215) */
static void kc_tab_seen(uint32_t id, float x0, float y0, float x1, float y1, float bright, float alpha)
{
    float *r = id == 0x17B ? s_tab_first : s_tab_last;
    r[0] = x0; r[1] = y0; r[2] = x1; r[3] = y1;
    (void)bright; (void)alpha;
    if (getenv("NGB_TAB_LOG")) {
        static int n;
        if (n++ % 120 == 0)
            fprintf(stderr, "[TAB] %X at %.1f,%.1f-%.1f,%.1f bright %.2f alpha %.2f\n", id, x0, y0, x1, y1, bright, alpha);
    }
}

/* The pause menu's L and R plates (in the tab row's own picture), on the
 * keyboard: Q and E keycaps over them, which change tabs in the menus
 * (src/keyboard.c); on a PlayStation pad its L2 and R2 (#113). Placed over
 * those plates. */
#define TK_SPRITE (PT_SPRITE + 9)     /* + 0 Q / L2, + 1 E / R2 */
#define TK_TEX    (PT_TEX + 9)
static GuestTex s_tk[3];              /* 0 the keys, 1 the PlayStation buttons, 2 the Nintendo ones (ZL, ZR) */
static uint32_t s_tk_entry, s_tk_defs;

static int tk_ready(void)
{
    if (s_tk_defs)
        return 1;
    static int failed;
    if (failed)
        return 0;
    for (int t = 0; t < 3; t++) {
        uint32_t *px = calloc(64 * KS * 32 * KS, sizeof *px);
        float at[4];
        /* the prompts' keys (21 x 23 cells), larger */
        if (t) {                  /* on a dark plate of their own: the pictures are wider than tall, the game's
                                   * L and R plates square, and showed above and below them */
            for (int i = 0; i < 2; i++) {
                /* a rounded square a texel in from the cell's edges, its edge's pixels partly covered (no
                 * steps along the corners once the texture is filtered down) */
                float x0 = (float)(i * 32 * KS), r = 4.0f * KS, in = 1.0f, cw = 21.0f * KS, ch = 23.0f * KS;
                for (int Y = 0; Y < 23 * KS; Y++)
                    for (int X = 0; X < 21 * KS; X++) {
                        float qx = X + 0.5f, qy = Y + 0.5f;
                        float dx = fmaxf(0, fmaxf(in + r - qx, qx - (cw - in - r))),
                              dy = fmaxf(0, fmaxf(in + r - qy, qy - (ch - in - r)));
                        float a = fminf(1, fmaxf(0, r - sqrtf(dx * dx + dy * dy) + 0.5f));
                        if (a > 0)
                            px[Y * 64 * KS + (int)x0 + X] = (uint32_t)lroundf(a * 255) << 24 | 0x26262Bu;
                    }
                picture_icon(px, 64 * KS, 32 * KS, x0 + KS, KS, x0 + 20 * KS, 22 * KS,
                             ngb_pad_picture(t, i ? XBOX_BUTTON_RTRIGGER : XBOX_BUTTON_LTRIGGER), at);
            }
        } else {
            key_icon(px, 64 * KS, 32 * KS, 0, 0, 21 * KS, 23 * KS, SDL_SCANCODE_Q);
            key_icon(px, 64 * KS, 32 * KS, 32 * KS, 0, 53 * KS, 23 * KS, SDL_SCANCODE_E);
        }
        if (!make_texture(&s_tk[t], 64 * KS, 32 * KS, 0x2A)) {
            free(px);
            failed = 1;
            return 0;
        }
        upload(&s_tk[t], px);
        free(px);
    }
    s_tk_entry = xbox_HeapAlloc(8, 8);
    MEM32(s_tk_entry) = s_tk[0].hdr;
    MEM32(s_tk_entry + 4) = s_tk[0].hdr;
    uint32_t d = xbox_HeapAlloc(0x18 * 2, 8);
    for (int i = 0; i < 2; i++, d += 0x18) {
        MEMF(d) = i * 0.5f; MEMF(d + 4) = 0; MEMF(d + 8) = i * 0.5f + 21.0f / 64; MEMF(d + 12) = 23.0f / 32;
        MEM32(d + 0x10) = TK_TEX;
        MEM16(d + 0x14) = 64;                          /* the texture's size: a slice of it is drawn */
        MEM16(d + 0x16) = 32;
    }
    s_tk_defs = d - 0x18 * 2;
    return 1;
}

static void sprite(uint32_t id, int x, int y, int z, uint8_t anchor, float sx, float sy, float bright, float alpha);
static void sprite_rgba(uint32_t id, int x, int y, int z, uint8_t anchor, float sx, float sy, float bright, float alpha,
                        uint32_t argb);

/* With the game's art read: Q and E drawn as the plates themselves (src/game_prompts.c: the plate's shape and
 * glow, the letter in its cut), 32 x 32 each at 4x, side by side */
static GuestTex s_tq;
static int s_tq_made;                 /* 0 not yet, 1 made, -1 could not */
static unsigned s_tq_gen;             /* (made again when Button Resolution changes) */

static int tq_ready(void)
{
    if (s_tq_made && (s_tq_made < 0 || s_tq_gen == pic_gen()))
        return s_tq_made > 0;
    s_tq_gen = pic_gen();
    const NgbPic *q = ngb_gp_tab_key(0), *e = ngb_gp_tab_key(1);
    s_tq_made = -1;
    if (!q || !e || q->w != 32 * KS || q->h != 32 * KS || e->w != q->w || e->h != q->h ||
        (!s_tq.hdr && !make_texture(&s_tq, 64 * KS, 32 * KS, 0x2A)))
        return 0;
    uint32_t *px = calloc(64 * KS * 32 * KS, sizeof *px);
    if (!px)
        return 0;
    for (int i = 0; i < 2; i++) {
        const uint8_t *c = (i ? e : q)->px;
        for (int y = 0; y < 32 * KS; y++)
            for (int x = 0; x < 32 * KS; x++, c += 4)
                px[y * 64 * KS + i * 32 * KS + x] = (uint32_t)c[3] << 24 | (uint32_t)c[0] << 16 |
                                                    (uint32_t)c[1] << 8 | c[2];
    }
    upload(&s_tq, px);
    free(px);
    s_tq_made = 1;
    return 1;
}

/* The keys' cells in their texture: the made plates' (whole halves) or the embedded keys' (21 x 23) */
static void tk_cells(int plates)
{
    for (int i = 0; i < 2; i++) {
        uint32_t d = s_tk_defs + i * 0x18;
        MEMF(d) = i * 0.5f;
        MEMF(d + 4) = 0;
        MEMF(d + 8) = i * 0.5f + (plates ? 0.5f : 21.0f / 64);
        MEMF(d + 12) = plates ? 1.0f : 23.0f / 32;
    }
}

static void kc_tab_keys(void)
{
    if (getenv("NGB_TAB_LOG")) {
        static int n;
        if (n++ % 120 == 0)
            fprintf(stderr, "[TAB] tick: kbm %d first %.1f..%.1f\n", xbox_InputKeyboardActive(), s_tab_first[0], s_tab_first[2]);
    }
    int set = ngb_pad_set();      /* -1 the keys, 1 PlayStation, 2 Nintendo: their pictures; 0 the game's own plates
                                   * (with Button Resolution High too: the Xbox's L and R are its plates) */
    if (!set || s_tab_first[2] <= s_tab_first[0] || !tk_ready())
        return;
    int plates = ngb_gp_ready();
    if (plates && set > 0)
        return;                   /* a controller with the game's own art: its L and R plates as they are */
    if (plates && !tq_ready())
        plates = 0;
    MEM32(s_tk_entry) = MEM32(s_tk_entry + 4) = plates ? s_tq.hdr : s_tk[set < 0 ? 0 : set].hdr;
    tk_cells(plates);
    /* Over the row's L and R plates, at their size: they stay at x 52..84 and 636..668 whichever tab is
     * chosen (the tabs' plates between them grow and move), 44..76 high with the row at rest -- 18.5
     * above the Weapon plate's centre, which follows the row as it slides in */
    float cy = (s_tab_first[1] + s_tab_first[3]) / 2;
    int y = (int)lroundf(cy - 18.5f);
    if (getenv("NGB_TAB_LOG")) {
        static int n;
        if (n++ % 120 == 0)
            fprintf(stderr, "[TAB] keys at y %d\n", y);
    }
    /* as bright as the row's plates, dimmed with them as an item is used (#215), and at their depth (0x1D6):
     * under what the item's use draws over the menu, its red flash. Opaque, though: the plates rest at 0.85
     * (their own L and R showed through), faded in and out with them. */
    float a = s_tab_alpha >= 0.85f ? 1.0f : s_tab_alpha / 0.85f;
    if (plates) {                 /* the plates themselves, on theirs */
        sprite(TK_SPRITE, 52, y, 0x1D6, 0, 1.0f, 1.0f, s_tab_bright, a);
        sprite(TK_SPRITE + 1, 636, y, 0x1D6, 0, 1.0f, 1.0f, s_tab_bright, a);
        return;
    }
    sprite(TK_SPRITE, 52, y - 1, 0x1D6, 0, 34.0f / 21, 34.0f / 23, s_tab_bright, a);   /* on the 32 x 32 plate */
    sprite(TK_SPRITE + 1, 636, y - 1, 0x1D6, 0, 34.0f / 21, 34.0f / 23, s_tab_bright, a);
}

/* Each button icon the game queues: the texture for the device in use. */
static void kc_check(uint32_t id)
{
    if (id < 5 || id > 10 || s_kc_made < 0 || getenv("NGB_PAD_PROMPTS"))
        return;
    uint32_t def = sprite_def(id);
    if (!def)
        return;
    uint32_t entry = 0x8DBB28 + MEM32(def + 0x10) * 8, now = MEM32(entry);
    int ours = s_kc_made > 0 && (now == s_kc[0].hdr || now == s_kc[1].hdr);
    if (!ngb_prompts_keys()) {
        if (ours)
            MEM32(entry) = s_kc_orig;                   /* the controller's icons back */
        return;
    }
    if (!s_kc_made) {
        s_kc_made = now && kc_make(MEM32(now + 0xC) & 0xFF) ? 1 : -1;
        if (s_kc_made < 0)
            return;
    } else if (s_kc_gen != pic_gen()) {
        kc_make(0);                                   /* the bindings changed: play's icons again */
    }
    if (!ours)
        s_kc_orig = now;
    MEM32(entry) = s_kc[ngb_menu_up() ? 1 : 0].hdr;
}

/* ---------- PlayStation prompts ---------- */

/* With a PlayStation pad in use (ngb_pad_prompts_ps, src/bindings.c), the game's button icons are its
 * buttons instead (#113): the X Y B A L R texture's cells (sprites 5-10) Square, Triangle, Circle, Cross,
 * L2 and R2 (the triggers), and the Black and White buttons' icons (sprites 0xB and 0xC, a texture each)
 * L1 and R1, the buttons they are on: made from the game's own art (src/game_prompts.c), the symbols in their
 * colours on dark buttons, as on the DualShock 2 of the game's time; typed until it is read. Each picture goes where its
 * sprite's definition takes it from, at KS times the texture's size. */
static const struct { uint16_t id; uint8_t slot; uint8_t button; } k_ps[8] = {
    { 5, 0, XBOX_BUTTON_X }, { 6, 0, XBOX_BUTTON_Y }, { 7, 0, XBOX_BUTTON_B }, { 8, 0, XBOX_BUTTON_A },
    { 9, 0, XBOX_BUTTON_LTRIGGER }, { 10, 0, XBOX_BUTTON_RTRIGGER }, { 0xB, 1, XBOX_BUTTON_BLACK },
    { 0xC, 2, XBOX_BUTTON_WHITE },
};
/* A Nintendo pad's the same way (#170): by label or by place (ngb_pad_picture). */
static struct {
    GuestTex t;
    uint32_t orig;                /* the game's texture header in the table */
    int made;                     /* 0 not yet, 1 made, -1 could not */
    unsigned gen;                 /* (Nintendo's: the layout it was made for) */
} s_ps[3][3];                     /* [0 PlayStation, 1 Nintendo, 2 the Xbox's with Button Resolution High]: 0 the
                                   * cells' texture, 1 Black's, 2 White's */

static int ps_make(int set, int slot, uint32_t entry, uint32_t hdr)
{
    int w, h;
    uint32_t *game = read_texture(hdr, MEM32(entry + 4), &w, &h);
    if (!game)
        return 0;
    free(game);
    uint32_t *px = calloc((size_t)w * KS * h * KS, sizeof *px);
    for (int i = 0; i < 8; i++) {
        uint32_t d = k_ps[i].slot == slot ? sprite_def(k_ps[i].id) : 0;
        if (!d)
            continue;
        float at[4];
        picture_icon(px, w * KS, h * KS, MEMF(d) * w * KS, MEMF(d + 4) * h * KS, MEMF(d + 8) * w * KS,
                     MEMF(d + 12) * h * KS, ngb_pad_picture(set + 1, k_ps[i].button), at);
    }
    GuestTex *t = &s_ps[set][slot].t;
    int ok = t->hdr || make_texture(t, w * KS, h * KS, MEM32(hdr + 0xC) & 0xFF);
    if (ok)
        upload(t, px);
    free(px);
    return ok;
}

/* White's icon (sprite 0xC) is drawn at about half the size of Black's (0xB), as the Xbox controller's
 * White button is smaller; as R1 it is drawn the size of L1: its definition's texture size (which, with
 * its corners, is the size it is drawn at, about its middle) made Black's drawn size over its own corners.
 * The game's back when the pad's own icons are. */
static void ps_white_size(uint32_t def, int big)
{
    static uint16_t orig[2];
    static int grown;
    if (!def || big == grown)
        return;
    uint32_t b = sprite_def(0xB);
    if (big && b) {
        orig[0] = MEM16(def + 0x14);
        orig[1] = MEM16(def + 0x16);
        float w = (MEMF(b + 8) - MEMF(b)) * MEM16(b + 0x14), h = (MEMF(b + 12) - MEMF(b + 4)) * MEM16(b + 0x16);
        MEM16(def + 0x14) = (uint16_t)lroundf(w / (MEMF(def + 8) - MEMF(def)));
        MEM16(def + 0x16) = (uint16_t)lroundf(h / (MEMF(def + 12) - MEMF(def + 4)));
        grown = 1;
    } else if (!big) {
        MEM16(def + 0x14) = orig[0];
        MEM16(def + 0x16) = orig[1];
        grown = 0;
    }
}

/* The set ps_check puts in: 0 PlayStation, 1 Nintendo, 2 the Xbox's drawn (Button Resolution High); -1 the game's
 * own (or the keys') */
static int ps_set(void)
{
    int set = ngb_pad_set();
    return set == 1 ? 0 : set == 2 ? 1 : set == 0 && ngb_bind_prompt_high() ? 2 : -1;
}

/* Each button icon the game queues, before the keyboard's (kc_check): the PlayStation or Nintendo pictures
 * while such a pad is in use, the Xbox's drawn with Button Resolution High, else the game's own back. */
static void ps_check(uint32_t id)
{
    if (id < 5 || id > 0xC)
        return;
    int slot = id <= 10 ? 0 : (int)id - 10, set = ps_set();
    uint32_t def = sprite_def(id);
    if (!def)
        return;
    uint32_t entry = 0x8DBB28 + MEM32(def + 0x10) * 8, now = MEM32(entry);
    int ours = -1;                /* the set whose texture is there now */
    for (int k = 0; k < 3; k++)
        if (s_ps[k][slot].made > 0 && now == s_ps[k][slot].t.hdr)
            ours = k;
    if (set < 0 || s_ps[set][slot].made < 0) {
        if (ours >= 0)
            MEM32(entry) = s_ps[ours][slot].orig;
        if (slot == 2)
            ps_white_size(def, 0);
        return;
    }
    if (slot == 2)
        ps_white_size(def, set < 2);   /* (the Xbox's White stays the smaller button) */
    if (ours < 0)                 /* (the keys' texture there: the game's is the one it replaced) */
        s_ps[set][slot].orig = slot == 0 && s_kc_made > 0 && (now == s_kc[0].hdr || now == s_kc[1].hdr) ? s_kc_orig
                                                                                                         : now;
    else if (ours != set)
        s_ps[set][slot].orig = s_ps[ours][slot].orig;
    if (!s_ps[set][slot].made || s_ps[set][slot].gen != pic_gen()) {
        s_ps[set][slot].gen = pic_gen();
        s_ps[set][slot].made = ps_make(set, slot, entry, s_ps[set][slot].orig) ? 1 : -1;
        if (s_ps[set][slot].made < 0) {
            MEM32(entry) = s_ps[set][slot].orig;
            return;
        }
    }
    MEM32(entry) = s_ps[set][slot].t.hdr;
}

/* ---------- "hold" prompts ---------- */

/* The techniques' "hold the button" icons (sprites 0x1CE-0x1D3, #125) are a texture of their own: X Y B A L R
 * cells 21 wide, a down arrow (rows 2-16) over the button (rows 13-29). With PlayStation or keyboard
 * prompts each button is that one's picture instead, the game's arrow over it. They are play's buttons,
 * so the keyboard's are play's keys, not the menu's. */
static struct {
    GuestTex t[4];                /* 0 PlayStation, 1 the keys, 2 Nintendo, 3 the Xbox's (Button Resolution High) */
    uint32_t orig;                /* the game's texture header in the table */
    int made[4];                  /* 0 not yet, 1 made, -1 could not */
    unsigned gen[4];              /* the bindings the keys' (and Nintendo's layout) one was made from */
} s_hold;

/* Whether the cell's pixel (x, y) is the arrow: its shaft, then its head narrowing to the tip. */
static int hold_arrow(int x, int y)
{
    if (y < 2 || y > 16)
        return 0;
    if (y <= 8)
        return x >= 6 && x <= 14;
    if (y <= 11)
        return x >= 3 && x <= 17;
    return x >= y - 8 && x <= 28 - y;
}

static int hold_make(int kind, uint32_t entry, uint32_t hdr)
{
    static const int play_b[6] = { 2, 3, 1, 0, 6, 7 };   /* X Y B A L R */
    int keys = kind == 1;
    int w, h;
    uint32_t *game = read_texture(hdr, MEM32(entry + 4), &w, &h);
    if (!game)
        return 0;
    if (w < 6 * 21 || h < 30) {
        free(game);
        return 0;
    }
    uint32_t *px = calloc((size_t)w * KS * h * KS, sizeof *px);
    float at[4];
    for (int i = 0; i < 6; i++) {
        float x0 = (float)(i * 21 * KS), y0 = 14.0f * KS, x1 = x0 + 21 * KS, y1 = 31.5f * KS;
        if (keys) {
            int in = ngb_bind_prompt(play_b[i]);
            if (in)
                key_icon(px, w * KS, h * KS, x0, y0, x1, y1, in);
        } else {
            picture_icon(px, w * KS, h * KS, x0, y0, x1, y1, ngb_pad_picture(kind == 0 ? 1 : kind, play_b[i]), at);
        }
    }
    /* The game's arrow over them, two rows higher (the top two are clear): a PlayStation button is
     * smaller than the Xbox one, so its symbol sits higher and the arrow's tip would cover it. */
    for (int Y = 0; Y < (h - 2) * KS; Y++)
        for (int X = 0; X < 6 * 21 * KS; X++) {
            int gx = X / KS, gy = Y / KS + 2;
            uint32_t c = game[gy * w + gx];
            if (!hold_arrow(gx % 21, gy) || (c >> 24) < 8)
                continue;
            float a = (c >> 24) / 255.0f;
            uint32_t d = px[Y * w * KS + X];
            float da = (d >> 24) / 255.0f, oa = a + da * (1 - a);
            uint32_t m = mix(d, c & 0xFFFFFF, a / oa);
            px[Y * w * KS + X] = (uint32_t)lroundf(oa * 255) << 24 | (m & 0xFFFFFF);
        }
    free(game);
    GuestTex *t = &s_hold.t[kind];
    int ok = t->hdr || make_texture(t, w * KS, h * KS, MEM32(hdr + 0xC) & 0xFF);
    if (ok)
        upload(t, px);
    free(px);
    return ok;
}

static void hold_check(uint32_t id)
{
    if (id < 0x1CE || id > 0x1D3)
        return;
    uint32_t def = sprite_def(id), y = sprite_def(0x1CF);
    if (!def || !y || MEM32(def + 0x10) != MEM32(y + 0x10))   /* (the cells of one texture only) */
        return;
    uint32_t entry = 0x8DBB28 + MEM32(def + 0x10) * 8, now = MEM32(entry);
    int ours = now && (now == s_hold.t[0].hdr || now == s_hold.t[1].hdr || now == s_hold.t[2].hdr ||
                       now == s_hold.t[3].hdr);
    int set = ngb_pad_set(), kind = set < 0 ? 1 : set == 1 ? 0 : set == 2 ? 2 : ngb_bind_prompt_high() ? 3 : -1;
    if (kind < 0 || s_hold.made[kind] < 0) {
        if (ours)
            MEM32(entry) = s_hold.orig;               /* the controller's icons back */
        return;
    }
    if (!ours)
        s_hold.orig = now;
    if (!s_hold.made[kind] || s_hold.gen[kind] != pic_gen()) {
        /* (the keys' picture is the one the bindings make, Nintendo's the one its layout does; all of them
         * again once the game's art is read) */
        s_hold.gen[kind] = pic_gen();
        s_hold.made[kind] = hold_make(kind, entry, s_hold.orig) ? 1 : -1;
        if (s_hold.made[kind] < 0) {
            MEM32(entry) = s_hold.orig;
            return;
        }
    }
    MEM32(entry) = s_hold.t[kind].hdr;
}

/* The game's own texture header for one of ours put in its place in the table (src/game_prompts.c reads the
 * game's button icons from there); any other as it is. */
uint32_t ngb_game_tex_header(uint32_t hdr)
{
    if (!hdr)
        return 0;
    if (s_kc_made > 0 && (hdr == s_kc[0].hdr || hdr == s_kc[1].hdr))
        return s_kc_orig;
    for (int k = 0; k < 3; k++)
        for (int slot = 0; slot < 3; slot++)
            if (s_ps[k][slot].made > 0 && hdr == s_ps[k][slot].t.hdr)
                return s_ps[k][slot].orig;
    for (int k = 0; k < 4; k++)
        if (s_hold.made[k] > 0 && hdr == s_hold.t[k].hdr)
            return s_hold.orig;
    return hdr;
}

/* ---------- making it ---------- */

uint32_t *ngb_guest_texture(uint32_t hdr, uint32_t pal_hdr, int *w, int *h);
uint32_t ngb_sprite_def(uint32_t id);

/* The game's sprite definition for an id, as sub_0021A960 finds it. */
static uint32_t sprite_def(uint32_t id)
{
    for (uint32_t g = 0x452A6C; g < 0x45A7F4; g += 0x34)
        if (MEM32(g - 32) && MEM32(g) <= id && id < MEM32(g) + MEM32(g + 4))
            return MEM32(g - 16) + (id - MEM32(g)) * 0x18;
    return 0;
}

/* For src/menu_font.c. */
uint32_t *ngb_guest_texture(uint32_t hdr, uint32_t pal_hdr, int *w, int *h)
{
    return read_texture(hdr, pal_hdr, w, h);
}

uint32_t ngb_sprite_def(uint32_t id)
{
    return sprite_def(id);
}

/* Once the pause menu's sprites are loaded: our plate, glow and page. */
static int pt_ready(void)
{
    if (s_ready >= 0 || !s_enabled)
        return s_ready > 0;
    uint32_t def = sprite_def(EXIT_PLATE);
    if (!def)
        return 0;                                   /* not loaded yet: later */
    s_game_font = 1;
    if (s_game_font && !game_font_ready())
        return 0;                                   /* the letters: later */
    s_ready = 0;
    uint32_t idx = MEM32(def + 0x10);
    if (idx >= PT_TEX)
        return 0;
    uint32_t hdr = MEM32(0x8DBB28 + idx * 8), pal = MEM32(0x8DBB2C + idx * 8);
    int w, h;
    uint32_t *plate = hdr ? read_texture(hdr, pal, &w, &h) : NULL;
    if (!plate || w > 256 || h > 128) {
        free(plate);
        fprintf(stderr, "[OPTIONS] the Exit plate is not one read here: six tabs\n");
        return 0;
    }
    if (!stbtt_InitFont(&s_font_tab, ngb_font_tab, 0) ||
        !stbtt_InitFont(&s_font_body, ngb_font_body, 0)) {
        free(plate);
        return 0;
    }
    uint32_t fmt_low = MEM32(hdr + 0xC) & 0xFF;
    /* (the page: in its tiles, or the whole of it in one texture if they cannot be made; not both, the contiguous
     *  memory is short) */
    if (!make_texture(&s_tex[0], w, h, fmt_low) || !make_texture(&s_tex[1], w, h, fmt_low) ||
        (!(pgt_ready() && sl_ready()) && !make_texture(&s_tex[2], PAGE_TW, PAGE_TH, fmt_low))) {
        free(plate);
        return 0;
    }
    make_plate(plate, w, h);
    upload(&s_tex[0], plate);
    memset(plate, 0, sizeof *plate * w * h);
    make_glow(plate, w, h);
    upload(&s_tex[1], plate);
    free(plate);

    s_entries = xbox_HeapAlloc(8 * PT_N, 8);
    s_defs = xbox_HeapAlloc(0x18 * PT_N, 8);
    for (int i = 0; i < PT_N; i++) {
        uint32_t e = s_entries + 8 * i, d = s_defs + 0x18 * i;
        MEM32(e) = s_tex[i].hdr;
        MEM32(e + 4) = pal;           /* unused by A8R8G8B8, but never null */
        MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = 1; MEMF(d + 12) = 1;
        MEM32(d + 0x10) = PT_TEX + i;
        MEM16(d + 0x14) = (uint16_t)(i < 2 ? w : PAGE_W);
        MEM16(d + 0x16) = (uint16_t)(i < 2 ? h : PAGE_H);
    }
    s_ready = 1;
    fprintf(stderr, "[SETTINGS] pause menu tab ready (textures at %08X %08X %08X)\n",
            s_tex[0].data, s_tex[1].data, s_tex[2].data);
    return 1;
}

static int pt_tabs(void) { return pt_ready() ? 7 : 6; }
/* Exit's row: the last, so 5 without the seventh tab, 6 with. */
#define EXIT_TAB (pt_tabs() == 7 ? 6u : 5u)

/* x of tab i (0-6) when there are seven: the six's, closed up. */
static int pt_tab_x(int i, int x6)
{
    if (pt_tabs() != 7)
        return x6;
    if (i == 6)
        x6 = 610;                                    /* after Settings (525) */
    return 74 + (int)lroundf((x6 - 80) * 0.88f);
}
#define PT_SCALE 0.88f

/* ---------- calling the game ---------- */

typedef struct { uint32_t s_ebx, s_esi, s_edi, s_ebp, s_esp, s_seh; } Saved;   /* (not ebx...: macros of the registers) */
static void save(Saved *s) { s->s_ebx = ebx; s->s_esi = esi; s->s_edi = edi; s->s_ebp = g_ebp; s->s_esp = esp; s->s_seh = g_seh_ebp; }
static void restore(const Saved *s) { ebx = s->s_ebx; esi = s->s_esi; edi = s->s_edi; g_ebp = s->s_ebp; esp = s->s_esp; g_seh_ebp = s->s_seh; }

void sub_002216B0(void);
void sub_00221170(void);
void sub_001E3400(void);
void sub_001E3250(void);
void sub_0031E790(void);
void sub_001DB4B0(void);

/* ---------- the game's volumes ----------
 *
 * OPTIONS' Audio Settings: Music, Sound Effects and Voice, 0-100, the system data's bytes 0x87-0x89 (live at
 * 0xDB9380: 0xDB9407-0xDB9409; the Options menu works on its copy at 0xDA4260, put back and saved as it closes,
 * sub_0017CC20). Set here as that page sets them (src/recomp/gen: sub_0017EB1A): Music through sub_001E3250, Sound
 * Effects into 0x44D458/0x44D45C, Voice into 0x44D460 and sub_0031E790. The pause menu's changes are saved as the
 * game saves the system data (sub_001DB4B0: its checksum, then the file) when the row or the page is left. */
int ngb_recomp_menu_active(void);   /* src/pc_menu.c */
static int s_vol_dirty;
static uint32_t s_vol_at;
static void volume_flush(void);

int ngb_volume(int k)
{
    if (k < 0 || k > 2)
        return 0;
    return ngb_recomp_menu_active() ? MEM8(0xDA42E7 + k) : MEM8(0xDB9407 + k);
}

/* The game's own table of them (0x42D3A9: per volume its lowest, highest and default; OPTIONS' Default Settings,
 * sub_001DA8A0) */
int ngb_volume_default(int k) { return k >= 0 && k <= 2 ? MEM8(0x42D3AB + 3 * k) : 60; }

void ngb_volume_set(int k, int v)
{
    if (k < 0 || k > 2)
        return;
    const int lo = MEM8(0x42D3A9 + 3 * k), hi = MEM8(0x42D3AA + 3 * k);
    v = v < lo ? lo : v > hi ? hi : v;
    MEM8(0xDB9407 + k) = (uint8_t)v;
    if (ngb_recomp_menu_active())
        MEM8(0xDA42E7 + k) = (uint8_t)v;                /* (the Options menu's copy, put back as it closes) */
    else
        s_vol_dirty = 1;                               /* (saved as the row is left, the page or the pause menu closed) */
    Saved sv;
    save(&sv);
    const uint32_t s_eax = eax, s_ecx = ecx, s_edx = edx;
    esp = (esp - 0x40) & ~0xFu;
    if (k == 0) {
        eax = (uint32_t)v;
        PUSH32(esp, 0);
        sub_001E3250();
    } else if (k == 1) {
        MEM32(0x44D45C) = (uint32_t)v;
        MEM32(0x44D458) = (uint32_t)v;
    } else {
        MEM32(0x44D460) = (uint32_t)v;
        PUSH32(esp, 0);
        sub_0031E790();
    }
    eax = s_eax; ecx = s_ecx; edx = s_edx;
    restore(&sv);
    s_vol_at = SDL_GetTicks();                         /* (saved 300 ms after the last change: ngb_volume_tick) */
}

/* Each frame (src/cheats.c's frame tick, the game's thread): a volume changed in the pause menu saved once it has
 * stayed 300 ms -- held Left / Right, or Default Settings' three, one save */
void ngb_volume_tick(void)
{
    if (s_vol_dirty && SDL_GetTicks() - s_vol_at >= 300)
        volume_flush();
}

/* The pause menu's volume changes saved */
static void volume_flush(void)
{
    if (!s_vol_dirty || MEM8(0xD7D2BE))                /* (the system data unusable, its load failed: not saved) */
        return;
    s_vol_dirty = 0;
    Saved sv;
    save(&sv);
    const uint32_t s_eax = eax, s_ecx = ecx, s_edx = edx;
    esp = (esp - 0x40) & ~0xFu;
    PUSH32(esp, 0);
    sub_001DB4B0();
    eax = s_eax; ecx = s_ecx; edx = s_edx;
    restore(&sv);
    fprintf(stderr, "[SETTINGS] volumes saved: music %d, effects %d, voice %d\n", MEM8(0xDB9407), MEM8(0xDB9408),
            MEM8(0xDB9409));
}

static void play_sound(int which)
{
    Saved sv;
    save(&sv);
    PUSH32(esp, 0x40);
    PUSH32(esp, (uint32_t)which);
    PUSH32(esp, 0);
    sub_001E3400();
    restore(&sv);
}

/* One sprite into the game's list, as its own menu code does it. */
static void sprite_rgba(uint32_t id, int x, int y, int z, uint8_t anchor, float sx, float sy,
                        float bright, float alpha, uint32_t argb)
{
    Saved sv;
    save(&sv);
    esp = (esp - 0x80) & ~0xFu;
    uint32_t p = esp + 0x10;
    MEM32(p) = id;
    MEM16(p + 4) = (uint16_t)x;
    MEM16(p + 6) = (uint16_t)y;
    MEM16(p + 8) = (uint16_t)z;
    MEM8(p + 0xA) = anchor;
    MEM8(p + 0xB) = 1;
    MEM8(p + 0xC) = 1;
    MEM32(p + 0x10) = 0;
    MEMF(p + 0x14) = sx;
    MEMF(p + 0x18) = sy;
    MEMF(p + 0x1C) = bright;
    MEMF(p + 0x20) = alpha;
    MEMF(p + 0x24) = 0;
    MEM32(p + 0x28) = argb;                           /* (the colour the sprite is tinted, as the game's 0xBA's 0xFF8181FF) */
    if (MEM32(0x43B490) == 1 && MEM32(0x8F7DFC) < MEM32(0x8F7DF8)) {
        ecx = MEM32(0x8F7DFC);
        esi = ecx * 0x70 + MEM32(0x8F7DF4);
        ecx = (ecx << 4) + MEM32(0x8F7DF0);
        PUSH32(esp, 0);
        PUSH32(esp, 0);
        eax = p;
        PUSH32(esp, 0);
        sub_002216B0();
        esp += 8;
        if (eax) {
            ecx = MEM32(0x8F7DFC);
            eax = (uint32_t)z;
            edx = 0;
            PUSH32(esp, 0);
            sub_00221170();
            MEM32(0x8F7DFC) = MEM32(0x8F7DFC) + 1;
        }
    }
    restore(&sv);
}

static void sprite(uint32_t id, int x, int y, int z, uint8_t anchor, float sx, float sy, float bright, float alpha)
{
    sprite_rgba(id, x, y, z, anchor, sx, sy, bright, alpha, 0xFFFFFFFFu);
}

/* ---------- the page, each frame ---------- */

int ngb_pause_tab_key(int *focus);   /* src/ingame_menu.c */
int ngb_pause_page_arriving(int page);   /* (the same, on the frame L or R brings it the pad) */
int ngb_pause_page_key(int *focus, int page);   /* (the same for the pause menu's tabs, 1 Settings, 2 Exit: */
int ngb_pause_tab_lr(void);          /* their keys as the game's pages'; 1: the pad given or taken by L or R) */
int ngb_pause_tab_repeat(void);      /* 1 when the last returned key came from auto-repeat or mouse wheel */
uint32_t ngb_tab_game_frames(void);  /* monotonic game-frame counter (for tab-arrival detection) */
void ngb_tab_give_pad(void);         /* (up past a page's top: the pad back to the tabs) */
void ngb_tab_pass_press(int dir);    /* (Left or Right on Exit: to the next tab, by the game, as its pages) */
void ngb_menu_mark(void);            /* src/menu_mouse.c */
#include "menu_mouse.h"

/* A debugging option from the environment, read once (these are asked per sprite or per frame). */
#define ENV_ONCE(name) (__extension__({ static const char *v_ = (const char *)1; \
    if (v_ == (const char *)1) v_ = getenv(name); v_; }))


/* K_ROW | the row the mouse is on (HIT_*: up to HIT_CTL + CTL_ROWS * 4, past a byte since the quick menu's
 * actions -- read back as a byte, the lower rows of Controls were other rows and categories) */
enum { K_UP = 1, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_CLEAR, K_ROW = 0x10000 };

/* For the mouse (any thread): the row of the page at (x, y) in the menu's
 * 720x480, or -1; *zone -1 on the "<" half of its value, 1 on the ">"
 * half, 0 on its name. */
static int s_focus, s_row = -1, s_cat;

/* The page's rows for the mouse: 0-4 a row of the category, 64 + c the
 * strip's word c. */
#define HIT_CAT 64
#define HIT_MORE 100              /* + 0 the arrow plate above the list, + 1 below */
#define HIT_CTL 128

/* Controls' list at (x, y) in page units: HIT_CTL + row * 4 + the column (3 its name), or -1. */
static int ctl_hit(const CtlGeo *g, float x, float y)
{
    if (x < 0 || x >= PAGE_W || y < g->y0 || y >= g->y0 + CTL_SHOWN * g->row_h)
        return -1;
    int r = s_ctl_top + (int)((y - g->y0) / g->row_h), c = 3;
    if (r >= CTL_ROWS)
        return -1;
    if (!CTL_IS_BIND(r))
        c = 0;                                        /* the settings, Default Controls: anywhere on it */
    for (int i = 0; i < 3 && CTL_IS_BIND(r); i++)
        if (fabsf(x - g->cx[i]) <= g->w[i] / 2)
            c = i;
    return HIT_CTL + r * 4 + c;
}

int ngb_pause_tab_hit(float x, float y, int *zone)
{
    x = (x - PG_X) / PG_S;                             /* (the page's units: drawn larger, layout_*) */
    y = (y - PG_Y) / PG_S;
    *zone = 0;
    for (int k = 0; k < 2; k++)                        /* the arrow plates (s_more: their middles) */
        if (s_more[k] > 0 && fabsf(y - s_more[k]) < MU(11) && fabsf(x - s_more_x) < MU(18))
            return HIT_MORE + k;
    if (y >= MY(STRIP_YM) && y < MY(STRIP_YM + 33)) {
        for (int c = 0; c < CATS; c++)
            if (x >= s_cat_x[c][0] && x < s_cat_x[c][1])
                return HIT_CAT + c;
        return -1;
    }
    if (s_cat == CAT_CTL)
        return ctl_hit(&s_geo_pz, x, y);
    int n = cat_count(s_cat), top = s_set_top[s_cat], shown = n - top < SET_SHOWN ? n - top : SET_SHOWN;
    if (x < MX(L_X0) || x >= MX(SET_X1M + 24) || y < MY(L_Y0) || y >= MY(L_Y0) + shown * MU(L_PITCH))
        return -1;
    int r = top + (int)((y - MY(L_Y0)) / MU(L_PITCH));
    if (x >= MX(SET_VAL_XM - SET_VAL_W / 2 - 10) && r < n && !IS_ACTION(s_cat_rows[s_cat][r]))   /* (right of the names') */
        *zone = x < MX(SET_VAL_XM) ? -1 : 1;
    return r;
}

/* A key on Controls' list (row its row); strip: up from the first row and down
 * from the last go to the categories' strip (row -1). Returns 0. */
static int ctl_keys(int key, int *row, int strip)
{
    switch (key) {
    case K_UP:
        if (*row > 0 || strip) {
            (*row)--;
            play_sound(1);
        }
        break;
    case K_DOWN:                                       /* (not round to the top: the last row stays, as the game's) */
        if (*row < CTL_ROWS - 1) {
            (*row)++;
            play_sound(1);
        }
        break;
    case K_LEFT:
    case K_RIGHT: {
        if (*row == CTL_MOUSE) {
            ngb_bind_step_mouse_sensitivity(key == K_LEFT ? -1 : 1);
            play_sound(1);
            break;
        }
        if (*row == CTL_PROMPTS) {
            ngb_bind_step_prompts(key == K_LEFT ? -1 : 1);
            play_sound(1);
            break;
        }
        if (*row == CTL_RES) {
            ngb_bind_step_prompt_high();
            play_sound(1);
            break;
        }
        if (CTL_TOGGLE(*row)) {                        /* (an On/Off row: either way flips it, as on the other pages) */
            ctl_toggle_flip(*row);
            play_sound(1);
            break;
        }
        if (!CTL_IS_BIND(*row))                        /* (Default Controls: no columns) */
            break;
        int c = s_ctl_col + (key == K_LEFT ? -1 : 1);
        if (c >= 0 && c <= 2 && !(c == 2 && CTL_IS_BIND(*row) && ngb_bind_pad_fixed(*row - CTL_BIND0))) {
            s_ctl_col = c;
            play_sound(1);
        }
        break;
    }
    case K_OK:
        if (CTL_TOGGLE(*row)) {
            ctl_toggle_flip(*row);
            play_sound(6);
        } else if (*row == CTL_MOUSE) {
            ngb_bind_step_mouse_sensitivity(1);
            play_sound(6);
        } else if (*row == CTL_PROMPTS) {
            ngb_bind_step_prompts(1);
            play_sound(6);
        } else if (*row == CTL_RES) {
            ngb_bind_step_prompt_high();
            play_sound(6);

        } else if (*row == CTL_DEF) {
            ngb_bind_defaults();
            ngb_pc_set_setting(56, ngb_pc_setting_default(56));   /* (Mouse Aims the Bow: settings.ini's, not the bindings') */
            ngb_pc_set_setting(59, ngb_pc_setting_default(59));   /* (Right Stick Aims the Bow, the same) */
            ngb_bind_set(0, 0, ngb_bind_get(0, 0));   /* saved */
            play_sound(6);
        } else if (CTL_IS_BIND(*row) && !(s_ctl_col == 2 && ngb_bind_pad_fixed(*row - CTL_BIND0))) {
            ngb_bind_capture_begin(*row - CTL_BIND0, s_ctl_col);
            play_sound(1);
        }
        break;
    case K_CLEAR:
        if (CTL_IS_BIND(*row) && !(s_ctl_col == 2 && ngb_bind_pad_fixed(*row - CTL_BIND0))) {
            ngb_bind_set(*row - CTL_BIND0, s_ctl_col, 0);
            play_sound(3);
        }
        break;
    }
    return 0;
}

/* The mouse on a cell of the list (HIT_CTL + row * 4 + column, 3 its name). */
static void ctl_mouse(int r, int *row)
{
    int rr = (r - HIT_CTL) / 4, c = (r - HIT_CTL) % 4;
    if (rr != *row || (c < 3 && c != s_ctl_col))
        play_sound(1);
    *row = rr;
    if (c < 3 && CTL_IS_BIND(rr) && !(c == 2 && ngb_bind_pad_fixed(rr - CTL_BIND0)))
        s_ctl_col = c;
}

void ngb_cheats_lock(void);

/* A page's Default Settings (its settings as at the first start) or Cheats' Lock Cheats */
static void page_action(int set)
{
    if (set == S_LOCKCHEATS) {
        ngb_cheats_lock();
        s_row = -1;                                   /* (Cheats gone from the strip: pt_draw moves on) */
        return;
    }
    for (int i = 0; i < CAT_ROWS && s_cat_rows[s_cat][i] >= 0; i++) {
        int w = s_cat_rows[s_cat][i];
        if (!IS_ACTION(w))
            ngb_pc_set_setting(w, ngb_pc_setting_default(w));
    }
}

/* Each frame the tab is the chosen one (from the tab row's pass): the pad,
 * then the page. */
/* ---------- the page coming in ----------
 *
 * As the game's pages, when their tab is chosen (measured on its Map and Info pages, at 60 frames a second): the new
 * names on the rows at once, then each row off to the left, faster and faster (0.1 s), out of sight a moment
 * (0.067 s), and back, slower and slower (0.2 s), each 0.03 s after the one above; the strip in from 300 to the
 * left, slowing down, its words fading in (0.2 s). Another of the page's categories chosen (as the game's
 * sub-pages): the rows' slide again, the strip left where it is. Drawn from the page as last drawn, its rows' bands moved, each frame
 * until all are back. */
#define AN_STEP 0.03
#define AN_OUT 0.1
#define AN_GONE 0.067
#define AN_BACK 0.2
#define AN_FAR 400.0f                 /* (the menu's units: past the screen's left) */
#define AN_STRIP 0.2

/* A row's way left of its place (page units) at t seconds since the page came in; -1 once over */
static float an_row(int i, double t)
{
    double u = t - i * AN_STEP;
    if (u < 0)
        return 0;
    if (u < AN_OUT)
        return MU(AN_FAR) * (float)((u / AN_OUT) * (u / AN_OUT));
    if (u < AN_OUT + AN_GONE)
        return MU(AN_FAR);
    if (u < AN_OUT + AN_GONE + AN_BACK) {
        double v = 1 - (u - AN_OUT - AN_GONE) / AN_BACK;
        return MU(AN_FAR) * (float)(v * v * v);
    }
    return -1;
}

/* The slide drawn as slices of the page's texture, each a sprite of its own at its place, not as a page drawn
 * again each frame: a page changed each frame was hashed, made and sent to the GPU again by the renderer each
 * frame, and frames were dropped. The strip without its words (s_strip_bare) is a small texture of its own. */
#define SL_SPRITE (PT_SPRITE + 0x40)
#define SL_N 384
#define SB_TEX (PT_TEX + 0x40)
#define SB_TH 128                     /* (the bare strip's band, then the rows its words are on) */
/* The page's texture in tiles, each a texture of its own: only those whose texels changed are sent again (a page
 * of 4 MB taken in again by the renderer at each move of the cursor cost it a frame), and the empty ones not drawn */
/* (each tile's texture a texel wider all round than its part of the page, with its neighbours' texels there: filtered
 *  at its edges as the whole page would be, the tiles meet without a seam or a shift) */
#define PGT_W 256                     /* its texture */
#define PGT_H 128
#define PGT_SW (PGT_W - 2)            /* its part of the page */
#define PGT_SH (PGT_H - 2)
#define PGT_C ((PAGE_TW + PGT_SW - 1) / PGT_SW)
#define PGT_R ((PAGE_TH + PGT_SH - 1) / PGT_SH)
#define PGT_N (PGT_C * PGT_R)
#define PGT_TEX (PT_TEX + 0x50)       /* + its number */
static GuestTex s_pgt_tex[PGT_N];
static uint32_t s_pgt_entry[PGT_N];
static uint8_t s_pgt_empty[PGT_N];
static int s_pgt_ok = -1;
static GuestTex s_sb_tex;
static uint32_t s_sb_entry, s_sl_defs;
static unsigned s_sb_gen = ~0u;
static int s_sb_ok, s_sb_w0, s_sb_wn;   /* made; its words' rows: the band's from w0, wn of them, after the bare strip */
static struct {
    uint32_t tex;                     /* its texture's number */
    int tw, th, z;                    /* that texture's texels */
    float X0, X1, Y0, Y1, DX, DY;     /* its texels in it, and where (page texels) */
    float alpha, al, ar;              /* its alpha, and times al at its left, ar at its right */
    float fx, fy, w, h;               /* (page_sprite: its place's fraction of a unit, its size in the menu's units) */
} s_sl[SL_N];
static int s_sl_n;

static int sl_ready(void)
{
    if (!s_sl_defs)
        s_sl_defs = xbox_HeapAlloc(SL_N * 0x18, 8);
    return s_sl_defs != 0;
}

static int pgt_ready(void)
{
    if (s_pgt_ok >= 0)
        return s_pgt_ok;
    s_pgt_ok = 0;
    for (int i = 0; i < PGT_N; i++) {                  /* (their textures made once they have something: page_upload) */
        if (!(s_pgt_entry[i] = xbox_HeapAlloc(8, 8)))
            return 0;
        MEM32(s_pgt_entry[i]) = MEM32(s_pgt_entry[i] + 4) = 0;
        s_pgt_empty[i] = 1;
    }
    return s_pgt_ok = 1;
}

/* The page drawn (draw_page, the Exit page's): to its tiles, those changed only (or whole, without them) */
static void page_upload(const uint32_t *px)
{
    if (!pgt_ready() || !sl_ready()) {
        upload(&s_tex[2], px);
        return;
    }
    static uint32_t last[PGT_N][PGT_W * PGT_H];
    static uint8_t made[PGT_N];
    static uint32_t tile[PGT_W * PGT_H];
    for (int t = 0; t < PGT_N; t++) {
        const int tx = t % PGT_C * PGT_SW - 1, ty = t / PGT_C * PGT_SH - 1;   /* (its texture's first texel's place) */
        const int x0 = tx < 0 ? 0 : tx, x1 = tx + PGT_W > PAGE_TW ? PAGE_TW : tx + PGT_W;
        memset(tile, 0, sizeof tile);
        for (int y = 0; y < PGT_H; y++) {
            const int Y = ty + y;
            if (Y >= 0 && Y < PAGE_TH)
                memcpy(tile + y * PGT_W + (x0 - tx), px + (size_t)Y * PAGE_TW + x0, sizeof *px * (size_t)(x1 - x0));
        }
        if (made[t] && !memcmp(tile, last[t], sizeof tile))
            continue;
        int empty = 1;
        for (int i = 0; i < PGT_W * PGT_H && empty; i++)
            empty = !(tile[i] >> 24);
        memcpy(last[t], tile, sizeof tile);
        made[t] = 1;
        s_pgt_empty[t] = 1;
        /* (a tile's texture made only once it has something: the page's lower part, under the screen's foot, never
         *  has, and the contiguous memory is short) */
        if (!s_pgt_tex[t].hdr) {
            if (empty)
                continue;
            if (!make_texture(&s_pgt_tex[t], PGT_W, PGT_H, 0x2A)) {
                static int told;
                if (!told++)
                    fprintf(stderr, "[SETTINGS] no memory for a part of the page's texture: it is left out\n");
                continue;
            }
            MEM32(s_pgt_entry[t]) = MEM32(s_pgt_entry[t] + 4) = s_pgt_tex[t].hdr;
        }
        s_pgt_empty[t] = (uint8_t)empty;
        if (!empty)
            upload(&s_pgt_tex[t], last[t]);
    }
}

/* The bare strip's texture, rows of it, made again when the page was drawn again */
static int sb_ready(int rows)
{
    if (rows <= 0 || rows >= SB_TH || rows > AN_STRIP_MAX_H)
        return 0;
    if (!s_sb_tex.hdr && !make_texture(&s_sb_tex, PAGE_TW, SB_TH, 0x2A))
        return 0;
    if (!s_sb_entry) {
        s_sb_entry = xbox_HeapAlloc(8, 8);
        if (!s_sb_entry)
            return 0;
        MEM32(s_sb_entry) = s_sb_tex.hdr;
        MEM32(s_sb_entry + 4) = s_sb_tex.hdr;
    }
    if (s_sb_gen != s_strip_bare_gen) {
        /* the strip without its words at the top; under it, a row left empty (filtered, the two did not bleed
         * into each other), the rows its words are on alone (the page's texels where they differ from it) */
        static uint32_t px[PAGE_TW * SB_TH];
        memset(px, 0, sizeof px);
        memcpy(px, s_strip_bare, sizeof *px * PAGE_TW * (size_t)rows);
        const int y0 = AN_STRIP_Y0 > 0 ? AN_STRIP_Y0 : 0;
        int w0 = rows, w1 = 0;
        for (int y = 0; y < rows && s_anim_src.px; y++)
            if (memcmp(s_anim_src.px + (size_t)(y0 + y) * PAGE_TW, s_strip_bare + (size_t)y * PAGE_TW, sizeof *px * PAGE_TW)) {
                w0 = y < w0 ? y : w0;
                w1 = y + 1;
            }
        s_sb_w0 = w0;
        s_sb_wn = w1 > w0 ? w1 - w0 : 0;
        s_sb_ok = rows + 1 + s_sb_wn <= SB_TH;
        for (int y = 0; y < s_sb_wn && s_sb_ok; y++)
            for (int x = 0; x < PAGE_TW; x++) {
                const uint32_t f = s_anim_src.px[(size_t)(y0 + w0 + y) * PAGE_TW + x];
                const uint32_t b = s_strip_bare[(size_t)(w0 + y) * PAGE_TW + x];
                px[(size_t)(rows + 1 + y) * PAGE_TW + x] = f != b ? f : 0;
            }
        if (s_sb_ok)
            upload(&s_sb_tex, px);
        s_sb_gen = s_strip_bare_gen;
    }
    return s_sb_ok;
}

static void sl_put(uint32_t tex, int tw, int th, float X0, float X1, float Y0, float Y1, float DX, float DY,
                   float alpha, float al, float ar, int z)
{
    if (X1 <= X0 || Y1 <= Y0 || s_sl_n >= SL_N)
        return;
    s_sl[s_sl_n].tex = tex;
    s_sl[s_sl_n].tw = tw;
    s_sl[s_sl_n].th = th;
    s_sl[s_sl_n].z = z;
    s_sl[s_sl_n].X0 = X0;
    s_sl[s_sl_n].X1 = X1;
    s_sl[s_sl_n].Y0 = Y0;
    s_sl[s_sl_n].Y1 = Y1;
    s_sl[s_sl_n].DX = DX;
    s_sl[s_sl_n].DY = DY;
    s_sl[s_sl_n].alpha = alpha;
    s_sl[s_sl_n].al = al;
    s_sl[s_sl_n].ar = ar;
    s_sl_n++;
}

/* A part of the page (its texels X0-X1, Y0-Y1) drawn at (DX, DY) (page texels), or of the bare strip's: split over the
 * tiles it lies on, the empty ones left out */
static void sl_add(int bare, float X0, float X1, float Y0, float Y1, float DX, float DY, float alpha, float al,
                   float ar, int z)
{
    if (X1 <= X0 || Y1 <= Y0)
        return;
    if (bare) {
        sl_put(SB_TEX, PAGE_TW, SB_TH, X0, X1, Y0, Y1, DX, DY, alpha, al, ar, z);
        return;
    }
    if (!pgt_ready()) {
        sl_put(PT_TEX + 2, PAGE_TW, PAGE_TH, X0, X1, Y0, Y1, DX, DY, alpha, al, ar, z);
        return;
    }
    for (int r = (int)(Y0 / PGT_SH); r < PGT_R && r * PGT_SH < Y1; r++)
        for (int c = (int)(X0 / PGT_SW); c < PGT_C && c * PGT_SW < X1; c++) {
            const int t = r * PGT_C + c;
            if (s_pgt_empty[t])
                continue;
            const float x0 = fmaxf(X0, (float)(c * PGT_SW)), x1 = fminf(X1, (float)((c + 1) * PGT_SW));
            const float y0 = fmaxf(Y0, (float)(r * PGT_SH)), y1 = fminf(Y1, (float)((r + 1) * PGT_SH));
            if (x1 <= x0 || y1 <= y0)
                continue;
            const float tl = al + (ar - al) * (x0 - X0) / (X1 - X0), tr = al + (ar - al) * (x1 - X0) / (X1 - X0);
            const float ox = (float)(c * PGT_SW - 1), oy = (float)(r * PGT_SH - 1);   /* (its texture's origin) */
            sl_put(PGT_TEX + t, PGT_W, PGT_H, x0 - ox, x1 - ox, y0 - oy, y1 - oy, DX + (x0 - X0), DY + (y0 - Y0), alpha,
                   tl, tr, z);
        }
}

/* A slice's corners as the game made them (sub_002216B0): moved by its place's fraction, its alpha ramped */
static void sl_verts(int i, uint32_t verts)
{
    float x0 = MEMF(verts), x1 = x0, y0 = MEMF(verts + 4), y1 = y0;
    for (int v = 1; v < 4; v++) {
        const float x = MEMF(verts + v * 28), y = MEMF(verts + v * 28 + 4);
        x0 = fminf(x0, x);
        x1 = fmaxf(x1, x);
        y0 = fminf(y0, y);
        y1 = fmaxf(y1, y);
    }
    const float sx = s_sl[i].w > 0 ? (x1 - x0) / s_sl[i].w : 0, sy = s_sl[i].h > 0 ? (y1 - y0) / s_sl[i].h : 0;
    const int ramp = s_sl[i].al != 1 || s_sl[i].ar != 1;
    for (int v = 0; v < 4; v++) {
        const uint32_t q = verts + v * 28;
        if (ramp) {
            const float t = x1 > x0 ? (MEMF(q) - x0) / (x1 - x0) : 1;
            const float m = s_sl[i].al + (s_sl[i].ar - s_sl[i].al) * t;
            const uint32_t c = MEM32(q + 16);
            MEM32(q + 16) = (uint32_t)lroundf((c >> 24) * m) << 24 | (c & 0xFFFFFF);
        }
        MEMF(q) += s_sl[i].fx * sx;
        MEMF(q + 4) += s_sl[i].fy * sy;
    }
}

/* Each frame a page is up (page: 0 Settings, 1 Exit; cat its category): its slide in, after the pause menu's
 * other tabs (or none), or its rows' at another category; returns 1 while it goes on (the page's texture is then
 * the moved one) */
/* Each row's way out to the left while the rows slide (page units; s_an_rows of them, 0 when still): for the
 * chosen row's blue, a sprite of its own, to go with its row */
static float s_an_dx[16];
static int s_an_rows;
/* The strip's way out to the left while it slides in (page units) and its words' fade: for the chosen category's
 * name, a sprite of its own over it (the page come in by L or R with the pad, its name chosen at once) */
static float s_an_sdx, s_an_sa = 1;

static int page_anim(int page, int cat)
{
    static uint32_t last_frame;
    static int last_page = -1, last_cat = -1, on, strip;
    static double t0;
    const uint64_t now = SDL_GetTicks64();
    const uint32_t gf = ngb_tab_game_frames();
    if (last_page < 0 || gf - last_frame >= 2 || page != last_page) {   /* (not drawn just before: the tab just chosen) */
        t0 = now / 1000.0;
        on = 1;
        strip = (last_page < 0 || page != last_page || s_anim_src.chosen < 0);
    } else if (cat != last_cat) {                      /* (another category: the rows only) */
        t0 = now / 1000.0;
        on = 1;
        strip = 0;
    }
    last_frame = gf;
    last_page = page;
    last_cat = cat;
    s_an_rows = 0;
    s_an_sdx = 0;
    s_an_sa = 1;
    s_sl_n = 0;
    if (!on || !s_anim_src.px)
        return 0;
    const double t = now / 1000.0 - t0;
    const float k = (float)PAGE_TW / PAGE_W;
    int going = 0;
    float dx[16];
    for (int i = 0; i < s_anim_src.rows && i < 16; i++) {
        dx[i] = an_row(i, t);
        going |= dx[i] >= 0;
    }
    const float sv = s_anim_src.strip && strip ? (float)(t / AN_STRIP) : 1;
    going |= sv < 1;
    if (!going) {                                      /* (over: the page as it is) */
        on = 0;
        return 0;
    }
    const int XE = (int)(s_anim_src.x1 * k) < PAGE_TW ? (int)(s_anim_src.x1 * k) : PAGE_TW;
    const int SY0 = AN_STRIP_Y0 > 0 ? AN_STRIP_Y0 : 0, SY1 = AN_STRIP_Y1;
    /* the strip: in from the left, its words fading in over it (the strip without them under, then with them at
     * their alpha), and faded at the page's left as the page has it (a t * t ramp, in four straight pieces) */
    if (sv < 1 && sb_ready(SY1 - SY0)) {
        const float w = 1 - (sv < 0 ? 0 : sv), a = 0.08f + 0.92f * (1 - w);
        const int d = (int)lroundf(MU(300) * w * w * k);
        s_an_sdx = d / k;
        s_an_sa = a;
        const float F1 = fminf(MX(STRIP_X0M + 56) * k, (float)(PAGE_TW - d));
        for (int layer = 0; layer < 2; layer++) {     /* the strip without its words, then its words alone */
            const float sy0 = layer ? SY1 - SY0 + 1 : 0, sy1 = sy0 + (layer ? s_sb_wn : SY1 - SY0);
            const float dy = (float)(SY0 + (layer ? s_sb_w0 : 0));
            const float al = layer ? a : 1.0f;
            const int z = layer ? 0x1CD : 0x1CC;
            for (int q = 0; q < 4; q++) {
                const float t0 = q / 4.0f, t1 = (q + 1) / 4.0f;
                sl_add(1, d + F1 * t0, d + F1 * t1, sy0, sy1, F1 * t0, dy, al, t0 * t0, t1 * t1, z);
            }
            sl_add(1, d + F1, (float)PAGE_TW, sy0, sy1, F1, dy, al, 1, 1, z);
        }
    } else
        sl_add(0, 0, PAGE_TW, (float)SY0, (float)SY1, 0, (float)SY0, 1, 1, 1, 0x1CC);
    sl_add(0, 0, PAGE_TW, 0, (float)SY0, 0, 0, 1, 1, 1, 0x1CC);
    /* the rows: each its band moved left (its part left of XE: past it, the description, left where it is), and
     * what lies between them where it is */
    const int ch = s_anim_src.chosen;
    float below = (float)SY1, first = -1;
    for (int i = 0; i < s_anim_src.rows && i < 16; i++) {
        const float y = MY(L_Y0) + i * MU(L_PITCH);
        /* (selected plate spans [0.6, 33.0]; neighbours shift -3 above / +1 below, so bands never overlap) */
        const float y0 = i == ch ? y + MU(0.4f)
                       : (ch >= 0 && i < ch) ? y + MU(0.5f)
                       : (ch >= 0 && i == ch + 1) ? y + MU(3.5f) : y + MU(1.0f);
        const float y1 = i == ch ? y + MU(33.4f)
                       : (ch >= 0 && i == ch - 1) ? y + MU(30.4f) : y + MU(L_PITCH + 1.0f);
        float Y0 = (float)(int)(y0 * k), Y1 = fminf((float)(int)(y1 * k), (float)PAGE_TH);
        if (Y0 < below)
            Y0 = below;
        if (Y1 <= Y0)
            continue;
        if (first < 0) {
            first = Y0;
            sl_add(0, 0, PAGE_TW, below, Y0, 0, below, 1, 1, 1, 0x1CC);
        } else
            sl_add(0, 0, (float)XE, below, Y0, 0, below, 1, 1, 1, 0x1CC);
        const int d = dx[i] > 0 ? (int)lroundf(dx[i] * k) : 0;
        sl_add(0, (float)d, (float)XE, Y0, Y1, 0, Y0, 1, 1, 1, 0x1CC);
        below = Y1;
    }
    if (first >= 0)
        sl_add(0, (float)XE, PAGE_TW, first, below, (float)XE, first, 1, 1, 1, 0x1CC);
    sl_add(0, 0, PAGE_TW, below, PAGE_TH, 0, below, 1, 1, 1, 0x1CC);
    for (int i = 0; i < s_anim_src.rows && i < 16; i++)
        s_an_dx[i] = dx[i] > 0 ? dx[i] : 0;
    s_an_rows = s_anim_src.rows < 16 ? s_anim_src.rows : 16;
    return 1;
}

/* The page: whole (its tiles), or while it slides in, its slices (page_anim) */
static void page_sprite(void)
{
    if (!sl_ready() || (!s_sl_n && !pgt_ready())) {
        sprite(PT_SPRITE + 2, PG_X, PG_Y, 0x1CC, 0, PG_S, PG_S, 1.0f, 1.0f);
        return;
    }
    if (!s_sl_n)                                       /* (still: the whole page, from its tiles) */
        sl_add(0, 0, PAGE_TW, 0, PAGE_TH, 0, 0, 1, 1, 1, 0x1CC);
    const float k = (float)PAGE_TW / PAGE_W, sc = PG_S / k;
    for (int i = 0; i < s_sl_n; i++) {
        const uint32_t d = s_sl_defs + i * 0x18;
        const float tw = (float)s_sl[i].tw, th = (float)s_sl[i].th;
        MEMF(d) = s_sl[i].X0 / tw;
        MEMF(d + 4) = s_sl[i].Y0 / th;
        MEMF(d + 8) = s_sl[i].X1 / tw;
        MEMF(d + 12) = s_sl[i].Y1 / th;
        MEM32(d + 0x10) = s_sl[i].tex;
        MEM16(d + 0x14) = (uint16_t)s_sl[i].tw;        /* (its texture's size: the drawn size its texels' at sc) */
        MEM16(d + 0x16) = (uint16_t)s_sl[i].th;
        const float mx = PG_X + s_sl[i].DX / k * PG_S, my = PG_Y + s_sl[i].DY / k * PG_S;
        const int xi = (int)floorf(mx), yi = (int)floorf(my);
        s_sl[i].fx = mx - xi;                          /* (the sprite's place is whole units: the rest added to */
        s_sl[i].fy = my - yi;                          /*  its corners, sl_verts, or the slices had seams) */
        s_sl[i].w = (s_sl[i].X1 - s_sl[i].X0) * sc;    /* (its size as drawn: for sl_verts, before it is drawn) */
        s_sl[i].h = (s_sl[i].Y1 - s_sl[i].Y0) * sc;
        sprite(SL_SPRITE + i, xi, yi, s_sl[i].z, 0, sc, sc, 1.0f, s_sl[i].alpha);
    }
    s_sl_n = 0;
}

static void pt_draw(void)
{
    if (!cat_shown(s_cat)) {   /* (on Cheats, now locked: the next one) */
        s_cat = CAT_CHEAT + 1;
        s_row = -1;
    }
    int was = s_focus, vals[S_COUNT], n = cat_count(s_cat);
    int key = ngb_pause_page_key(&s_focus, 1);
    const int lr = ngb_pause_tab_lr();
    if (key == K_CLEAR && !(s_cat == CAT_CTL && s_row >= 0))
        key = K_OK;                                   /* X chooses, as in the game's menus (#111); in Controls' list it clears */
    if (ngb_bind_capturing()) {                       /* waiting for the key to bind: nothing else */
        key = 0;
        if (!ngb_bind_capture_tick())
            play_sound(6);
    }
    if (key & K_ROW) {                                /* the mouse on a row or a category */
        int r = key & 0xFFFF;
        if (r == HIT_MORE || r == HIT_MORE + 1) {    /* an arrow plate: the row past the shown ones */
            int down = r == HIT_MORE + 1;
            if (s_cat == CAT_CTL) {
                int to = down ? s_ctl_top + CTL_SHOWN : s_ctl_top - 1;
                if (to >= 0 && to < CTL_ROWS) {
                    s_row = to;
                    ctl_scroll(s_row);
                    play_sound(1);
                }
            } else {
                int to = down ? s_set_top[s_cat] + SET_SHOWN : s_set_top[s_cat] - 1;
                if (to >= 0 && to < n) {
                    s_row = to;
                    play_sound(1);
                }
            }
        } else if (r >= HIT_CTL && s_cat == CAT_CTL) {      /* a cell of Controls' list */
            ctl_mouse(r, &s_row);
        } else if (r >= HIT_CAT && r < HIT_CAT + CATS) {
            if (s_row >= 0 || r - HIT_CAT != s_cat) {
                s_cat = r - HIT_CAT;
                s_row = -1;
                play_sound(1);
            }
        } else if (r != s_row && r < n) {
            s_row = r;
            play_sound(1);
        }
        key = 0;
    }

    if (s_focus && !was)
        s_row = -1;                                   /* in: on the strip, the categories chosen from there */
    if (s_cat == CAT_CTL && s_row >= 0 && key)
        key = ctl_keys(key, &s_row, 1);
    if (s_cat == CAT_CTL) {
        if (CTL_IS_BIND(s_row) && s_ctl_col == 2 && ngb_bind_pad_fixed(s_row - CTL_BIND0))
            s_ctl_col = 1;                            /* a stick's: not the controller's to change */
        ctl_scroll(s_row);
        if (s_row < 0)
            s_ctl_top = 0;
    }
    switch (key) {
    case K_UP:                                        /* up past the strip: to the tabs, as the game's pages (no wrap) */
        if (s_row < 0) {
            if (!ngb_pause_tab_repeat()) {
                s_focus = 0;
                ngb_tab_give_pad();
            }
            break;
        }
        s_row--;
        play_sound(1);
        break;
    case K_DOWN:
        if (s_row < n - 1) {
            s_row++;
            play_sound(1);
        }
        break;
    case K_LEFT:
    case K_RIGHT:
    case K_OK:
        if (s_row < 0 && key == K_OK) {
            s_row = 0;                                /* into the category */
        } else if (s_row < 0) {
            do
                s_cat = (s_cat + (key == K_LEFT ? CATS - 1 : 1)) % CATS;
            while (!cat_shown(s_cat));                /* (past Cheats while they are locked) */
        } else if (IS_ACTION(s_cat_rows[s_cat][s_row])) {   /* A only: never on Left / Right */
            if (key != K_OK)
                break;
            page_action(s_cat_rows[s_cat][s_row]);
            play_sound(6);
            break;
        } else {
            change(s_cat_rows[s_cat][s_row], key == K_LEFT ? -1 : 1);
        }
        play_sound(1);
        break;
    }
    if (s_focus != was && !lr)
        play_sound(s_focus ? 6 : 3);                  /* in, as a tab's page; back (not by L or R: the tabs' own) */
    {   /* the volumes saved once left: their row, or the page */
        static int vrow = -2, vcat = -1;
        if (!s_focus || s_row != vrow || s_cat != vcat)
            volume_flush();
        vrow = s_focus ? s_row : -2;
        vcat = s_cat;
    }
    for (int i = 0; i < S_COUNT; i++)
        vals[i] = ngb_pc_setting(i);
    /* what is drawn, each part in bits of its own (the list's top, past 15 since the quick menu's actions,
     * ran into the column's: a scroll could leave the page as it was) */
    int shown = (s_cat & 7) << 28 | ((s_row + 1) & 0xFF) << 20 | (s_ctl_col & 3) << 18 |
                (s_cat == CAT_CTL ? s_ctl_top & 0x3F : 0) << 12 | (int)((unsigned)cat_shown(CAT_CHEAT) << 31);
    if (s_cat == CAT_CTL)                             /* and the bindings, and waiting for one, and the pad's set */
        shown ^= (int)(pic_gen() & 0x7FF) << 1 ^ ngb_bind_capturing() ^ ngb_pad_set_pad() << 25;
    static int ready_drawn = -1;                       /* (the game's pieces readable since: drawn again with them) */
    const int ready = plate_kind() | (piece(0x186) && piece(0x187)) << 1 | (piece(0x1F1) != NULL) << 2;
    if (ready != ready_drawn) {
        ready_drawn = ready;
        s_drawn.page = -1;
    }
    if (s_drawn.page != 0 || s_focus != s_drawn.focused || shown != s_drawn.row ||
        memcmp(vals, s_drawn.vals, sizeof vals)) {
        draw_page(s_focus, s_cat, s_row);
        if (s_cat == CAT_CTL && getenv("NGB_CTL_LOG"))   /* NGB_CTL_LOG=1: the Controls list as drawn */
            fprintf(stderr, "[CTL] row %d col %d top %d\n", s_row, s_ctl_col, s_ctl_top);
        s_drawn.page = 0;
        s_drawn.focused = s_focus;
        s_drawn.row = shown;
        memcpy(s_drawn.vals, vals, sizeof vals);
    }
    page_anim(0, s_cat);
    sel_glow(s_focus);                                 /* (the rows' blue moving with its row) */
    page_sprite();
}

/* ---------- Are you sure? ---------- */

/* A question and Yes / No in a box in the menus' colours, over the pause
 * menu (Exit's page) or the main menu (EXIT GAME): the pad its, A or
 * left/right to choose, B for No (src/ingame_menu.c's pad for the tab). */
void ngb_tab_take_pad(void);          /* src/ingame_menu.c */
void ngb_tab_give_pad(void);
void ngb_quit_to_desktop(void);
void ngb_restart_to_menu(void);
void ngb_pause_resume(void);

#define DLG_W 420                     /* in the menu's 720x480 */
#define DLG_H 105                     /* the texture's shape: 1024 x 256 */
#define DLG_TW 1024                   /* its texture */
#define DLG_TH 256
static GuestTex s_dlg_tex;
static int s_dlg_open, s_dlg_sel, s_dlg_focus, s_dlg_drawn = -1, s_dlg_back;
static int s_dlg_z = 0x1CC;           /* its depth: over the pause menu; over the Options menu's plates (0x1F8) there */
static const char *s_dlg_q;

static void dlg_fill(uint32_t *px, float x, float y, float w, float h, uint32_t rgb, float a)
{
    const float k = (float)DLG_TW / DLG_W;
    for (int Y = (int)(y * k); Y < (int)((y + h) * k) && Y < DLG_TH; Y++)
        for (int X = (int)(x * k); X < (int)((x + w) * k) && X < DLG_TW; X++) {
            uint32_t c = px[Y * DLG_TW + X];
            float ca = (c >> 24) / 255.0f, oa = a + ca * (1 - a);
            uint32_t m = oa > 0 ? mix(c, rgb, a / oa) : rgb;
            px[Y * DLG_TW + X] = (uint32_t)lroundf(oa * 255) << 24 | (m & 0xFFFFFF);
        }
}

/* Text into the box: its letters (the game's menu font, as the pages) in rgb
 * over a dark edge; glow: in the violet haze of the game's chosen menu item. */
static void dlg_text(uint32_t *px, const char *t, float cx, float base, float size, uint32_t rgb, int glow)
{
    static uint8_t m[DLG_TW * DLG_TH];
    static float halo[DLG_TW * DLG_TH];
    const float k = (float)DLG_TW / DLG_W;
    int game = s_game_font;
    s_game_font = game_font_ready();
    float w = text_width(&s_font_body, t, size * k, 1.0f);
    memset(m, 0, sizeof m);
    draw_text(m, DLG_TW, DLG_TH, &s_font_body, t, size * k, 1.0f, cx * k - w / 2, base * k);
    s_game_font = game;
    if (glow) {   /* as make_glow: white letters in a strong violet haze */
        for (int i = 0; i < DLG_TW * DLG_TH; i++)
            halo[i] = m[i] / 255.0f;
        box_blur(halo, DLG_TW, DLG_TH, 5);
        for (int i = 0; i < DLG_TW * DLG_TH; i++) {
            float a = fminf(halo[i] * 3.5f, 1.0f) * 0.9f;
            if (a > 0.01f)
                px[i] = mix(px[i], 0x8986F4, a);
        }
    }
    for (int Y = 3; Y < DLG_TH; Y++)                   /* the dark edge under, then the letters */
        for (int X = 3; X < DLG_TW; X++)
            if (m[(Y - 3) * DLG_TW + X - 3])
                px[Y * DLG_TW + X] = mix(px[Y * DLG_TW + X], 0x000000, m[(Y - 3) * DLG_TW + X - 3] / 255.0f * 0.8f);
    for (int i = 0; i < DLG_TW * DLG_TH; i++)
        if (m[i])
            px[i] = mix(px[i], rgb, m[i] / 255.0f);
}

/* As the game's own menus: a near-black panel between gold rules (its Information bar's), the
 * question in white, Yes and No as its menu items -- grey, the chosen one white in the violet haze. */
static void dlg_draw(void)
{
    static uint32_t px[DLG_TW * DLG_TH];
    memset(px, 0, sizeof px);
    for (int y = 0; y < DLG_H; y++) {                  /* the panel, darker at its middle */
        float t = fabsf(y - DLG_H / 2.0f) / (DLG_H / 2.0f);
        dlg_fill(px, 0, (float)y, DLG_W, 1, 0x040404, 0.93f - 0.1f * t * t);
    }
    for (int x = 0; x < DLG_W; x++) {                  /* the rules, fading toward the ends */
        float t = fabsf(x - DLG_W / 2.0f) / (DLG_W / 2.0f), a = 0.95f * (1 - t * t * t * t);
        dlg_fill(px, (float)x, 2, 1, 1.5f, 0xA08A48, a);
        dlg_fill(px, (float)x, DLG_H - 3.5f, 1, 1.5f, 0xA08A48, a);
        dlg_fill(px, (float)x, 5, 1, 0.75f, 0x6A5A2A, a * 0.6f);
        dlg_fill(px, (float)x, DLG_H - 6, 1, 0.75f, 0x6A5A2A, a * 0.6f);
    }
    dlg_text(px, s_dlg_q, DLG_W / 2.0f, 45, 28, 0xF0F0F0, 0);
    for (int i = 0; i < 2; i++) {
        float cx = DLG_W * (i ? 0.66f : 0.34f);
        if (i == s_dlg_sel) {   /* the game's chosen item: a soft violet bar behind it */
            const float k = (float)DLG_TW / DLG_W;
            for (int Y = (int)(62 * k); Y < (int)(96 * k) && Y < DLG_TH; Y++)
                for (int X = (int)((cx - 70) * k); X < (int)((cx + 70) * k); X++) {
                    float dx = (X / k - cx) / 70, dy = (Y / k - 79) / 17, d = dx * dx + dy * dy;
                    if (d < 1)
                        px[Y * DLG_TW + X] = mix(px[Y * DLG_TW + X], 0x6E64D2, 0.75f * (1 - d) * (1 - d));
                }
        }
        dlg_text(px, i ? "No" : "Yes", cx, 88, 27, i == s_dlg_sel ? 0xFFFFFF : 0x9A9A9A, i == s_dlg_sel);
    }
    upload(&s_dlg_tex, px);
}

static int dlg_ready(void)
{
    if (s_dlg_def)
        return 1;
    if (!s_font_body.data && !stbtt_InitFont(&s_font_body, ngb_font_body, 0))
        return 0;
    if (!make_texture(&s_dlg_tex, DLG_TW, DLG_TH, 0x2A))
        return 0;
    s_dlg_entry = xbox_HeapAlloc(8, 8);
    uint32_t d = xbox_HeapAlloc(0x18, 8);
    MEM32(s_dlg_entry) = s_dlg_tex.hdr;
    MEM32(s_dlg_entry + 4) = s_dlg_tex.hdr;            /* (no palette: never read) */
    MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = 1; MEMF(d + 12) = 1;
    MEM32(d + 0x10) = DLG_TEX;
    MEM16(d + 0x14) = DLG_W;
    MEM16(d + 0x16) = DLG_H;
    s_dlg_def = d;
    return 1;
}

/* Opens the box with question q (No chosen); 0 if it cannot be made. */
static int ngb_confirm_open(const char *q, int pad_taken)
{
    if (!dlg_ready())
        return 0;
    s_dlg_q = q;
    s_dlg_z = 0x1CC;
    s_dlg_sel = 1;
    s_dlg_open = 1;
    s_dlg_drawn = -1;
    s_dlg_focus = 1;
    if (!pad_taken)
        ngb_tab_take_pad();
    return 1;
}

/* Each frame while open: -1 still open, 1 Yes, 0 No (B, or L/R). */
static int ngb_confirm_tick(void)
{
    if (!s_dlg_open)
        return 0;
    int key = ngb_pause_tab_key(&s_dlg_focus), r = -1;
    if (key == K_CLEAR)
        key = K_OK;                                    /* X chooses, as in the game's menus (#111) */
    s_dlg_back = key == K_BACK;
    if (key & K_ROW) {                                 /* the mouse */
        if ((key & 0xFFFF) < 2 && (key & 0xFFFF) != s_dlg_sel) {
            s_dlg_sel = key & 0xFFFF;
            play_sound(1);
        }
        key = 0;
    }
    switch (key) {
    case K_LEFT:
    case K_RIGHT:
    case K_UP:
    case K_DOWN:
        s_dlg_sel ^= 1;
        play_sound(1);
        break;
    case K_OK:
        r = s_dlg_sel == 0;
        play_sound(r ? 6 : 3);
        break;
    case K_BACK:
        r = 0;
        play_sound(3);
        break;
    }
    if (!s_dlg_focus && r < 0)                         /* L/R: gone to another tab */
        r = 0;
    if (r >= 0) {
        s_dlg_open = 0;
        return r;
    }
    if (s_dlg_drawn != s_dlg_sel) {
        dlg_draw();
        s_dlg_drawn = s_dlg_sel;
    }
    sprite(DLG_SPRITE, 360 - DLG_W / 2, 240 - DLG_H / 2, s_dlg_z, 0, 1.0f, 1.0f, 1.0f, 1.0f);
    return -1;
}

int ngb_confirm_is_open(void) { return s_dlg_open; }

/* ---------- the Controls panel ---------- */

/* Controls' list on a panel of its own over the Options menu: from the main
 * menu's RECOMP SETTINGS (src/pc_menu.c's Controls category) and in place of
 * the game's own Button Settings, which knows only the controller and shows
 * the menus' keys. It has the pad while open (as a tab's page); B (Esc, a
 * right click) closes it and the menu goes back from the page under it. */
#define OV_SPRITE (PT_SPRITE + 11)
#define OV_TEX    (PT_TEX + 11)
#define OV_X 99                       /* in the menu's 720x480: over the page, centred (450 x OV_S wide) */
#define OV_Y 86
#define OV_H 270                      /* of PAGE_H drawn */
#define OV_S 1.16f                    /* drawn larger */
static GuestTex s_ov_tex;
static uint32_t s_ov_entry, s_ov_def;
static int s_ov_open, s_ov_focus, s_ov_row, s_ov_drawn = -1;
void ngb_tab_give_pad_back(void);     /* src/ingame_menu.c */

static int ov_ready(void)
{
    if (s_ov_def)
        return 1;
    if (!s_font_body.data && !stbtt_InitFont(&s_font_body, ngb_font_body, 0))
        return 0;
    if (!make_texture(&s_ov_tex, PAGE_TW, PAGE_TH, 0x2A))
        return 0;
    s_ov_entry = xbox_HeapAlloc(8, 8);
    uint32_t d = xbox_HeapAlloc(0x18, 8);
    MEM32(s_ov_entry) = s_ov_tex.hdr;
    MEM32(s_ov_entry + 4) = s_ov_tex.hdr;
    MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = 1; MEMF(d + 12) = 1;
    MEM32(d + 0x10) = OV_TEX;
    MEM16(d + 0x14) = PAGE_W;
    MEM16(d + 0x16) = PAGE_H;
    s_ov_def = d;
    return 1;
}

static void ov_draw(void)
{
    static uint32_t px[PAGE_TW * PAGE_TH];
    static uint8_t m[PAGE_TW * PAGE_TH];
    memset(px, 0, sizeof px);
    memset(m, 0, sizeof m);   /* (page_text clears only each line's box) */
    int game = s_game_font;
    s_game_font = game_font_ready();
    for (int y = 0; y < OV_H; y++) {                   /* the panel, as the Are you sure? box */
        float t = fabsf(y - OV_H / 2.0f) / (OV_H / 2.0f);
        page_fill(px, 0, (float)y, PAGE_W, 1, 0x040404, 0.95f - 0.08f * t * t, 0.95f - 0.08f * t * t);
    }
    for (int x = 0; x < PAGE_W; x++) {
        float t = fabsf(x - PAGE_W / 2.0f) / (PAGE_W / 2.0f), a = 0.95f * (1 - t * t * t * t);
        page_fill(px, (float)x, 2, 1, 1.5f, 0xA08A48, a, a);
        page_fill(px, (float)x, OV_H - 3.5f, 1, 1.5f, 0xA08A48, a, a);
    }
    page_text(px, m, "Controls", 14, 28, 22, 0xC8C4FF, 0);
    s_plates_options = 1;
    draw_controls(px, m, 1, s_ov_row);
    s_plates_options = 0;
    s_game_font = game;
    upload(&s_ov_tex, px);
}

int ngb_controls_hit(float x, float y) { return ctl_hit(&s_geo_ov, (x - OV_X) / OV_S, (y - OV_Y) / OV_S); }

/* Each frame of the Options menu (src/pc_menu.c's description picker): want
 * while the page that opens the panel is the one up. */
void ngb_controls_panel_tick(int want)
{
    if (!want) {
        if (s_ov_open > 0) {                           /* the menu went on without it */
            ngb_bind_capture_cancel();
            ngb_tab_give_pad();
        }
        s_ov_open = 0;
        return;
    }
    if (s_ov_open < 0)                                 /* closed: until the menu leaves the page */
        return;
    if (!s_ov_open) {
        if (!ov_ready())
            return;
        s_ov_open = 1;
        s_ov_focus = 1;
        s_ov_row = 0;
        s_ov_drawn = -1;
        s_ctl_col = 0;
        s_ctl_top = 0;
        ngb_tab_take_pad();
        play_sound(6);
    }
    int key = ngb_pause_tab_key(&s_ov_focus);
    if (ngb_bind_capturing()) {
        key = 0;
        if (!ngb_bind_capture_tick())
            play_sound(6);
    }
    if (key & K_ROW) {
        int r = key & 0xFFFF;
        if (r >= HIT_CTL)
            ctl_mouse(r, &s_ov_row);
        key = 0;
    }
    if (key)
        ctl_keys(key, &s_ov_row, 0);
    if (CTL_IS_BIND(s_ov_row) && s_ctl_col == 2 && ngb_bind_pad_fixed(s_ov_row - CTL_BIND0))
        s_ctl_col = 1;
    ctl_scroll(s_ov_row);
    if (!s_ov_focus) {                                 /* B: closed, and the menu goes back */
        s_ov_open = -1;
        ngb_bind_capture_cancel();
        ngb_tab_give_pad_back();
        play_sound(3);
        return;
    }
    int shown = ((s_ov_row + 1) & 0xFF) << 20 | (s_ctl_col & 3) << 18 | (s_ctl_top & 0x3F) << 12;   /* as the tab's */
    shown ^= (int)(pic_gen() & 0x7FF) << 1 ^ ngb_bind_capturing() ^ ngb_pad_set_pad() << 25;
    /* and the two rows that are settings.ini's, not the bindings' (they flipped with the row still reading as before) */
    shown ^= (int)((unsigned)(ngb_pc_setting(56) != 0) << 29 | (unsigned)(ngb_pc_setting(59) != 0) << 30);
    if (shown != s_ov_drawn) {
        ov_draw();
        s_ov_drawn = shown;
    }
    sprite(OV_SPRITE, OV_X, OV_Y, 0x1F8, 0, OV_S, OV_S, 1.0f, 1.0f);   /* over the menu's plates */
}

int ngb_controls_panel_open(void) { return s_ov_open > 0; }

/* ---------- RECOMP SETTINGS' scroll marks ----------
 *
 * A page with more rows than it shows (src/pc_menu.c, pc_scroll_window): a small triangle over its first row shown
 * while rows are above it, and under its last while rows are below, in the silver of the game's own arrows (the
 * Costume Selection's), over a dark edge as the menu's letters have. One texture, the up one in its top half. */
#define SM_SPRITE (PT_SPRITE + 14)    /* the up one; the down one SM_SPRITE2 */
#define SM_SPRITE2 (PT_SPRITE + 16)
#define SM_TEX    (PT_TEX + 14)       /* the up one's; the down one's SM_TEX2 */
#define SM_TEX2   (PT_TEX + 16)
#define SM_W 28                       /* in the menu's 720x480 */
#define SM_H 13
#define SM_TW 64                      /* their textures */
#define SM_TH 32
static GuestTex s_sm_tex[2];
static volatile uint64_t s_sm_ms;     /* when the marks were last drawn, and where (the menu's units) */
static volatile float s_sm_at[2], s_sm_cx;
static uint32_t s_sm_entry[2], s_sm_def[2];

/* How much of the texel (x, y) of a half (64 x 32, the tip at the top) the triangle covers, grown by g texels */
static float sm_cover(int x, int y, float g)
{
    int in = 0;
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++) {
            float px_ = x + (i + 0.5f) / 4, py_ = y + (j + 0.5f) / 4;
            float t = (py_ - 6) / 20;                 /* 0 the tip, 1 the base */
            float half = 26 * t;                      /* the half width there */
            if (py_ >= 6 - g && py_ <= 26 + g && fabsf(px_ - 32) <= half + g * 1.4f)
                in++;
        }
    return in / 16.0f;
}

static int sm_ready(void)
{
    if (s_sm_def[0])
        return 1;
    for (int k = 0; k < 2; k++)
        if (!s_sm_tex[k].hdr && !make_texture(&s_sm_tex[k], SM_TW, SM_TH, 0x2A))
            return 0;
    static uint32_t px[2][SM_TW * SM_TH];
    for (int y = 0; y < SM_TH; y++)
        for (int x = 0; x < SM_TW; x++) {
            float a = sm_cover(x, y, 0), edge = sm_cover(x, y, 3.0f) * 0.75f;
            uint32_t rgb = mix(0xF2F2F2, 0x9C9C9C, fminf(fmaxf((y - 6) / 20.0f, 0), 1)) & 0xFFFFFF;   /* lighter at the tip */
            float oa = a + edge * (1 - a);
            uint32_t c = (uint32_t)lroundf(oa * 255) << 24 | (mix(0, rgb, oa > 0 ? a / oa : 0) & 0xFFFFFF);
            px[0][y * SM_TW + x] = c;                       /* the up one */
            px[1][(SM_TH - 1 - y) * SM_TW + x] = c;         /* the down one, turned over */
        }
    for (int k = 0; k < 2; k++) {
        upload(&s_sm_tex[k], px[k]);
        s_sm_entry[k] = xbox_HeapAlloc(8, 8);
        MEM32(s_sm_entry[k]) = s_sm_tex[k].hdr;
        MEM32(s_sm_entry[k] + 4) = s_sm_tex[k].hdr;
        uint32_t d = xbox_HeapAlloc(0x18, 8);
        MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = 1; MEMF(d + 12) = 1;
        MEM32(d + 0x10) = k ? SM_TEX2 : SM_TEX;
        MEM16(d + 0x14) = SM_W;
        MEM16(d + 0x16) = SM_H;
        s_sm_def[k] = d;
    }
    return 1;
}

/* ---------- the chosen row's pulsing blue ----------
 *
 * As the game's lists light their chosen item: a blue inside its plate, pulsing. The page is drawn only when it
 * changes, so the blue is a sprite of its own, under the page (its plates' insides let it through), each frame. */
#define GL_SPRITE (PT_SPRITE + 17)
#define GL_TEX    (PT_TEX + 17)
#define GH_SPRITE (PT_SPRITE + 18)    /* + 1 the chosen category's letters (s_head; + 0 unused) */
#define HEAD_GLOW 0xBA                /* the game's haze behind a chosen sub-page's name (its Weapon page's strip) */
#define GH_TEX    (PT_TEX + 18)
#define GL_TW GLM_W
#define GL_TH GLM_H
static GuestTex s_gl_tex;
static uint32_t s_gl_entry, s_gl_def;

static int gl_ready(void)
{
    if (s_gl_def)
        return 1;
    if (!s_gl_tex.hdr && !make_texture(&s_gl_tex, GL_TW, GL_TH, 0x2A))
        return 0;
    static uint32_t px[GL_TW * GL_TH];
    for (int y = 0; y < GL_TH; y++)
        for (int x = 0; x < GL_TW; x++) {
            float v = fabsf((y + 0.5f) / GL_TH - 0.5f) * 2, u = fabsf((x + 0.5f) / GL_TW - 0.5f) * 2;
            float a = 1.0f;                                         /* (solid: the plate's inside is its shape) */
            (void)u;
            uint32_t rgb = mix(0x8C88E8, 0x4A46B4, v);             /* the game's lavender, lighter along its middle */
            px[y * GL_TW + x] = (uint32_t)lroundf(a * 255) << 24 | (rgb & 0xFFFFFF);
        }
    upload(&s_gl_tex, px);
    s_gl_entry = xbox_HeapAlloc(8, 8);
    MEM32(s_gl_entry) = s_gl_tex.hdr;
    MEM32(s_gl_entry + 4) = s_gl_tex.hdr;
    uint32_t d = xbox_HeapAlloc(0x18, 8);
    MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = 1; MEMF(d + 12) = 1;
    MEM32(d + 0x10) = GL_TEX;
    MEM16(d + 0x14) = GL_TW;
    MEM16(d + 0x16) = GL_TH;
    s_gl_def = d;
    return 1;
}

static GuestTex s_gh_tex;
static uint32_t s_gh_entry, s_gh_def;

static int gh_ready(void)
{
    if (s_gh_def)
        return 1;
    if (!s_gh_tex.hdr && !make_texture(&s_gh_tex, GH_TW, GH_TH, 0x2A))
        return 0;
    s_gh_entry = xbox_HeapAlloc(8, 8);
    MEM32(s_gh_entry) = s_gh_tex.hdr;
    MEM32(s_gh_entry + 4) = s_gh_tex.hdr;
    s_gh_def = xbox_HeapAlloc(2 * 0x18, 8);         /* two: the haze, the letters */
    return 1;
}

/* The glowing name drawn (s_gh_px, s_head_w x s_head_h of each half): to its texture, its two sprites' shape */
static void gh_upload(void)
{
    upload(&s_gh_tex, s_gh_px);
    for (int i = 0; i < 2; i++) {
        uint32_t d = s_gh_def + i * 0x18;
        MEMF(d) = 0;
        MEMF(d + 4) = i * 0.5f;
        MEMF(d + 8) = (float)s_head_w / GH_TW;
        MEMF(d + 12) = i * 0.5f + (float)s_head_h / GH_TH;
        MEM32(d + 0x10) = GH_TEX;
        MEM16(d + 0x14) = GH_TW;                       /* the texture's size: a slice of it is drawn */
        MEM16(d + 0x16) = GH_TH;
    }
}

/* Each frame the page is up: the blue under the chosen row's inside (page units, s_glow), and under the chosen
 * category's name (s_head), pulsing together */
static void sel_glow(int focused)
{
    /* The game's menus' pulse counts by 0x8DAF20, which its own pages move a frame at a time; on ours (theirs not
     * run) it stands still: moved on here, one a frame, so ours pulse, and theirs go on in step after. */
    static uint32_t count_was;
    if (MEM32(0x8DAF20) == count_was)
        MEM32(0x8DAF20) = count_was + 1;
    count_was = MEM32(0x8DAF20);
    if (!focused)
        return;
    /* (the game's, measured on its lists: every 2 s from about a third up to full and back, in straight lines:
     *  as long dark as bright; in step with its own, which all go by one count, as at 0x1EE4CE: the frame count
     *  0x8DAF20 against a half-period 0xDB9ADA, |count mod 2n - n| / n, full when the count is a whole period) */
    /* (darker, not fainter: the chosen plate's inside is left see-through for it, and the page's red came through
     *  as it faded; the game's goes to black) */
    const int n = MEM8(0xDB9ADA);
    float tri;
    if (n > 0) {
        int m = (int32_t)MEM32(0x8DAF20) % (2 * n);
        m += m < 0 ? 2 * n : 0;
        tri = fabsf((float)(m - n)) / n;
    } else {
        tri = (float)fabs(fmod(SDL_GetTicks64() / 1000.0, 2.0) - 1.0);   /* (SDL's clock: clock_gettime is not Windows') */
    }
    const float a = 0.3f + 0.7f * tri;
    if (s_head_on && s_gh_def && !s_dlg_open) {       /* the name: the game's haze pulsing, its letters over it as they are */
        const float cx = PG_X + (s_head_cx - s_an_sdx) * PG_S;
        /* Fade out under the left blade ornament (x = 16..72) while the strip slides in. */
        float clip_a = 1.0f;
        if (s_an_sdx > 0) {
            clip_a = (cx - (STRIP_X0M + 24.0f)) / 48.0f;
            if (clip_a < 0.0f) clip_a = 0.0f;
            if (clip_a > 1.0f) clip_a = 1.0f;
        }
        const float ha = s_an_sa * clip_a;
        const uint32_t d = sprite_def(HEAD_GLOW);
        if (d && ha > 0.0f) {
            /* (as the game's pages draw it: 46 of the menu's units tall from 6 above the strip's top, its middle on
             *  the word's, as wide as 1.51 the word and 11 -- measured behind Melee Weapons 179.2, Archives 107.2,
             *  Chapter Intro 164.8, Kunai Scrolls 161.6; tinted 0x8181FF; its alpha 0.2 to 1 and back, linear, with
             *  the rows' blue) */
            const float w = MEM16(d + 0x14) * (MEMF(d + 8) - MEMF(d)), h = MEM16(d + 0x16) * (MEMF(d + 12) - MEMF(d + 4));
            if (w > 0 && h > 0) {
                const float gw = 1.51f * s_head_tw * PG_S + 11.3f;
                sprite_rgba(HEAD_GLOW, (int)lroundf(cx - gw / 2), STRIP_YM - 6, 0x1CE, 0, gw / w, 46.0f / h, 1.0f,
                            (0.2f + 0.8f * (a - 0.3f) / 0.7f) * ha, 0xFF8181FFu);
            }
        }
        if (ha > 0.0f) {
            const float sc = PG_S * PAGE_W / PAGE_TW;
            const int x = (int)lroundf(PG_X + (s_head[0] - s_an_sdx) * PG_S), y = (int)lroundf(PG_Y + s_head[1] * PG_S);
            sprite(GH_SPRITE + 1, x, y, 0x1CF, 0, sc, sc, 1.0f, ha);   /* (with the strip, while it slides in) */
        }
    }
    if (!s_glow_on || !gl_ready())
        return;
    if (s_glow_dirty) {                                /* the blue in the chosen plate's shape (s_glow_mask) */
        static uint32_t gp[GL_TW * GL_TH];
        for (int y = 0; y < GL_TH; y++) {
            float v = fabsf((y + 0.5f) / GL_TH - 0.5f) * 2;
            /* (the game's, as its lists show it: at its brightest about 127, 126, 238 over the plate, near its menus'
             *  tint 0x8181FF, measured beside ours on its Weapon page) */
            uint32_t rgb = mix(0x8C8BFF, 0x6C6BD6, v) & 0xFFFFFF;
            for (int x = 0; x < GL_TW; x++)
                gp[y * GL_TW + x] = (uint32_t)s_glow_mask[y * GL_TW + x] << 24 | rgb;
        }
        upload(&s_gl_tex, gp);
        s_glow_dirty = 0;
    }
    /* while the rows slide in (page_anim), with its row: as far left as the row is, and cut at the page's left
     * edge as the row is (the left of its texture left out) */
    float gx0 = s_glow[0], cut = 0;
    const int i = (int)floorf(((s_glow[1] + s_glow[3]) / 2 - MY(L_Y0)) / MU(L_PITCH));
    if (s_an_rows && i >= 0 && i < s_an_rows && s_an_dx[i] > 0) {
        gx0 -= s_an_dx[i];
        if (gx0 < 0) {
            cut = -gx0 / (s_glow[2] - s_glow[0]);
            if (cut >= 1)
                return;
            gx0 = 0;
        }
    }
    MEMF(s_gl_def) = cut;
    float x = PG_X + gx0 * PG_S, y = PG_Y + s_glow[1] * PG_S;
    float w = (s_glow[2] - s_glow[0]) * PG_S, h = (s_glow[3] - s_glow[1]) * PG_S;
    sprite(GL_SPRITE, (int)lroundf(x), (int)lroundf(y), 0x1CA, 0, w / GL_TW, h / GL_TH, a, 1.0f);
}

/* From the page's drawing: the marks for rows above and below what is shown, centred on the rows' plates (the
 * game's sprite 0x246, from x), over the first plate's top and under the last's (its top last_y) */
void ngb_scroll_marks(int above, int below, int x, int first_y, int last_y)
{
    if ((!above && !below) || !sm_ready())
        return;
    uint32_t def = sprite_def(0x246);
    const float k = MEMF(0x415424);                    /* (the plates' scale, as the page draws them) */
    int w = (int)lroundf((def ? MEM16(def + 0x14) : 220) * k), h = 36;   /* (the plate: its texture's rows 0-35) */
    int cx = x + w / 2 - SM_W / 2;
    if (above)
        sprite(SM_SPRITE, cx, first_y - SM_H - 2, 0x1C2, 0, 1.0f, 1.0f, 1.0f, 1.0f);
    if (below)
        sprite(SM_SPRITE2, cx, last_y + h + 2, 0x1C2, 0, 1.0f, 1.0f, 1.0f, 1.0f);
    s_sm_ms = SDL_GetTicks64();
    s_sm_at[0] = above ? (float)(first_y - SM_H / 2 - 2) : -1000;
    s_sm_at[1] = below ? (float)(last_y + h + 2 + SM_H / 2) : -1000;
    s_sm_cx = (float)(cx + SM_W / 2);
}

/* For the mouse (the main thread): -1 on the up mark, 1 on the down one, while they are drawn; else 0 */
int ngb_scroll_mark_hit(float x, float y)
{
    uint64_t now = SDL_GetTicks64();   /* (the same clock as s_sm_ms) */
    if (now - s_sm_ms > 150 || fabsf(x - s_sm_cx) > SM_W)
        return 0;
    for (int k = 0; k < 2; k++)
        if (fabsf(y - s_sm_at[k]) < SM_H)
            return k ? 1 : -1;
    return 0;
}

/* Debugging (NGB_SPRITE_RANGE_DUMP=lo-hi, hex ids): each sprite of the range's definition, and each
 * texture they use whole, as PPM in the working directory -- once. */
void ngb_sprite_range_dump(void)
{
    const char *e = getenv("NGB_SPRITE_RANGE_DUMP");
    static int done;
    unsigned lo, hi;
    if (!e || done || sscanf(e, "%x-%x", &lo, &hi) != 2)
        return;
    done = 1;
    uint32_t seen[64];
    int ns = 0;
    for (unsigned id = lo; id <= hi; id++) {
        uint32_t d = sprite_def(id);
        if (!d) {
            fprintf(stderr, "[SPRITES] %04X none\n", id);
            continue;
        }
        uint32_t ti = MEM32(d + 0x10);
        fprintf(stderr, "[SPRITES] %04X tex %X uv %.3f %.3f %.3f %.3f size %u %u\n", id, ti, MEMF(d), MEMF(d + 4),
                MEMF(d + 8), MEMF(d + 12), MEM16(d + 0x14), MEM16(d + 0x16));
        int k = 0;
        while (k < ns && seen[k] != ti) k++;
        if (k < ns || ns == 64)
            continue;
        seen[ns++] = ti;
        int w, h;
        uint32_t *px = read_texture(MEM32(0x8DBB28 + ti * 8), MEM32(0x8DBB2C + ti * 8), &w, &h);
        char path[64];
        snprintf(path, sizeof path, "tex_%03X.ppm", ti);
        FILE *f = px ? fopen(path, "wb") : NULL;
        if (f) {
            fprintf(f, "P6\n%d %d\n255\n", w, h);
            for (int i = 0; i < w * h; i++) {
                float a = (px[i] >> 24) / 255.0f;
                for (int c = 2; c >= 0; c--)
                    fputc((int)lroundf((px[i] >> (8 * c) & 255) * a + 40 * (1 - a)), f);
            }
            fclose(f);
        }
        free(px);
    }
}

/* ---------- the extra costumes' pictures ---------- */

/* The Costume Selection's pictures (src/costume_menu.c) for the two costumes the game never offers (1, Shinobi
 * Shozoku, and 2, the Ninja of the Future), which it has none of: its own default costume's picture (sprite 0x750)
 * as a dark silhouette, the costume's name across it in the game's letters. A picture of the player's own, in the
 * texture packs' folder (NV2A_TEX_REPLACE, <data>/textures: costume_shinobi / costume_future, .png or .dds), is
 * shown instead, without the name; it is drawn at the game's pictures' size (256 x 512: that shape, or twice it). */
#define CP_SPRITE (PT_SPRITE + 12)    /* + 0..1: costumes 1-2 */
#define CP_TEX    (PT_TEX + 12)
static GuestTex s_cp_tex[2];
static uint32_t s_cp_entry[2], s_cp_def[2];
static int s_cp_failed;
static const char *const s_cp_name[2] = { "SHINOBI", "FUTURE" };
static const char *const s_cp_file[2] = { "costume_shinobi", "costume_future" };

unsigned char *stbi_load_from_memory(const unsigned char *buf, int len, int *x, int *y, int *comp, int req);
void stbi_image_free(void *p);

static uint8_t *cp_file_bytes(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    uint8_t *b = NULL;
    long len = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    if (len > 0 && len < (64 << 20) && fseek(f, 0, SEEK_SET) == 0 && (b = malloc((size_t)len)) &&
        fread(b, 1, (size_t)len, f) != (size_t)len) {
        free(b);
        b = NULL;
    }
    fclose(f);
    *n = b ? (size_t)len : 0;
    return b;
}

static uint32_t rgb565(unsigned c)
{
    unsigned r = c >> 11 & 31, g = c >> 5 & 63, b = c & 31;
    return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
}

/* A .dds's top level as ARGB: DXT1/3/5, plain 32-bit (BGRA or RGBA by its masks), or 8-bit with a palette (as the
 * game's own pictures are). NULL: not one of those. */
static uint32_t *cp_dds(const uint8_t *f, size_t n, int *w, int *h)
{
    #define U32(at) ((uint32_t)f[at] | (uint32_t)f[(at) + 1] << 8 | (uint32_t)f[(at) + 2] << 16 | (uint32_t)f[(at) + 3] << 24)
    if (n < 128 || memcmp(f, "DDS ", 4) || U32(4) != 124)
        return NULL;
    *h = (int)U32(12);
    *w = (int)U32(16);
    uint32_t pf = U32(80), cc = U32(84);
    int kind = (pf & 4) && cc == 0x31545844 ? 1 : (pf & 4) && cc == 0x33545844 ? 3 : (pf & 4) && cc == 0x35545844 ? 5
             : (pf & 0x40) && U32(88) == 32 ? 32 : (pf & 0x20) && U32(88) == 8 ? 8 : 0;
    if (!kind || *w <= 0 || *h <= 0 || *w > 8192 || *h > 8192)
        return NULL;
    size_t bw = (size_t)(*w + 3) / 4, bh = (size_t)(*h + 3) / 4, bs = kind == 1 ? 8 : 16;
    if (n - 128 < (kind == 32 ? (size_t)*w * *h * 4 : kind == 8 ? 1024 + (size_t)*w * *h : bw * bh * bs))
        return NULL;
    uint32_t *px = calloc((size_t)*w * *h, sizeof *px);
    const uint8_t *d = f + 128;
    if (!px)
        return NULL;
    if (kind == 8) {                                   /* 256 entries of R, G, B, A, then an index a pixel */
        for (int i = 0; i < *w * *h; i++) {
            const uint8_t *e = d + 4 * d[1024 + i];
            px[i] = (uint32_t)e[3] << 24 | (uint32_t)e[0] << 16 | (uint32_t)e[1] << 8 | e[2];
        }
        return px;
    }
    if (kind == 32) {
        int rgba = U32(92) == 0x000000FF, alpha = pf & 1;
        for (int i = 0; i < *w * *h; i++, d += 4) {
            uint32_t a = alpha ? d[3] : 255, r = rgba ? d[0] : d[2], b = rgba ? d[2] : d[0];
            px[i] = a << 24 | r << 16 | (uint32_t)d[1] << 8 | b;
        }
        return px;
    }
    for (size_t by = 0; by < bh; by++)
        for (size_t bx = 0; bx < bw; bx++, d += bs) {
            const uint8_t *c = kind == 1 ? d : d + 8;
            unsigned c0 = c[0] | c[1] << 8, c1 = c[2] | c[3] << 8;
            uint32_t pal[4] = { rgb565(c0), rgb565(c1) }, al[16];
            int four = kind != 1 || c0 > c1;
            for (int k = 0; k < 3; k++) {
                unsigned a = pal[0] >> (8 * k) & 255, b = pal[1] >> (8 * k) & 255;
                pal[2] |= (four ? (2 * a + b) / 3 : (a + b) / 2) << (8 * k);
                pal[3] |= (four ? (a + 2 * b) / 3 : 0) << (8 * k);
            }
            for (int i = 0; i < 16; i++) {
                unsigned idx = c[4 + i / 4] >> (2 * (i % 4)) & 3;
                al[i] = kind == 1 ? (!four && idx == 3 ? 0 : 255)
                      : kind == 3 ? (d[i / 2] >> (4 * (i & 1)) & 15) * 17 : 255;
                al[i] = al[i] << 24 | pal[idx];
            }
            if (kind == 5) {
                unsigned a[8] = { d[0], d[1] };
                for (int k = 2; k < 8; k++)
                    a[k] = a[0] > a[1] ? ((8 - k) * a[0] + (k - 1) * a[1]) / 7
                         : k < 6 ? ((6 - k) * a[0] + (k - 1) * a[1]) / 5 : k == 6 ? 0 : 255;
                uint64_t bits = 0;
                for (int k = 0; k < 6; k++)
                    bits |= (uint64_t)d[2 + k] << (8 * k);
                for (int i = 0; i < 16; i++)
                    al[i] = (al[i] & 0xFFFFFF) | a[bits >> (3 * i) & 7] << 24;
            }
            for (int i = 0; i < 16; i++) {
                size_t x = bx * 4 + i % 4, y = by * 4 + i / 4;
                if ((int)x < *w && (int)y < *h)
                    px[y * *w + x] = al[i];
            }
        }
    return px;
    #undef U32
}

/* The player's picture for costume slot i, ARGB at its own size (halved until it fits 512 x 1024, twice the game's own); NULL none. */
static uint32_t *cp_custom(int i, int *w, int *h)
{
    const char *dir = getenv("NV2A_TEX_REPLACE");
    char path[4200];
    size_t n;
    uint8_t *b;
    uint32_t *px = NULL;
    if (!dir || !*dir)
        return NULL;
    snprintf(path, sizeof path, "%s/%s.dds", dir, s_cp_file[i]);
    if ((b = cp_file_bytes(path, &n))) {
        px = cp_dds(b, n, w, h);
        if (!px)
            fprintf(stderr, "[COSTUME] %s: not DXT1/3/5, 32-bit nor 8-bit with a palette\n", path);
        free(b);
    }
    snprintf(path, sizeof path, "%s/%s.png", dir, s_cp_file[i]);
    if (!px && (b = cp_file_bytes(path, &n))) {
        int c;
        uint8_t *rgba = stbi_load_from_memory(b, (int)n, w, h, &c, 4);
        if (rgba && *w > 0 && *h > 0) {
            px = malloc((size_t)*w * *h * sizeof *px);
            for (int k = 0; px && k < *w * *h; k++)
                px[k] = (uint32_t)rgba[4 * k + 3] << 24 | (uint32_t)rgba[4 * k] << 16 |
                        (uint32_t)rgba[4 * k + 1] << 8 | rgba[4 * k + 2];
        } else
            fprintf(stderr, "[COSTUME] %s: not a picture\n", path);
        if (rgba)
            stbi_image_free(rgba);
        free(b);
    }
    while (px && (*w > 512 || *h > 1024)) {           /* (a box filter, by halves; 512 x 1024 is twice the game's) */
        int nw = (*w + 1) / 2, nh = (*h + 1) / 2;
        uint32_t *half = malloc((size_t)nw * nh * sizeof *half);
        if (!half) {
            free(px);
            return NULL;
        }
        for (int y = 0; y < nh; y++)
            for (int x = 0; x < nw; x++) {
                unsigned sum[4] = { 0 };
                for (int k = 0; k < 4; k++) {
                    int sx = 2 * x + (k & 1), sy = 2 * y + (k >> 1);
                    uint32_t c = px[(sy < *h ? sy : *h - 1) * *w + (sx < *w ? sx : *w - 1)];
                    for (int ch = 0; ch < 4; ch++)
                        sum[ch] += c >> (8 * ch) & 255;
                }
                half[y * nw + x] = (sum[3] / 4) << 24 | (sum[2] / 4) << 16 | (sum[1] / 4) << 8 | sum[0] / 4;
            }
        free(px);
        px = half;
        *w = nw;
        *h = nh;
    }
    return px;
}

uint32_t ngb_extra_costume_picture(int n)
{
    int i = n - 1;
    if (i < 0 || i > 1 || s_cp_failed)
        return 0;
    if (s_cp_def[i])
        return CP_SPRITE + i;
    uint32_t def = sprite_def(0x750);
    if (!def || (!s_font_body.data && !stbtt_InitFont(&s_font_body, ngb_font_body, 0)))
        return 0;                                      /* not loaded yet: later */
    int cw, ch, tw = 1, th = 1;
    uint32_t *px = NULL, *own = cp_custom(i, &cw, &ch);
    if (own) {
        while (tw < cw) tw <<= 1;
        while (th < ch) th <<= 1;
        px = calloc((size_t)tw * th, sizeof *px);
        for (int y = 0; px && y < ch; y++)
            memcpy(px + (size_t)y * tw, own + (size_t)y * cw, (size_t)cw * sizeof *px);
        free(own);
        if (!px)
            return 0;                                  /* (tried again the next time the menu opens) */
    } else {
        uint32_t ti = MEM32(def + 0x10), hdr = MEM32(0x8DBB28 + ti * 8), pal = MEM32(0x8DBB2C + ti * 8);
        int w, h;
        uint32_t *src = hdr ? read_texture(hdr, pal, &w, &h) : NULL;
        if (!src) {
            s_cp_failed = 1;
            return 0;
        }
        int x0 = (int)lroundf(MEMF(def) * w), y0 = (int)lroundf(MEMF(def + 4) * h);
        cw = (int)lroundf((MEMF(def + 8) - MEMF(def)) * w);
        ch = (int)lroundf((MEMF(def + 12) - MEMF(def + 4)) * h);
        while (tw < cw) tw <<= 1;
        while (th < ch) th <<= 1;
        if (cw <= 8 || ch <= 8 || tw > 1024 || th > 1024 || x0 < 0 || y0 < 0 || x0 + cw > w || y0 + ch > h) {
            free(src);
            s_cp_failed = 1;
            return 0;
        }
        px = calloc((size_t)tw * th, sizeof *px);
        uint8_t *m = calloc((size_t)tw * th, 1);
        if (!px || !m) {
            free(src);
            free(px);
            free(m);
            return 0;
        }
        for (int y = 0; y < ch; y++)                   /* the shape, dark, a little of its detail left */
            for (int x = 0; x < cw; x++) {
                uint32_t c = src[(y0 + y) * w + x0 + x];
                float l = luma(c) / 255.0f;
                px[y * tw + x] = (c & 0xFF000000u) | (mix(0x1C1C2A, 0x7A7896, l) & 0xFFFFFF);
            }
        free(src);
        int game = s_game_font;
        s_game_font = game_font_ready();
        const char *name = s_cp_name[i];
        float size = ch * 0.085f, tx = text_width(&s_font_body, name, size, 1.0f);
        draw_text(m, tw, th, &s_font_body, name, size, 1.0f, (cw - tx) / 2, ch * 0.56f);
        s_game_font = game;
        for (int y = 2; y < th; y++)                   /* the dark edge under, then the letters */
            for (int x = 2; x < tw; x++) {
                float a = m[(y - 2) * tw + x - 2] / 255.0f;
                if (a > 0)
                    px[y * tw + x] = 0xFF000000u | (mix(px[y * tw + x], 0x000000, a * 0.8f) & 0xFFFFFF);
            }
        for (int i2 = 0; i2 < tw * th; i2++)
            if (m[i2])
                px[i2] = 0xFF000000u | (mix(px[i2], 0xF0F0F0, m[i2] / 255.0f) & 0xFFFFFF);
        free(m);
    }
    int ok = make_texture(&s_cp_tex[i], tw, th, 0x2A);
    if (ok)
        upload(&s_cp_tex[i], px);
    free(px);
    if (!ok) {
        s_cp_failed = 1;
        return 0;
    }
    s_cp_entry[i] = xbox_HeapAlloc(8, 8);
    MEM32(s_cp_entry[i]) = s_cp_tex[i].hdr;
    MEM32(s_cp_entry[i] + 4) = s_cp_tex[i].hdr;
    uint32_t d = xbox_HeapAlloc(0x18, 8);
    MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = (float)cw / tw; MEMF(d + 12) = (float)ch / th;
    MEM32(d + 0x10) = CP_TEX + (uint32_t)i;
    MEM16(d + 0x14) = MEM16(def + 0x14);               /* drawn at the game's pictures' size */
    MEM16(d + 0x16) = MEM16(def + 0x16);
    s_cp_def[i] = d;
    return CP_SPRITE + i;
}

/* For the mouse: Yes (0) or No (1) at (x, y), or -1. */
int ngb_confirm_hit(float x, float y)
{
    x -= 360 - DLG_W / 2;
    y -= 240 - DLG_H / 2;
    if (y < 62 || y >= 98)
        return -1;
    if (x >= DLG_W * 0.34f - 56 && x < DLG_W * 0.34f + 56)
        return 0;
    if (x >= DLG_W * 0.66f - 56 && x < DLG_W * 0.66f + 56)
        return 1;
    return -1;
}

/* The main menu's EXIT GAME (src/main_menu.c): the box, each frame
 * of the main menu's drawer; Yes closes the game. */
static int s_mm_exit;
void ngb_main_menu_exit(void)
{
    if (!s_mm_exit && ngb_confirm_open("Exit Game?", 0))
        s_mm_exit = 1;
}

int ngb_main_menu_exit_tick(void)
{
    if (!s_mm_exit)
        return 0;
    int r = ngb_confirm_tick();
    if (r < 0)
        return 1;                                       /* the box has the pad */
    s_mm_exit = 0;
    if (r == 1)
        ngb_quit_to_desktop();
    else
        ngb_tab_give_pad();
    return 0;
}

/* RECOMP SETTINGS' Cheats (src/pc_menu.c): "Do you want to use cheats?" over the game's menu as the page opens,
 * No chosen, the pad taken while it is open; each frame -1 while it is, then 1 Yes (settings.ini cheats_unlocked:
 * the pause menu's Cheats too) or 0 No (locked, asked again next time). */
static const char s_cheat_q[] = "Do you want to use cheats?";
static int s_mm_cheat;
int ngb_cheats_ask_open(void)
{
    if (!s_mm_cheat && ngb_confirm_open(s_cheat_q, 0)) {
        s_mm_cheat = 1;
        s_dlg_z = 0x1FA;                              /* over the page's rows and plates */
    }
    return s_mm_cheat;
}

int ngb_cheats_ask_tick(void)
{
    if (!s_mm_cheat)
        return 0;
    int r = ngb_confirm_tick();
    if (r < 0)
        return -1;
    s_mm_cheat = 0;
    ngb_tab_give_pad();
    if (r == 1)
        ngb_pc_set_setting(46, 1);
    return r;
}

/* ---------- the Talisman of Rebirth, equipped from the item page ----------
 *
 * The item page lists the Talisman of Rebirth but gives it no Select (src/talisman.c gives it one): A or X on
 * it equips or unequips it -- the Talisman of Rebirth setting (43, settings.ini talisman_of_rebirth; src/cheats.c
 * sub_002FD3E0 reads it as Ryu falls) -- and "Equipped" or "Not Equipped" is shown over the page, by its count.
 * Each frame the page's hint is drawn with the talisman chosen. */
#define TL_SPRITE (PT_SPRITE + 15)
#define TL_TEX    (PT_TEX + 15)
#define TL_W 150                      /* in the menu's 720x480 */
#define TL_H 24
#define TL_TW 512                     /* its texture */
#define TL_TH 128
static GuestTex s_tl_tex;
static uint32_t s_tl_def, s_tl_entry;

static int tl_ready(void)
{
    if (s_tl_def)
        return 1;
    if (!s_font_body.data && !stbtt_InitFont(&s_font_body, ngb_font_body, 0))
        return 0;
    if (!make_texture(&s_tl_tex, TL_TW, TL_TH, 0x2A))
        return 0;
    s_tl_entry = xbox_HeapAlloc(8, 8);
    MEM32(s_tl_entry) = s_tl_tex.hdr;
    MEM32(s_tl_entry + 4) = s_tl_tex.hdr;
    uint32_t d = xbox_HeapAlloc(0x18, 8);
    MEMF(d) = 0; MEMF(d + 4) = 0; MEMF(d + 8) = 1; MEMF(d + 12) = 1;
    MEM32(d + 0x10) = TL_TEX;
    MEM16(d + 0x14) = TL_W;
    MEM16(d + 0x16) = TL_H;
    s_tl_def = d;
    return 1;
}

/* The word in the game's menu font, right-aligned in the texture, in rgb over a dark edge. */
static void tl_draw(int on)
{
    static uint32_t px[TL_TW * TL_TH];
    static uint8_t m[TL_TW * TL_TH];
    const float k = (float)TL_TW / TL_W;
    const char *t = on ? "Equipped" : "Not Equipped";
    uint32_t rgb = on ? 0xF0F0F0 : 0x9A9A9A;
    memset(px, 0, sizeof px);
    memset(m, 0, sizeof m);
    int game = s_game_font;
    s_game_font = game_font_ready();
    float w = text_width(&s_font_body, t, 19 * k, 1.0f);
    draw_text(m, TL_TW, TL_TH, &s_font_body, t, 19 * k, 1.0f, TL_TW - 4 - w, 18 * k);
    s_game_font = game;
    for (int Y = 3; Y < TL_TH; Y++)                    /* the dark edge under, then the letters */
        for (int X = 3; X < TL_TW; X++)
            if (m[(Y - 3) * TL_TW + X - 3])
                px[Y * TL_TW + X] = (uint32_t)(m[(Y - 3) * TL_TW + X - 3] * 0.8f) << 24;
    for (int i = 0; i < TL_TW * TL_TH; i++)
        if (m[i]) {
            uint32_t c = px[i];
            float a = m[i] / 255.0f, ca = (c >> 24) / 255.0f, oa = a + ca * (1 - a);
            px[i] = (uint32_t)lroundf(oa * 255) << 24 | (mix(c, rgb, oa > 0 ? a / oa : 1) & 0xFFFFFF);
        }
    upload(&s_tl_tex, px);
}

void ngb_talisman_item_page(void)
{
    static int pad_was = -1, drawn = -1;
    static uint64_t last_ms;
    int pad = (MEM32(MEM8(0xDB932E) * 0x78 + 0xD219A8) & 0x500) != 0;   /* A or X (0x10, Start, closes the menu) */
    uint64_t now = SDL_GetTicks64();
    if (now - last_ms > 100)
        pad_was = 1;                                   /* (just come onto it: a press held from before is not one) */
    last_ms = now;
    if (pad && pad_was == 0) {
        ngb_pc_set_setting(43, !ngb_pc_setting(43));
        play_sound(ngb_pc_setting(43) ? 6 : 3);
    }
    pad_was = pad;
    if (!tl_ready())
        return;
    int on = ngb_pc_setting(43) != 0;
    if (drawn != on) {
        tl_draw(on);
        drawn = on;
    }
    sprite(TL_SPRITE, 650 - TL_W, 292, 0x1F8, 0, 1.0f, 1.0f, 1.0f, 1.0f);   /* over the count's box, by its right */
}

/* ---------- Exit's page ---------- */

/* Return to Game (the game's own Exit: the menu closed, as Start does),
 * Return to Main Menu (the game has no way back from play but the console's
 * reset: the program starts again, at the main menu -- src/ingame_menu.c)
 * and Exit Game; the last two after a second A. */
void ngb_pause_resume(void);          /* src/ingame_menu.c */
void ngb_restart_to_menu(void);
void ngb_quit_to_desktop(void);

#define EXIT_ROWS 3
#define EXIT_X1M 352                  /* its rows' right (the menu's units): the longest name's end, and a little room,
                                       * as the game's (its plates one width, its long names squeezed into them) */
static const char *const s_exit_label[EXIT_ROWS] = { "Return to Game", "Return to Main Menu", "Exit Game" };
static const char *const s_exit_help[EXIT_ROWS] = {
    "Closes this menu.",
    "Back to the main menu. Unsaved progress is lost.",
    "Closes the game. Unsaved progress is lost.",
};
static const char *const s_exit_q[EXIT_ROWS] = { "", "Return to the Main Menu?", "Exit Game?" };
static int s_exit_row, s_exit_armed = -1;   /* (no longer armed: the box asks) */

static void draw_exit_page(int focused, int row, int armed)
{
    static uint32_t px[PAGE_TW * PAGE_TH];
    static uint8_t m[PAGE_TW * PAGE_TH];
    memset(px, 0, sizeof px);
    memset(m, 0, sizeof m);   /* (page_text clears only each line's box) */
    const int plates = piece_ok(0);                    /* (as the Settings page's rows: the game's list) */
    const int chosen = focused && row >= 0 && row < EXIT_ROWS ? row : -1;
    s_glow_on = 0;
    s_head_on = 0;
    if (plates)                                        /* the plates first, the chosen one last (as Controls') */
        for (int pass = 0; pass < 2; pass++)
            for (int i = 0; i < EXIT_ROWS; i++) {
                int sel = focused && i == row;
                if (sel == pass)
                    page_plate(px, sel ? SEL_X0(MX(L_X0)) : MX(L_X0),
                               sel ? SEL_X1(MX(L_X0), MX(EXIT_X1M)) : MX(EXIT_X1M),
                               MY(L_Y0) + i * MU(L_PITCH) + row_dy(i, chosen), sel ? 1.25f : 1.0f);
            }
    for (int i = 0; i < EXIT_ROWS; i++) {
        float y = MY(L_Y0) + i * MU(L_PITCH), base = y + (plates ? MU(L_BASE) + row_dy(i, chosen) : MU(L_PITCH) * 0.66f);
        int sel = focused && i == row;
        if (!plates && sel)
            page_fill(px, MX(L_X0), y + 2, MX(EXIT_X1M) - MX(L_X0), MU(L_PITCH) - 4, 0x6E64DC, 0.85f, 0.05f);
        page_text_sh(px, m, s_exit_label[i], MX(L_TEXT_X) + (sel ? SEL_DX : 0), base + (sel ? SEL_DROP(L_TEXT) : 0),
                     sel ? L_TEXT * SEL_TEXT : L_TEXT, sel ? 0xFFFFFF : focused ? 0xE6E6EB : 0xA0A0A8, 0, 0);
    }
    if (focused && row >= 0 && row < EXIT_ROWS && !armed)   /* (not under the box: it showed through it) */
        page_desc(px, m, s_exit_help[row]);
    s_anim_src.px = px;
    s_anim_src.rows = EXIT_ROWS;
    s_anim_src.chosen = chosen;
    s_anim_src.strip = 0;
    s_anim_src.x1 = MX(DESC_X - 2);
    page_upload(px);
}

static void pt_exit_draw(void)
{
    if (ngb_confirm_is_open()) {                       /* Are you sure? (over the page, without its help line) */
        if (s_drawn.page != 1 || s_drawn.row != -2) {
            draw_exit_page(1, s_exit_row, 1);
            s_drawn.page = 1;
            s_drawn.row = -2;
        }
        page_anim(1, 0);                              /* (kept going: else, the box gone, it started again) */
        sel_glow(s_focus);
        page_sprite();
        int r = ngb_confirm_tick();
        if (r == 1) {
            if (s_exit_row == 1)
                ngb_restart_to_menu();
            else
                ngb_quit_to_desktop();
        } else if (r == 0 && s_dlg_back) {
            ngb_tab_take_pad();                        /* B: the page again, still with the pad */
        } else if (r == 0 && !s_dlg_focus) {
            s_focus = 0;                               /* L/R: to the next tab */
        }
        return;
    }
    int was = s_focus;
    int key = ngb_pause_page_key(&s_focus, 2);
    int lr = ngb_pause_tab_lr();
    if (key == K_CLEAR)
        key = K_OK;                                   /* X chooses, as in the game's menus (#111) */
    const int from_row = (key & K_ROW) != 0;
    if (from_row) {                                   /* the mouse on a row */
        int r = key & 0xFFFF;
        if (r < EXIT_ROWS && r != s_exit_row) {
            s_exit_row = r;
            s_exit_armed = -1;
            play_sound(1);
        }
        key = 0;
    }
    if (s_focus && !was && !from_row) {
        s_exit_row = 0;                               /* in: on Return to Game */
        s_exit_armed = -1;
    }
    if (!s_focus)
        s_exit_armed = -1;
    switch (key) {
    case K_UP:                                        /* up past the first: to the tabs, as the game's pages (no wrap) */
        if (s_exit_row == 0) {
            if (!ngb_pause_tab_repeat()) {
                s_focus = 0;
                ngb_tab_give_pad();
            }
            break;
        }
        s_exit_row--;
        s_exit_armed = -1;
        play_sound(1);
        break;
    case K_DOWN:
        if (s_exit_row < EXIT_ROWS - 1) {
            s_exit_row++;
            s_exit_armed = -1;
            play_sound(1);
        }
        break;
    case K_LEFT:                                      /* to the tab beside, as from the game's own pages */
    case K_RIGHT:
        s_focus = 0;
        s_exit_armed = -1;
        ngb_tab_pass_press(key == K_LEFT ? -1 : 1);
        lr = ngb_pause_tab_lr();
        break;
    case K_OK:
        play_sound(6);
        if (s_exit_row == 0) {
            s_focus = 0;
            ngb_pause_resume();
        } else {
            ngb_confirm_open(s_exit_q[s_exit_row], 1);
        }
        break;
    }
    if (s_focus != was && !lr && !(key == K_OK && s_exit_row == 0))
        play_sound(s_focus ? 6 : 3);
    int shown = (s_exit_row * 4 + s_exit_armed + 1) | plate_kind() << 8;   /* (and the plates readable since) */
    if (s_drawn.page != 1 || s_focus != s_drawn.focused || shown != s_drawn.row) {
        draw_exit_page(s_focus, s_exit_row, 0);
        s_drawn.page = 1;
        s_drawn.focused = s_focus;
        s_drawn.row = shown;
    }
    page_anim(1, 0);
    sel_glow(s_focus);
    page_sprite();
}

/* What the mouse points at: 0 the Settings page, 1 Exit's, 2 the box. */
int ngb_pause_tab_page(void) { return s_dlg_open ? 2 : s_ov_open > 0 ? 3 : s_drawn.page == 1 ? 1 : 0; }

/* For the mouse: Exit's page's row at (x, y), or -1. */
int ngb_pause_exit_hit(float x, float y)
{
    x = (x - PG_X) / PG_S;
    y = (y - PG_Y) / PG_S;
    if (y < MY(L_Y0) || y >= MY(L_Y0) + EXIT_ROWS * MU(L_PITCH))
        return -1;
    int r = (int)((y - MY(L_Y0)) / MU(L_PITCH));
    if (r < 0 || r >= EXIT_ROWS)
        return -1;
    float x0 = s_focus && r == s_exit_row ? SEL_X0(MX(L_X0)) : MX(L_X0);
    float x1 = s_focus && r == s_exit_row ? SEL_X1(MX(L_X0), MX(EXIT_X1M)) : MX(EXIT_X1M);
    return x >= x0 && x < x1 ? r : -1;
}

/* ---------- the engine's tables ---------- */

/* A row table with one more row: Exit's, the last; the row before it,
 * where Exit was, is Options, doing nothing when chosen (so the engine
 * opens no page under the tabs for it). */
static uint8_t s_exit_action;

static uint32_t copy_rows(uint32_t src)
{
    int n = 0;
    while (MEM8(src + 0x1C * n) != 0xFF)
        n++;
    uint32_t va = xbox_HeapAlloc(0x1C * (n + 2), 4);
    memcpy((void *)XBOX_PTR(va), (void *)XBOX_PTR(src), 0x1C * (n + 1));
    uint32_t e = va + 0x1C * n;
    memcpy((void *)XBOX_PTR(e), (void *)XBOX_PTR(src + 0x1C * (n - 1)), 0x1C);
    MEM8(e) = (uint8_t)n;                             /* Exit, now the last */
    s_exit_action = MEM8(e + 1);
    memset((void *)XBOX_PTR(e + 0x1C), 0, 0x1C);
    MEM8(e + 0x1C) = 0xFF;
    return va;
}

/* Before the game starts: the pause menu's pages, the tab rows with the
 * seventh. Their last row stays 5 until the textures are made. */
static uint32_t s_pages;

void ngb_pause_tab_init(void)
{
#ifdef __ANDROID__
    extern int ngb_gpu_choice_offered(void);   /* src/android_gpu.c: both drivers work here (decided now if not yet) */
    if (!ngb_gpu_choice_offered()) {
        signed char *r = s_cat_rows[0];
        for (int i = 0, j = 0; i < CAT_ROWS; i++)
            if (r[i] != S_GPUDRV)
                r[j++] = r[i];
        r[CAT_ROWS - 1] = -1;
    }
#endif
    if (getenv("NGB_NO_SETTINGS_TAB"))  /* the game's six tabs */
        return;
    int n = 0;
    while (MEM8(PAUSE_PAGES + 0x18 * n) != 0xFF)
        n++;
    s_pages = xbox_HeapAlloc(0x18 * (n + 1), 4);
    memcpy((void *)XBOX_PTR(s_pages), (void *)XBOX_PTR(PAUSE_PAGES), 0x18 * (n + 1));
    uint32_t src[4] = { 0 }, dst[4] = { 0 };
    for (int i = 0; i < n; i++) {
        uint32_t p = s_pages + 0x18 * i;
        if (MEM8(p) != 0 && MEM8(p) != 1 && MEM8(p) != 0x0E)
            continue;
        int k = 0;
        while (k < 4 && src[k] && src[k] != MEM32(p + 0xC))
            k++;
        if (k < 4 && !src[k]) {
            src[k] = MEM32(p + 0xC);
            dst[k] = copy_rows(src[k]);
        }
        if (k < 4)
            MEM32(p + 0xC) = dst[k];
    }
    for (int m = 0; m < 16; m++)
        if (MEM32(MENU_TABLES + 4 * m) == PAUSE_PAGES)
            MEM32(MENU_TABLES + 4 * m) = s_pages;
    s_enabled = 1;
}

/* The tab row's last row: 6 once there is a seventh tab to show; the row
 * before it Options (nothing: 0xFF, the engine opens no page) then, Exit's
 * own (close) while there is none. */
static void pt_rows(void)
{
    if (!s_pages)
        return;
    int seven = pt_tabs() == 7, last = pt_tabs() - 1;
    for (uint32_t p = s_pages; MEM8(p) != 0xFF; p += 0x18)
        if (MEM8(p) == 0 || MEM8(p) == 1 || MEM8(p) == 0x0E) {
            MEM8(p + 2) = (uint8_t)last;
            MEM8(MEM32(p + 0xC) + 0x1C * 5 + 1) = seven ? 0xFF : s_exit_action;
            if (seven)                                /* Exit: our page's, A does nothing */
                MEM8(MEM32(p + 0xC) + 0x1C * 6 + 1) = 0xFF;
        }
}


/* ---------- the lifted functions ---------- */

/**
 * sub_00182240
 * Original: 0x00182240 - 0x001823D3 (403 bytes, 119 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_00182240(void)
{
    RECOMP_ENTRY(0x00182240u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_00182240: ;
    _fb = (uint32_t)(0x48) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0x48;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, 0 (32-bit) */
    eax = MEM32(0x41CCD8);
    PUSH32(esp, ebx);
    ebx = 2;
    MEM32(esp + 0x48) = eax;
    PUSH32(esp, esi);
    MEM8(esp + 0x44) = LO8(ebx);
    MEM8(esp + 0x45) = LO8(ebx);
    MEM8(esp + 0x46) = LO8(ebx);
    MEM8(esp + 0x47) = LO8(ebx);
    MEM8(esp + 0x48) = LO8(ebx);
    MEM8(esp + 0x49) = LO8(ebx);
    pt_rows();                                       /* Settings: */
    if (pt_tabs() == 7) MEM8(esp + 0x4A) = LO8(ebx); /* Settings: a seventh */
    if (CMP_EQ(_fa, _fb)) goto loc_00182278; /* je: equal / zero */

loc_0018226F: ;
    eax = ZX8(MEM8(edx + 1));
    MEM8(esp + eax + 0x44) = 3;

loc_00182278: ;
    SET_LO8(eax, MEM8(edx + 1));
    ecx = esp + 0x44;
    MEM32(esp + 0x10) = ecx;
    ecx = ZX8(LO8(eax));
    MEM32(esp + 0x20) = ecx;
    SET_LO8(ecx, MEM8(edx + 2));
    esi = ZX8(LO8(ecx));
    MEM32(esp + 0x24) = esi;
    esi = MEM32(0xDA41C8);
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 1 (32-bit) */
    MEM16(esp + 0x36) = LO16(ebx);
    MEM16(esp + 0x38) = 0;
    MEM32(esp + 0x28) = (uint32_t)pt_tabs();         /* Settings: was 6 */
    if (CMP_NE(_fa, _fb)) goto loc_001822CE; /* jne: not equal / not zero */

loc_001822B3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    SET_LO16(ecx, LO16(ebx));
    MEM16(esp + 0x3E) = LO16(ecx);
    if (CMP_NE(_fa, _fb)) goto loc_0018232A; /* jne: not equal / not zero */

loc_001822BF: ;
    SET_LO8(eax, MEM8(0xDA420A));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018232A; /* je: equal / zero */

loc_001822C8: ;
    SET_LO16(ecx, 0x11);
    goto loc_00182325;

loc_001822CE: ;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(3) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 3 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001822D8; /* jne: not equal / not zero */

loc_001822D3: ;
    SET_LO16(ecx, LO16(esi));
    goto loc_00182325;

loc_001822D8: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(eax) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001822E2; /* je: equal / zero */

loc_001822DC: ;
    SET_LO16(ecx, 9);
    goto loc_00182325;

loc_001822E2: ;
    _fa = (uint32_t)(MEM8(edx + 0xC)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(edx + 0xC), 0xFF (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001822EE; /* je: equal / zero */

loc_001822E8: ;
    SET_LO16(ecx, 5);
    goto loc_00182325;

loc_001822EE: ;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00182322; /* je: equal / zero */

loc_001822F2: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    SET_LO8(ecx, MEM8(0xDA420B));
    SET_LO8(edx, MEM8(0xDA420A));
    if (CMP_NE(_fa, _fb)) goto loc_00182322; /* jne: not equal / not zero */

loc_00182302: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(edx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(edx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00182310; /* je: equal / zero */

loc_00182306: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 0 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00182310; /* jne: not equal / not zero */

loc_0018230A: ;
    SET_LO16(ecx, 0xB);
    goto loc_00182325;

loc_00182310: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00182322; /* jne: not equal / not zero */

loc_00182314: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(edx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(edx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00182322; /* je: equal / zero */

loc_00182318: ;
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), 0 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00182322; /* jne: not equal / not zero */

loc_0018231C: ;
    SET_LO16(ecx, 0xC);
    goto loc_00182325;

loc_00182322: ;
    SET_LO16(ecx, 0); /* xor self */
    _fa = (uint32_t)(LO16(ecx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* xor result */

loc_00182325: ;
    MEM16(esp + 0x3E) = LO16(ecx);

loc_0018232A: ;
    edx = esp + 8;
    PUSH32(esp, edx);
    MEM16(esp + 0x38) = (uint16_t)pt_tabs();         /* Settings: was 6 */
    MEM32(esp + 0x30) = 0;
    MEM16(esp + 0xC) = LO16(ecx);
    MEM16(esp + 0xE) = LO16(ebx);
    PUSH32(esp, 0x0018234Du); RECOMP_ABI_CALL(0x0020B1D0u, sub_0020B1D0); /* call 0x0020B1D0 */

loc_0018234D: ;
    eax = esp + 0x14;
    PUSH32(esp, eax);
    PUSH32(esp, 0x00182357u); RECOMP_ABI_CALL(0x0020CDA0u, sub_0020CDA0); /* call 0x0020CDA0 */

loc_00182357: ;
    ecx = MEM32(0xDA41E8);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    POP32(esp, esi);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    eax = MEM32(0x42A8E4);
    POP32(esp, ebx);
    if (CMP_NE(_fa, _fb)) goto loc_001823A3; /* jne: not equal / not zero */

loc_0018236C: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ecx (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_0018237A; /* je: equal / zero */

loc_00182370: ;
    ecx = MEM32(0xDA4218);
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ecx, eax (32-bit) */
    if (TEST_NZ(_fa, _fb)) goto loc_001823C6; /* jne: not equal / not zero */

loc_0018237A: ;
    edx = MEM32(0xDA41E8);
    ecx = MEM32(0xDA4218);
    edx = edx | eax;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    ecx = ecx | eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    MEM32(0xDA41E8) = edx;
    MEM32(0xDA4218) = ecx;
    ecx = MEM32(esp + 0x44);
    PUSH32(esp, 0x0018239Fu); RECOMP_ABI_CALL(0x00379C29u, sub_00379C29); /* call 0x00379C29 */

loc_0018239F: ;
    _fb = (uint32_t)(0x48) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x48;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

loc_001823A3: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ecx (32-bit) */
    ecx = MEM32(0x42A904);
    if (TEST_Z(_fa, _fb)) goto loc_001823B3; /* je: equal / zero */

loc_001823AD: ;
    MEM32(0xDA41E8) = MEM32(0xDA41E8) & ecx;
    _fa = (uint32_t)(MEM32(0xDA41E8)) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */

loc_001823B3: ;
    edx = MEM32(0xDA4218);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, edx (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001823C6; /* je: equal / zero */

loc_001823BD: ;
    eax = edx;
    eax = eax & ecx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(0xDA4218) = eax;

loc_001823C6: ;
    ecx = MEM32(esp + 0x44);
    PUSH32(esp, 0x001823CFu); RECOMP_ABI_CALL(0x00379C29u, sub_00379C29); /* call 0x00379C29 */

loc_001823CF: ;
    _fb = (uint32_t)(0x48) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x48;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

}

/**
 * sub_0020CDA0
 * Original: 0x0020CDA0 - 0x0020D618 (2168 bytes, 487 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: standard_frame
 */
void sub_0020CDA0(void)
{
    RECOMP_ENTRY(0x0020CDA0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* prologue saves caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    #define fp_push(v) do { double _fp_value = (v); \
        g_fp_top = (g_fp_top + 7u) & 7u; \
        g_fp_stack[g_fp_top] = _fp_value; } while (0)
    #define fp_pop() (g_fp_top = (g_fp_top + 1u) & 7u)
    #define fp_top() g_fp_stack[g_fp_top]
    #define fp_st(i) g_fp_stack[(g_fp_top + (i)) & 7u]
    #define fp_st1() fp_st(1)

loc_0020CDA0: ;
    PUSH32(esp, ebp);
    ebp = esp;
    g_ebp = ebp; /* publish frame for frameless callees */
    g_seh_ebp = ebp;
    esp = esp & 0xFFFFFFF0u;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0xA4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0xA4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    PUSH32(esp, ebx);
    ebx = MEM32(ebp + 8);
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    eax = ebx;
    esi = 0x8DB948;
    MEM32(esp + 0x98) = 0x17B;
    MEM32(esp + 0x9C) = 0x17A;
    MEM32(esp + 0xA0) = 0x178;
    MEM32(esp + 0xA4) = 0x17C;
    MEM32(esp + 0xA8) = 0x179;
    MEM32(esp + 0xAC) = 0x177;
    MEM32(esp + 0x80) = 0x181;
    MEM32(esp + 0x84) = 0x180;
    MEM32(esp + 0x88) = 0x17E;
    MEM32(esp + 0x8C) = 0x182;
    MEM32(esp + 0x90) = 0x17F;
    MEM32(esp + 0x94) = 0x17D;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020CE42u); RECOMP_ABI_CALL(0x0020C6F0u, sub_0020C6F0); /* call 0x0020C6F0 */

loc_0020CE42: ;

    esi = MEM32(0x8DB970);
    esi++;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(esp + 0x54) = eax;
    eax = MEM32(0x8DB844);
    MEM32(0x8DB970) = esi;
    ecx = ZX16(MEM16(ebx + 0x24));
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    MEM32(0x8DB8AC) = eax;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, edi (32-bit) */
    MEM32(0x8DB844) = edi;
    if (CMP_BE(_fa, _fb)) goto loc_0020CE86; /* jbe: below or equal (unsigned <=) */

loc_0020CE6F: ;
    edx = MEM32(ebx);

loc_0020CE71: ;
    _fa = (uint32_t)(MEM8(edx + eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(edx + eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020CE81; /* jne: not equal / not zero */

loc_0020CE77: ;
    MEM32(0x8DB844) = 1;

loc_0020CE81: ;
    eax++;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ecx (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_0020CE71; /* jb: below (unsigned <) */

loc_0020CE86: ;
    _fa = (uint32_t)(MEM32(ebx + 0x10)) & 0xFFFFFFFFu; _fb = EXIT_TAB; /* Settings: Exit's row */
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ebx + 0x10), 5 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020CE92; /* jne: not equal / not zero */

loc_0020CE8C: ;
    MEM32(0x8DB8B0) = edi;

loc_0020CE92: ;
    SET_LO16(ebx, MEM16(0x8DB962));
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    eax = MEM32(0x8DB934);
    _fb = (uint32_t)(0x2C) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(ebx, LO16(ebx) + 0x2C);
    _fa = (uint32_t)(LO16(ebx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    xmm1 = XMM_SCALAR(MEMF(0x414BF4)); /* movss */
    MEM32(esp + 0x10) = 0x16F;
    MEM16(esp + 0x14) = 0x34;
    MEM16(esp + 0x16) = LO16(ebx);
    MEM16(esp + 0x18) = 0x1D6;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x30) = xmm1.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020CF1B; /* jne: not equal / not zero */

loc_0020CF0D: ;
    xmm1 = XMM_SCALAR(MEMF(0x414AB4)); /* movss */
    MEMF(esp + 0x2C) = xmm1.f[0]; /* movss */

loc_0020CF1B: ;
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    ecx = MEM32(0x8F7DFC);
    if (CMP_NE(_fa, _fb)) goto loc_0020CF81; /* jne: not equal / not zero */

loc_0020CF2A: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020CF81; /* jae: above or equal (unsigned >=) */

loc_0020CF32: ;
    eax = MEM32(0x8F7DF4);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, edi);
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020CF53u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020CF53: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020CF79; /* je: equal / zero */

loc_0020CF60: ;
    eax = 0x1D6;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020CF6Cu); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020CF6C: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020CF79: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020CF81: ;
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    _fa = (uint32_t)(MEM32(0x8DB934)) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x8DB934), edi (32-bit) */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    xmm1 = XMM_SCALAR(MEMF(0x414BF4)); /* movss */
    MEM32(esp + 0x10) = 0x170;
    MEM16(esp + 0x14) = 0x27C;
    MEM16(esp + 0x16) = LO16(ebx);
    MEM16(esp + 0x18) = 0x1D6;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x30) = xmm1.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020CFF6; /* jne: not equal / not zero */

loc_0020CFE8: ;
    xmm1 = XMM_SCALAR(MEMF(0x414AB4)); /* movss */
    MEMF(esp + 0x2C) = xmm1.f[0]; /* movss */

loc_0020CFF6: ;
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D058; /* jne: not equal / not zero */

loc_0020CFFF: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D058; /* jae: above or equal (unsigned >=) */

loc_0020D007: ;
    edx = MEM32(0x8F7DF4);
    ebx = MEM32(0x8F7DF0);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    PUSH32(esp, edi);
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + edx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D02Au); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D02A: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D050; /* je: equal / zero */

loc_0020D037: ;
    eax = 0x1D6;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D043u); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D043: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020D050: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020D058: ;
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO16(ebx, MEM16(0x8DB962));
    _fb = (uint32_t)(0x16) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(ebx, LO16(ebx) + 0x16);
    _fa = (uint32_t)(LO16(ebx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    eax = 1;
    MEM32(0x8DB934) = eax;
    MEM32(esp + 0x10) = 0x171;
    MEM16(esp + 0x14) = LO16(edi);
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1A) = 0;
    edx = ebx + -4;
    MEM16(esp + 0x16) = LO16(edx);
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), eax (32-bit) */
    MEM8(esp + 0x1B) = LO8(eax);
    MEM8(esp + 0x1C) = LO8(eax);
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    if (CMP_NE(_fa, _fb)) goto loc_0020D124; /* jne: not equal / not zero */

loc_0020D0CD: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D124; /* jae: above or equal (unsigned >=) */

loc_0020D0D5: ;
    eax = MEM32(0x8F7DF4);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, edi);
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D0F6u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D0F6: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D11C; /* je: equal / zero */

loc_0020D103: ;
    eax = 0x1CC;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D10Fu); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D10F: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020D11C: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020D124: ;
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    eax = ebx + 0xA;
    MEM16(esp + 0x16) = LO16(eax);
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    xmm1 = XMM_SCALAR(MEMF(0x415E78)); /* movss */
    MEM32(esp + 0x10) = 0x172;
    MEM16(esp + 0x14) = 0xFF;
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x24) = xmm1.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020D1E6; /* jne: not equal / not zero */

loc_0020D18F: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D1E6; /* jae: above or equal (unsigned >=) */

loc_0020D197: ;
    eax = MEM32(0x8F7DF4);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, edi);
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D1B8u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D1B8: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D1DE; /* je: equal / zero */

loc_0020D1C5: ;
    eax = 0x1CC;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D1D1u); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D1D1: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020D1DE: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020D1E6: ;
    eax = MEM32(0x43B490);
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    _fb = (uint32_t)(0x4A) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ebx = ebx + 0x4A;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    MEMF(esp + 0x34) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(0x415E78)); /* movss */
    MEM32(esp + 0x10) = 0x173;
    MEM16(esp + 0x14) = 0xFF;
    MEM16(esp + 0x16) = LO16(ebx);
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020D29C; /* jne: not equal / not zero */

loc_0020D252: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D29C; /* jae: above or equal (unsigned >=) */

loc_0020D25A: ;
    edx = MEM32(0x8F7DF4);
    ebx = MEM32(0x8F7DF0);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    PUSH32(esp, edi);
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + edx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D27Du); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D27D: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D29C; /* je: equal / zero */

loc_0020D284: ;
    ecx = MEM32(0x8F7DFC);
    eax = 0x1CC;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D296u); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D296: ;
    MEM32(0x8F7DFC) = MEM32(0x8F7DFC) + 1;
    _fa = (uint32_t)(MEM32(0x8F7DFC)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */

loc_0020D29C: ;
    SET_LO16(eax, MEM16(0x8DB962));
    SET_LO16(ecx, MEM16(0x977680));
    _fb = (uint32_t)(0xA) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(eax, LO16(eax) + 0xA);
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    MEM16(esp + 0x6A) = LO16(eax);
    eax = 0x80FFFFFFu;
    esi = esp + 0x58;
    ebx = 0x8F7DF0;
    MEM16(esp + 0x68) = LO16(edi);
    MEM16(esp + 0x6C) = LO16(ecx);
    MEM16(esp + 0x6E) = 0x17;
    MEM8(esp + 0x74) = 0;
    MEM32(esp + 0x78) = edi;
    MEM16(esp + 0x70) = LO16(edi);
    MEM32(esp + 0x5C) = 0xFFFFFF;
    MEM32(esp + 0x60) = eax;
    MEM32(esp + 0x64) = eax;
    MEM32(esp + 0x7C) = 1;
    MEM32(esp + 0x58) = eax;
    MEM16(esp + 0x72) = 0x1CB;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D307u); RECOMP_ABI_CALL(0x00222250u, sub_00222250); /* call 0x00222250 */

loc_0020D307: ;
    SET_LO16(eax, MEM16(0x8DB962));
    ecx = MEM32(ebp + 8);
    _fb = (uint32_t)(MEM16(0x43A038)) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(eax, LO16(eax) + MEM16(0x43A038));
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(MEM16(ecx + 0x24)) & 0xFFFFu; _fb = (uint32_t)(LO16(edi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(ecx + 0x24), LO16(edi) (16-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_0020D5EA; /* jbe: below or equal (unsigned <=) */

loc_0020D323: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    ebx = MEM32(0x8F7DFC);
    MEMF(esp + 0x34) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    MEM16(esp + 0x16) = LO16(eax);
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEM8(esp + 0x1A) = 0x10;
    MEM32(esp + 0x40) = 0x8DB980;
    MEM32(esp + 0x4C) = 0x38;
    goto loc_0020D380;

loc_0020D372: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    /* nop */

loc_0020D380: ;
    eax = MEM32(ecx + 0x10);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEMF(esp + 0x48) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x3C) = 0;
    if (CMP_NE(_fa, _fb)) goto loc_0020D39D; /* jne: not equal / not zero */

loc_0020D395: ;
    MEMF(esp + 0x44) = xmm0.f[0]; /* movss */
    goto loc_0020D3BD;

loc_0020D39D: ;
    /* Settings: the other tabs dimmed (0.6) while our page has the cursor, as the game dims them for its own pages
     * (0x8DB844: one of its pages in state 3, which ours never are) */
    ecx = MEM32(0x8DB844) || (pt_tabs() == 7 && (eax == PT_TAB || eax == 6) &&
                               (s_focus || ngb_pause_page_arriving(eax == PT_TAB ? 1 : 2)));
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    xmm0 = XMM_SCALAR(MEMF(0x414BF4)); /* movss */
    MEMF(esp + 0x44) = xmm0.f[0]; /* movss */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D3C3; /* je: equal / zero */

loc_0020D3B5: ;
    xmm0 = XMM_SCALAR(MEMF(0x414BB4)); /* movss */

loc_0020D3BD: ;
    MEMF(esp + 0x48) = xmm0.f[0]; /* movss */

loc_0020D3C3: ;
    _fa = (uint32_t)(MEM32(esp + 0x4C)) & 0xFFFFFFFFu; _fb = (uint32_t)(0x38) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esp + 0x4C), 0x38 (32-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_0020D3EC; /* jbe: below or equal (unsigned <=) */

loc_0020D3CA: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_0020D3EC; /* jb: below (unsigned <) */

loc_0020D3CE: ;
    edx = (uint32_t)(int32_t)SMEM16(0x43A03C);
    MEM32(esp + 0x3C) = edx;
    fp_push((double)SMEM32(esp + 0x3C)); /* fild */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMD(0x415E70)); /* fmul qword ptr [0x415e70] */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D3E8u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_0020D3E8: ;
    MEM32(esp + 0x3C) = eax;

loc_0020D3EC: ;
    eax = pt_tabs() == 7 && edi == PT_TAB ? PT_SPRITE : MEM32(esp + (pt_tabs() == 7 && edi == 6 ? 5 : edi) * 4 + 0x98); /* Settings: */
    ecx = MEM32(esp + 0x40);
    SET_LO16(edx, (uint16_t)pt_tab_x((int)edi, (int16_t)MEM16(ecx))); /* Settings: */
    _fb = (uint32_t)(MEM16(esp + 0x3C)) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(edx, LO16(edx) + MEM16(esp + 0x3C));
    _fa = (uint32_t)(LO16(edx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x48)); /* movss */
    MEM32(esp + 0x10) = eax;
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x44)); /* movss */
    MEM16(esp + 0x14) = LO16(edx);
    MEM16(esp + 0x18) = 0x1CD;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    if (pt_tabs() == 7) { MEMF(esp + 0x24) *= PT_SCALE; MEMF(esp + 0x28) *= PT_SCALE; } /* Settings: */
    if (CMP_NE(_fa, _fb)) goto loc_0020D4C8; /* jne: not equal / not zero */

loc_0020D43A: ;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D4C8; /* jae: above or equal (unsigned >=) */

loc_0020D446: ;
    ecx = MEM32(0x8F7DF4);
    esi = ebx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + ecx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = ebx;
    ebx = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, 0);
    PUSH32(esp, 0);
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D46Du); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D46D: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D4C2; /* je: equal / zero */

loc_0020D474: ;
    esi = MEM32(0xC0CF14);
    eax = MEM32(0x8F7DFC);
    edx = MEM32(esi + 4);
    ecx = esp + 0x50;
    PUSH32(esp, ecx);
    eax = eax << 0x11;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edx);
    eax = eax | 0x734;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    PUSH32(esp, esi);
    MEM32(esp + 0x5C) = eax;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D49Au); RECOMP_ABI_CALL(0x00222DB0u, sub_00222DB0); /* call 0x00222DB0 */

loc_0020D49A: ;
    ecx = 1;
    edx = 0xC0CF10;
    ebx = eax;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D4ABu); RECOMP_ABI_CALL(0x00222DE0u, sub_00222DE0); /* call 0x00222DE0 */

loc_0020D4AB: ;
    MEM32(esi + 4) = ebx;
    eax = MEM32(ebx + 4);
    MEM32(eax) = ebx;
    ebx = MEM32(0x8F7DFC);
    ebx++;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ebx;
    goto loc_0020D4C8;

loc_0020D4C2: ;
    ebx = MEM32(0x8F7DFC);

loc_0020D4C8: ;
    eax = MEM32(0x8DB844);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D5C1; /* jne: not equal / not zero */

loc_0020D4D5: ;
    ecx = MEM32(ebp + 8);
    _fa = (uint32_t)(MEM32(ecx + 0x10)) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ecx + 0x10), edi (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D5C1; /* jne: not equal / not zero */

loc_0020D4E1: ;
    eax = MEM32(esp + 0x40);
    SET_LO16(ecx, (uint16_t)pt_tab_x((int)edi, (int16_t)MEM16(eax))); /* Settings: */
    _fb = (uint32_t)(MEM16(esp + 0x3C)) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(ecx, LO16(ecx) + MEM16(esp + 0x3C));
    _fa = (uint32_t)(LO16(ecx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    edx = pt_tabs() == 7 && edi == PT_TAB ? PT_SPRITE + 1 : MEM32(esp + (pt_tabs() == 7 && edi == 6 ? 5 : edi) * 4 + 0x80); /* Settings: */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x44)); /* movss */
    MEM32(esp + 0x10) = edx;
    MEM16(esp + 0x14) = LO16(ecx);
    MEM16(esp + 0x18) = 0x1CE;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    if (pt_tabs() == 7) { MEMF(esp + 0x24) *= PT_SCALE; MEMF(esp + 0x28) *= PT_SCALE; } /* Settings: */
    if (CMP_NE(_fa, _fb)) goto loc_0020D5C1; /* jne: not equal / not zero */

loc_0020D531: ;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D5C1; /* jae: above or equal (unsigned >=) */

loc_0020D53D: ;
    ecx = MEM32(0x8F7DF4);
    esi = ebx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + ecx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = ebx;
    ebx = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, 0);
    PUSH32(esp, 0);
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D564u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D564: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D5BB; /* je: equal / zero */

loc_0020D56B: ;
    esi = MEM32(0xC0CF14);
    edx = MEM32(0x8F7DFC);
    ecx = MEM32(esi + 4);
    eax = esp + 0x50;
    PUSH32(esp, eax);
    edx = edx << 0x11;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, ecx);
    edx = edx | 0x738;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    PUSH32(esp, esi);
    MEM32(esp + 0x5C) = edx;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D593u); RECOMP_ABI_CALL(0x00222DB0u, sub_00222DB0); /* call 0x00222DB0 */

loc_0020D593: ;
    ecx = 1;
    edx = 0xC0CF10;
    ebx = eax;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D5A4u); RECOMP_ABI_CALL(0x00222DE0u, sub_00222DE0); /* call 0x00222DE0 */

loc_0020D5A4: ;
    MEM32(esi + 4) = ebx;
    edx = MEM32(ebx + 4);
    MEM32(edx) = ebx;
    ebx = MEM32(0x8F7DFC);
    ebx++;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ebx;
    goto loc_0020D5C1;

loc_0020D5BB: ;
    ebx = MEM32(0x8F7DFC);

loc_0020D5C1: ;
    ecx = MEM32(esp + 0x4C);
    esi = MEM32(esp + 0x40);
    eax = 2;
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    MEM32(esp + 0x4C) = ecx;
    ecx = MEM32(ebp + 8);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = ZX16(MEM16(ecx + 0x24));
    edi++;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, eax (32-bit) */
    MEM32(esp + 0x40) = esi;
    if (CMP_B(_fa, _fb)) goto loc_0020D372; /* jb: below (unsigned <) */

loc_0020D5EA: ;
    _fa = (uint32_t)(MEM32(ecx + 0x10)) & 0xFFFFFFFFu; _fb = (uint32_t)(2) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ecx + 0x10), 2 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D60D; /* jne: not equal / not zero */

loc_0020D5F0: ;
    PUSH32(esp, ecx);
    PUSH32(esp, 0x8DB948);
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D5FBu); RECOMP_ABI_CALL(0x00214750u, sub_00214750); /* call 0x00214750 */

loc_0020D5FB: ;
    ecx = MEM32(esp + 0x5C);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = ecx | eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    eax = ecx;
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebx);
    esp = ebp;
    POP32(esp, ebp);
    { uint32_t r_ = eax; kc_tab_keys(); eax = r_; }   /* Settings: Q and E on the keyboard */
    esp += 4; return; /* ret */

loc_0020D60D: ;
    eax = MEM32(esp + 0x54);
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebx);
    esp = ebp;
    POP32(esp, ebp);
    { uint32_t r_ = eax; kc_tab_keys(); eax = r_; }   /* Settings: Q and E on the keyboard */
    esp += 4; return; /* ret */

    #undef fp_push
    #undef fp_pop
    #undef fp_top
    #undef fp_st
    #undef fp_st1
}

/**
 * sub_0021A960
 * Original: 0x0021A960 - 0x0021A9A9 (73 bytes, 35 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_0021A960(void)
{
    RECOMP_ENTRY(0x0021A960u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_0021A960: ;
    /* Settings: our sprites. */
    if ((eax & 0xFFFF) >= PT_SPRITE && (eax & 0xFFFF) < PT_SPRITE + PT_N && s_ready == 1) {
        eax = s_defs + ((eax & 0xFFFF) - PT_SPRITE) * 0x18;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == TL_SPRITE && s_tl_def) {     /* the item page: the talisman equipped or not */
        eax = s_tl_def;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == DLG_SPRITE && s_dlg_def) {   /* Settings: the Are you sure? box */
        eax = s_dlg_def;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == OV_SPRITE && s_ov_def) {     /* Settings: the Controls panel */
        eax = s_ov_def;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) >= SL_SPRITE && (eax & 0xFFFF) < SL_SPRITE + SL_N && s_sl_defs) {   /* the page's slices */
        eax = s_sl_defs + ((eax & 0xFFFF) - SL_SPRITE) * 0x18;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == GL_SPRITE && s_gl_def) {     /* the chosen row's blue */
        eax = s_gl_def;
        esp += 4; return;
    }
    if (((eax & 0xFFFF) == GH_SPRITE || (eax & 0xFFFF) == GH_SPRITE + 1) && s_gh_def) {   /* the chosen category's */
        eax = s_gh_def + ((eax & 0xFFFF) - GH_SPRITE) * 0x18;
        esp += 4; return;
    }
    if (((eax & 0xFFFF) == SM_SPRITE || (eax & 0xFFFF) == SM_SPRITE2) && s_sm_def[0]) {   /* RECOMP SETTINGS' scroll marks */
        eax = s_sm_def[(eax & 0xFFFF) == SM_SPRITE2];
        esp += 4; return;
    }
    if ((eax & 0xFFFF) >= CP_SPRITE && (eax & 0xFFFF) < CP_SPRITE + 2 && s_cp_def[(eax & 0xFFFF) - CP_SPRITE]) {
        eax = s_cp_def[(eax & 0xFFFF) - CP_SPRITE];      /* Settings: an extra costume's picture */
        esp += 4; return;
    }
    if ((eax & 0xFFFF) >= TK_SPRITE && (eax & 0xFFFF) < TK_SPRITE + 2 && s_tk_defs) {   /* Settings: Q, E */
        eax = s_tk_defs + ((eax & 0xFFFF) - TK_SPRITE) * 0x18;
        esp += 4; return;
    }
    PUSH32(esp, esi);
    esi = eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 0 (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_0021A96B; /* jge: greater or equal (signed >=) */

loc_0021A967: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    POP32(esp, esi);
    esp += 4; return; /* ret */

loc_0021A96B: ;
    eax = 0x452A6C;
    PUSH32(esp, edi);

loc_0021A971: ;
    ecx = MEM32(eax + -32);
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0021A98A; /* je: equal / zero */

loc_0021A978: ;
    edx = MEM32(eax);
    ecx = ZX16(LO16(esi));
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, ecx (32-bit) */
    if (CMP_A(_fa, _fb)) goto loc_0021A98A; /* ja: above (unsigned >) */

loc_0021A981: ;
    edi = MEM32(eax + 4);
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    edi = edi + edx;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, ecx (32-bit) */
    if (CMP_A(_fa, _fb)) goto loc_0021A999; /* ja: above (unsigned >) */

loc_0021A98A: ;
    _fb = (uint32_t)(0x34) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + 0x34;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x45A7F4) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x45A7F4 (32-bit) */
    if (CMP_L(_fas, _fbs)) goto loc_0021A971; /* jl: less (signed <) */

loc_0021A994: ;
    POP32(esp, edi);
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    POP32(esp, esi);
    esp += 4; return; /* ret */

loc_0021A999: ;
    ecx = MEM32(eax);
    edx = MEM32(eax + -16);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esi = esi - ecx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    ecx = esi + esi * 2;
    POP32(esp, edi);
    eax = edx + ecx * 8;
    POP32(esp, esi);
    esp += 4; return; /* ret */

}

/**
 * sub_001805C0
 * Original: 0x001805C0 - 0x00180DA5 (2021 bytes, 512 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_001805C0(void)
{
    RECOMP_ENTRY(0x001805C0u);
    ngb_menu_mark();                                 /* Settings: a menu is up */
    {
        void ngb_aspect_menu_running(void);         /* src/pc_menu.c: the menus' 16:9 mode */
        ngb_aspect_menu_running();
    }
    uint32_t ebp = 0;
    ebp = g_ebp;  /* frameless: caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    ebp = g_seh_ebp; /* fpo_leaf: inherit caller's frame */

loc_001805C0: ;
    PUSH32(esp, ecx);
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    esi = MEM32(esp + 0x10);
    SET_LO8(eax, MEM8(esi + 0x13));
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    MEM32(esp + 8) = ebx;
    if (CMP_EQ(_fa, _fb)) goto loc_001805F1; /* je: equal / zero */

loc_001805D4: ;
    SET_LO8(eax, MEM8(esi + 0x11));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001805E0; /* je: equal / zero */

loc_001805DB: ;
    SET_LO8(eax, LO8(eax) - 1);
    _fa = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fb = (_fa == 0x7Fu); /* dec result/SF/OF; CF unchanged */
    MEM8(esi + 0x11) = LO8(eax);

loc_001805E0: ;
    _fa = (uint32_t)(MEM8(esi + 0x11)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0x11), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001805F1; /* jne: not equal / not zero */

loc_001805E5: ;
    eax = MEM32(esi + 0x18);
    eax = eax & 0xFFFFFFFCu;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM8(esi + 0x13) = LO8(ebx);
    MEM32(esi + 0x18) = eax;

loc_001805F1: ;
    _fa = (uint32_t)(MEM32(esi + 0x18)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esi + 0x18), ebx (32-bit) */
    PUSH32(esp, ebp);
    PUSH32(esp, edi);
    if (CMP_EQ(_fa, _fb)) goto loc_001806E2; /* je: equal / zero */

loc_001805FC: ;
    ebp = MEM32(0xDA4218);
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFF00u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ebp, 0xFFFFFF00u (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_00180632; /* je: equal / zero */

loc_0018060A: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0x80000000u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, 0x80000000u (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180616: ;
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180632; /* je: equal / zero */

loc_0018061D: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180625: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(0x10) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), 0x10 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180632: ;
    eax = MEM32(0xDA3E40);
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xA) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xA (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018066E; /* jne: not equal / not zero */

loc_0018063E: ;
    _fa = (uint32_t)(MEM32(0xDA4810)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA4810), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018066E; /* je: equal / zero */

loc_00180646: ;
    ecx = 9;
    PUSH32(esp, 0x00180650u); RECOMP_ABI_CALL(0x000324C0u, sub_000324C0); /* call 0x000324C0 */

loc_00180650: ;
    ecx = ZX8(MEM8(0xDB932E));
    ecx = (uint32_t)((int32_t)ecx * (int32_t)0x78);
    edx = MEM32(ecx + 0xD219A8);
    eax = eax | 0x220;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test edx, eax (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_0018066E; /* je: equal / zero */

loc_00180669: ;
    edi = 1;

loc_0018066E: ;
    eax = MEM32(0x42A8CC);
    PUSH32(esp, 0x00180678u); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_00180678: ;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA41C0), 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180685: ;
    SET_LO8(ecx, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 3 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018069A; /* je: equal / zero */

loc_0018068D: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 4 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018069A; /* je: equal / zero */

loc_00180692: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_0018069A: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001806B2; /* jne: not equal / not zero */

loc_0018069E: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0x7FFFFFFF) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ebp, 0x7FFFFFFF (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001806B2; /* je: equal / zero */

loc_001806A6: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ebp, 1 (32-bit) */
    if (TEST_NZ(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_001806B2: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(8) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 8 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001806BF; /* je: equal / zero */

loc_001806B7: ;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_001806BF: ;
    MEM8(esi + 0xD) = 1;
    MEM32(0xDA421C) = 0xFFFFFFFFu;
    _fa = (uint32_t)(MEM8(esi + 1)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 1), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001806E2; /* jne: not equal / not zero */

loc_001806D3: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001806E2; /* je: equal / zero */

loc_001806DB: ;
    MEM8(0xDA420A) = 0x80;

loc_001806E2: ;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA41C0), ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018097B; /* jne: not equal / not zero */

loc_001806EE: ;
    SET_LO8(edx, MEM8(esi + 2));
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(MEM8(esi + 1)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), MEM8(esi + 1) (8-bit) */
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    if (CMP_EQ(_fa, _fb)) goto loc_0018078B; /* je: equal / zero */

loc_001806FD: ;
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    MEM8(0xDA2A61) = LO8(ebx);
    if (CMP_NE(_fa, _fb)) goto loc_00180761; /* jne: not equal / not zero */

loc_00180752: ;
    SET_LO8(ebx, MEM8(0xBBBA40));
    PUSH32(esp, 0x0018075Du); RECOMP_ABI_CALL(0x00184360u, sub_00184360); /* call 0x00184360 */

loc_0018075D: ;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_0018078B;

loc_00180761: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018076C; /* jne: not equal / not zero */

loc_00180765: ;
    PUSH32(esp, 0x0018076Au); RECOMP_ABI_CALL(0x00184400u, sub_00184400); /* call 0x00184400 */

loc_0018076A: ;
    goto loc_0018078B;

loc_0018076C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180777; /* jne: not equal / not zero */

loc_00180770: ;
    PUSH32(esp, 0x00180775u); RECOMP_ABI_CALL(0x001844C0u, sub_001844C0); /* call 0x001844C0 */

loc_00180775: ;
    goto loc_0018078B;

loc_00180777: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018078B; /* jne: not equal / not zero */

loc_0018077B: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(eax, MEM8(0xDA3E44));
    PUSH32(esp, eax);
    PUSH32(esp, 0x00180788u); RECOMP_ABI_CALL(0x00184550u, sub_00184550); /* call 0x00184550 */

loc_00180788: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_0018078B: ;
    _fa = (uint32_t)(MEM8(esi + 0xD)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0xD), LO8(ebx) (8-bit) */
    edi = MEM32(esi + 0x28);
    if (CMP_EQ(_fa, _fb)) goto loc_001807A2; /* je: equal / zero */

loc_00180793: ;
    MEM8(esi + 0xD) = LO8(ebx);
    ecx = ZX8(MEM8(edi + 8));
    MEM32(esi + 0x1C) = ecx;
    goto loc_0018094B;

loc_001807A2: ;
    SET_LO8(eax, MEM8(esi + 0xC));
    ebp = 0; /* xor self */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xFF (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180816; /* jne: not equal / not zero */

loc_001807AB: ;
    _fa = (uint32_t)(MEM8(esi + 1)) & 0xFFu; _fb = EXIT_TAB & 0xFFu; /* Settings: Exit's row */
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 1), Exit's */
    if (CMP_EQ(_fa, _fb)) goto loc_00180816; /* je: equal / zero */

loc_001807B1: ;
    eax = MEM32(0x42A5E0);
    PUSH32(esp, 0x001807BBu); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_001807BB: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(7) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 7 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180816; /* jne: not equal / not zero */

loc_001807C0: ;
    edx = MEM32(esi + 0x2C);
    SET_LO8(eax, MEM8(edx + 1));
    MEM8(esi + 0xC) = LO8(eax);
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    ebp = 1;

loc_00180816: ;
    SET_LO8(eax, MEM8(esi + 0xC));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xFF (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_00180821: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018093C; /* jne: not equal / not zero */

loc_00180829: ;
    eax = MEM32(esi + 0x2C);
    SET_LO8(eax, MEM8(eax + 3));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018083C; /* jne: not equal / not zero */

loc_00180833: ;
    _fa = (uint32_t)(MEM16(0xDA2C60)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2C60), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180856; /* je: equal / zero */

loc_0018083C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180849; /* jne: not equal / not zero */

loc_00180840: ;
    _fa = (uint32_t)(MEM16(0xDA3D86)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA3D86), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180856; /* je: equal / zero */

loc_00180849: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(6) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 6 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180861; /* jne: not equal / not zero */

loc_0018084D: ;
    _fa = (uint32_t)(MEM16(0xDA2B02)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2B02), LO16(ebx) (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180861; /* jne: not equal / not zero */

loc_00180856: ;
    MEM32(0xDA41C0) = ebx;
    goto loc_00180CBC;

loc_00180861: ;
    SET_LO8(ecx, MEM8(esi + 2));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(MEM8(esi + 1)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), MEM8(esi + 1) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180878; /* jne: not equal / not zero */

loc_00180869: ;
    PUSH32(esp, 0x40);
    PUSH32(esp, 6);
    PUSH32(esp, 0x00180872u); RECOMP_ABI_CALL(0x001E3400u, sub_001E3400); /* call 0x001E3400 */

loc_00180872: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_00180878: ;
    SET_LO8(edx, MEM8(esi + 0xC));
    eax = MEM32(esi + 0x2C);
    MEM8(esi) = LO8(edx);
    ecx = MEM32(0xDA41C0);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, ebx (32-bit) */
    MEM32(0xDA41C0) = ecx;
    SET_LO8(eax, MEM8(eax + 3));
    MEM8(0xDA4200) = LO8(eax);
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEM8(0xDA4211) = 1;
    MEM32(0xDA4218) = 2;
    MEM8(0xDA4213) = 1;
    MEM8(0xDA420D) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180903: ;
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018091C; /* jne: not equal / not zero */

loc_0018090A: ;
    SET_LO8(ebx, MEM8(0xBBBA40));
    PUSH32(esp, 0x00180915u); RECOMP_ABI_CALL(0x00184360u, sub_00184360); /* call 0x00184360 */

loc_00180915: ;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_00180CBC;

loc_0018091C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018092A; /* jne: not equal / not zero */

loc_00180920: ;
    PUSH32(esp, 0x00180925u); RECOMP_ABI_CALL(0x00184400u, sub_00184400); /* call 0x00184400 */

loc_00180925: ;
    goto loc_00180CBC;

loc_0018092A: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180C7A; /* jne: not equal / not zero */

loc_00180932: ;
    PUSH32(esp, 0x00180937u); RECOMP_ABI_CALL(0x001844C0u, sub_001844C0); /* call 0x001844C0 */

loc_00180937: ;
    goto loc_00180CBC;

loc_0018093C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(7) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 7 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180944: ;
    edx = ZX8(MEM8(edi + 8));
    MEM32(esi + 0x1C) = edx;

loc_0018094B: ;
    edx = MEM32(0xDA41E8);
    ecx = MEM32(0xDA4218);
    eax = 0x7FFFFFFF;
    edx = edx & eax;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ecx = ecx & eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(0xDA41C8) = 3;
    MEM32(0xDA41E8) = edx;
    MEM32(0xDA4218) = ecx;
    goto loc_00180CBC;

loc_0018097B: ;
    eax = MEM32(0xDA421C);
    ecx = MEM32(0xDA3E40);
    ebp = 0; /* xor self */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFF) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xFF (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001809B4; /* je: equal / zero */

loc_0018098F: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(4) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 4 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180999; /* je: equal / zero */

loc_00180994: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(9) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 9 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001809C2; /* jne: not equal / not zero */

loc_00180999: ;
    eax = ZX8(MEM8(0xDB932E));
    eax = (uint32_t)((int32_t)eax * (int32_t)0x78);
    _fa = (uint32_t)(MEM32(eax + 0xD219A8)) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFF30) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test MEM32(eax + 0xD219A8), 0xFF30 (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001809C2; /* je: equal / zero */

loc_001809AF: ;
    ebp = 1;

loc_001809B4: ;
    MEM8(esi + 0xD) = 1;
    MEM32(0xDA421C) = 0xFFFFFFFFu;

loc_001809C2: ;
    _fa = (uint32_t)(MEM8(esi + 0xD)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0xD), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A8B; /* je: equal / zero */

loc_001809CB: ;
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xA) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0xA (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001809FD; /* jne: not equal / not zero */

loc_001809D2: ;
    _fa = (uint32_t)(MEM32(0xDA4810)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA4810), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A25; /* je: equal / zero */

loc_001809DA: ;
    ecx = 9;
    PUSH32(esp, 0x001809E4u); RECOMP_ABI_CALL(0x000324C0u, sub_000324C0); /* call 0x000324C0 */

loc_001809E4: ;
    ecx = ZX8(MEM8(0xDB932E));
    ecx = (uint32_t)((int32_t)ecx * (int32_t)0x78);
    edx = MEM32(ecx + 0xD219A8);
    eax = eax | 0x220;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test edx, eax (32-bit) */
    goto loc_00180A1E;

loc_001809FD: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(9) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 9 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180A25; /* jne: not equal / not zero */

loc_00180A02: ;
    _fa = (uint32_t)(MEM32(0xDA4810)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA4810), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A25; /* je: equal / zero */

loc_00180A0A: ;
    edx = ZX8(MEM8(0xDB932E));
    edx = (uint32_t)((int32_t)edx * (int32_t)0x78);
    _fa = (uint32_t)(MEM32(edx + 0xD219A8)) & 0xFFFFFFFFu; _fb = (uint32_t)(0xF20) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test MEM32(edx + 0xD219A8), 0xF20 (32-bit) */

loc_00180A1E: ;
    if (TEST_Z(_fa, _fb)) goto loc_00180A25; /* je: equal / zero */

loc_00180A20: ;
    edi = 1;

loc_00180A25: ;
    eax = MEM32(0x42A8CC);
    PUSH32(esp, 0x00180A2Fu); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_00180A2F: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A48; /* je: equal / zero */

loc_00180A37: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(8) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 8 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A48; /* je: equal / zero */

loc_00180A3C: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180A48; /* jne: not equal / not zero */

loc_00180A40: ;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_00180A48: ;
    eax = MEM32(esi + 0x28);
    MEM8(esi + 0xD) = LO8(ebx);
    ecx = ZX8(MEM8(eax + 8));
    MEM32(esi + 0x1C) = ecx;
    edx = MEM32(0xDA41E8);
    ecx = MEM32(0xDA4218);
    eax = 0x7FFFFFFF;
    edx = edx & eax;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ecx = ecx & eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(0xDA41C8) = 3;
    MEM32(0xDA41E8) = edx;
    MEM32(0xDA4218) = ecx;
    MEM32(0xDA41C0) = ebx;
    goto loc_00180CBC;

loc_00180A8B: ;
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(MEM8(esi + 2)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 2), LO8(eax) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180A97: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180AA3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180AC7; /* je: equal / zero */

loc_00180AA7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180AB2; /* je: equal / zero */

loc_00180AAB: ;
    ebp = 3;
    goto loc_00180AE4;

loc_00180AB2: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180AC7; /* je: equal / zero */

loc_00180AB6: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180ABE: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(4) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 4 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180AC7: ;
    SET_LO8(eax, MEM8(0xDA4201));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180AD7; /* jne: not equal / not zero */

loc_00180AD0: ;
    ebp = 1;
    goto loc_00180AE4;

loc_00180AD7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180ADF: ;
    ebp = 2;

loc_00180AE4: ;
    eax = MEM32(0x42A898);
    edi = MEM32(esi + 0x28);
    PUSH32(esp, 0x00180AF1u); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_00180AF1: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    edx = MEM32(esi + 0x2C);
    MEM32(esp + 0x18) = edx;
    if (CMP_NE(_fa, _fb)) goto loc_00180B1E; /* jne: not equal / not zero */

loc_00180AFD: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebp) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ebp (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B05: ;
    eax = ZX8(MEM8(esi + 1));
    ecx = ZX8(MEM8(edi + 2));
    eax++;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ecx (32-bit) */
    if (CMP_LE(_fas, _fbs)) goto loc_00180B3E; /* jle: less or equal (signed <=) */

loc_00180B12: ;
    edx = ZX8(MEM8(edi + 1));
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    edx = edx - ecx;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = edx + eax + -1;
    goto loc_00180B3E;

loc_00180B1E: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(2) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 2 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180B23: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebp) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ebp (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B27: ;
    eax = ZX8(MEM8(esi + 1));
    ecx = ZX8(MEM8(edi + 1));
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ecx (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_00180B3E; /* jge: greater or equal (signed >=) */

loc_00180B34: ;
    edx = ZX8(MEM8(edi + 2));
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    edx = edx - ecx;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = edx + eax + 1;

loc_00180B3E: ;
    _fa = (uint32_t)(MEM8(esi + 2)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 2), LO8(eax) (8-bit) */
    MEM8(esi + 1) = LO8(eax);
    if (CMP_EQ(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B46: ;
    PUSH32(esp, 0x40);
    PUSH32(esp, 1);
    PUSH32(esp, 0x00180B4Fu); RECOMP_ABI_CALL(0x001E3400u, sub_001E3400); /* call 0x001E3400 */

loc_00180B4F: ;
    eax = MEM32(0xDA3E40);
    eax = MEM32(eax * 4 + 0x42A280);
    SET_LO8(edx, MEM8(esi));
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    MEM32(esp + 0x10) = 1;
    PUSH32(esp, 0x00180B6Du); RECOMP_ABI_CALL(0x0017D8D0u, sub_0017D8D0); /* call 0x0017D8D0 */

loc_00180B6D: ;
    eax = MEM32(eax + 0xC);
    SET_LO8(edx, MEM8(esi + 1));
    PUSH32(esp, 0x00180B78u); RECOMP_ABI_CALL(0x0017D8F0u, sub_0017D8F0); /* call 0x0017D8F0 */

loc_00180B78: ;
    MEM32(esi + 0x2C) = eax;
    SET_LO8(eax, LO8(edx));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = EXIT_TAB & 0xFFu; /* Settings: Exit's row */
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), Exit's */
    if (CMP_EQ(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B81: ;
    ecx = MEM32(esp + 0x18);
    SET_LO8(edx, MEM8(ecx + 1));
    MEM8(esi + 0xC) = LO8(edx);

loc_00180B8B: ;
    SET_LO8(eax, MEM8(esi + 2));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(MEM8(esi + 1)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), MEM8(esi + 1) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_00180B97: ;
    _fa = (uint32_t)(MEM8(esi + 0xC)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0xC), 0xFF (8-bit) */
    MEM8(0xDA2A61) = LO8(ebx);
    if (CMP_EQ(_fa, _fb)) goto loc_00180C91; /* je: equal / zero */

loc_00180BA7: ;
    eax = MEM32(esi + 0x2C);
    SET_LO8(eax, MEM8(eax + 3));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180BBA; /* jne: not equal / not zero */

loc_00180BB1: ;
    _fa = (uint32_t)(MEM16(0xDA2C60)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2C60), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BDA; /* je: equal / zero */

loc_00180BBA: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180BC7; /* jne: not equal / not zero */

loc_00180BBE: ;
    _fa = (uint32_t)(MEM16(0xDA3D86)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA3D86), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BDA; /* je: equal / zero */

loc_00180BC7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(6) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 6 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180BD4; /* jne: not equal / not zero */

loc_00180BCB: ;
    _fa = (uint32_t)(MEM16(0xDA2B02)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2B02), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BDA; /* je: equal / zero */

loc_00180BD4: ;
    _fa = (uint32_t)(MEM32(esp + 0x10)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esp + 0x10), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BFB; /* je: equal / zero */

loc_00180BDA: ;
    MEM32(0xDA41C0) = MEM32(0xDA41C0) - 1;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    MEM8(esi) = LO8(ebx);
    MEM8(esi + 3) = LO8(ebx);
    MEM8(esi + 4) = LO8(ebx);
    MEM16(esi + 6) = LO16(ebx);
    MEM16(esi + 8) = LO16(ebx);
    MEM8(esi + 0x14) = LO8(ebx);
    MEM8(esi + 0x11) = LO8(ebx);
    MEM32(esi + 0x18) = ebx;
    goto loc_00180C0C;

loc_00180BFB: ;
    _fa = (uint32_t)(MEM8(0xDA4200)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA4200), LO8(eax) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180903; /* je: equal / zero */

loc_00180C07: ;
    MEM8(0xDA4200) = LO8(eax);

loc_00180C0C: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEM8(0xDA4211) = 1;
    MEM32(0xDA4218) = 2;
    MEM8(0xDA4213) = 1;
    MEM8(0xDA420D) = LO8(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    goto loc_00180903;

loc_00180C7A: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180C7E: ;
    ecx = 0; /* xor self */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(ecx, MEM8(0xDA3E44));
    PUSH32(esp, ecx);
    PUSH32(esp, 0x00180C8Cu); RECOMP_ABI_CALL(0x00184550u, sub_00184550); /* call 0x00184550 */

loc_00180C8C: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180CBC;

loc_00180C91: ;
    MEM32(0xDA41C0) = MEM32(0xDA41C0) - 1;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    MEM8(esi) = LO8(ebx);
    MEM8(esi + 3) = LO8(ebx);
    MEM8(esi + 4) = LO8(ebx);
    MEM16(esi + 6) = LO16(ebx);
    MEM16(esi + 8) = LO16(ebx);
    MEM8(esi + 0x14) = LO8(ebx);
    MEM8(esi + 0x11) = LO8(ebx);
    MEM32(esi + 0x18) = ebx;
    SET_LO8(edx, MEM8(0xDA4201));
    MEM8(0xDA4202) = LO8(edx);

loc_00180CBC: ;
    edi = MEM32(0xDA41C0);
    edx = esi;
    PUSH32(esp, 0x00180CC9u); RECOMP_ABI_CALL(0x00182240u, sub_00182240); /* call 0x00182240 */

loc_00180CC9: ;
    SET_LO8(eax, MEM8(0xDA41D1));
    MEM8(esp + 0x18) = LO8(eax);
    eax = ZX8(LO8(eax));
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(5) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 5 (32-bit) */
    POP32(esp, edi);
    POP32(esp, ebp);
    if (eax == PT_TAB && pt_tabs() == 7) { pt_draw(); goto loc_00180D2E; } /* Settings: then as Exit */
    if (eax == 6 && pt_tabs() == 7) { pt_exit_draw(); goto loc_00180D2E; } /* Settings: Exit's page, ours */
    if (CMP_A(_fa, _fb)) goto loc_00180D3B; /* ja: above (unsigned >) */

loc_00180CDC: ;
    { uint32_t _jt = MEM32(eax * 4 + 0x180DA8); /* switch: 6 entries, 6 targets */
    if (_jt == 0x00180CE3u) goto loc_00180CE3;
    if (_jt == 0x00180CF2u) goto loc_00180CF2;
    if (_jt == 0x00180D01u) goto loc_00180D01;
    if (_jt == 0x00180D10u) goto loc_00180D10;
    if (_jt == 0x00180D1Fu) goto loc_00180D1F;
    if (_jt == 0x00180D2Eu) goto loc_00180D2E;
    g_seh_ebp = ebp; RECOMP_ITAIL(_jt); return; }

loc_00180CE3: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180CEDu); RECOMP_ABI_CALL(0x00180DC0u, sub_00180DC0); /* call 0x00180DC0 */

loc_00180CED: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180CF2: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180CFCu); RECOMP_ABI_CALL(0x001818E0u, sub_001818E0); /* call 0x001818E0 */

loc_00180CFC: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D01: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180D0Bu); RECOMP_ABI_CALL(0x00181380u, sub_00181380); /* call 0x00181380 */

loc_00180D0B: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D10: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180D1Au); RECOMP_ABI_CALL(0x00181C00u, sub_00181C00); /* call 0x00181C00 */

loc_00180D1A: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D1F: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180D29u); RECOMP_ABI_CALL(0x00181F40u, sub_00181F40); /* call 0x00181F40 */

loc_00180D29: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D2E: ;
    SET_LO8(eax, 0); /* xor self */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fas = (int32_t)(int8_t)(_fa); /* xor result */
    MEM8(0xDA4213) = LO8(ebx);
    PUSH32(esp, 0x00180D3Bu); RECOMP_ABI_CALL(0x001828B0u, sub_001828B0); /* call 0x001828B0 */

loc_00180D3B: ;
    _fa = (uint32_t)(MEM8(esp + 0x10)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esp + 0x10), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D4B; /* jne: not equal / not zero */

loc_00180D42: ;
    _fa = (uint32_t)(MEM32(0xDA41C8)) & 0xFFFFFFFFu; _fb = (uint32_t)(3) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA41C8), 3 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D91; /* jne: not equal / not zero */

loc_00180D4B: ;
    ecx = ZX8(MEM8(0x589764));
    SET_LO8(edx, MEM8(0xDB9413));
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0x31) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0x31 (32-bit) */
    if (CMP_G(_fas, _fbs)) ecx = ebx; /* cmovg */
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D69; /* jne: not equal / not zero */

loc_00180D64: ;
    eax = 1;

loc_00180D69: ;
    eax = (uint32_t)((int32_t)eax * (int32_t)0x32);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + ecx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(eax * 4 + 0x428F98);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x80000000u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x80000000u (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_00180D81; /* jb: below (unsigned <) */

loc_00180D7C: ;
    _fb = (uint32_t)(0x80000000u) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0x80000000u;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */

loc_00180D81: ;
    ecx = eax;
    PUSH32(esp, 0x00180D88u); RECOMP_ABI_CALL(0x0031F6E0u, sub_0031F6E0); /* call 0x0031F6E0 */

loc_00180D88: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180D91; /* je: equal / zero */

loc_00180D8C: ;
    PUSH32(esp, 0x00180D91u); RECOMP_ABI_CALL(0x00184820u, sub_00184820); /* call 0x00184820 */

loc_00180D91: ;
    _fa = (uint32_t)(MEM32(esi + 0x18)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esi + 0x18), ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D9E; /* jne: not equal / not zero */

loc_00180D96: ;
    eax = MEM32(esi + 0x1C);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180DA1; /* jne: not equal / not zero */

loc_00180D9E: ;
    eax = eax | 0xFFFFFFFFu;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */

loc_00180DA1: ;
    POP32(esp, esi);
    POP32(esp, ebx);
    POP32(esp, ecx);
    esp += 4; return; /* ret */

}

/**
 * sub_002216B0
 * Original: 0x002216B0 - 0x00221C6A (1466 bytes, 381 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
static void sprite_submit(void);

static int sprite_log(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("NGB_SPRITE_LOG") != NULL;
    return on;
}

/* Every sprite the game queues passes here: the letters of its menus are
 * noted for the mouse (src/menu_mouse.c), with where they were put. */
void ngb_menu_glyph(float x0, float y0, float x1, float y1, float bright, uint32_t z);
extern uint32_t ngb_font_tex[];
extern int ngb_font_tex_n;

/* The sprite's texture coordinates drawn in from its edges. The game's
 * sprites map texels to the console's pixels one to one, so a pixel never
 * samples past a sprite's edge; drawn larger, the pixels along the edge
 * sample there, and bilinear filtering blends in what lies beyond -- the
 * next picture in the texture, or (wrapping) the far edge: thin lines along
 * the seams of a menu's pieces and around its plates. Taking each edge in
 * by half a texel less half a pixel keeps every sample within the sprite,
 * and leaves the console's 1x as it was. A quad is four vertices of seven
 * dwords: x y z rhw colour u v. NGB_NO_EDGE_INSET=1 leaves them.
 * An axis-aligned quad is left to the renderer's QuadSnap (src/d3d/vk/backend.cpp), which clamps the
 * coordinates to what the console's pixel centres sample without moving them: taken in here as well,
 * the picture was stretched by a texel, its outer pixels cut off -- the left side of round letters
 * flat, the HUD's frames cropped (#312). Only with NGB_D3D_NO_QUADSNAP=1, or a turned quad, are they
 * taken in here. */

static int quad_snapped(uint32_t verts)
{
    static int nosnap = -1;
    if (nosnap < 0)
        nosnap = getenv("NGB_D3D_NO_QUADSNAP") != NULL;
    if (nosnap)
        return 0;
    float x0 = MEMF(verts), x1 = x0, y0 = MEMF(verts + 4), y1 = y0;
    for (int v = 1; v < 4; v++) {
        float x = MEMF(verts + v * 28), y = MEMF(verts + v * 28 + 4);
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    if (x1 - x0 < 1.0f || y1 - y0 < 1.0f)
        return 0;
    for (int v = 0; v < 4; v++) {   /* every corner on the box, within a hundredth of a pixel, as QuadSnap */
        float x = MEMF(verts + v * 28), y = MEMF(verts + v * 28 + 4);
        if (!((fabsf(x - x0) <= 0.01f || fabsf(x - x1) <= 0.01f) && (fabsf(y - y0) <= 0.01f || fabsf(y - y1) <= 0.01f)))
            return 0;
    }
    return 1;
}

static void edge_inset(uint32_t p, uint32_t verts)
{
    static int off = -1;
    if (off < 0)
        off = getenv("NGB_NO_EDGE_INSET") != NULL;
    int scale = ngb_pc_setting(0);
    if (scale <= 1 || off || quad_snapped(verts))
        return;
    uint32_t def = sprite_def(MEM32(p) & 0xFFFF);
    if (!def)
        return;
    uint32_t hdr = MEM32(0x8DBB28 + MEM32(def + 0x10) * 8);
    if (!hdr)
        return;
    uint32_t fmt = MEM32(hdr + 0xC);
    float tw = (float)(1 << (fmt >> 20 & 0xF)), th = (float)(1 << (fmt >> 24 & 0xF));
    for (int axis = 0; axis < 2; axis++) {
        uint32_t off = 20 + 4 * axis;
        float lo = MEMF(verts + off), hi = lo;
        for (int v = 1; v < 4; v++) {
            float t = MEMF(verts + v * 28 + off);
            if (t < lo) lo = t;
            if (t > hi) hi = t;
        }
        float size = axis ? th : tw, d = 0.5f / size * (1.0f - 1.0f / scale);
        if (hi - lo < 4 * d || hi > 4.0f || lo < -4.0f)  /* tiny, or not 0-1 coordinates */
            continue;
        for (int v = 0; v < 4; v++) {
            float t = MEMF(verts + v * 28 + off);
            MEMF(verts + v * 28 + off) = t == lo ? t + d : t == hi ? t - d : t;
        }
    }
}

void ngb_aspect_tick(void);   /* src/pc_menu.c */

void sub_002216B0(void)
{
    ngb_aspect_tick();
    uint32_t p = eax, verts = esi, def = 0;
    if (ngb_font_tex_n && (MEM32(p) & 0xFFFF) < 0x200) {
        def = sprite_def(MEM32(p) & 0xFFFF);
        int glyph = 0;
        for (int i = 0; def && i < ngb_font_tex_n; i++)
            glyph |= ngb_font_tex[i] == MEM32(def + 0x10);
        if (!glyph)
            def = 0;
    }
    if (!def && (MEM32(p) & 0xFFFF) == 0xC5) {        /* the title's PRESS START BUTTON */
        extern void ngb_title_seen(void);              /* (src/ingame_menu.c: Return to Main Menu) */
        extern void ngb_responsive_title(void);
        ngb_title_seen();
        ngb_responsive_title();                        /* (src/responsive.c: Start taken at once) */
    }
    if (!def && (MEM32(p) & 0xFFFF) == 0x146) {       /* GAME OVER's words: Menus and Screens boxes the screen from its */
        extern void ngb_gameover_seen(void);           /* first frame, over the dying game (src/ingame_menu.c) */
        ngb_gameover_seen();
    }
    ngb_gp_poll();                                     /* the game's art for the prompts, once loaded */
    ps_check(MEM32(p) & 0xFFFF);                       /* a PlayStation pad's buttons (#113) */
    hold_check(MEM32(p) & 0xFFFF);                     /* the techniques' "hold" icons too (#125) */
    kc_check(MEM32(p) & 0xFFFF);                       /* keys for the button icons (font glyphs too) */
    {   /* Our pages (Settings, Exit): the Weapon page's category strip (sprites 0x186-0x187, a dark band
         * with a light underline) is still drawn under them; above 1x its underline showed as a line
         * across the blade and through our page. Not drawn there. */
        uint32_t id = MEM32(p) & 0xFFFF;
        if ((id == 0x186 || id == 0x187) && pt_tabs() == 7 && (MEM8(0xDA41D1) == PT_TAB || MEM8(0xDA41D1) == 6) &&
            ngb_menu_up()) {
            eax = 0;
            esp += 4;
            return;
        }
    }
    if ((MEM32(p) & 0xFFFF) == 0x16F) {               /* the L plate: how bright, for the keys over it (#215) */
        s_tab_bright = MEMF(p + 0x1C);
        s_tab_alpha = MEMF(p + 0x20);
    }
    if ((MEM32(p) & 0xFFFF) == 0x17B || (MEM32(p) & 0xFFFF) == 0x177)   /* Weapon's and Exit's plates: where */
        kc_tab_seen(MEM32(p) & 0xFFFF, MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4), MEMF(verts + 15 * 4),
                    MEMF(p + 0x1C), MEMF(p + 0x20));
    if (!def && ngb_recomp_menu_active()) {
        rp_check(MEM32(p) & 0xFFFF);                   /* RECOMP SETTINGS' header and words */
        if (rp_skip(MEM32(p) & 0xFFFF)) {              /* and four categories, not six */
            eax = 0;
            esp += 4;
            return;
        }
    }
    sprite_submit();
    if (eax && (MEM32(p) & 0xFFFF) >= SL_SPRITE && (MEM32(p) & 0xFFFF) < SL_SPRITE + SL_N)
        sl_verts((MEM32(p) & 0xFFFF) - SL_SPRITE, verts);   /* (the page's slices: their places to the fraction) */
    if (eax && s_ov_open > 0 && (MEM32(p) & 0xFFFF) != OV_SPRITE) {   /* the Controls panel: what is under it */
        float cx = (MEMF(verts) + MEMF(verts + 7 * 4)) / 2, cy = (MEMF(verts + 4) + MEMF(verts + 15 * 4)) / 2;
        if (cx >= 42 && cx < 690 && cy >= OV_Y - 8 && cy < OV_Y + OV_H * OV_S + 4)
            for (int v = 0; v < 4; v++) {              /* (the page's frame too) not drawn: off the screen */
                MEMF(verts + v * 28) = -4096.0f;
                MEMF(verts + v * 28 + 4) = -4096.0f;
            }
    }
    if (eax && !def && (s_tab_first[2] > 0 || ENV_ONCE("NGB_SPRITE_AT_ANY")) && ENV_ONCE("NGB_SPRITE_AT")) {   /* debugging: sprites at console row y (pause menu) */
        static int n;
        float y = (float)atof(ENV_ONCE("NGB_SPRITE_AT")), y0 = MEMF(verts + 4), y1 = MEMF(verts + 15 * 4);
        uint32_t d = sprite_def(MEM32(p) & 0xFFFF);
        static uint32_t seen[256];
        static int ns;
        uint32_t key = (MEM32(p) & 0xFFFF) << 16 ^ (uint32_t)lroundf(y0 * 7 + y1 * 13);
        int k = 0;
        while (k < ns && seen[k] != key) k++;
        if (k == ns && ns < 256 && n < 200 && ((fabsf(y0 - y) < 1.5f || fabsf(y1 - y) < 1.5f) ||
                       (y0 < y && y1 > y && MEMF(verts + 7 * 4) - MEMF(verts) > 150))) {
            seen[ns++] = key;
            n++;
            fprintf(stderr, "[AT] %04X tex %X x %.1f..%.1f y %.2f..%.2f v %.4f..%.4f def v %.4f..%.4f size %u\n",
                    MEM32(p) & 0xFFFF, d ? MEM32(d + 0x10) : 0, MEMF(verts), MEMF(verts + 7 * 4), y0, y1,
                    MEMF(verts + 24), MEMF(verts + 15 * 4 + 20), d ? MEMF(d + 4) : 0, d ? MEMF(d + 12) : 0,
                    d ? MEM16(d + 0x16) : 0);
        }
    }
    if (eax)
        edge_inset(p, verts);
    if (!def && eax && ENV_ONCE("NGB_SPRITE_DUMP")) {    /* debugging: a sprite's texture as PPM, once */
        static char done[0x800];
        uint32_t id = MEM32(p) & 0xFFFF, d = id < 0x800 && !done[id] ? sprite_def(id) : 0;
        char want[16];
        snprintf(want, sizeof want, ",%X,", id);
        char list[256];
        snprintf(list, sizeof list, ",%s,", ENV_ONCE("NGB_SPRITE_DUMP"));
        if (d && strstr(list, want)) {
            done[id] = 1;
            uint32_t ti = MEM32(d + 0x10);
            int w, h;
            uint32_t *px = read_texture(MEM32(0x8DBB28 + ti * 8), MEM32(0x8DBB2C + ti * 8), &w, &h);
            char path[96];
            snprintf(path, sizeof path, "sprite_%04X.ppm", id);   /* in the working directory */
            FILE *f = px ? fopen(path, "wb") : NULL;
            if (f) {
                fprintf(f, "P6\n%d %d\n255\n", w, h * 2);
                for (int i = 0; i < w * h; i++) {          /* colour over grey, then the alpha */
                    float a = (px[i] >> 24) / 255.0f;
                    for (int c = 2; c >= 0; c--)
                        fputc((int)lroundf((px[i] >> (8 * c) & 255) * a + 96 * (1 - a)), f);
                }
                for (int i = 0; i < w * h; i++)
                    for (int c = 0; c < 3; c++)
                        fputc(px[i] >> 24, f);
                fclose(f);
                fprintf(stderr, "[SPRITE] %04X texture %X %dx%d dumped; def uv %.3f %.3f %.3f %.3f size %u %u\n", id, ti, w, h,
                        MEMF(d), MEMF(d + 4), MEMF(d + 8), MEMF(d + 12), MEM16(d + 0x14), MEM16(d + 0x16));
            }
            free(px);
        }
    }
    if (!def && eax && sprite_log()) {
        static uint32_t seen[2048];
        static int ns;
        uint32_t id = MEM32(p) & 0xFFFF, d = sprite_def(id);
        int k = 0;
        while (k < ns && seen[k] != id) k++;
        if (k == ns && ns < 2048 && d) {
            seen[ns++] = id;
            uint32_t ti = MEM32(d + 0x10), hdr = MEM32(0x8DBB28 + ti * 8);
            fprintf(stderr, "[SPRITE] %04X tex %X data %08X fmt %08X uv %.3f %.3f %.3f %.3f at %.0f,%.0f-%.0f,%.0f\n",
                    id, ti, hdr ? MEM32(hdr + 4) : 0, hdr ? MEM32(hdr + 0xC) : 0,
                    MEMF(d), MEMF(d + 4), MEMF(d + 8), MEMF(d + 12),
                    MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4), MEMF(verts + 15 * 4));
        }
    }
    if (!def && eax && ngb_menu_up()) {                /* a button prompt's icon */
        uint32_t id = MEM32(p) & 0xFFFF;
        static const uint8_t button[6] = { 0x04, 0x08, 0x02, 0x01, 0x40, 0x80 };  /* X Y B A LT RT */
        uint32_t d = id >= 5 && id <= 10 ? sprite_def(id) : 0;
        if (d && MEM32(d + 0x10) == 0)
            ngb_menu_add_item(MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4),
                              MEMF(verts + 15 * 4), 1.0f, 0x8B000000u, button[id - 5], 3);
    }
    if (!def && eax && ngb_menu_up()) {                /* a pause menu tab: where it is */
        static const uint16_t tab_id[7] = { 0x17B, 0x17A, 0x178, 0x17C, 0x179, PT_SPRITE, 0x177 };
        uint32_t id = MEM32(p) & 0xFFFF;
        for (int t = 0; t < 7; t++)
            if (id == tab_id[t]) {
                ngb_menu_add_item(MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4),
                                  MEMF(verts + 15 * 4), t == MEM8(0xDA41D1) ? 1.0f : 0.4f,
                                  0x7AB00000u, (uint32_t)t, 1);
                break;
            }
    }
    const uint32_t sid = MEM32(p) & 0xFFFF;
    if (!def && eax && ngb_menu_up() && ngb_engine_row() >= 0 &&
        !(sid >= SL_SPRITE && sid < SL_SPRITE + SL_N)) {   /* plates and the like */
        float x0 = MEMF(verts), y0 = MEMF(verts + 4), x1 = MEMF(verts + 7 * 4), y1 = MEMF(verts + 15 * 4);
        float w = x1 - x0, h = y1 - y0;
        if (w > 8 && h > 8 && w < 600 && h < 200) {
            uint32_t g = 0x5B000000u | (MEM16(p + 8) & 0xFFF) << 12 |
                         ((uint32_t)lroundf(w / 4) & 0x3F) << 6 | ((uint32_t)lroundf(h / 4) & 0x3F);
            ngb_menu_add_item(x0, y0, x1, y1, MEMF(p + 0x1C) * MEMF(p + 0x20), g,
                              (uint32_t)lroundf(y0) << 16 | ((uint32_t)lroundf(x0) & 0xFFFF), 2);
        }
    }
    if (def && eax) {
        uint32_t tex = MEM32(def + 0x10);
        for (int i = 0; i < ngb_font_tex_n; i++)
            if (ngb_font_tex[i] == tex) {
                ngb_menu_glyph(MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4),
                               MEMF(verts + 15 * 4), MEMF(p + 0x1C) * MEMF(p + 0x20),
                               MEM16(p + 8));
                break;
            }
    }
}

static void sprite_submit(void)
{
    RECOMP_ENTRY(0x002216B0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* frameless: caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    double _fca = 0.0, _fcb = 0.0;
    (void)_fca; (void)_fcb;
    #define fp_push(v) do { double _fp_value = (v); \
        g_fp_top = (g_fp_top + 7u) & 7u; \
        g_fp_stack[g_fp_top] = _fp_value; } while (0)
    #define fp_pop() (g_fp_top = (g_fp_top + 1u) & 7u)
    #define fp_top() g_fp_stack[g_fp_top]
    #define fp_st(i) g_fp_stack[(g_fp_top + (i)) & 7u]
    #define fp_st1() fp_st(1)
    ebp = g_seh_ebp; /* fpo_leaf: inherit caller's frame */

loc_002216B0: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    PUSH32(esp, ebx);
    PUSH32(esp, ebp);
    ebp = MEM32(esp + 0x18);
    PUSH32(esp, edi);
    edi = eax;
    eax = MEM32(edi);
    ebx = ecx;
    PUSH32(esp, 0x002216C5u); RECOMP_ABI_CALL(0x0021A960u, sub_0021A960); /* call 0x0021A960 */

loc_002216C5: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00221C61; /* je: equal / zero */

loc_002216CD: ;
    ecx = MEM32(eax + 0x10);
    if (ecx >= PT_TEX && ecx < PT_TEX + PT_N && s_ready == 1) { /* Settings: ours */
        ecx = s_entries + (ecx - PT_TEX) * 8;
        goto pt_entry;
    }
    if (ecx == TL_TEX && s_tl_entry) {                 /* the item page's talisman word */
        ecx = s_tl_entry;
        goto pt_entry;
    }
    if (ecx == DLG_TEX && s_dlg_entry) {               /* Settings: the box's */
        ecx = s_dlg_entry;
        goto pt_entry;
    }
    if (ecx == OV_TEX && s_ov_entry) {                 /* Settings: the Controls panel's */
        ecx = s_ov_entry;
        goto pt_entry;
    }
    if (ecx == GL_TEX && s_gl_entry) {                 /* the chosen row's blue */
        ecx = s_gl_entry;
        goto pt_entry;
    }
    if (ecx >= PGT_TEX && ecx < PGT_TEX + PGT_N && s_pgt_entry[ecx - PGT_TEX]) {   /* the page's tiles */
        ecx = s_pgt_entry[ecx - PGT_TEX];
        goto pt_entry;
    }
    if (ecx == SB_TEX && s_sb_entry) {                 /* the bare strip, for the slide */
        ecx = s_sb_entry;
        goto pt_entry;
    }
    if (ecx == GH_TEX && s_gh_entry) {                 /* the chosen category's */
        ecx = s_gh_entry;
        goto pt_entry;
    }
    if ((ecx == SM_TEX || ecx == SM_TEX2) && s_sm_entry[1]) {   /* RECOMP SETTINGS' scroll marks */
        ecx = s_sm_entry[ecx == SM_TEX2];
        goto pt_entry;
    }
    if (ecx >= CP_TEX && ecx < CP_TEX + 2 && s_cp_entry[ecx - CP_TEX]) {   /* Settings: an extra costume's */
        ecx = s_cp_entry[ecx - CP_TEX];
        goto pt_entry;
    }
    if (ecx == TK_TEX && s_tk_entry) {                 /* Settings: the Q and E keys' */
        ecx = s_tk_entry;
        goto pt_entry;
    }
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0x516) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0x516 (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_00221C61; /* jae: above or equal (unsigned >=) */

loc_002216DC: ;
    ecx = ecx * 8 + 0x8DBB28;
pt_entry: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00221C61; /* je: equal / zero */

loc_002216EB: ;
    edx = MEM32(ecx);
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0 (32-bit) */
    MEM32(ebx) = edx;
    if (CMP_EQ(_fa, _fb)) goto loc_00221C61; /* je: equal / zero */

loc_002216F7: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, 0 (32-bit) */
    ecx = MEM32(ecx + 4);
    MEM32(ebx + 4) = ecx;
    edx = MEM32(edi + 0x10);
    MEM32(ebx + 8) = edx;
    ecx = (uint32_t)(int32_t)SMEM16(edi + 4);
    edx = (uint32_t)(int32_t)SMEM16(edi + 6);
    SET_LO16(ebx, MEM16(eax + 0x14));
    xmm4.f[0] = (float)(int32_t)ecx; /* cvtsi2ss */
    SET_LO16(ecx, MEM16(eax + 0x16));
    xmm5.f[0] = (float)(int32_t)edx; /* cvtsi2ss */
    edx = (uint32_t)(int32_t)SMEM8(edi + 0xB);
    MEM16(esp + 0xC) = LO16(ecx);
    ecx = (uint32_t)(int32_t)SMEM8(edi + 0xC);
    if (CMP_NE(_fa, _fb)) goto loc_002217BD; /* jne: not equal / not zero */

loc_00221730: ;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00221740; /* jne: not equal / not zero */

loc_00221735: ;
    xmm3 = XMM_SCALAR(MEMF(eax + 8)); /* movss */
    xmm1 = XMM_SCALAR(MEMF(eax)); /* movss */
    goto loc_00221749;

loc_00221740: ;
    xmm3 = XMM_SCALAR(MEMF(eax)); /* movss */
    xmm1 = XMM_SCALAR(MEMF(eax + 8)); /* movss */

loc_00221749: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0022175A; /* jne: not equal / not zero */

loc_0022174E: ;
    xmm0 = XMM_SCALAR(MEMF(eax + 4)); /* movss */
    xmm2 = XMM_SCALAR(MEMF(eax + 0xC)); /* movss */
    goto loc_00221764;

loc_0022175A: ;
    xmm0 = XMM_SCALAR(MEMF(eax + 0xC)); /* movss */
    xmm2 = XMM_SCALAR(MEMF(eax + 4)); /* movss */

loc_00221764: ;
    MEMF(esi + 0x18) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x30) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x34) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x50) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x68) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x6C) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x14) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x4C) = xmm3.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(eax + 8)); /* movss */
    xmm0.f[0] = xmm0.f[0] - MEMF(eax); /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(edi + 0x14); /* mulss */
    edx = ZX16(LO16(ebx));
    xmm1.f[0] = (float)(int32_t)edx; /* cvtsi2ss */
    xmm0.f[0] = xmm0.f[0] * xmm1.f[0]; /* mulss */
    xmm1 = XMM_SCALAR(MEMF(eax + 0xC)); /* movss */
    xmm1.f[0] = xmm1.f[0] - MEMF(eax + 4); /* subss */
    eax = ZX16(MEM16(esp + 0xC));
    xmm2.f[0] = (float)(int32_t)eax; /* cvtsi2ss */
    goto loc_00221850;

loc_002217BD: ;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0xFFFFFFFFu (32-bit) */
    xmm2 = XMM_SCALAR(MEMF(ebp)); /* movss */
    xmm3 = XMM_SCALAR(MEMF(ebp + 4)); /* movss */
    xmm0 = XMM_SCALAR(MEMF(ebp + 8)); /* movss */
    xmm1 = XMM_SCALAR(MEMF(ebp + 0xC)); /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_00221805; /* jne: not equal / not zero */

loc_002217D6: ;
    MEMF(esi + 0x68) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x4C) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x30) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x14) = xmm0.f[0]; /* movss */

loc_002217EA: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0022181B; /* jne: not equal / not zero */

loc_002217EF: ;
    MEMF(esi + 0x18) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x34) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x50) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x6C) = xmm3.f[0]; /* movss */
    goto loc_0022182F;

loc_00221805: ;
    MEMF(esi + 0x68) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x4C) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x30) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x14) = xmm2.f[0]; /* movss */
    goto loc_002217EA;

loc_0022181B: ;
    MEMF(esi + 0x18) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x34) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x50) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x6C) = xmm1.f[0]; /* movss */

loc_0022182F: ;
    edx = ZX16(MEM16(esp + 0xC));
    xmm0.f[0] = xmm0.f[0] - xmm2.f[0]; /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(edi + 0x14); /* mulss */
    ecx = ZX16(LO16(ebx));
    xmm2.f[0] = (float)(int32_t)ecx; /* cvtsi2ss */
    xmm0.f[0] = xmm0.f[0] * xmm2.f[0]; /* mulss */
    xmm1.f[0] = xmm1.f[0] - xmm3.f[0]; /* subss */
    xmm2.f[0] = (float)(int32_t)edx; /* cvtsi2ss */

loc_00221850: ;
    eax = MEM32(esp + 0x18);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    xmm1.f[0] = xmm1.f[0] * MEMF(edi + 0x18); /* mulss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x43B494); /* mulss */
    xmm1.f[0] = xmm1.f[0] * xmm2.f[0]; /* mulss */
    if (CMP_EQ(_fa, _fb)) goto loc_0022189B; /* je: equal / zero */

loc_00221869: ;
    ecx = MEM32(eax);
    fp_push((double)SMEM32(eax)); /* fild */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_00221877; /* jge: greater or equal (signed >=) */

loc_00221871: ;
    fp_top() = RECOMP_FP_PC(fp_top() + MEMF(0x4148E4)); /* fadd dword ptr [0x4148e4] */

loc_00221877: ;
    edx = MEM32(eax + 4);
    MEMF(esp + 0xC) = (float)fp_top(); fp_pop(); /* fstp */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0 (32-bit) */
    fp_push((double)SMEM32(eax + 4)); /* fild */
    if (CMP_GE(_fas, _fbs)) goto loc_0022188B; /* jge: greater or equal (signed >=) */

loc_00221885: ;
    fp_top() = RECOMP_FP_PC(fp_top() + MEMF(0x4148E4)); /* fadd dword ptr [0x4148e4] */

loc_0022188B: ;
    xmm0 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    MEMF(esp + 0x10) = (float)fp_top(); fp_pop(); /* fstp */
    xmm1 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */

loc_0022189B: ;
    xmm6 = XMM_ZERO(); /* xorps self = zero */
    _fca = xmm6.f[0]; _fcb = xmm0.f[0]; /* comiss */
    if ((_fca >= _fcb)) goto loc_00221C61; /* jae: above or equal (unsigned >=) (xmm6.f[0] vs xmm0.f[0]) */

loc_002218A7: ;
    _fca = xmm6.f[0]; _fcb = xmm1.f[0]; /* comiss */
    if ((_fca >= _fcb)) goto loc_00221C61; /* jae: above or equal (unsigned >=) (xmm6.f[0] vs xmm1.f[0]) */

loc_002218B0: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(eax, MEM8(edi + 0xA));
    eax = eax & 0xF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    if ((_fa == 0)) goto loc_002218EE; /* je: equal / zero */

loc_002218BD: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_002218D5; /* je: equal / zero */

loc_002218C0: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    xmm3 = XMM_SCALAR(MEMF(0x4148C0)); /* movss */
    if ((_fa != 0)) goto loc_00221918; /* jne: not equal / not zero */

loc_002218CB: ;
    xmm4.f[0] = xmm4.f[0] - xmm0.f[0]; /* subss */
    xmm4.f[0] = xmm4.f[0] - xmm3.f[0]; /* subss */
    goto loc_002218FE;

loc_002218D5: ;
    xmm2 = XMM_SCALAR(MEMF(0x4148C0)); /* movss */
    xmm3 = xmm0; /* movaps */
    xmm3.f[0] = xmm3.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] - xmm3.f[0]; /* subss */
    xmm4.f[0] = xmm4.f[0] - xmm2.f[0]; /* subss */
    goto loc_002218F6;

loc_002218EE: ;
    xmm4.f[0] = xmm4.f[0] - MEMF(0x4148C0); /* subss */

loc_002218F6: ;
    xmm3 = XMM_SCALAR(MEMF(0x4148C0)); /* movss */

loc_002218FE: ;
    xmm2 = xmm4; /* movaps */
    xmm2.f[0] = xmm2.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi) = xmm4.f[0]; /* movss */
    MEMF(esi + 0x1C) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x38) = xmm4.f[0]; /* movss */
    MEMF(esi + 0x54) = xmm2.f[0]; /* movss */

loc_00221918: ;
    eax = ZX8(MEM8(edi + 0xA));
    eax = eax >> 4;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    if ((_fa == 0)) goto loc_0022193B; /* je: equal / zero */

loc_00221924: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_00221930; /* je: equal / zero */

loc_00221927: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_0022195A; /* jne: not equal / not zero */

loc_0022192A: ;
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    goto loc_0022193B;

loc_00221930: ;
    xmm0 = xmm1; /* movaps */
    xmm0.f[0] = xmm0.f[0] * xmm3.f[0]; /* mulss */
    xmm5.f[0] = xmm5.f[0] - xmm0.f[0]; /* subss */

loc_0022193B: ;
    xmm5.f[0] = xmm5.f[0] - xmm3.f[0]; /* subss */
    xmm0 = xmm5; /* movaps */
    MEMF(esi + 4) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x20) = xmm0.f[0]; /* movss */
    xmm0.f[0] = xmm0.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi + 0x3C) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x58) = xmm0.f[0]; /* movss */

loc_0022195A: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    MEMF(esi + 8) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x24) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x40) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x5C) = xmm6.f[0]; /* movss */
    MEMF(esi + 0xC) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x44) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x60) = xmm0.f[0]; /* movss */
    eax = ZX8(MEM8(edi + 0x2B));
    MEM32(esp + 0x10) = eax;
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x20)); /* fmul dword ptr [edi + 0x20] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B498)); /* fmul dword ptr [0x43b498] */
    PUSH32(esp, 0x002219A4u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_002219A4: ;
    ecx = ZX8(MEM8(edi + 0x2A));
    MEM32(esp + 0x10) = ecx;
    ebx = eax;
    ebx = ebx << 8;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x1C)); /* fmul dword ptr [edi + 0x1c] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B49C)); /* fmul dword ptr [0x43b49c] */
    PUSH32(esp, 0x002219C3u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_002219C3: ;
    edx = ZX8(MEM8(edi + 0x29));
    MEM32(esp + 0x10) = edx;
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx | eax;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    ebx = ebx << 8;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x1C)); /* fmul dword ptr [edi + 0x1c] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B49C)); /* fmul dword ptr [0x43b49c] */
    PUSH32(esp, 0x002219E7u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_002219E7: ;
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx | eax;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    eax = MEM32(edi + 0x28);
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx << 8;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    MEM32(esp + 0x10) = eax;
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    if (CMP_GE(_fas, _fbs)) goto loc_00221A0B; /* jge: greater or equal (signed >=) */

loc_00221A05: ;
    fp_top() = RECOMP_FP_PC(fp_top() + MEMF(0x4148E4)); /* fadd dword ptr [0x4148e4] */

loc_00221A0B: ;
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x1C)); /* fmul dword ptr [edi + 0x1c] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B49C)); /* fmul dword ptr [0x43b49c] */
    PUSH32(esp, 0x00221A19u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_00221A19: ;
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx | eax;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    ecx = ebx;
    edx = ebx;
    MEM32(esi + 0x10) = ebx;
    MEM32(esi + 0x2C) = ebx;
    MEM32(esi + 0x48) = ecx;
    MEM32(esi + 0x64) = edx;
    xmm0 = XMM_SCALAR(MEMF(edi + 0x24)); /* movss */
    _fca = xmm0.f[0]; _fcb = MEMF(0x414904); /* comiss */
    if ((_fca > _fcb)) goto loc_00221A50; /* ja: above (unsigned >) (xmm0.f[0] vs MEMF(0x414904)) */

loc_00221A3E: ;
    xmm0 = XMM_SCALAR(MEMF(0x414980)); /* movss */
    _fca = xmm0.f[0]; _fcb = MEMF(edi + 0x24); /* comiss */
    if ((_fca <= _fcb || (_fca != _fca || _fcb != _fcb))) goto loc_00221C23; /* jbe: below or equal (unsigned <=) (xmm0.f[0] vs MEMF(edi + 0x24)) */

loc_00221A50: ;
    fp_push(MEMF(edi + 0x24)); /* fld float */
    ecx = ZX8(MEM8(edi + 0xA));
    { double _t = fp_top(); fp_push(_t); } /* fld st(0) */
    eax = ecx;
    fp_top() = sin(fp_top()); /* fsin */
    eax = eax & 0xF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    MEMF(esp + 0x10) = (float)fp_top(); fp_pop(); /* fstp */
    fp_top() = cos(fp_top()); /* fcos */
    MEMF(esp + 0xC) = (float)fp_top(); fp_pop(); /* fstp */
    if ((_fa == 0)) goto loc_00221A93; /* je: equal / zero */

loc_00221A6F: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_00221A7C; /* je: equal / zero */

loc_00221A72: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_00221A99; /* jne: not equal / not zero */

loc_00221A75: ;
    xmm1 = XMM_SCALAR(MEMF(esi + 0x1C)); /* movss */
    goto loc_00221A9F;

loc_00221A7C: ;
    xmm1 = XMM_SCALAR(MEMF(esi + 0x1C)); /* movss */
    xmm1.f[0] = xmm1.f[0] - MEMF(esi); /* subss */
    xmm1.f[0] = xmm1.f[0] * MEMF(0x4148C0); /* mulss */
    xmm1.f[0] = xmm1.f[0] + MEMF(esi); /* addss */
    goto loc_00221A9F;

loc_00221A93: ;
    xmm1 = XMM_SCALAR(MEMF(esi)); /* movss */
    goto loc_00221A9F;

loc_00221A99: ;
    xmm1 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */

loc_00221A9F: ;
    ecx = ecx >> 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    ecx = ecx - 0;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    if ((_fa == 0)) goto loc_00221ACD; /* je: equal / zero */

loc_00221AA7: ;
    ecx--;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_00221AB4; /* je: equal / zero */

loc_00221AAA: ;
    ecx--;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_00221AD4; /* jne: not equal / not zero */

loc_00221AAD: ;
    xmm0 = XMM_SCALAR(MEMF(esi + 0x3C)); /* movss */
    goto loc_00221ADA;

loc_00221AB4: ;
    xmm0 = XMM_SCALAR(MEMF(esi + 0x3C)); /* movss */
    xmm0.f[0] = xmm0.f[0] - MEMF(esi + 4); /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x4148C0); /* mulss */
    xmm0.f[0] = xmm0.f[0] + MEMF(esi + 4); /* addss */
    goto loc_00221ADA;

loc_00221ACD: ;
    xmm0 = XMM_SCALAR(MEMF(esi + 4)); /* movss */
    goto loc_00221ADA;

loc_00221AD4: ;
    xmm0 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */

loc_00221ADA: ;
    xmm3 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm2 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */
    xmm5 = XMM_SCALAR(MEMF(esi)); /* movss */
    xmm6 = XMM_SCALAR(MEMF(esi + 4)); /* movss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    xmm4 = xmm6; /* movaps */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm6.f[0] = xmm6.f[0] * xmm3.f[0]; /* mulss */
    xmm7 = xmm5; /* movaps */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] + xmm7.f[0]; /* addss */
    xmm4.f[0] = xmm4.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi) = xmm4.f[0]; /* movss */
    xmm4 = XMM_ZERO(); /* xorps self = zero */
    xmm7 = xmm4; /* movaps */
    xmm7.f[0] = xmm7.f[0] - xmm5.f[0]; /* subss */
    xmm5 = XMM_SCALAR(MEMF(esi + 0x1C)); /* movss */
    xmm7.f[0] = xmm7.f[0] + xmm6.f[0]; /* addss */
    xmm6 = XMM_SCALAR(MEMF(esi + 0x20)); /* movss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    MEMF(esp + 0xC) = xmm6.f[0]; /* movss */
    xmm6.f[0] = xmm6.f[0] * xmm2.f[0]; /* mulss */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm7.f[0] = xmm7.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 4) = xmm7.f[0]; /* movss */
    xmm7 = xmm5; /* movaps */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm7.f[0]; /* addss */
    xmm6.f[0] = xmm6.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi + 0x1C) = xmm6.f[0]; /* movss */
    xmm6 = xmm4; /* movaps */
    xmm6.f[0] = xmm6.f[0] - xmm5.f[0]; /* subss */
    xmm5 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm5.f[0]; /* addss */
    xmm5 = XMM_SCALAR(MEMF(esi + 0x38)); /* movss */
    xmm6.f[0] = xmm6.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 0x20) = xmm6.f[0]; /* movss */
    xmm6 = XMM_SCALAR(MEMF(esi + 0x3C)); /* movss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    MEMF(esp + 0xC) = xmm6.f[0]; /* movss */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm6.f[0] = xmm6.f[0] * xmm2.f[0]; /* mulss */
    xmm7 = xmm5; /* movaps */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm7.f[0]; /* addss */
    xmm6.f[0] = xmm6.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi + 0x38) = xmm6.f[0]; /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm6 = xmm4; /* movaps */
    xmm6.f[0] = xmm6.f[0] - xmm5.f[0]; /* subss */
    xmm5 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm5.f[0]; /* addss */
    xmm5 = XMM_SCALAR(MEMF(esi + 0x54)); /* movss */
    xmm6.f[0] = xmm6.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 0x3C) = xmm6.f[0]; /* movss */
    xmm6 = XMM_SCALAR(MEMF(esi + 0x58)); /* movss */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    MEMF(esp + 0xC) = xmm6.f[0]; /* movss */
    xmm7 = xmm5; /* movaps */
    xmm6.f[0] = xmm6.f[0] * xmm2.f[0]; /* mulss */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm7.f[0]; /* addss */
    xmm6.f[0] = xmm6.f[0] + xmm1.f[0]; /* addss */
    xmm1 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] - xmm5.f[0]; /* subss */
    xmm1.f[0] = xmm1.f[0] * xmm3.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] + xmm1.f[0]; /* addss */
    xmm4.f[0] = xmm4.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 0x54) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x58) = xmm4.f[0]; /* movss */

loc_00221C23: ;
    edi = MEM32(edi);
    eax = edi + -263;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(7) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 7 (32-bit) */
    if (CMP_A(_fa, _fb)) goto loc_00221C55; /* ja: above (unsigned >) */

loc_00221C30: ;
    eax = ZX8(MEM8(eax + 0x221C74));
    { uint32_t _jt = MEM32(eax * 4 + 0x221C6C); /* switch: 2 entries, 2 targets */
    if (_jt == 0x00221C3Eu) goto loc_00221C3E;
    if (_jt == 0x00221C50u) goto loc_00221C50;
    g_seh_ebp = ebp; RECOMP_ITAIL(_jt); return; }

loc_00221C3E: ;
    ecx = MEM32(esi + 0x38);
    POP32(esp, edi);
    POP32(esp, ebp);
    MEM32(esi + 0x54) = ecx;
    eax = 1;
    POP32(esp, ebx);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

loc_00221C50: ;
    edx = MEM32(esi + 0x1C);
    MEM32(esi) = edx;

loc_00221C55: ;
    POP32(esp, edi);
    POP32(esp, ebp);
    eax = 1;
    POP32(esp, ebx);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

loc_00221C61: ;
    POP32(esp, edi);
    POP32(esp, ebp);
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    POP32(esp, ebx);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

    #undef fp_push
    #undef fp_pop
    #undef fp_top
    #undef fp_st
    #undef fp_st1
}


/* Text in the game's own menu letters as a premultiplied BGRA picture (src/fps_text.c, the frame counter): white,
 * with the soft dark shadow down and right the game's text has, the capital cap pixels tall. 0 while the font is
 * not loaded. */
int ngb_game_text_picture(const char *s, float cap, uint32_t *out, int maxw, int maxh, int *ow, int *oh)
{
    float cell[4];
    if (!game_font_ready() || glyph('H', cell) < 0 || cap < 4)
        return 0;
    float px = cap / 0.66f, k = cap / s_cap_h;        /* (game_text's scale: the capital px * 0.66 tall) */
    int shadow = cap >= 18 ? 2 : 1, pad = (int)ceilf(cap * 0.2f) + shadow + 2;
    float base = pad + (s_cap_top + s_cap_h) * k;
    int w = (int)ceilf(game_text(NULL, 0, 0, s, px, 1.0f, 0, 0)) + 2 * pad;
    int h = (int)ceilf(base + (cell[3] - cell[1] - s_cap_top - s_cap_h) * k) + pad;
    if (w > maxw) w = maxw;
    if (h > maxh) h = maxh;
    uint8_t *m = calloc((size_t)w * h, 1);
    float *sh = malloc(sizeof *sh * w * h);
    if (!m || !sh) {
        free(m);
        free(sh);
        return 0;
    }
    game_text(m, w, h, s, px, 1.0f, (float)pad, base);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            sh[y * w + x] = x >= shadow && y >= shadow ? m[(y - shadow) * w + x - shadow] / 255.0f : 0;
    box_blur(sh, w, h, shadow);
    for (int i = 0; i < w * h; i++) {
        float a = m[i] / 255.0f, s2 = fminf(sh[i] * 1.6f, 1.0f) * 0.9f, oa = a + s2 * (1 - a);
        uint32_t white = (uint32_t)lroundf(a * 255);       /* premultiplied: the shadow adds no colour */
        out[i] = (uint32_t)lroundf(oa * 255) << 24 | white << 16 | white << 8 | white;
    }
    free(sh);
    free(m);
    *ow = w;
    *oh = h;
    return 1;
}
