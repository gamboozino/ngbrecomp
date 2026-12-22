/*
 * Touch controls (Android): an original Xbox pad laid over the screen -- the two sticks, the d-pad, A B X Y in
 * their colours, Black and White, the triggers, Back and Start and the stick clicks -- read from the screen's touches and
 * merged into the pad state the keyboard gives (src/keyboard.c, xbox_keyboard_map), which the game reads while
 * no controller is connected. With a controller connected they are hidden and their touches ignored.
 *
 * The picture is made here, at the window's own size (half its size, enlarged by the presenter, blurred every
 * piece: #284; NGB_TOUCH_HALF=1 makes it at half again, to compare), premultiplied BGRA, again whenever something
 * on it changes; the presenter blends it over each frame (xboxrecomp's present_sdl.c, nv2a_overlay_picture). The pieces
 * are made from the game's own button art (src/game_prompts.c: the game's gems, plates and Black and White
 * buttons at touch size, a d-pad drawn in the look of its icon, the sticks' wells; each held piece a picture of
 * its own), and saved in the save folder (<save folder>/touch-art), so a later start shows them from its first
 * frame. On a first start nothing is drawn until they are made (a second or so after the game's textures load).
 * Should they not come -- the game's textures not read after STANDIN_AFTER_MS of frames, or the arcade, which has no game_prompts.c --
 * stand-ins so a phone without a controller still has its controls: Kenney's Mobile Controls (CC0: assets/touch,
 * embedded by CMakeLists.txt) for the sticks and d-pad, the buttons dark discs with their letters in Noto Sans
 * (OFL: launcher_font.h), held: a gold ring round them. Half see-through untouched.
 *
 * Places are in screen heights from the left or right edge or the middle (a tall screen keeps its controls in
 * the corners; a less wide one draws the d-pad and right stick in towards the middle). Each can be moved and
 * resized (the edit button, at the left edge): see "the editor" below.
 *
 * Threads: the touches arrive on Android's UI thread (SDL's event watch, run as they are sent); the pad state
 * is read wherever the input is polled; the picture is made by whichever thread presents (the PFIFO thread or
 * the renderer's), one at a time under the presenter's lock. s_lock keeps the state short-held: the picture is
 * drawn from a copy, outside it.
 * NGB_TOUCH_LOG=1 logs each control a finger lands on.
 */
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>

#include "platform/xbox_winnt.h"
#include "input/xinput_xbox.h"
#include "game_prompts.h"
#include "port.h"

int xbox_InputControllerPresent(void);
void xbox_InputTouchUsed(void);   /* xboxrecomp input/xinput_device.c */
unsigned char *stbi_load_from_memory(const unsigned char *buf, int len, int *x, int *y, int *comp, int req);
void stbi_image_free(void *p);
extern const struct { const char *name; const unsigned char *data; const unsigned int *len; } ngb_touch_pngs[];
extern const int ngb_touch_png_count;   /* (CMakeLists.txt: the stand-in pieces by file name) */
#include "launcher_font.h"              /* (the stand-in buttons' letters) */
/* (weak: the arcade programs, built with this file, have no src/game_prompts.c) */
__attribute__((weak)) const NgbPic *ngb_gp_touch(const char *piece);

enum Kind { BUTTON, STICK, DPAD };
enum Id { LSTICK, RSTICK, DPAD_ID, BA, BB, BX, BY, LB, RB, LT, RT, BACK, START, LS, RS, EDIT, OPACITY, NINPO, WINDJUMP,
           HIDE, NCTRL,
           SMALLER = NCTRL, LARGER, RESET, DONE, NALL };   /* (the editor's own, shown while it is open) */

typedef struct {
    enum Kind kind;
    int edge;            /* x measured from: 0 the left edge, 1 the right, 2 the middle */
    float x, y, r;       /* centre and radius, in screen heights */
    const char *name;    /* (the log's) */
    const char *label;   /* a stand-in button's letters, and their colour */
    uint32_t colour;
    const char *piece;   /* a button's piece made from the game's art (src/game_prompts.c) */
} Ctrl;

/* The places (#285, from a player's own drawings): Block (LT) held by a left finger at the top left, the camera's RT as
 * large at the top right with the camera toggle (RS) under it, the left stick low and large where the thumb rests, the
 * face buttons within the other thumb's reach. Start and Back stay in the middle (#284). Black and White are above the
 * left stick. Ninpo is out to the right below RT, clear of Y (it cancels most attacks: a near miss of Y was a Ninpo),
 * X+A low, left of X and below the right stick; both as large as the face buttons. */
static const Ctrl s_ctrl[NALL] = {
    [LSTICK]  = { STICK,  0, 0.43f, 0.72f, 0.17f, "left stick", NULL, 0, NULL },
    [RSTICK]  = { STICK,  1, 0.82f, 0.66f, 0.09f, "right stick", NULL, 0, NULL },   /* (only the camera out of a
                                                       fight: its ring small, its knob larger: KNOB) */
    [DPAD_ID] = { DPAD,   0, 0.74f, 0.84f, 0.12f, "d-pad", NULL, 0, NULL },
    [BA]      = { BUTTON, 1, 0.36f, 0.83f, 0.075f, "A", "A", 0x7CC84E, "button_a" },
    [BB]      = { BUTTON, 1, 0.24f, 0.71f, 0.07f,  "B", "B", 0xE8574F, "button_b" },
    [BX]      = { BUTTON, 1, 0.48f, 0.71f, 0.075f, "X", "X", 0x4C9BEA, "button_x" },
    [BY]      = { BUTTON, 1, 0.36f, 0.59f, 0.075f, "Y", "Y", 0xF2C83A, "button_y" },
    [LB]      = { BUTTON, 0, 0.17f, 0.35f, 0.05f,  "LB", "LB", 0xE6E6E6, "button_black" },
    [RB]      = { BUTTON, 0, 0.30f, 0.35f, 0.05f,  "RB", "RB", 0xE6E6E6, "button_white" },
    [LT]      = { BUTTON, 0, 0.24f, 0.15f, 0.10f,  "LT", "LT", 0xE6E6E6, "trigger_l" },
    [RT]      = { BUTTON, 1, 0.24f, 0.15f, 0.10f,  "RT", "RT", 0xE6E6E6, "trigger_r" },   /* (LT's place and size,
                                                       from the other edge) */
    [BACK]    = { BUTTON, 2, -0.085f, 0.89f, 0.055f, "BACK", "BACK", 0xE6E6E6, "back" },   /* (off the gesture bar, */
    [START]   = { BUTTON, 2, 0.085f, 0.89f, 0.055f, "START", "START", 0xE6E6E6, "start" },   /* near each other: both
                                                       pressed at once for a reset, #284) */
    [LS]      = { BUTTON, 0, 0.09f, 0.90f, 0.04f,  "LS", "LS", 0xE6E6E6, "click_l" },
    [RS]      = { BUTTON, 1, 0.09f, 0.30f, 0.045f, "RS", "RS", 0xE6E6E6, "click_r" },
    [EDIT]    = { BUTTON, 0, 0.05f, 0.41f, 0.035f, "edit", "EDIT", 0xE6E6E6, "edit" },   /* the editor opened */
    [OPACITY] = { BUTTON, 0, 0.05f, 0.52f, 0.035f, "opacity", "%", 0xE6E6E6, "opacity" },   /* how solid the
                                                       controls are drawn, a step each tap (#285) */
    /* two buttons in one touch (#285) */
    [NINPO]    = { BUTTON, 1, 0.26f, 0.42f, 0.075f, "Y+B", "Y+B", 0xE6E6E6, "ninpo" },
    [WINDJUMP] = { BUTTON, 1, 0.63f, 0.87f, 0.075f, "X+A", "X+A", 0xE6E6E6, "windjump" },   /* (place_default keeps it
                                                       clear of Start on a less wide screen) */
    [HIDE]     = { BUTTON, 0, 0.05f, 0.63f, 0.035f, "hide when idle", "3s", 0xE6E6E6, "hide" },   /* the controls
                                                       hidden when untouched a while, or not: a tap each (#285) */
    /* the editor's, across the top between LT and RT */
    [SMALLER]  = { BUTTON, 2, -0.24f, 0.11f, 0.055f, "smaller", "-", 0xE6E6E6, "smaller" },
    [LARGER]   = { BUTTON, 2, -0.08f, 0.11f, 0.055f, "larger", "+", 0xE6E6E6, "larger" },
    [RESET]    = { BUTTON, 2, 0.08f, 0.11f, 0.055f, "reset", "RESET", 0xE6E6E6, "reset" },
    [DONE]     = { BUTTON, 2, 0.24f, 0.11f, 0.055f, "done", "OK", 0xE6E6E6, "done" },
};
#define KNOB (0.12f / 0.09f)                      /* the right stick's knob to its ring */

/* NINPO and WINDJUMP press two buttons (Ninpo, Y+B; X+A, the jump off a wall or an enemy) in the same frame,
 * which two thumbs on glass rarely manage; their pieces are the HUD's own art drawn again (src/game_prompts.c).
 * The arcade (no game_prompts.c there) has no use for them: not shown, not touched. */
static bool shown(int ctrl)
{
    return (ctrl != NINPO && ctrl != WINDJUMP) || ngb_gp_touch;
}

#include "ingame_menu.h"                    /* 49, 50: the opacity, hidden when idle */
#pragma weak ngb_pc_setting
#pragma weak ngb_pc_set_setting
/* Where the player put a control (under s_lock): from the edge it is nearest, so it stays there on a screen of another
 * shape. Not set: s_ctrl's, fitted to the screen (place_default). */
typedef struct { bool set; int edge; float x, y, r; } Own;
static Own s_own[NCTRL];
static bool s_own_known, s_own_save;              /* read from touch.ini; to be saved */
static unsigned s_own_gen;                        /* +1 when places other than the chosen control's change */
static int s_opacity = -1, s_opacity_save;        /* the controls' opacity, percent (setting 49: under s_lock);
                                                     * to be saved */
static int s_autohide = -1, s_autohide_save;      /* 1: hidden when untouched a while (setting 50: under s_lock);
                                                     * to be saved */
static unsigned s_serial = 1;
static void own_path(char *out, size_t n, int make_dir)
{
    char dir[1024];
    ngb_config_dir(dir, sizeof dir, make_dir);
    snprintf(out, n, "%s/touch.ini", dir);
}

#define R_LEAST 0.03f                             /* a control's radius, screen heights */
#define R_MOST 0.25f
static const char *const k_edge[3] = { "left", "right", "middle" };

/* touch.ini: a control moved or resized a line, "<name> = <edge> <x> <y> <radius>", in screen heights */
static void own_read(void)
{
    char path[1100], line[200], name[40], edge[16];
    own_path(path, sizeof path, 0);
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    while (fgets(line, sizeof line, f)) {
        Own o = { .set = true, .edge = -1 };
        if (sscanf(line, " %39[^=] = %15s %f %f %f", name, edge, &o.x, &o.y, &o.r) != 5)
            continue;
        for (size_t n = strlen(name); n && name[n - 1] == ' ';)
            name[--n] = 0;
        for (int e = 0; e < 3; e++)
            if (!strcmp(edge, k_edge[e]))
                o.edge = e;
        /* (written so that a value that is no number is refused too) */
        if (o.edge < 0 || !(fabsf(o.x) < 10) || !(o.y >= 0 && o.y <= 1) || !(o.r >= R_LEAST && o.r <= R_MOST))
            continue;
        for (int i = 0; i < NCTRL; i++)
            if (!strcmp(name, s_ctrl[i].name))
                s_own[i] = o;
    }
    fclose(f);
}

static void own_write(const Own *own)
{
    char path[1100], part[1110];
    own_path(path, sizeof path, 1);
    snprintf(part, sizeof part, "%s.tmp", path);
    FILE *f = fopen(part, "w");
    bool ok = f != NULL;
    if (f) {
        fprintf(f, "# The touch controls moved or resized (their edit button). Delete this file for the usual places.\n"
                   "# name = edge, then from it x, from the top y, and the radius, in screen heights\n");
        for (int i = 0; i < NCTRL; i++)
            if (own[i].set)
                fprintf(f, "%s = %s %.4f %.4f %.4f\n", s_ctrl[i].name, k_edge[own[i].edge], own[i].x, own[i].y, own[i].r);
        ok = !ferror(f);
        ok = fclose(f) == 0 && ok;
    }
#ifdef _WIN32
    if (ok)
        remove(path);
#endif
    if (!ok || rename(part, path) != 0) {
        remove(part);
        fprintf(stderr, "touch: %s not written\n", path);
    }
}

/* (under s_lock, on the game's side: touch_init) the places and the settings read; the controls are drawn only once
 * they are, so never in one place and found in another */
static void layout_known(void)
{
    if (!s_own_known) {
        own_read();
        s_own_known = true;
        s_own_gen++;
        s_serial++;
    }
    if (s_opacity < 0) {
        int v = ngb_pc_setting ? ngb_pc_setting(49) : 100;
        s_opacity = v >= 30 && v <= 100 ? v : 100;
        s_serial++;
    }
    if (s_autohide < 0) {
        s_autohide = ngb_pc_setting && ngb_pc_setting(50) == 1;
        s_serial++;
    }
}

static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static float s_aspect = 16.0f / 9;            /* the window's width over its height */
static bool s_down[NCTRL];
static float s_stick[2][2];                   /* each stick's knob, -1..1 (y down) */
static int s_dpad;                            /* XBOX_GAMEPAD_DPAD_* bits */
/* s_serial: +1 each change of what the picture shows (declared with the layout, above) */
static int s_art_shown;                       /* the controls drawn (the last picture's; any thread reads it) */
static uint64_t s_touch_ms;                   /* the last finger's down, move or up (SDL ticks; 0 none yet) */
#define IDLE_HIDE_MS 3000                     /* untouched this long, nothing held: the controls hidden, when their
                                               * button says so (#285: a clean picture in cutscenes); any touch
                                               * shows them, and works */

#define MAX_FINGERS 10
static struct { SDL_FingerID id; int ctrl; bool used; } s_finger[MAX_FINGERS];

typedef struct { float x, y, r; } Place;

/* Where a control is on a screen this wide until the player moves it: its place (in screen heights) and radius */
static Place place_default(const Ctrl *c, float aspect)
{
    Place p = { c->x, c->y, c->r };
    if (aspect < 1.75f && (c == &s_ctrl[LSTICK] || c == &s_ctrl[DPAD_ID])) {
        /* a less wide screen (16:10, 4:3): the left stick a little smaller and further out, the d-pad between it and
         * Back, as large as fits there */
        float room0 = 0.25f + 0.14f, room1 = aspect / 2 - 0.14f, r = (room1 - room0) / 2.2f;
        if (c == &s_ctrl[LSTICK]) {
            p.x = 0.25f;
            p.r = 0.14f;
        } else {
            p.r = r < 0.06f ? 0.06f : r > 0.12f ? 0.12f : r;
            p.x = (room0 + room1) / 2;
        }
        return p;
    }
    if (c == &s_ctrl[DPAD_ID]) {   /* right of the game's quick menu (the items' cross, which it works): that is
                                    * at the lower left of a 16:9 picture, in the middle of a wider screen */
        float clear = (aspect - 16.0f / 9) / 2 + 0.50f, most = aspect / 2 - 0.28f;   /* (and left of Back) */
        p.x = p.x > clear ? p.x : clear;
        p.x = p.x < most ? p.x : most;
    }
    if (c == &s_ctrl[LSTICK]) {   /* clear of the d-pad, which comes in from the middle on a less wide screen (16:9:
                                   * below, the stick would take its upper left) */
        float dpad = aspect / 2 - 0.28f, most = (dpad < s_ctrl[DPAD_ID].x ? dpad : s_ctrl[DPAD_ID].x) - 0.30f;
        p.x = p.x < most ? p.x : most;
    }
    if (c == &s_ctrl[RSTICK]) {   /* (clear of the d-pad, which comes in on a less wide screen) */
        Place d = place_default(&s_ctrl[DPAD_ID], aspect);
        float most = aspect - (d.x + d.r + p.r + 0.03f);
        p.x = p.x < most ? p.x : most;
    }
    if (c == &s_ctrl[WINDJUMP]) {   /* (clear of Start, which is in the middle) */
        float most = aspect / 2 - 0.25f;   /* (as large as a face button since #285: 16:10 met Start at 0.22) */
        if (most < 0.50f) {   /* (4:3: no room there; above X and right of Ninpo) */
            p.x = 0.56f;
            p.y = 0.47f;
        } else if (p.x > most) {
            p.x = most;
        }
    }
    p.x = c->edge == 2 ? aspect / 2 + p.x : c->edge ? aspect - p.x : p.x;
    return p;
}

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Where it is: the player's own place, kept whole on the screen, or the usual one */
static Place place_at(const Ctrl *c, float aspect, const Own *own)
{
    int i = (int)(c - s_ctrl);
    if (i >= NCTRL || !own[i].set)
        return place_default(c, aspect);
    const Own *o = &own[i];
    Place p = { o->edge == 2 ? aspect / 2 + o->x : o->edge ? aspect - o->x : o->x, o->y, o->r };
    p.x = clampf(p.x, p.r, fmaxf(p.r, aspect - p.r));
    p.y = clampf(p.y, p.r, 1 - p.r);
    return p;
}

static Place place(const Ctrl *c)
{
    return place_at(c, s_aspect, s_own);
}

/* The control under (x, y) (screen heights), the sticks and pad found from a little way off */
static int hit(float x, float y, bool buttons_only)
{
    int best = -1, on = -1;
    float best_d = 1e9f, on_d = 1e9f;
    for (int i = 0; i < NCTRL; i++) {
        if (!shown(i))
            continue;
        const Ctrl *c = &s_ctrl[i];
        if (buttons_only && c->kind != BUTTON)
            continue;
        Place at = place(c);
        float dx = x - at.x, dy = y - at.y, d;
        float reach = c->kind == STICK ? at.r * 1.7f : c->kind == DPAD ? at.r * 1.4f : at.r * 1.35f;
        d = sqrtf(dx * dx + dy * dy);
        /* (on a button itself: that button, though a stick's wider reach takes it in too; of two moved over each other
         * the one whose middle is nearer, but the edit button always: covered, it could not be opened again) */
        if (c->kind == BUTTON && d <= at.r) {
            if (i == EDIT)
                return i;
            if (d / at.r < on_d) {
                on_d = d / at.r;
                on = i;
            }
        }
        if (d > reach)
            continue;
        d /= reach;
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return on >= 0 ? on : best;
}

static void set_stick(int i, float x, float y)
{
    Place at = place(&s_ctrl[i]);
    float dx = (x - at.x) / at.r, dy = (y - at.y) / at.r, m = sqrtf(dx * dx + dy * dy);
    if (m > 1) {
        dx /= m;
        dy /= m;
    }
    int s = i == LSTICK ? 0 : 1;
    s_stick[s][0] = dx;
    s_stick[s][1] = dy;
}

static int dpad_dirs(float x, float y)
{
    Place at = place(&s_ctrl[DPAD_ID]);
    float dx = x - at.x, dy = y - at.y;
    if (dx * dx + dy * dy < (at.r * 0.25f) * (at.r * 0.25f))
        return 0;
    float a = atan2f(-dy, dx) * 180.0f / (float)M_PI;   /* 0 right, 90 up */
    int d = 0;
    /* (the diagonals 20 degrees wide, not 45: scrolling down a menu took Left or Right too and changed a row, #284) */
    if (a > -55.0f && a < 55.0f) d |= XBOX_GAMEPAD_DPAD_RIGHT;
    if (a > 35.0f && a < 145.0f) d |= XBOX_GAMEPAD_DPAD_UP;
    if (a > 125.0f || a < -125.0f) d |= XBOX_GAMEPAD_DPAD_LEFT;
    if (a < -35.0f && a > -145.0f) d |= XBOX_GAMEPAD_DPAD_DOWN;
    return d;
}

static void finger_on(int ctrl, float x, float y)
{
    if (ctrl == LSTICK || ctrl == RSTICK)
        set_stick(ctrl, x, y);
    else if (ctrl == DPAD_ID)
        s_dpad = dpad_dirs(x, y);
    else
        s_down[ctrl] = true;
    if (ctrl == LSTICK || ctrl == RSTICK || ctrl == DPAD_ID)
        s_down[ctrl] = true;
}

/* What the fingers hold now, from scratch (a button let go is up unless another finger holds it) */
static void finger_off(int ctrl)
{
    for (int f = 0; f < MAX_FINGERS; f++)
        if (s_finger[f].used && s_finger[f].ctrl == ctrl)
            return;
    s_down[ctrl] = false;
    if (ctrl == LSTICK || ctrl == RSTICK)
        s_stick[ctrl == LSTICK ? 0 : 1][0] = s_stick[ctrl == LSTICK ? 0 : 1][1] = 0;
    if (ctrl == DPAD_ID)
        s_dpad = 0;
}

static void drop_all(void)
{
    memset(s_finger, 0, sizeof s_finger);
    memset(s_down, 0, sizeof s_down);
    memset(s_stick, 0, sizeof s_stick);
    s_dpad = 0;
}

/* ---- the editor ----
 * Opened by the edit button: the game gets nothing from the touches (it is not paused). A finger on a control chooses
 * it and drags it; two fingers anywhere resize the one chosen, as do Smaller and Larger. Reset puts every control in
 * its usual place, and tapped again before anything else is changed, back where they were. Done, or the edit button
 * tapped again, closes it. A tap is a finger that has not moved: a drag begun on one of the editor's own buttons
 * takes the control under it, so none can be lost there. Each change is saved as the finger lifts. All under s_lock. */
static bool s_edit;
static int s_sel = -1;                            /* the control chosen */
static struct { bool used, moved, pinched; SDL_FingerID id; int tool, ctrl; float x0, y0, x, y, dx, dy; } e1;
static struct { bool used; SDL_FingerID id; float x, y, apart, r; } e2;   /* the pinch's other finger */
static bool e_changed;
static Own s_undo[NCTRL];                         /* the places before Reset */
static bool s_can_undo;
#define TAP 0.015f                                /* a finger moved less than this (screen heights) is a tap */

/* false: there already (at the least or most size, or against the screen's edge), so nothing to save or undo */
static bool own_put(int i, float x, float y, float r)
{
    r = clampf(r, R_LEAST, R_MOST);
    x = clampf(x, r, fmaxf(r, s_aspect - r));
    y = clampf(y, r, 1 - r);
    Place at = place(&s_ctrl[i]);
    if (fabsf(x - at.x) < 1e-4f && fabsf(y - at.y) < 1e-4f && fabsf(r - at.r) < 1e-4f)
        return false;
    int edge = x < s_aspect / 3 ? 0 : x > s_aspect * 2 / 3 ? 1 : 2;
    s_own[i] = (Own){ true, edge, edge == 2 ? x - s_aspect / 2 : edge ? s_aspect - x : x, y, r };
    s_can_undo = false;
    e_changed = true;
    return true;
}

static int edit_hit(float x, float y, int from, int to)
{
    int best = -1;
    float best_d = 1;
    for (int i = from; i < to; i++) {
        if (!shown(i))
            continue;
        Place at = place(&s_ctrl[i]);
        float d = hypotf(x - at.x, y - at.y) / fmaxf(at.r * 1.2f, 0.05f);
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

/* A finger lifted after a change: to be saved, and the untouched controls drawn again (they may not have been drawn at
 * all while it was made: a long load) */
static void edit_changed(void)
{
    if (e_changed) {
        s_own_save = true;
        s_own_gen++;
    }
    e_changed = false;
}

static void edit_open(bool open)
{
    drop_all();
    memset(&e1, 0, sizeof e1);
    memset(&e2, 0, sizeof e2);
    s_edit = open;
    s_sel = -1;
    s_can_undo = false;
    edit_changed();
    s_serial++;
}

static void edit_tool(int tool)
{
    if (tool == DONE) {
        edit_open(false);
    } else if (tool == RESET) {
        Own was[NCTRL];
        memcpy(was, s_own, sizeof was);
        if (s_can_undo)
            memcpy(s_own, s_undo, sizeof s_own);
        else
            memset(s_own, 0, sizeof s_own);
        memcpy(s_undo, was, sizeof s_undo);
        s_can_undo = !s_can_undo;
        s_own_gen++;
        e_changed = true;
    } else if (s_sel >= 0) {
        Place at = place(&s_ctrl[s_sel]);
        own_put(s_sel, at.x, at.y, tool == LARGER ? at.r * 1.1f : at.r / 1.1f);
    }
}

static void edit_choose(int ctrl)
{
    Place at = place(&s_ctrl[ctrl]);
    s_sel = ctrl;
    e1.dx = at.x - e1.x0;
    e1.dy = at.y - e1.y0;
}

static void edit_touch(uint32_t type, SDL_FingerID id, float x, float y)
{
    if (type == SDL_FINGERDOWN && !e1.used) {
        memset(&e1, 0, sizeof e1);
        e1.used = true;
        e1.id = id;
        e1.x = e1.x0 = x;
        e1.y = e1.y0 = y;
        e1.tool = edit_hit(x, y, NCTRL, NALL);
        e1.ctrl = edit_hit(x, y, 0, NCTRL);
        if (e1.tool < 0 && e1.ctrl >= 0)
            edit_choose(e1.ctrl);
    } else if (type == SDL_FINGERDOWN && !e2.used) {
        if (s_sel < 0 || (e1.tool >= 0 && !e1.moved))
            return;
        e2.used = e1.pinched = true;
        e2.id = id;
        e2.x = x;
        e2.y = y;
        e2.apart = fmaxf(hypotf(x - e1.x, y - e1.y), 0.05f);
        e2.r = place(&s_ctrl[s_sel]).r;
    } else if (type == SDL_FINGERMOTION && ((e1.used && id == e1.id) || (e2.used && id == e2.id))) {
        if (id == e1.id) {
            e1.x = x;
            e1.y = y;
            if (!e1.moved && hypotf(x - e1.x0, y - e1.y0) > TAP) {
                e1.moved = true;
                if (e1.tool >= 0 && e1.ctrl >= 0)
                    edit_choose(e1.ctrl);
            }
        } else {
            e2.x = x;
            e2.y = y;
        }
        if (e2.used) {   /* (in steps: a picture of the control is made for each size) */
            Place at = place(&s_ctrl[s_sel]);
            float r = roundf(e2.r * hypotf(e2.x - e1.x, e2.y - e1.y) / e2.apart * 400) / 400;
            if (!own_put(s_sel, at.x, at.y, r))
                return;
        } else if (e1.moved && !e1.pinched && e1.ctrl >= 0) {
            if (!own_put(s_sel, x + e1.dx, y + e1.dy, place(&s_ctrl[s_sel]).r))
                return;
        } else {
            return;
        }
    } else if (type == SDL_FINGERUP && e2.used && (id == e2.id || id == e1.id)) {
        if (id == e1.id) {   /* (the finger left does nothing more: it would drag the control from where it is) */
            e1.id = e2.id;
            e1.x = e2.x;
            e1.y = e2.y;
        }
        e2.used = false;
    } else if (type == SDL_FINGERUP && e1.used && id == e1.id) {
        e1.used = false;
        if (!e1.moved && !e1.pinched) {
            if (e1.tool >= 0)
                edit_tool(e1.tool);
            else if (e1.ctrl == EDIT)
                edit_tool(DONE);
            else if (e1.ctrl < 0)
                s_sel = -1;
        }
        edit_changed();
    } else {
        return;
    }
    s_serial++;
}

static int SDLCALL touch_watch(void *unused, SDL_Event *ev)
{
    (void)unused;
    if (ev->type != SDL_FINGERDOWN && ev->type != SDL_FINGERMOTION && ev->type != SDL_FINGERUP)
        return 0;
    if (ev->type != SDL_FINGERUP && xbox_InputControllerPresent())
        return 0;   /* (a finger lifting still lets go) */
    if (ev->type == SDL_FINGERDOWN && !__atomic_load_n(&s_art_shown, __ATOMIC_ACQUIRE))
        return 0;   /* (no controls drawn yet: a tap on the intro presses nothing unseen) */
    pthread_mutex_lock(&s_lock);
    s_touch_ms = SDL_GetTicks64();
    {   /* (the window's own shape: the presenter's may not have come, where it cannot draw the picture) */
        SDL_Window *w = SDL_GetWindowFromID(ev->tfinger.windowID);
        int ww = 0, wh = 0;
        if (w)
            SDL_GetWindowSize(w, &ww, &wh);
        if (ww > 0 && wh > 0)
            s_aspect = (float)ww / (float)wh;
    }
    float x = ev->tfinger.x * s_aspect, y = ev->tfinger.y;
    if (s_edit && xbox_InputControllerPresent()) {   /* (a finger lifting, the controls hidden meanwhile: no tap; closed
                                                       * here, as let_go would soon) */
        edit_open(false);
        pthread_mutex_unlock(&s_lock);
        return 0;
    }
    if (s_edit) {
        if (ev->type == SDL_FINGERDOWN)
            xbox_InputTouchUsed();
        edit_touch(ev->type, ev->tfinger.fingerId, x, y);
        pthread_mutex_unlock(&s_lock);
        return 0;
    }
    int f;
    for (f = 0; f < MAX_FINGERS && !(s_finger[f].used && s_finger[f].id == ev->tfinger.fingerId); f++)
        ;
    if (ev->type == SDL_FINGERDOWN && f == MAX_FINGERS) {
        int c = hit(x, y, false);
        for (f = 0; c >= 0 && f < MAX_FINGERS && s_finger[f].used; f++)
            ;
        if (c == EDIT && f < MAX_FINGERS) {   /* (all let go: this finger too, whose lift the editor takes for nothing) */
            xbox_InputTouchUsed();
            edit_open(true);
            c = -1;
        }
        if (c == OPACITY && f < MAX_FINGERS) {   /* a step less solid each tap, back to solid after the faintest */
            s_opacity = s_opacity <= 40 ? 100 : s_opacity - 20;
            s_opacity_save = 1;
        }
        if (c == HIDE && f < MAX_FINGERS) {   /* hidden when idle, or never */
            s_autohide = !s_autohide;
            s_autohide_save = 1;
        }
        if (c >= 0 && f < MAX_FINGERS) {
            xbox_InputTouchUsed();   /* (the pad's prompts, not the keyboard's) */
            s_finger[f].used = true;
            s_finger[f].id = ev->tfinger.fingerId;
            s_finger[f].ctrl = c;
            finger_on(c, x, y);
            s_serial++;
            static int log = -1;
            if (log < 0)
                log = getenv("NGB_TOUCH_LOG") != NULL;
            if (log)
                fprintf(stderr, "[TOUCH] %s at %.2f, %.2f\n", s_ctrl[c].name, x, y);
        }
    } else if (ev->type == SDL_FINGERMOTION && f < MAX_FINGERS) {
        int c = s_finger[f].ctrl;
        if (s_ctrl[c].kind == BUTTON && c >= BA && c <= BY) {   /* sliding across the face buttons */
            int to = hit(x, y, true);
            if (to >= BA && to <= BY && to != c) {
                s_finger[f].ctrl = to;
                finger_off(c);
                finger_on(to, x, y);
                s_serial++;
            }
        } else if (c == LSTICK || c == RSTICK || c == DPAD_ID) {   /* (the picture again only for a visible change) */
            int s = c == RSTICK, was_dpad = s_dpad;
            float was_x = c == DPAD_ID ? 0 : s_stick[s][0], was_y = c == DPAD_ID ? 0 : s_stick[s][1];
            finger_on(c, x, y);
            if (c == DPAD_ID ? s_dpad != was_dpad
                             : fabsf(s_stick[s][0] - was_x) + fabsf(s_stick[s][1] - was_y) > 1.0f / 32)
                s_serial++;
        }
    } else if (ev->type == SDL_FINGERUP && f < MAX_FINGERS) {
        int c = s_finger[f].ctrl;
        s_finger[f].used = false;
        finger_off(c);
        s_serial++;
    }
    pthread_mutex_unlock(&s_lock);
    return 0;
}

/* A controller connected: everything held let go, so nothing stays down while the touches are ignored, nor
 * comes back down when it goes */
static void let_go(void)
{
    static int had;
    int now = xbox_InputControllerPresent();
    if (__atomic_exchange_n(&had, now, __ATOMIC_ACQ_REL) == now || !now)   /* (two readers: play, the quick menu) */
        return;
    pthread_mutex_lock(&s_lock);
    edit_open(false);   /* (all let go, the editor closed) */
    pthread_mutex_unlock(&s_lock);
}

static void touch_init(void)
{
    static int done;
    if (__atomic_exchange_n(&done, 1, __ATOMIC_ACQ_REL))
        return;
    pthread_mutex_lock(&s_lock);
    layout_known();
    pthread_mutex_unlock(&s_lock);
    SDL_AddEventWatch(touch_watch, NULL);
}

/* Merged into the keyboard's pad state (src/keyboard.c), and read alone by the quick menu (src/quick_ui.c) */
void ngb_touch_map(XBOX_INPUT_STATE *st)
{
    touch_init();
    let_go();
    /* the places and the opacity written here, on the game's side, not on Android's UI thread; one caller at a time
     * (play and the quick menu both come here), each writing what is current, so a later tap is never overwritten
     * by an earlier one */
    static pthread_mutex_t save_lock = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&save_lock);
    pthread_mutex_lock(&s_lock);
    bool save = s_own_save;
    Own own[NCTRL];
    memcpy(own, s_own, sizeof own);
    int opacity = s_opacity_save ? s_opacity : -1;
    int autohide = s_autohide_save ? s_autohide : -1;
    s_own_save = false;
    s_opacity_save = s_autohide_save = 0;
    pthread_mutex_unlock(&s_lock);
    if (save)
        own_write(own);
    if (opacity >= 0 && ngb_pc_set_setting)
        ngb_pc_set_setting(49, opacity);
    if (autohide >= 0 && ngb_pc_set_setting)
        ngb_pc_set_setting(50, autohide);
    pthread_mutex_unlock(&save_lock);
    pthread_mutex_lock(&s_lock);
    WORD b = st->Gamepad.wButtons | (WORD)s_dpad;
    if (s_down[BACK]) b |= XBOX_GAMEPAD_BACK;
    if (s_down[START]) b |= XBOX_GAMEPAD_START;
    if (s_down[LS]) b |= XBOX_GAMEPAD_LEFT_THUMB;
    if (s_down[RS]) b |= XBOX_GAMEPAD_RIGHT_THUMB;
    st->Gamepad.wButtons = b;
    static const struct { int ctrl, button; } analog[] = {
        { BA, XBOX_BUTTON_A }, { BB, XBOX_BUTTON_B }, { BX, XBOX_BUTTON_X }, { BY, XBOX_BUTTON_Y },
        { LB, XBOX_BUTTON_BLACK }, { RB, XBOX_BUTTON_WHITE },   /* (as a 360 pad's bumpers are: input/xinput_device.c) */
        { LT, XBOX_BUTTON_LTRIGGER }, { RT, XBOX_BUTTON_RTRIGGER },
    };
    for (size_t i = 0; i < sizeof analog / sizeof analog[0]; i++)
        if (s_down[analog[i].ctrl] || (s_down[NINPO] && (analog[i].ctrl == BY || analog[i].ctrl == BB)) ||
            (s_down[WINDJUMP] && (analog[i].ctrl == BX || analog[i].ctrl == BA)))
            st->Gamepad.bAnalogButtons[analog[i].button] = 255;
    if (s_down[LSTICK]) {
        st->Gamepad.sThumbLX = (SHORT)(s_stick[0][0] * 32767);
        st->Gamepad.sThumbLY = (SHORT)(-s_stick[0][1] * 32767);
    }
    if (s_down[RSTICK]) {
        st->Gamepad.sThumbRX = (SHORT)(s_stick[1][0] * 32767);
        st->Gamepad.sThumbRY = (SHORT)(-s_stick[1][1] * 32767);
    }
    pthread_mutex_unlock(&s_lock);
}

/* ---- the picture ---- */

static uint32_t *s_px;   /* the picture being drawn (the presenter's buffer), and what it shows */
static int s_w, s_h;
static bool d_down[NCTRL];
static float d_stick[2][2], d_aspect;
static Own d_own[NCTRL];
static unsigned d_own_gen;
static bool d_edit;
static int d_sel = -1;            /* the editor's chosen control (-1 none, or no editor) */
static float d_opacity = 1;       /* Touch Opacity: every piece's opacity times this */
static int d_autohide;            /* the hide button's state: its picture */
static int d_dpad;

typedef struct { uint8_t *px; int w, h; } Sprite;   /* straight-alpha RGBA */

/* A stand-in piece by name (assets/touch), decoded the first time (drawing is one thread at a time: the
 * presenter's lock) */
static const Sprite *sprite(const char *name)
{
    static struct { char name[40]; Sprite s; } cache[32];
    int i;
    for (i = 0; i < 32 && cache[i].name[0] && strcmp(cache[i].name, name); i++)
        ;
    if (i == 32)
        return NULL;
    if (!cache[i].name[0]) {
        snprintf(cache[i].name, sizeof cache[i].name, "%s", name);
        for (int k = 0; k < ngb_touch_png_count; k++)
            if (!strcmp(ngb_touch_pngs[k].name, name)) {
                int n;
                cache[i].s.px = stbi_load_from_memory(ngb_touch_pngs[k].data, (int)*ngb_touch_pngs[k].len,
                                                      &cache[i].s.w, &cache[i].s.h, &n, 4);
                break;
            }
    }
    return &cache[i].s;
}

/* What the controls are drawn with: nothing yet, the pieces made from the game's art, or the stand-ins */
enum Art { ART_NONE, ART_GAME, ART_STANDIN };
static enum Art s_art;   /* (the picture being drawn's) */

#define STANDIN_AFTER_MS 20000   /* frames without the game's art, the stand-ins then */

/* The presenter's, each frame it asks for the picture: the game's pieces once there (saved by an earlier start, or
 * made); the stand-ins after STANDIN_AFTER_MS of frames without them (each frame counted at most 0.1 s, so a long
 * load does not count) -- or at once in the arcade, which has no game art -- until the game's come */
static enum Art art_now(void)
{
    static int standin;
    static uint64_t last;
    static uint32_t waited;
    if (ngb_gp_touch && ngb_gp_touch("pad"))
        return ART_GAME;
    if (standin)
        return ART_STANDIN;
    uint64_t now = SDL_GetTicks64();
    if (last)
        waited += (uint32_t)(now - last < 100 ? now - last : 100);
    last = now;
    if (!ngb_gp_touch || waited >= STANDIN_AFTER_MS) {
        standin = 1;
        fprintf(stderr, "touch: the game's art not read, the stand-in controls shown\n");
        return ART_STANDIN;
    }
    return ART_NONE;
}

/* A stand-in button: a dark disc with the button's letters (launcher_font.h) in its colour, 128 x 128, made the
 * first time */
static const Sprite *standin_button(int id)
{
    static Sprite made[NALL];
    static bool tried[NALL];
    const Ctrl *c = &s_ctrl[id];
    if (tried[id] || !c->label)
        return made[id].px ? &made[id] : NULL;
    tried[id] = true;
    const int N = 128;
    const float R = 52, rim = 3.5f;
    float *ink = calloc((size_t)N * N, sizeof(float));
    uint8_t *px = calloc((size_t)N * N, 4);
    if (!ink || !px) {
        free(ink);
        free(px);
        return NULL;
    }
    /* the letters at k times the font's size: as tall as fits, no wider than the disc's middle */
    int n = (int)strlen(c->label), tw = 0;
    for (int i = 0; i < n; i++)
        tw += c->label[i] >= 32 && c->label[i] < 127 ? launcher_font_w[c->label[i] - 32] : 0;
    float k = n == 1 ? 2.3f : n == 2 ? 1.75f : 1.2f;
    if (tw * k > 1.6f * R)
        k = 1.6f * R / tw;
    float gh = LAUNCHER_FONT_H_PX * k;
    int x0 = N, y0 = N, x1 = -1, y1 = -1;
    float pen = 0;
    for (int i = 0; i < n; i++) {
        int g = c->label[i] - 32;
        if (g < 0 || g >= 95)
            continue;
        int w = launcher_font_w[g];
        const uint8_t *src = launcher_font_px + launcher_font_off[g];
        for (int Y = 0; Y < (int)ceilf(gh) && Y < N; Y++)
            for (int X = (int)floorf(pen); X < (int)ceilf(pen + w * k) && X < N; X++) {
                float u = (X + 0.5f - pen) / k - 0.5f, v = (Y + 0.5f) / k - 0.5f;   /* (bilinear) */
                int iu = (int)floorf(u), iv = (int)floorf(v);
                float fu = u - iu, fv = v - iv, a = 0;
                for (int q = 0; q < 4; q++) {
                    int su = iu + (q & 1), sv = iv + (q >> 1);
                    if (su < 0 || sv < 0 || su >= w || sv >= LAUNCHER_FONT_H_PX)
                        continue;
                    a += src[sv * w + su] / 255.0f * ((q & 1) ? fu : 1 - fu) * ((q >> 1) ? fv : 1 - fv);
                }
                if (a > ink[Y * N + X])
                    ink[Y * N + X] = a;
                if (a > 0.05f) {
                    if (X < x0) x0 = X;
                    if (X > x1) x1 = X;
                    if (Y < y0) y0 = Y;
                    if (Y > y1) y1 = Y;
                }
            }
        pen += w * k;
    }
    int dx = x1 < 0 ? 0 : N / 2 - (x0 + x1 + 1) / 2, dy = y1 < 0 ? 0 : N / 2 - (y0 + y1 + 1) / 2;
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            float d = hypotf(x + 0.5f - N / 2.0f, y + 0.5f - N / 2.0f);
            float a = fminf(1, fmaxf(0, R - d + 0.5f));
            if (a <= 0)
                continue;
            float t = fminf(1, fmaxf(0, d - (R - rim) + 0.5f));    /* the rim, lighter */
            float r = 0x2A + (0x58 - 0x2A) * t, g = 0x2A + (0x58 - 0x2A) * t, b = 0x33 + (0x66 - 0x33) * t;
            int sx = x - dx, sy = y - dy;
            float l = sx >= 0 && sy >= 0 && sx < N && sy < N ? ink[sy * N + sx] : 0;
            r += ((c->colour >> 16 & 255) - r) * l;
            g += ((c->colour >> 8 & 255) - g) * l;
            b += ((c->colour & 255) - b) * l;
            uint8_t *p = &px[4 * (y * N + x)];
            p[0] = (uint8_t)lroundf(r);
            p[1] = (uint8_t)lroundf(g);
            p[2] = (uint8_t)lroundf(b);
            p[3] = (uint8_t)lroundf(a * 255);
        }
    free(ink);
    made[id].px = px;
    made[id].w = made[id].h = N;
    return &made[id];
}

/* A piece: made from the game's art ("pad", "dpad_east_lit"...), else the embedded one of that name with
 * "touch_" before it (Kenney's) */
static const Sprite *piece(const char *name)
{
    static Sprite s;
    if (s_art == ART_GAME) {
        const NgbPic *p = ngb_gp_touch(name);
        if (!p)
            return NULL;
        s.px = p->px;
        s.w = p->w;
        s.h = p->h;
        return &s;
    }
    char n[48];
    snprintf(n, sizeof n, "touch_%s", name);
    return sprite(n);
}

/* What was drawn over the untouched controls in each of the presenter's buffers (it hands a few in turn, each
 * still holding the picture drawn into it last): only those boxes are put back before the next picture, not the
 * whole of it copied, which at the window's own size is ten megabytes a frame while a stick is dragged. */
#define OVER_BUFS 4
#define OVER_BOXES 24
typedef struct { uint32_t *px; int w, h, n; unsigned bg; int box[OVER_BOXES][4]; } Over;
static Over s_over[OVER_BUFS];
static Over *s_rec;      /* the buffer being drawn over (NULL: the untouched picture itself) */
static unsigned s_bg_gen;   /* +1 each untouched picture made */
static int s_chg[2 * OVER_BOXES][4], s_chg_n = -1;   /* the last picture against the one before (-1: all of it) */

static void over_box(int x0, int y0, int x1, int y1)
{
    Over *o = s_rec;
    if (!o || o->n < 0)
        return;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > s_w ? s_w : x1;
    y1 = y1 > s_h ? s_h : y1;
    if (x0 >= x1 || y0 >= y1)
        return;
    if (o->n == OVER_BOXES) {
        o->n = -1;       /* (more than kept: the whole picture put back next time) */
        return;
    }
    int *b = o->box[o->n++];
    b[0] = x0; b[1] = y0; b[2] = x1; b[3] = y1;
}

/* A picture at the size it is drawn, premultiplied BGRA: scaled once and kept (scaled at each drawing, a few
 * held buttons and a dragged stick took milliseconds of every frame). Each pixel is the picture's texels under it
 * averaged by how much of each it covers (the game's pieces are made larger than drawn), or sampled bilinearly
 * where it is drawn larger. ox, oy: where the picture's corner lies in its first pixel (0..1). */
typedef struct { const uint8_t *src; int sw, sh, w, h; float bw, bh, ox, oy; uint32_t *px; } Scaled;
#define SCALED_N 96
static Scaled s_scaled[SCALED_N];
static int s_nscaled;
static size_t s_scaled_bytes;
#define SCALED_BYTES (32u << 20)   /* (resizing a control makes one for each size on the way) */

static const Scaled *scaled(const Sprite *sp, int w, int h, float bw, float bh, float ox, float oy)
{
    for (int i = 0; i < s_nscaled; i++) {
        const Scaled *c = &s_scaled[i];
        if (c->src == sp->px && c->sw == sp->w && c->sh == sp->h && c->w == w && c->h == h &&
            fabsf(c->bw - bw) < 1e-3f && fabsf(c->bh - bh) < 1e-3f && fabsf(c->ox - ox) < 1e-3f &&
            fabsf(c->oy - oy) < 1e-3f)
            return c;
    }
    size_t bytes = sizeof(uint32_t) * (size_t)w * h;
    if (s_nscaled == SCALED_N || (s_nscaled && s_scaled_bytes + bytes > SCALED_BYTES)) {   /* (other sizes' left from a
                                       * window since resized, or a control: all made again) */
        for (int i = 0; i < s_nscaled; i++)
            free(s_scaled[i].px);
        s_nscaled = 0;
        s_scaled_bytes = 0;
    }
    uint32_t *px = malloc(bytes);
    if (!px)
        return NULL;
    s_scaled_bytes += bytes;
    float kx = sp->w / bw, ky = sp->h / bh;
    bool area = kx > 1.0f || ky > 1.0f;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float acc[4] = {0, 0, 0, 0};
            if (area) {
                float u0 = (x - ox) * kx, v0 = (y - oy) * ky, u1 = u0 + kx, v1 = v0 + ky;
                int iu0 = (int)floorf(u0), iv0 = (int)floorf(v0), iu1 = (int)ceilf(u1), iv1 = (int)ceilf(v1);
                for (int v = iv0 < 0 ? 0 : iv0; v < iv1 && v < sp->h; v++) {
                    float wv = fminf(v1, v + 1.0f) - fmaxf(v0, (float)v);
                    for (int u = iu0 < 0 ? 0 : iu0; u < iu1 && u < sp->w; u++) {
                        float wgt = wv * (fminf(u1, u + 1.0f) - fmaxf(u0, (float)u));
                        const uint8_t *t = &sp->px[((size_t)v * sp->w + u) * 4];
                        float ta = t[3] / 255.0f * wgt;
                        acc[0] += t[0] / 255.0f * ta;
                        acc[1] += t[1] / 255.0f * ta;
                        acc[2] += t[2] / 255.0f * ta;
                        acc[3] += ta;
                    }
                }
                for (int k = 0; k < 4; k++)
                    acc[k] /= kx * ky;
            } else {
                float u = (x + 0.5f - ox) / bw * sp->w - 0.5f, v = (y + 0.5f - oy) / bh * sp->h - 0.5f;
                if (!(u < -0.5f || v < -0.5f || u > sp->w - 0.5f || v > sp->h - 0.5f)) {
                    int iu = (int)floorf(u), iv = (int)floorf(v);
                    float fu = u - iu, fv = v - iv;
                    for (int k = 0; k < 4; k++) {   /* (premultiplied before filtering: no dark fringes) */
                        int su = iu + (k & 1), sv = iv + (k >> 1);
                        su = su < 0 ? 0 : su >= sp->w ? sp->w - 1 : su;
                        sv = sv < 0 ? 0 : sv >= sp->h ? sp->h - 1 : sv;
                        const uint8_t *t = &sp->px[((size_t)sv * sp->w + su) * 4];
                        float wgt = ((k & 1) ? fu : 1 - fu) * ((k >> 1) ? fv : 1 - fv), ta = t[3] / 255.0f;
                        acc[0] += wgt * t[0] / 255.0f * ta;
                        acc[1] += wgt * t[1] / 255.0f * ta;
                        acc[2] += wgt * t[2] / 255.0f * ta;
                        acc[3] += wgt * ta;
                    }
                }
            }
            for (int k = 0; k < 4; k++)
                acc[k] = acc[k] < 0 ? 0 : acc[k] > 1 ? 1 : acc[k];
            px[(size_t)y * w + x] = (uint32_t)(acc[2] * 255 + 0.5f) | (uint32_t)(acc[1] * 255 + 0.5f) << 8 |
                                    (uint32_t)(acc[0] * 255 + 0.5f) << 16 | (uint32_t)(acc[3] * 255 + 0.5f) << 24;
        }
    Scaled *c = &s_scaled[s_nscaled++];
    *c = (Scaled){ sp->px, sp->w, sp->h, w, h, bw, bh, ox, oy, px };
    return c;
}

/* A picture over the box of size (bw, bh) centred at (cx, cy), at opacity a, blended premultiplied */
static void draw_sprite(const Sprite *sp, float cx, float cy, float bw, float bh, float a)
{
    if (!sp || !sp->px || bw < 1 || bh < 1 || bw > 4096 || bh > 4096)
        return;
    int x0 = (int)floorf(cx - bw / 2), y0 = (int)floorf(cy - bh / 2), x1 = (int)ceilf(cx + bw / 2),
        y1 = (int)ceilf(cy + bh / 2);
    const Scaled *sc = scaled(sp, x1 - x0, y1 - y0, bw, bh, cx - bw / 2 - x0, cy - bh / 2 - y0);
    if (!sc)
        return;
    over_box(x0, y0, x1, y1);
    a *= d_opacity;
    uint32_t A = (uint32_t)((a < 0 ? 0 : a > 1 ? 1 : a) * 256 + 0.5f);
    for (int y = y0 < 0 ? 0 : y0; y < y1 && y < s_h; y++) {
        const uint32_t *q = sc->px + (size_t)(y - y0) * sc->w - x0;
        uint32_t *row = s_px + (size_t)y * s_w;
        for (int x = x0 < 0 ? 0 : x0; x < x1 && x < s_w; x++) {
            uint32_t t = q[x];
            if (!(t >> 24))
                continue;
            uint32_t c = row[x], k = 255 * 256 - (t >> 24) * A, o = 0;   /* (what of the picture under it is kept) */
            for (int sh = 0; sh < 32; sh += 8)
                o |= (((c >> sh & 0xFF) * k + (t >> sh & 0xFF) * A * 255 + 255 * 128) / (255 * 256)) << sh;
            row[x] = o;
        }
    }
}

static void draw(const char *name, float cx, float cy, float bw, float bh, float a)
{
    draw_sprite(sprite(name), cx, cy, bw, bh, a);
}

static void draw_piece(const char *name, float cx, float cy, float bw, float bh, float a)
{
    draw_sprite(piece(name), cx, cy, bw, bh, a);
}

/* A button's picture, idle or held */
static void draw_button(const Ctrl *c, bool lit, float cx, float cy, float r, float a)
{
    if (s_art == ART_GAME) {
        char n[40];
        snprintf(n, sizeof n, lit ? "%s%s_lit" : "%s%s", c->piece,
                 c == &s_ctrl[HIDE] && d_autohide ? "_on" : "");   /* (an eye; struck through: hidden when idle) */
        draw_piece(n, cx, cy, 2.5f * r, 2.5f * r, a);
    } else {   /* (the disc about the button's size) */
        draw_sprite(standin_button((int)(c - s_ctrl)), cx, cy, (lit ? 2.6f : 2.5f) * r, (lit ? 2.6f : 2.5f) * r, a);
        if (lit)
            draw("touch_button_lit", cx, cy, 2.3f * r, 2.3f * r, 0.9f);
    }
}

#define IDLE 0.55f   /* how see-through a control is, untouched */

/* The controls untouched, the sticks without their knobs: drawn once for each size, then each picture starts
 * from it and adds only the knobs and what is held (a stick dragged redraws a few small pictures, not all) */
static uint32_t *s_bg;
static int s_bg_w, s_bg_h;
static float s_bg_aspect;
static enum Art s_bg_art;
static unsigned s_bg_own_gen;
static int s_bg_edit = -2;        /* the editor's chosen control, NCTRL with none; -1 the editor closed */
static float s_bg_opacity = -1;
static int s_bg_autohide = -1;

/* One of them; whole: moved to whole pixels, so its picture at each size is made once as it is dragged */
static void draw_ctrl(int i, bool whole)
{
    const Ctrl *c = &s_ctrl[i];
    Place at = place_at(c, d_aspect, d_own);
    float u = (float)s_h, cx = at.x * u, cy = at.y * u, r = at.r * u;
    float size = (c->kind == STICK ? 2 : c->kind == DPAD ? 2.2f : 2.5f) * r;
    if (whole) {
        cx = roundf(cx - size / 2) + size / 2;
        cy = roundf(cy - size / 2) + size / 2;
    }
    if (c->kind == STICK)
        draw_piece("pad", cx, cy, size, size, IDLE);
    else if (c->kind == DPAD)
        draw_piece("dpad", cx, cy, size, size, IDLE);
    else   /* (the pieces fill about four fifths of their picture: drawn a little over the button's size) */
        /* (the face buttons, and the two that press two, a little less see-through: X and A were faint) */
        draw_button(c, false, cx, cy, r, IDLE + ((i >= BA && i <= BY) || i == NINPO || i == WINDJUMP ? 0.2f : 0.1f));
}

static void draw_idle(void)
{
    memset(s_px, 0, sizeof(uint32_t) * (size_t)s_w * s_h);
    for (int i = 0; i < NCTRL; i++)
        if (shown(i) && i != d_sel)   /* (the editor's chosen one is drawn over them, as it moves) */
            draw_ctrl(i, false);
}

/* The picture is drawn in memory of our own and its changed boxes copied into the presenter's buffer: blended
 * in that buffer itself (the GPU's, mapped: slow to read on a phone) a dragged stick took a Pixel 4a from 60 fps
 * to 22 at the window's own size. */
static uint32_t *s_cv;
static Over s_cvrec;

static void box_copy(uint32_t *to, const uint32_t *from, const Over *o)
{
    for (int b = 0; b < o->n; b++)
        for (int y = o->box[b][1]; y < o->box[b][3]; y++)
            memcpy(to + (size_t)y * s_w + o->box[b][0], from + (size_t)y * s_w + o->box[b][0],
                   sizeof(uint32_t) * (size_t)(o->box[b][2] - o->box[b][0]));
}

static void draw_all(void)
{
    float u = (float)s_h;
    size_t px = (size_t)s_w * s_h;
    bool fresh = false;
    uint32_t *out = s_px;
    int edit = !d_edit ? -1 : d_sel < 0 ? NCTRL : d_sel;
    if (!s_bg || !s_cv || s_bg_w != s_w || s_bg_h != s_h || s_bg_aspect != d_aspect || s_bg_art != s_art ||
        s_bg_own_gen != d_own_gen || s_bg_edit != edit || s_bg_opacity != d_opacity || s_bg_autohide != d_autohide) {
        free(s_bg);
        free(s_cv);
        s_bg = malloc(sizeof(uint32_t) * px);
        s_cv = malloc(sizeof(uint32_t) * px);
        if (!s_bg || !s_cv) {
            free(s_bg);
            free(s_cv);
            s_bg = s_cv = NULL;
            s_bg_gen++;
            s_chg_n = -1;
            memset(out, 0, sizeof(uint32_t) * px);   /* (no memory: nothing shown) */
            return;
        }
        s_px = s_cv;
        draw_idle();
        memcpy(s_bg, s_cv, sizeof(uint32_t) * px);
        s_bg_w = s_w;
        s_bg_h = s_h;
        s_bg_aspect = d_aspect;
        s_bg_art = s_art;
        s_bg_own_gen = d_own_gen;
        s_bg_edit = edit;
        s_bg_opacity = d_opacity;
        s_bg_autohide = d_autohide;
        s_bg_gen++;
        fresh = true;
    } else if (s_cvrec.n >= 0) {
        box_copy(s_cv, s_bg, &s_cvrec);       /* (what was over the untouched controls: taken away) */
    } else {
        memcpy(s_cv, s_bg, sizeof(uint32_t) * px);
    }
    s_px = s_cv;
    Over was = s_cvrec;                       /* (the picture before this one) */
    bool was_ok = !fresh && was.n >= 0;
    s_cvrec.n = 0;
    s_rec = &s_cvrec;
    for (int i = 0; i < NCTRL; i++) {
        if (!shown(i))
            continue;
        const Ctrl *c = &s_ctrl[i];
        Place at = place_at(c, d_aspect, d_own);
        float cx = at.x * u, cy = at.y * u, r = at.r * u;
        if (i == d_sel) {   /* the editor's chosen one, the sticks' lit ring round it (and under it: it would dim it) */
            float size = (c->kind == BUTTON ? 2.7f : 2.3f) * r;
            draw_piece("pad_lit", roundf(cx - size / 2) + size / 2, roundf(cy - size / 2) + size / 2, size, size, 1.0f);
            draw_ctrl(i, true);
        }
        bool on = d_down[i];
        if (c->kind == STICK) {
            int s = i == RSTICK;
            float k = s ? KNOB * r : r;   /* (the knob's size) */
            float go = k > r ? 0.4f : 0.55f;   /* (how far it moves: inside the smaller ring) */
            float nx = cx + d_stick[s][0] * r * go, ny = cy + d_stick[s][1] * r * go;
            nx = roundf(nx - k / 2) + k / 2;   /* (moved by whole pixels: its picture at this size made once) */
            ny = roundf(ny - k / 2) + k / 2;
            draw_piece("nub", nx, ny, k, k, on ? 0.95f : IDLE + 0.2f);
            if (on) {
                draw_piece("pad_lit", cx, cy, 2 * r, 2 * r, 0.9f);
                draw_piece("nub_lit", nx, ny, k, k, 0.9f);
            }
        } else if (c->kind == DPAD && on) {
            static const struct { int bit; const char *lit; float dx, dy; } arms[] = {
                { XBOX_GAMEPAD_DPAD_UP, "dpad_north_lit", 0, -1 },
                { XBOX_GAMEPAD_DPAD_DOWN, "dpad_south_lit", 0, 1 },
                { XBOX_GAMEPAD_DPAD_LEFT, "dpad_west_lit", -1, 0 },
                { XBOX_GAMEPAD_DPAD_RIGHT, "dpad_east_lit", 1, 0 },
            };
            float size = 2.2f * r;   /* (the picture's arms are a third of it each) */
            draw_piece("dpad", cx, cy, size, size, 0.45f);   /* (over the untouched one: less see-through) */
            for (int a = 0; a < 4; a++)
                if (d_dpad & arms[a].bit)
                    draw_piece(arms[a].lit, cx + arms[a].dx * size / 3, cy + arms[a].dy * size / 3, size / 2,
                               size / 2, 0.95f);
        } else if (c->kind == BUTTON && on) {
            draw_button(c, true, cx, cy, r, 1.0f);   /* (the game's pieces: their own held picture) */
        }
    }
    if (d_edit) {
        for (int i = NCTRL; i < NALL; i++) {
            Place at = place_at(&s_ctrl[i], d_aspect, d_own);
            draw_button(&s_ctrl[i], false, at.x * u, at.y * u, at.r * u, 1.0f);
        }
    }
    s_rec = NULL;
    s_px = out;
    /* Into the presenter's buffer: where it differs from the picture that buffer holds (drawn some frames ago) */
    Over *o = NULL;
    for (int i = 0; i < OVER_BUFS; i++)
        if (s_over[i].px == out)
            o = &s_over[i];
    if (!o) {            /* (a buffer not seen before: in the place of the one least lately drawn) */
        static int next;
        o = &s_over[next++ % OVER_BUFS];
        o->px = out;
        o->n = -1;
    }
    if (o->n >= 0 && s_cvrec.n >= 0 && o->bg == s_bg_gen && o->w == s_w && o->h == s_h) {
        box_copy(out, s_cv, o);
        box_copy(out, s_cv, &s_cvrec);
    } else {
        memcpy(out, s_cv, sizeof(uint32_t) * px);
    }
    o->bg = s_bg_gen;
    o->w = s_w;
    o->h = s_h;
    o->n = s_cvrec.n;
    if (s_cvrec.n > 0)
        memcpy(o->box, s_cvrec.box, sizeof(int[4]) * (size_t)s_cvrec.n);
    /* Where this picture differs from the one before it: what either has over the untouched controls */
    if (was_ok && s_cvrec.n >= 0) {
        memcpy(s_chg, was.box, sizeof(int[4]) * (size_t)was.n);
        memcpy(s_chg + was.n, s_cvrec.box, sizeof(int[4]) * (size_t)s_cvrec.n);
        s_chg_n = was.n + s_cvrec.n;
    } else {
        s_chg_n = -1;
    }
}

/* The presenter's, after a picture it was given: the boxes (x0, y0, x1, y1) where it differs from the one given
 * before, so only those go to the GPU (the whole of it, ten megabytes at a phone's size, on each step of a
 * dragged stick took the game to 22 fps on a Pixel 4a). -1: all of it. */
int nv2a_overlay_changed(int (*box)[4], int max)
{
    if (s_chg_n < 0 || s_chg_n > max)
        return -1;
    memcpy(box, s_chg, sizeof(int[4]) * (size_t)s_chg_n);
    return s_chg_n;
}

/* The presenter asks first whether there is a picture at all */
bool nv2a_layer_wanted(void)
{
    return !xbox_InputControllerPresent();
}

/* The touch controls on screen (src/d3d/vk/backend.cpp: the Interact prompt kept off them) */
int ngb_touch_shown(void)
{
    return !xbox_InputControllerPresent() && __atomic_load_n(&s_art_shown, __ATOMIC_ACQUIRE);
}

/* The presenter's call (xboxrecomp present_sdl.c), with the window's size: the picture drawn into px (at most
 * max pixels) when it changed since *serial (0: draw it whatever), its size; false while hidden (a controller
 * in use, or nothing to draw them with yet). */
bool nv2a_overlay_picture(uint32_t win_w, uint32_t win_h, uint32_t *px, size_t max, uint32_t *ow, uint32_t *oh,
                          unsigned *serial)
{
    if (xbox_InputControllerPresent() || !win_w || !win_h) {
        pthread_mutex_lock(&s_lock);
        s_touch_ms = 0;   /* (shown for the time again once the controller goes, not found idle at once) */
        pthread_mutex_unlock(&s_lock);
        return false;
    }
    /* (the window's own size; one of more pixels than the presenter's buffer holds at three quarters, or half) */
    static int half = -1;
    if (half < 0)
        { const char *e = getenv("NGB_TOUCH_HALF"); half = e && *e == '1'; }
    int w = (int)win_w, h = (int)win_h;
    if (!half && (size_t)w * h > max) {
        w = (int)(win_w * 3 / 4);
        h = (int)(win_h * 3 / 4);
    }
    if (half || (size_t)w * h > max) {
        w = (int)(win_w / 2);
        h = (int)(win_h / 2);
    }
    if (!w || !h || (size_t)w * h > max)
        return false;
    pthread_mutex_lock(&s_lock);
    s_aspect = (float)win_w / (float)win_h;
    enum Art art = art_now();
    if (!s_own_known) {           /* (not drawn before the game's side has read the places: the settings are its) */
        __atomic_store_n(&s_art_shown, 0, __ATOMIC_RELEASE);
        pthread_mutex_unlock(&s_lock);
        return false;
    }
    if (art != s_art)
        s_serial++;               /* (the game's pieces made meanwhile: all again, a picture the presenter takes) */
    __atomic_store_n(&s_art_shown, art != ART_NONE, __ATOMIC_RELEASE);
    if (art == ART_NONE) {        /* (none yet: nothing over the game) */
        s_art = art;
        pthread_mutex_unlock(&s_lock);
        return false;
    }
    {   /* idle: hidden (the picture kept; shown again as it was, or drawn again for a change meanwhile) */
        uint64_t ms = SDL_GetTicks64();
        bool held = false;
        for (int f = 0; f < MAX_FINGERS; f++)
            held |= s_finger[f].used;
        if (!s_touch_ms || held)
            s_touch_ms = ms;   /* (the first picture: shown for the time, then hidden) */
        if (s_autohide == 1 && !s_edit && ms - s_touch_ms > IDLE_HIDE_MS) {
            pthread_mutex_unlock(&s_lock);
            return false;
        }
    }
    unsigned now = s_serial;
    bool changed = *serial != now;
    if (changed) {
        memcpy(d_down, s_down, sizeof d_down);
        memcpy(d_stick, s_stick, sizeof d_stick);
        d_dpad = s_dpad;
        d_aspect = s_aspect;
        memcpy(d_own, s_own, sizeof d_own);
        d_own_gen = s_own_gen;
        d_edit = s_edit;
        d_sel = s_edit ? s_sel : -1;
        d_opacity = (s_opacity < 0 || s_edit ? 100 : s_opacity) / 100.0f;   /* (all to be seen while edited) */
        d_autohide = s_autohide == 1;
    }
    pthread_mutex_unlock(&s_lock);
    *ow = (uint32_t)w;
    *oh = (uint32_t)h;
    if (changed) {
        s_px = px;
        s_w = w;
        s_h = h;
        s_art = art;
        draw_all();
        *serial = now;
    }
    return true;
}
