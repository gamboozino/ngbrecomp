/*
 * settings_def.h -- single source of truth for setting IDs and menu metadata.
 *
 * Shared by src/ingame_menu.c (ngb_pc_setting / ngb_pc_set_setting),
 * src/pause_tab.c (pause menu Settings tab), and src/pc_menu.c (RECOMP SETTINGS).
 */
#ifndef NGB_SETTINGS_DEF_H
#define NGB_SETTINGS_DEF_H

typedef enum NgbSettingId {
    NGB_SET_RENDER          = 0,
    NGB_SET_TEXTURE         = 1,
    NGB_SET_SHADOW          = 2,
    NGB_SET_DISPLAY         = 3,
    NGB_SET_VSYNC           = 4,
    NGB_SET_FPS             = 5,
    NGB_SET_WINDOW          = 6,
    NGB_SET_ASPECT          = 7,
    NGB_SET_SKIP            = 8,
    NGB_SET_LAUNCHER        = 9,
    NGB_SET_MSAA            = 10,
    NGB_SET_HEALTH          = 11,
    NGB_SET_NINPO           = 12,
    NGB_SET_ESSENCE         = 13,
    NGB_SET_ALLDIFF         = 14,
    NGB_SET_SCARABS         = 15,
    NGB_SET_ALLCOST         = 16,
    NGB_SET_EXTRACOST       = 17,  /* pause_tab: Extra Costume; ingame_menu: movie_43 */
    NGB_SET_GLOW            = 18,
    NGB_SET_QUICKFREEZE     = 19,
    NGB_SET_QUICKSCALE      = 20,
    NGB_SET_INFITEMS        = 21,
    NGB_SET_INFAMMO         = 22,
    NGB_SET_POSAUDIO        = 23,
    NGB_SET_HUD             = 24,
    NGB_SET_AUDIOOUT        = 25,
    NGB_SET_MISSIONS        = 26,
    NGB_SET_ARCADE          = 27,
    NGB_SET_MOVIES          = 28,
    NGB_SET_LOADDETAIL      = 29,
    NGB_SET_RTHREAD         = 30,
    NGB_SET_INTERCEPT       = 31,
    NGB_SET_ALLWEAP         = 32,
    NGB_SET_ESSCHARGE       = 33,
    NGB_SET_CUTSKIP         = 34,
    NGB_SET_GPUDRV          = 35,
    NGB_SET_RESPONSIVE      = 36,
    NGB_SET_ALLARM          = 37,
    NGB_SET_ALLSCROLL       = 38,
    NGB_SET_ONEHIT          = 39,
    NGB_SET_INSTANT         = 40,
    NGB_SET_HUDSTYLE        = 41,
    NGB_SET_HUDASPECT       = 42,
    NGB_SET_TALISMAN        = 43,
    NGB_SET_CROSSHAIR       = 44,
    NGB_SET_INTERP          = 45,
    NGB_SET_CHEATS_UNLOCKED = 46,
    NGB_SET_SHURIKEN        = 47,
    /* 48 was the touch controls' layout (two of them, before their editor) */
    NGB_SET_TOUCH_OPACITY   = 49,
    NGB_SET_TOUCH_AUTOHIDE  = 50,
    NGB_SET_FOV             = 51,
    NGB_SET_BOSSNAMES       = 52,
    NGB_SET_MENUASPECT      = 53,
    NGB_SET_SKIPDEATH       = 54,
    NGB_SET_AUTOCHAPTER     = 55,
    NGB_SET_MOUSE_BOW_AIM   = 56,
    NGB_SET_AUTOGUARD       = 57,
    NGB_SET_KEEP60          = 58,
    NGB_SET_RSTICK_BOW_AIM  = 59,
    NGB_SET_MUSICVOL        = 60,
    NGB_SET_SEVOL           = 61,
    NGB_SET_VOICEVOL        = 62,
    NGB_SET_TEXPACK         = 63,
    NGB_SET_MONITOR         = 64,
    NGB_SET_FRAMERATE       = 65,
    NGB_SET_VFRLIMIT        = 66,
    NGB_SET_MENURES         = 67,
    NGB_SET_BUTTONRES       = 68,
    NGB_SET_AIM_TOGGLE      = 69,
    NGB_SET_AIR_CENTER      = 70,
    NGB_SET_COUNT           = 71
} NgbSettingId;

/*
 * Menu labels and help text for settings shown in the pause menu's Settings tab
 * (and referenced by ID). Each entry is X(id, label, help).
 * Designated initializers ([id] = ...) keep indices locked to NgbSettingId
 * with zero positional drift.
 */
#define NGB_SETTINGS_MENU_TABLE(X) \
    X(NGB_SET_RENDER,      "Render Resolution",       "Draws the game at a multiple of the console's resolution.") \
    X(NGB_SET_TEXTURE,     "Anisotropic Filtering",   "Keeps textures sharp at an angle. Off: the console's filtering.") \
    X(NGB_SET_SHADOW,      "Shadow Resolution",       "The detail of the characters' shadows; 1x is the console's.") \
    X(NGB_SET_DISPLAY,     "Display",                 "A window, the whole screen, or a window without a frame.") \
    X(NGB_SET_MONITOR,     "Monitor",                 "The display the game goes to. Auto: the desktop chooses. On Wayland, Fullscreen and Borderless only.") \
    X(NGB_SET_VSYNC,       "V-Sync",                  "No tearing. Mailbox: least delay. FIFO: steadiest. Adaptive: a late frame goes at once.") \
    X(NGB_SET_FPS,         "FPS Counter",             "Frames per second, in the corner of the screen.") \
    X(NGB_SET_WINDOW,      "Window Size",             "The size of the window when not full screen.") \
    X(NGB_SET_ASPECT,      "Aspect Ratio",            "The shape of the picture and the window sizes offered.") \
    X(NGB_SET_SKIP,        "Skip Intros",             "Starts at the title screen. From the next start.") \
    X(NGB_SET_LAUNCHER,    "Settings at Startup",     "The settings screen before the game. From the next start.") \
    X(NGB_SET_MSAA,        "Anti-Aliasing (MSAA)",    "Smooths the edges of the 3D: 2x to 8x samples a pixel.") \
    X(NGB_SET_HEALTH,      "Infinite Health",         "Ryu's health stays full. For this session only.") \
    X(NGB_SET_NINPO,       "Infinite Ninpo",          "Ninpo is always ready. For this session only.") \
    X(NGB_SET_ESSENCE,     "Infinite Essence",        "As much essence as can be held. For this session only.") \
    X(NGB_SET_ALLDIFF,     "All Difficulties",        "Every difficulty at New Game, Ninja Dog to Master Ninja.") \
    X(NGB_SET_SCARABS,     "Golden Scarabs",          "All 50: Muramasa gives every reward. For this session only.") \
    X(NGB_SET_ALLCOST,     "All Costumes",            "Every costume at the Costume Selection, and three it never offers.") \
    X(NGB_SET_EXTRACOST,   "Extra Costume",           "Costumes in the game it never offers. From the next area.") \
    X(NGB_SET_GLOW,        "Bloom",                   "The game's glow around bright things, steady and even at any resolution.") \
    X(NGB_SET_QUICKFREEZE, "Quick Menu Pause",        "The game pauses while the quick menu is open (once Ryu's action ends).") \
    X(NGB_SET_QUICKSCALE,  "Quick Menu",              "A d-pad menu of weapons, Ninpo and items (Up and Down open it), at this size.") \
    X(NGB_SET_INFITEMS,    "Infinite Items",          "Healing items, talismans and jewels are not used up. For this session only.") \
    X(NGB_SET_INFAMMO,     "Infinite Projectiles",    "Shuriken, smoke bombs, arrows and spears are not used up. For this session only.") \
    X(NGB_SET_POSAUDIO,    "Positional Audio",        "Sounds placed around you. Console: as on the Xbox. Mixed: brighter, easier to place. Clear: by level only.") \
    X(NGB_SET_HUD,         "HUD",                     "The health and Ninpo bar, weapons and the rest drawn over play. Off: a clear screen.") \
    X(NGB_SET_AUDIOOUT,    "Audio Output",            "Speakers. Auto: 5.1 when the output device has 5.1 or 7.1 channels, else stereo. Needs a restart of the game.") \
    X(NGB_SET_MISSIONS,    "Missions",                "MISSIONS in the main menu without earning it.") \
    X(NGB_SET_ARCADE,      "Arcade Ninja Gaiden",     "ARCADE NINJA GAIDEN in the main menu without earning it.") \
    X(NGB_SET_MOVIES,      "Movie Theater",           "MOVIE THEATER in the main menu without earning it.") \
    X(NGB_SET_LOADDETAIL,  "Lower Detail Under Load", "Eases off detail when busy, as on the Xbox; Ryu's shadow may flicker.") \
    X(NGB_SET_RTHREAD,     "Multithreaded Renderer",  "Drawing on a thread of its own, for slower CPUs. Needs restart.") \
    X(NGB_SET_INTERCEPT,   "Intercept",               "Tap guard as a hit lands to turn it aside (the Hurricane Pack's move Black left out).") \
    X(NGB_SET_ALLWEAP,     "All Weapons",             "Every weapon, at Level 1 or at its highest level, with its ammunition. Turned off, they are taken back.") \
    X(NGB_SET_ESSCHARGE,   "Essence-Only Charging",   "Holding attack no longer charges an Ultimate Technique: only absorbing essence does.") \
    X(NGB_SET_CUTSKIP,     "Skip Any Cutscene",       "Start skips any movie or in-game cutscene, watched before or not. Off: as on the Xbox.") \
    X(NGB_SET_GPUDRV,      "GPU Driver",              "Phone: the phone's own Vulkan driver. Turnip: Mesa's, built into the app. Needs a restart of the game.") \
    X(NGB_SET_RESPONSIVE,  "Responsive Menus",        "Start at the title, in a cutscene's opening wait and after equipping in the pause menu works at once.") \
    X(NGB_SET_ALLARM,      "All Armlets",             "Every armlet and band. Turned off, they are taken back.") \
    X(NGB_SET_ALLSCROLL,   "All Scrolls",             "The Izuna Drop, Counter Attack and Guillotine Throw scrolls. Turned off, they are taken back.") \
    X(NGB_SET_ONEHIT,      "One Hit Kill",            "Any hit that hurts an enemy or a boss kills it. For this session only.") \
    X(NGB_SET_INSTANT,     "Instant Charge",          "Ultimate Techniques charge at once, to the strongest the weapon has. For this session only.") \
    X(NGB_SET_HUDSTYLE,    "HUD Style",               "Compact: the health bar, weapon and karma window smaller and nearer the screen's corners.") \
    X(NGB_SET_HUDASPECT,   "HUD Aspect",              "Corrected: the HUD in its own shape on a wide screen, not stretched across it.") \
    X(NGB_SET_TALISMAN,    "Talisman of Rebirth",     "Off: a Talisman of Rebirth is never used; at no health Ryu dies, the talismans kept.") \
    X(NGB_SET_CROSSHAIR,   "Bow Crosshair",           "On: a dot in the middle of the screen while aiming a bow in first person.") \
    X(NGB_SET_FRAMERATE,   "Frame Rate",              "Experimental. Above the game's 60. 120 FPS: on 120 Hz and up. Variable: the display's rate, from 70 Hz.") \
    X(NGB_SET_VFRLIMIT,    "VFR FPS Limit",           "The most pictures a second with Frame Rate on Variable.") \
    X(NGB_SET_INTERP,      "Frame Interpolation",     "Experimental. Pictures between the game's frames, on a 120 Hz or faster display.") \
    X(NGB_SET_SHURIKEN,    "Shuriken Icon",           "On: the HUD shows the Shuriken or Windmill Shuriken when one is equipped.") \
    X(NGB_SET_FOV,         "Field of View",           "How much the camera shows in play, from top to bottom. 50 is the game's own (Original); the cutscenes keep it.") \
    X(NGB_SET_BOSSNAMES,   "Boss Names",              "The boss's name by its health bar in a boss fight: over its middle or at its left.") \
    X(NGB_SET_MENUASPECT,  "Menus and Screens",       "Corrected: the menus, chapter cards and other full screens in their own 3:2 shape on a wide screen, the sides filled.") \
    X(NGB_SET_SKIPDEATH,   "Skip Death Screen",       "After dying, Continue is chosen at once and the stage starts again.") \
    X(NGB_SET_AUTOCHAPTER, "Auto Chapter Screen",     "The chapter card and the text after loading go on by themselves, without a button.") \
    X(NGB_SET_AUTOGUARD,   "Auto Guard",              "Ryu blocks every hit he could block, as if Block were pressed. For this session only.") \
    X(NGB_SET_KEEP60,      "Keep 60 FPS",             "On: the scenes the game shows at 30 FPS, such as the airship engines' sparks, shown at 60. The game's speed is the same.") \
    X(NGB_SET_MUSICVOL,    "Music Volume",            "Sets the music volume.") \
    X(NGB_SET_SEVOL,       "Sound Effects Volume",    "Sets the sound effects volume.") \
    X(NGB_SET_VOICEVOL,    "Voice Volume",            "Sets the voice volume.") \
    X(NGB_SET_TEXPACK,     "Texture Packs",           "Uses custom textures from the textures folder. Off: the game's original textures.") \
    X(NGB_SET_MENURES,     "Menu Resolution",         "The plates and bars of the pause menu's Settings and Exit pages. High: sharper, or your texture pack's.") \
    X(NGB_SET_BUTTONRES,   "Button Resolution",       "Original: the button prompts as sharp as the game's own. High: drawn sharper, the Xbox buttons too.")

#endif
