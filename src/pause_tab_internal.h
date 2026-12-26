/*
 * pause_tab_internal.h -- internal interface shared by pause_tab.c,
 * pause_tab_prompts.c, and pause_tab_hooks.c.
 */
#ifndef NGB_PAUSE_TAB_INTERNAL_H
#define NGB_PAUSE_TAB_INTERNAL_H

#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xbox_memory_layout.h"
#include "launcher.h"
#include "ingame_menu.h"
#include "pause_tab.h"
#include "bindings.h"
#include "game_prompts.h"
#include "menu_mouse.h"
#include "input/xinput_xbox.h"
#include <SDL_timer.h>

/* Rounding inline: built for any x86-64 (no SSE4.1) */
static inline long ngb_lroundf(float x) { return (long)(x >= 0 ? x + 0.5f : x - 0.5f); }
static inline float ngb_floorf(float x) { float t = (float)(long)x; return t > x ? t - 1 : t; }
static inline float ngb_ceilf(float x) { float t = (float)(long)x; return t < x ? t + 1 : t; }
static inline int ngb_ifloor(double x) { int t = (int)x; return t > x ? t - 1 : t; }
static inline int ngb_iceil(double x) { int t = (int)x; return t < x ? t + 1 : t; }
#include "stb_truetype.h"
#define lroundf(x) ngb_lroundf(x)
#define floorf(x) ngb_floorf(x)
#define ceilf(x) ngb_ceilf(x)

extern const unsigned char ngb_font_tab[], ngb_font_body[], ngb_font_label[];
extern const unsigned int ngb_font_tab_len, ngb_font_body_len;
int ngb_recomp_menu_active(void);
void ngb_menu_mark(void);

/* Shared sprite/texture IDs and geometry constants */
#define PT_TAB      5
#define PT_SPRITE   0x7F00
#define PT_TEX      0x516
#define PT_N        4             /* the Settings plate, its glow, the page, Exit's plate as the seventh */
#define PT_EXIT     (PT_SPRITE + 3)
#define DLG_SPRITE  (PT_SPRITE + 8)
#define DLG_TEX     (PT_TEX + 8)

#define PAGE_W 450
#define PAGE_H 450
#define PAGE_X 250
#define PAGE_Y 118
#define PAGE_TW 1024
#define PAGE_TH 1024
/* Menu Resolution (setting 67, #356): High draws the pause menu's Settings and Exit pages with s_hd times the texels
 * each way. The guest's textures keep their size (its contiguous memory is short) and hold the page made smaller; the
 * renderer draws the large one in their place (ngb_texture_hd). Laid out in the page's own texels (PAGE_TW) as before,
 * drawn in these: PX_TW wide, and only as far down as the screen's foot (row 558 of 1024) and a little more. */
#define HD_MAX 2
extern int s_hd;                      /* 1 Original, HD_MAX High */
#define PX_TW (PAGE_TW * s_hd)
#define PX_TH (s_hd > 1 ? 640 * s_hd : PAGE_TH)
#define PX_MAX_W (PAGE_TW * HD_MAX)
#define PX_MAX_H (640 * HD_MAX)

#define SL_SPRITE (PT_SPRITE + 0x40)
#define SL_N 384
#define SB_TEX (PT_TEX + 0x40)
#define PGT_W 256
#define PGT_H 128
#define PGT_SW (PGT_W - 2)
#define PGT_SH (PGT_H - 2)
#define PGT_C ((PAGE_TW + PGT_SW - 1) / PGT_SW)
#define PGT_R ((PAGE_TH + PGT_SH - 1) / PGT_SH)
#define PGT_N (PGT_C * PGT_R)
#define PGT_TEX (PT_TEX + 0x50)

#define OV_SPRITE (PT_SPRITE + 11)
#define OV_TEX    (PT_TEX + 11)
#define OV_X 99
#define OV_Y 86
#define OV_H 270
#define OV_S 1.16f

#define SM_SPRITE  (PT_SPRITE + 14)
#define SM_SPRITE2 (PT_SPRITE + 16)
#define SM_TEX     (PT_TEX + 14)
#define SM_TEX2    (PT_TEX + 16)

#define GL_SPRITE (PT_SPRITE + 17)
#define GL_TEX    (PT_TEX + 17)
#define GH_SPRITE (PT_SPRITE + 18)
#define GH_TEX    (PT_TEX + 18)

#define CP_SPRITE (PT_SPRITE + 12)
#define CP_TEX    (PT_TEX + 12)

#define TL_SPRITE (PT_SPRITE + 15)
#define TL_TEX    (PT_TEX + 15)

#define TK_SPRITE (PT_SPRITE + 9)
#define TK_TEX    (PT_TEX + 9)
#ifdef __ANDROID__
#define SAVES_SPRITE (PT_SPRITE + 19)
#define SAVES_TEX    (PT_TEX + 19)
#endif

#define PT_SCALE 0.88f
#define EXIT_TAB (pt_tabs() == 7 ? 6u : 5u)

#define ENV_ONCE(name) (__extension__({ static const char *v_ = (const char *)1; \
    if (v_ == (const char *)1) v_ = getenv(name); v_; }))

typedef struct {
    uint32_t hdr, data;           /* guest: the texture's header and texels */
    int w, h;
} GuestTex;

static inline uint32_t pt_mix_impl(uint32_t c, uint32_t rgb, float a)
{
    int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    r += (int)lroundf(((int)(rgb >> 16 & 255) - r) * a);
    g += (int)lroundf(((int)(rgb >> 8 & 255) - g) * a);
    b += (int)lroundf(((int)(rgb & 255) - b) * a);
    return (c & 0xFF000000u) | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
}
#define mix pt_mix_impl

/* Namespace internal cross-TU symbols with ngb_pt_ to prevent linker collisions */
#define read_texture    ngb_pt_read_texture
#define make_texture    ngb_pt_make_texture
#define upload          ngb_pt_upload
#define glyph           ngb_pt_glyph
#define game_font_ready ngb_pt_game_font_ready
#define game_text       ngb_pt_game_text
#define draw_text       ngb_pt_draw_text
#define text_width      ngb_pt_text_width
#define box_blur        ngb_pt_box_blur
#define rp_skip         ngb_pt_rp_skip
#define rp_check        ngb_pt_rp_check
#define sprite_def      ngb_pt_sprite_def
#define sprite_rgba     ngb_pt_sprite_rgba
#define sprite          ngb_pt_sprite
#define pt_tabs         ngb_pt_tabs
#define pt_tab_x        ngb_pt_tab_x
#define sl_verts        ngb_pt_sl_verts
#define pt_draw         ngb_pt_draw
#define pt_exit_draw    ngb_pt_exit_draw
#define pt_rows         ngb_pt_rows
#define pic_gen         ngb_pt_pic_gen
#define picture_icon    ngb_pt_picture_icon
#define key_icon        ngb_pt_key_icon
#define kc_tab_seen     ngb_pt_kc_tab_seen
#define kc_tab_keys     ngb_pt_kc_tab_keys
#define kc_check        ngb_pt_kc_check
#define ps_check        ngb_pt_ps_check
#define hold_check      ngb_pt_hold_check

#define s_dlg_def       ngb_pt_s_dlg_def
#define s_dlg_entry     ngb_pt_s_dlg_entry
#define s_entries       ngb_pt_s_entries
#define s_defs          ngb_pt_s_defs
#define s_ready         ngb_pt_s_ready
#define s_game_font     ngb_pt_s_game_font
#define s_font_bold     ngb_pt_s_font_bold
#define s_pgt_entry     ngb_pt_s_pgt_entry
#define s_sb_entry      ngb_pt_s_sb_entry
#define s_sl_defs       ngb_pt_s_sl_defs
#define s_ov_entry      ngb_pt_s_ov_entry
#define s_ov_def        ngb_pt_s_ov_def
#define s_ov_open       ngb_pt_s_ov_open
#define s_sm_entry      ngb_pt_s_sm_entry
#define s_sm_def        ngb_pt_s_sm_def
#define s_gl_entry      ngb_pt_s_gl_entry
#define s_gl_def        ngb_pt_s_gl_def
#define s_gh_entry      ngb_pt_s_gh_entry
#define s_gh_def        ngb_pt_s_gh_def
#define s_cp_entry      ngb_pt_s_cp_entry
#define s_cp_def        ngb_pt_s_cp_def
#define s_tl_def        ngb_pt_s_tl_def
#define s_tl_entry      ngb_pt_s_tl_entry
#define s_tab_first     ngb_pt_s_tab_first
#define s_tab_last      ngb_pt_s_tab_last
#define s_tab_bright    ngb_pt_s_tab_bright
#define s_tab_alpha     ngb_pt_s_tab_alpha
#define s_tk_entry      ngb_pt_s_tk_entry
#define s_tk_defs       ngb_pt_s_tk_defs
#define s_cap_top       ngb_pt_s_cap_top
#define s_cap_h         ngb_pt_s_cap_h
#define s_focus         ngb_pt_s_focus

/* Defined in pause_tab.c */
extern uint32_t s_dlg_def, s_dlg_entry;
extern uint32_t s_entries, s_defs;
extern int s_ready;
uint32_t pt_exit_plate(void);      /* Exit's plate: ours when it is the seventh tab, else the game's */
extern int s_focus;
extern int s_game_font;
extern float s_cap_top, s_cap_h;
extern stbtt_fontinfo s_font_bold;
extern uint32_t s_pgt_entry[PGT_N];
extern uint32_t s_sb_entry, s_sl_defs;
extern uint32_t s_ov_entry, s_ov_def;
extern int s_ov_open;
extern uint32_t s_sm_entry[2], s_sm_def[2];
extern uint32_t s_gl_entry, s_gl_def;
extern uint32_t s_gh_entry, s_gh_def;
extern uint32_t s_cp_entry[2], s_cp_def[2];
extern uint32_t s_tl_def, s_tl_entry;
#ifdef __ANDROID__
extern uint32_t s_saves_def, s_saves_entry;
extern int s_rp_emitting, s_rp_pending;
int ngb_recomp_saves_state(void);
void rp_saves_capture(uint32_t p);
#endif

uint32_t *read_texture(uint32_t hdr, uint32_t pal_hdr, int *w, int *h);
int make_texture(GuestTex *t, int w, int h, uint32_t fmt_low);
void upload(const GuestTex *t, const uint32_t *px);
int glyph(int c, float cell[4]);
int game_font_ready(void);
float game_text(uint8_t *m, int w, int h, const char *s, float px, float sx, float x, float base);
float draw_text(uint8_t *m, int w, int h, const stbtt_fontinfo *f, const char *s, float px, float sx, float x, float base);
float text_width(const stbtt_fontinfo *f, const char *s, float px, float sx);
int ngb_pt_init_font(stbtt_fontinfo *info, const unsigned char *data, int offset);
void box_blur(float *v, int w, int h, int r);
int rp_skip(uint32_t id);
void rp_check(uint32_t id);
uint32_t sprite_def(uint32_t id);
void sprite_rgba(uint32_t id, int x, int y, int z, uint8_t anchor, float sx, float sy, float bright, float alpha, uint32_t argb);
void sprite(uint32_t id, int x, int y, int z, uint8_t anchor, float sx, float sy, float bright, float alpha);
int pt_tabs(void);
int pt_tab_x(int i, int x6);
void sl_verts(int i, uint32_t verts);
void pt_draw(void);
void pt_exit_draw(void);
void pt_rows(void);

/* Defined in pause_tab_prompts.c */
extern float s_tab_first[4], s_tab_last[4];
extern float s_tab_bright, s_tab_alpha;
extern uint32_t s_tk_entry, s_tk_defs;
unsigned pic_gen(void);
int picture_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, const char *name, float at[4]);
void key_icon(uint32_t *px, int pw, int ph, float x0, float y0, float x1, float y1, int in);
void kc_tab_seen(uint32_t id, float x0, float y0, float x1, float y1, float bright, float alpha);
void kc_tab_keys(void);
void kc_check(uint32_t id);
void ps_check(uint32_t id);
void hold_check(uint32_t id);

#endif
