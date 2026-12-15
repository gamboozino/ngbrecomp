/*
 * pause_tab_prompts.c -- keyboard, PlayStation, and hold button prompt
 * sprite replacements (split from pause_tab.c).
 */
#include "pause_tab_internal.h"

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
unsigned pic_gen(void)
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
    if (!s_font_bold.data && !ngb_pt_init_font(&s_font_bold, ngb_font_label, 0))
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
int picture_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, const char *name,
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
void key_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, int in)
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
float s_tab_first[4], s_tab_last[4];
float s_tab_bright = 1, s_tab_alpha = 1;   /* the L plate's (sprite 0x16F): dimmed as an item is used (#215) */
void kc_tab_seen(uint32_t id, float x0, float y0, float x1, float y1, float bright, float alpha)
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
static GuestTex s_tk[3];              /* 0 the keys, 1 the PlayStation buttons, 2 the Nintendo ones (ZL, ZR) */
uint32_t s_tk_entry, s_tk_defs;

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

void kc_tab_keys(void)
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
void kc_check(uint32_t id)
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
void ps_check(uint32_t id)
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

void hold_check(uint32_t id)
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
