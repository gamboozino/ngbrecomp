/*
 * launcher.h -- the settings screen shown before the game, and the settings
 * file behind it ($XDG_CONFIG_HOME/NinjaGaidenBlack/settings.ini).
 */
#ifndef NGB_LAUNCHER_H
#define NGB_LAUNCHER_H
#include <stddef.h>

enum { ASPECT_4_3, ASPECT_16_9, ASPECT_16_10, ASPECT_21_9, ASPECT_32_9, ASPECT_COUNT };

typedef struct NgbSettings {
    int aspect;          /* ASPECT_* */
    int width, height;   /* window size */
    int fullscreen;
    int scale;           /* render scale 1..10 */
    int vsync;
    int show_fps;        /* frame rate and frame time overlay */
    int anisotropy;      /* 0 the console's texture filtering; 2, 4, 8, 16 trilinear + anisotropic */
    int msaa;            /* MSAA samples: 1 (off), 2, 4, 8 */
    int shadow_scale;    /* shadow map resolution multiple: 1, 2, 4 or 8 */
    int quick_menu_freeze; /* pause gameplay while the D-pad carousel is open */
    int quick_menu_scale;  /* whole menu size: 100..10 in tens; 0 disables it */
    int skip_intro;
    int show_launcher;   /* show the settings screen at startup */
    int all_difficulties;
    int all_costumes;       /* every costume at New Game's Costume Selection */
    int unlock[3];          /* the main menu's MISSIONS, ARCADE NINJA GAIDEN and MOVIE THEATER (src/cheats.c) */
    int movie_43;           /* the game's Movie Display Ratio 4:3 (kept here: src/pc_menu.c) */
    int positional_audio;   /* 3D sounds placed left and right (#30): 0 off, 1 the HRTF filters, 2 panning only (#86), 3 both mixed (#126) */
    int show_hud;           /* the in-play HUD (src/hud.c, #80) */
    int hud_style;          /* Display > HUD Style: 0 as the game draws it, 1 Compact (src/d3d/vk/backend.cpp, #121) */
    int talisman;           /* Gameplay > Talisman of Rebirth: 1 used as Ryu dies (the game's), 0 never (src/cheats.c) */
    int frame_rate;         /* Display > Frame Rate: 0 60 FPS, 1 120 FPS (Fixed), 2 Variable (VFR); excludes frame_interp */
    int vfr_fps_limit;      /* Display > VFR FPS Limit: 0 Match Refresh, 1 120 FPS */
    int frame_interp;       /* Graphics > Frame Interpolation (src/d3d/gpu/threaded.cpp, #226): 0 off, 1 Full Rate, 2 Half Rate, 3 2x */
    int text_language;      /* settings.ini text_language (no menu, #236): 0 auto (the system's language), 1 English, 2 Japanese */
    int bow_crosshair;      /* Gameplay > Bow Crosshair: a dot in the middle while aiming a bow in first person (src/camera.c, #228) */
    int touch_opacity;      /* Android: the touch controls' opacity, percent, 30..100 (their button, #285) */
    int touch_autohide;     /* Android: 1 the touch controls hidden when untouched 3 s (their button, #285) */
    int gpu_driver;         /* Android: Graphics > GPU Driver, 0 the phone's own, 1 Turnip; read only where both work
                             * (src/android_gpu.c), at the next start */
    int fov;                /* Display > Field of View: the vertical one in play, degrees; 0 the game's own 50 (src/pc_menu.c) */
    int menu_aspect;        /* Display > Menus and Screens: 0 stretched as the game's widescreen mode draws them, 1 at 3:2
                             * with the bars filled (#301: ngb_menu_box, src/pc_menu.c) */
    int keep_60fps;         /* Display > Keep 60 FPS: the scenes the game shows at 30 FPS shown at 60 (src/keep_60fps.c, #193) */
    int boss_names;         /* Display > Boss Names: 0 off, 1 centred over the boss's bar, 2 at its left (src/hud.c) */
    int right_stick_bow_aim; /* Controls > Right Stick Aims the Bow: the right stick turns a bow's first-person aim too (src/camera.c, #140) */
    int air_center;          /* Controls > Center Camera in the Air (src/camera.c, #383) */
    int aim_bow_toggle;      /* Controls > Toggle Aim Bow: a press of Aim Bow aims, another stops (src/bindings.c, #384) */
    int mouse_bow_aim;      /* Controls > Mouse Aims the Bow: the mouse turns a bow's first-person aim itself (src/camera.c, #218) */
    int shuriken_icon;      /* Gameplay > Shuriken Icon: the HUD's projectile box for the Shuriken and Windmill Shuriken too (src/hud.c, #276) */
    int skip_death_screen;  /* Gameplay > Skip Death Screen: GAME OVER's waits cut short, the text card after Continue goes on (src/death_screen.c, #283) */
    int auto_chapter_screen; /* Gameplay > Auto Chapter Screen: the chapter card and the text card after a load go on by themselves (src/death_screen.c, #205) */
    int cheats_unlocked;    /* the Cheats asked for once ("Use cheats?" Yes): until then they stay locked (src/pause_tab.c) */
    int hud_aspect;         /* Display > HUD Aspect: 0 stretched as the game's widescreen mode draws it, 1 its own shape (the renderer narrows only the HUD's elements: src/d3d/vk/backend.cpp, #220 #219) */
    int audio_output;       /* 0 auto (5.1 on a 5.1 or 7.1 device), 1 stereo, 2 5.1 (src/audio/dsound_hle.cpp) */
    int smooth_glow;        /* Bloom: 2 On (#248, #270), 3 Off (src/d3d/vk/glow_options.h; 0 Original and 1 Reduced by NGB_BLOOM only) */
    int menu_high;          /* Graphics > Menu Resolution: 1 High, 0 Original (the pause menu's Settings and Exit pages, #356) */
    int texture_packs;      /* Graphics > Texture Packs: 1 On, 0 Off (#344) */
    int monitor;            /* Display > Monitor: 0 Auto (where the desktop puts the window), n the n-th display (#197) */
    int detail_under_load;  /* the game's own detail lowering when the GPU looks busy (src/d3d/d3d.c, #50, #114) */
    int render_thread;      /* Multithreaded Renderer: drawing on a thread of its own (src/d3d/gpu/threaded.cpp) */
    int intercept;          /* Gameplay > Intercept (src/intercept.c, #109): 0 off, 1 Black's, 2 the Hurricane Pack's */
    int essence_charging;   /* Gameplay > Essence-Only Charging (src/ut_charge.c, #120) */
    int skip_cutscenes;     /* Gameplay > Skip Any Cutscene (src/cutscene_skip.c, #139) */
    int responsive_menus;   /* Gameplay > Responsive Menus (src/responsive.c, #116) */
    /* Hard, Very Hard and Master Ninja offered without clearing the one before */
} NgbSettings;

void ngb_settings_load(NgbSettings *s);
void ngb_settings_defaults(NgbSettings *s);
void ngb_settings_save(const NgbSettings *s);

/* The settings shown on the settings screens, in order: aspect, window
 * size, display, render resolution, anisotropic filtering, MSAA, shadow resolution,
 * V-Sync, FPS counter, skip intros. */
#define NGB_SETTINGS_ITEMS 10
/* Step setting item one way (dir -1/+1); its label and current value. */
void ngb_settings_change(NgbSettings *s, int item, int dir);
void ngb_settings_row_text(const NgbSettings *s, int item, const char **label,
                           char *val, size_t n);

/* V-Sync's values: 0 Off, 1 Mailbox (the newest frame at each refresh: least delay; what Nvidia calls Fast),
 * 2 Adaptive (FIFO relaxed), 3 FIFO (every frame in turn: classic V-Sync). Its name, and the next one the
 * menus step to, in the order Off, Mailbox, FIFO, Adaptive. */
const char *ngb_vsync_name(int v);
int ngb_vsync_step(int v, int dir);

/* The quick menu's size (Gameplay): 25, 50, 75 or 100 percent, or 0 (Off). */
int ngb_quick_scale_value(int v);
int ngb_touch_opacity_value(int v);   /* Touch Opacity: 30..100 in tens */
int ngb_quick_scale_step(int v, int dir);
int ngb_positional_step(int v, int step);   /* src/ingame_menu.c: Positional Audio in the menus' order */
int ngb_glow_step(int v, int step);         /* src/ingame_menu.c: Bloom in the menus' order */

/* The window sizes offered for an aspect ratio, smallest first; the index of
 * the settings' own (-1: none of them). */
int ngb_settings_size_count(int aspect);
void ngb_settings_size_at(int aspect, int i, int *w, int *h);
int ngb_settings_size_index(const NgbSettings *s);
void ngb_settings_snap_size(NgbSettings *s);   /* the nearest size of s's aspect */

/* Width/height of the aspect, for the presenter. */
double ngb_settings_aspect_ratio(const NgbSettings *s);

/* Runs the settings screen in its own window. Returns 1 to start the game,
 * 0 to quit. Saves the settings when the game is started. */
int ngb_launcher_run(NgbSettings *s);

/* The settings the game was started with, for the in-game menu (F1 or
 * Back+Start), which starts from them and changes them. */
void ngb_menu_set_running(const NgbSettings *s);

#endif
