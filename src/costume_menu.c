/*
 * costume_menu.c -- the Costume Selection with the costumes the game never offers, and the cursed look.
 *
 * The game has eight costumes (chr_ryu.afs, chr_ryua-g.afs: 0-7) but its Costume Selection (New Game's,
 * and Load Game's Costume) offers five: the game's choice and 4-7, from a table of 12-byte entries at
 * 0x3E9D0C -- the picture's sprite id (the locked one id + 5), the flag that unlocks it
 * (sub_001DB520) and the costume. The list here is that one and NG2004's Ninja of the Future (2) and Shinobi
 * Shozoku (1) after it. Those two are locked as the game's own are (a white shape, not chosen) until All Costumes
 * is on (src/cheats.c) or the game's four are all earned; their shapes are the game's own unused first two of
 * cos_menu.spr (0x755, the game's choice's, and 0x756), and their pictures ours (src/pause_tab.c: the default
 * picture as a dark silhouette with the costume's name, or the player's own). Costume 3 is left out: it is the
 * default costume with the curse Doku lays on Ryu, which every costume has (below).
 *
 * The functions below are the lifted ones (src/manual_functions.json) with each change marked "Costumes:"; the
 * picture carousel's round list of eleven entry pointers (five, then six more to wrap) is worked out from the row
 * instead.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL_thread.h>

#include "xbox_memory_layout.h"   /* xbox_HeapAlloc */

#define GAME_TABLE 0x3E9D0C       /* the game's five */
#define EXTRAS 2
#define EXTRA_FLAG 0x100          /* an extra costume's "flag" (| which): unlocked as extra_unlocked() says */

int ngb_pc_setting(int which);                 /* src/ingame_menu.c: 16 All Costumes */
uint32_t ngb_extra_costume_picture(int n);     /* src/pause_tab.c: costume n's picture, sprite id; 0 none */

static uint32_t s_table;          /* ours: the game's five, then 1-2 */
static int s_n = 5;               /* how many are offered (set as the menu opens) */

static uint32_t table(void)
{
    if (!s_table) {
        s_table = xbox_HeapAlloc(12 * (5 + EXTRAS), 4);
        memcpy((void *)XBOX_PTR(s_table), (void *)XBOX_PTR(GAME_TABLE), 12 * 5);
    }
    return s_table;
}

/* The game's own four costumes all earned (its flags 1-4, bytes of the system data: sub_001DB520): the two
 * it never offers are unlocked then without the cheat too (#253): nothing in the game unlocks them. */
static int all_earned(void)
{
    for (int i = 0; i < 4; i++)
        if (!MEM8(0xDB941C + i))
            return 0;
    return 1;
}

/* The game's story cleared on a difficulty (0x589755: 0 Ninja Dog, 1 Normal, 2 Hard, 3 Very Hard, 4 Master Ninja), as
 * sub_001DADC0 records it at the end: 0xDB9868 + the difficulty, 1 until then, 0 once cleared. Any clear sets flag 7
 * (Hard unlocked, 0xDB9472), a Very Hard or Master Ninja one flag 9 (0xDB9474), both of the system data. */
static int cleared_any(void) { return MEM8(0xDB9472) != 0; }
static int cleared_very_hard(void) { return MEM8(0xDB9474) != 0; }
/* (its clear time too, 0xDB9870 + 4 x the difficulty, also written by sub_001DADC0: the byte is set back to 1 by
 * the Ranking's upload, sub_00301F40) */
static int cleared_master_ninja(void) { return MEM8(0xDB9868 + 4) == 0 || MEM32(0xDB9870 + 4 * 4) != 0; }

/* What unlocks what, as Ninja Gaiden (2004) gave them (#316, #264), All Costumes all of them, and the game's own four
 * all earned both extras as before (#253): the Shinobi Shozoku (extra 0) and the Legendary Black Falcon from the
 * first chapter with any clear, the Ninja of the Future (extra 1) with Master Ninja's, the curse (the Fiend Curse of
 * the 2004 game) with Very Hard's. */
static int extra_unlocked(int i)
{
    if (ngb_pc_setting(16) || all_earned())
        return 1;
    return i == 0 ? cleared_any() : cleared_master_ninja();
}
static int curse_unlocked(void) { return ngb_pc_setting(16) || cleared_very_hard(); }
static int falcon_unlocked(void) { return ngb_pc_setting(16) || cleared_any(); }

/* In place of the game's flag check (sub_001DB520, ecx the flag, eax the answer): an extra costume's, answered
 * here; 0 for the game's own, which the caller then asks the game. */
static int extra_flag(void)
{
    if (!(ecx & EXTRA_FLAG))
        return 0;
    eax = (uint32_t)extra_unlocked((int)(ecx & 1));
    return 1;
}

/* As the menu opens, the list: the game's five, the locked ones as the game shows them (white shapes,
 * not chosen: its own checks of the flag, #246), then the extra costumes. Locked, an extra's sprite is its
 * shape - 5, as the game draws a locked entry's; unlocked, our picture (the shape itself until it is made). */
static void costume_count_now(void)
{
    uint32_t t = table();
    memcpy((void *)XBOX_PTR(t), (void *)XBOX_PTR(GAME_TABLE), 12 * 5);
    s_n = 5;
    for (int j = 0; j < EXTRAS; j++) {
        const int i = EXTRAS - 1 - j;                 /* (the Ninja of the Future first, then the Shinobi Shozoku) */
        const int open = extra_unlocked(i);
        uint32_t id = open ? ngb_extra_costume_picture(1 + i) : 0;
        uint32_t e = t + 12 * s_n;
        MEM32(e) = id ? id : open ? 0x755u + (uint32_t)i : 0x750u + (uint32_t)i;
        MEM32(e + 4) = EXTRA_FLAG | (uint32_t)i;
        MEM32(e + 8) = (uint32_t)(1 + i);
        s_n++;
    }
}

/* ---------- the cursed look ----------
 *
 * Doku's curse is Ryu's model variant 1 (object 0 +0x277A, set through sub_00308630), which the saved game keeps
 * at 0x5896FC (sub_002FBF50 copies it there; sub_002FC190 gives it back to Ryu as each area starts) -- each
 * costume's model has it. A costume chosen with the right trigger or Shift held is worn cursed: the variant is
 * written into the saved game as the next area starts; without it the curse is cleared (not in chapter 15, where the
 * story's own curse is on him: Doku's at the end of chapter 14). As it is chosen Doku plays a pain sound (chr_doku.afs: doku.wva's 33rd line, doku_j.wva's 47th
 * with the Japanese voices, 0xDB9413 0). The game's choice chosen with the left trigger or Ctrl is the Legendary
 * Black Falcon itself, and at New Game Ryu plays a confirmation line (cmn.afs: ryu.wva's 72nd line, ryu_j.wva's
 * 77th). NGB_QUIET_CONFIRM=1 keeps them both quiet. */
int ngb_curse_modifier_held(void);             /* src/bindings.c */
int ngb_falcon_modifier_held(void);            /* src/bindings.c */
int ngb_game_file_path(const char *archive, char *out, size_t n);   /* src/quick_ui.c */
void dsound_hle_play_pcm(const int16_t *pcm, uint32_t n, uint32_t rate, float gain);   /* src/audio/dsound_hle.cpp */

static int s_curse_pending = -1;  /* the variant for the next area start; -1 none */
static int s_curse_costume = -1;  /* ... chosen in Load Game's Costume: only for a save wearing it (0x589760); -1 any */

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* Xbox ADPCM (IMA, mono 36-byte blocks of 64 frames) to 16-bit */
static void adpcm_decode(const uint8_t *b, uint32_t blocks, int16_t *out)
{
    static const int ix[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };
    static const int st[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55,
        60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494,
        544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
        3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289,
        16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
    for (uint32_t k = 0; k < blocks; k++, b += 36) {
        int pred = (int16_t)(b[0] | b[1] << 8), idx = b[2] > 88 ? 88 : b[2];
        int16_t *o = out + k * 64;
        o[0] = (int16_t)pred;
        for (int j = 0; j < 63; j++) {
            int n = b[4 + j / 2] >> ((j & 1) * 4) & 15, step = st[idx], diff = step >> 3;
            if (n & 1) diff += step >> 2;
            if (n & 2) diff += step >> 1;
            if (n & 4) diff += step;
            pred = n & 8 ? pred - diff : pred + diff;
            pred = pred < -32768 ? -32768 : pred > 32767 ? 32767 : pred;
            idx += ix[n];
            idx = idx < 0 ? 0 : idx > 88 ? 88 : idx;
            o[1 + j] = (int16_t)pred;
        }
    }
}

/* A voice line (line, from 0) of a .wva in a game archive, from the player's copy (a mod's first), at gain: nothing
 * if it cannot be read */
static void play_line_now(const char *archive, const char *want, uint32_t line, float gain)
{
    char path[4200];
    FILE *f = ngb_game_file_path(archive, path, sizeof path) ? fopen(path, "rb") : NULL;
    uint8_t h[8], *names = NULL, *w = NULL;
    uint32_t n = 0, off = 0, size = 0;
    if (!f || fread(h, 1, 8, f) != 8 || memcmp(h, "AFS", 4) || (n = le32(h + 4)) == 0 || n > 4096)
        goto done;
    uint8_t *ents = malloc((n + 1) * 8);
    if (!ents || fread(ents, 8, n + 1, f) != n + 1) {
        free(ents);
        goto done;
    }
    names = malloc(48 * n);
    if (names && !fseek(f, (long)le32(ents + 8 * n), SEEK_SET) && fread(names, 48, n, f) == n)
        for (uint32_t i = 0; i < n; i++)
            if (!strncmp((const char *)names + 48 * i, want, 32)) {
                off = le32(ents + 8 * i);
                size = le32(ents + 8 * i + 4);
            }
    free(ents);
    if (!size || size > (8u << 20) || !(w = malloc(size)) || fseek(f, (long)off, SEEK_SET) || fread(w, 1, size, f) != size)
        goto done;
    if (size < 8 || 8 + 4 * (uint64_t)line > size || le32(w) <= line)
        goto done;
    uint32_t at = le32(w + 4 + 4 * line) & 0x7FFFFFFF;   /* (its top bit a mark) */
    if ((uint64_t)at + 0x30 > size)
        goto done;
    uint32_t bytes = le32(w + at), tag = w[at + 4] | w[at + 5] << 8, ch = w[at + 6] | w[at + 7] << 8;
    uint32_t rate = le32(w + at + 8);
    if (tag != 0x69 || ch != 1 || rate < 4000 || rate > 96000 || (uint64_t)at + 0x30 + bytes > size)
        goto done;
    uint32_t blocks = bytes / 36;
    int16_t *pcm = malloc((size_t)blocks * 64 * sizeof *pcm);
    if (pcm) {
        adpcm_decode(w + at + 0x30, blocks, pcm);   /* (the data 0x30 on: the header, the size first) */
        dsound_hle_play_pcm(pcm, blocks * 64, rate, gain);
        free(pcm);
    }
done:
    if (!size || !w)
        fprintf(stderr, "[COSTUME] voice line not found (%s/%s)\n", archive, want);
    free(names);
    free(w);
    if (f)
        fclose(f);
}

/* ... read and decoded on a thread of its own, so the menu does not wait on the disc; at the game's Voice Volume
 * (OPTIONS, Audio Settings: 0x44D460, 0-100; 0.3 at its default 60) */
struct line_job { const char *archive, *want; uint32_t line; float gain; };
static int line_thread(void *p)
{
    struct line_job *j = p;
    play_line_now(j->archive, j->want, j->line, j->gain);
    free(j);
    return 0;
}
static void play_line(const char *archive, const char *want, uint32_t line)
{
    uint32_t v = MEM32(0x44D460);
    struct line_job *j = malloc(sizeof *j);
    if (!j || !v)
        goto none;
    *j = (struct line_job){ archive, want, line, 0.5f * (float)(v > 100 ? 100 : v) / 100.0f };
    SDL_Thread *t = SDL_CreateThread(line_thread, "costume-voice", j);
    if (t) {
        SDL_DetachThread(t);
        return;
    }
none:
    free(j);
}

/* The main menu's choice, kept in its object (0xC075C0 +0x90, src/main_menu.c): 0 New Game, 1 Load Game, 2 Missions */
static int new_game(void) { return MEM32(0xC075C0 + 0x90) == 0; }

/* The voices: 0xDB9413 0 the Japanese ones */
static int japanese_voices(void) { return MEM8(0xDB9413) == 0; }

/* NGB_QUIET_CONFIRM=1: no voice line as a costume is chosen */
static int quiet(void)
{
    const char *q = getenv("NGB_QUIET_CONFIRM");
    return q && *q && *q != '0';
}

/* A costume chosen (the menu's A, its own checks passed). With the right trigger (Shift) held it is worn cursed,
 * without it not (chapter 15 keeps the story's own curse, below). The game's choice chosen with the left trigger
 * (Ctrl) is the Legendary Black Falcon itself. */
static void costume_chosen(void)
{
    const int curse = curse_unlocked(), rt = ngb_curse_modifier_held(), lt = ngb_falcon_modifier_held();
    const int cursed = curse && rt;   /* (costume 3 below is cursed with variant 0: Doku all the same) */
    s_curse_pending = cursed ? 1 : curse ? 0 : -1;   /* (no curse to choose: the save's left as it is) */
    s_curse_costume = -1;
    fprintf(stderr, "[COSTUME] costume %u chosen%s\n", LO8(edx), cursed ? ", cursed" : "");
    if (cursed && LO8(edx) == 0xFF) {
        /* The game's choice (the Legendary Black Falcon's picture: the game picks the costume by the chapter, the
         * Shinobi Shozoku for a New Game's first) cursed: the game's own cursed Ryu, costume 3, its model cursed
         * already -- worn from the first chapter too. */
        MEM8(ebx + 0x3D) = 3;
        SET_LO8(edx, 3);
        s_curse_pending = 0;
    } else if (LO8(edx) == 0xFF && lt && falcon_unlocked()) {
        /* chosen with the left trigger or Ctrl: the Legendary Black Falcon itself, costume 0, from the first chapter
         * (the cursed one above wins when both are held) */
        MEM8(ebx + 0x3D) = 0;
        SET_LO8(edx, 0);
        if (new_game() && !quiet())                     /* (New Game's, not a mission's: Ryu's line) */
            play_line("cmn.afs", japanese_voices() ? "ryu_j.wva" : "ryu.wva", japanese_voices() ? 76 : 71);
    }
    if (LO8(edx) != 0xFF && MEM32(0xC075C0 + 0x90) == 1)
        s_curse_costume = LO8(edx);                   /* (Load Game's Costume: for one save of the list) */
    if (cursed && !quiet())                           /* (Doku's line) */
        play_line("chr_doku.afs", japanese_voices() ? "doku_j.wva" : "doku.wva", japanese_voices() ? 46 : 32);
}

/* Back on the main menu (src/main_menu.c): a pick not taken into a game by then is dropped (chosen, then backed
 * out of), so a save loaded later is not given it */
void ngb_costume_menu_left(void)
{
    s_curse_pending = -1;
    s_curse_costume = -1;
}

/* Chapter 15 (0xDB9AC6 15: it counts them from 1, as a chapter 15 save loaded shows; read from the save by the area
 * start, 0 as the costume is chosen): Doku's curse at the end of chapter 14 is on Ryu for all of it; a costume chosen without
 * the curse leaves it. */
static int story_cursed_chapter(void)
{
    return MEM8(0xDB9AC6) == 15;
}

static void give_variant(uint32_t model, int v)
{
    const uint32_t s_ebx = ebx, s_esi = esi, s_edi = edi, s_ebp = g_ebp, s_esp = esp, s_seh = g_seh_ebp;
    MEM16(0x4B75CA) = (uint16_t)v;
    PUSH32(esp, 0);
    PUSH32(esp, 1);
    PUSH32(esp, (uint32_t)v);
    PUSH32(esp, model);
    PUSH32(esp, 0);   /* (the return address the callee's ret takes) */
    sub_00308630();
    ebx = s_ebx; esi = s_esi; edi = s_edi; g_ebp = s_ebp; esp = s_esp; g_seh_ebp = s_seh;
}

/* As the game checks before it gives the variant (sub_002FC190): the model's entry in the list at 0xC05E2C (0xB0
 * bytes each, in use when its first byte is set, the model at +4; 0xC05E34 of them in use) not busy (+0xC 0); none,
 * ready */
static int model_ready(uint32_t model)
{
    uint32_t e = MEM32(0xC05E2C), n = MEM32(0xC05E34);
    for (int guard = 0; n && e && guard < 4096; guard++, e += 0xB0)
        if (MEM8(e)) {
            if (MEM32(e + 4) == model)
                return MEM16(e + 0xC) == 0;
            n--;
        }
    return 1;
}

static void fc190_orig(void);

/* sub_002FC190, as each area starts: the saved game's copy of Ryu (his sword, 0x5895BA..., and his variant,
 * 0x5896FC) given to him, his variant through sub_00308630 -- in a game under way only (0x589753, the saved game's
 * "started" flag: not as a New Game or a mission starts). The variant chosen is put in the saved game first, so the
 * game itself gives it; where it gives nothing, it is given here, as the game would (Ryu is made by then). */
void sub_002FC190(void)
{
    int want = s_curse_pending;
    s_curse_pending = -1;
    if (want >= 0 && s_curse_costume >= 0 && MEM8(0x589760) != (uint8_t)s_curse_costume)
        want = -1;                             /* (chosen for a save other than the one loaded) */
    if (s_curse_costume >= 0)
        fprintf(stderr, "[COSTUME] area start: worn %u, chosen %d, variant %d\n", MEM8(0x589760), s_curse_costume, want);
    s_curse_costume = -1;
    if (want == 0 && story_cursed_chapter())
        want = -1;                             /* (the story's curse kept) */
    if (want >= 0 && MEM16(0x5896FC) != (uint16_t)want) {
        MEM16(0x5896FC) = (uint16_t)want;
        for (uint32_t a = 0x7F1A94; a < 0x7F1A94 + 24; a++)
            MEM8(a) = 1;                       /* (the game's checksums taken anew, as after a cheat's write) */
    }
    const int started = MEM8(0x589753);
    fc190_orig();
    if (want < 0)
        return;
    const uint32_t model = MEM32(0x4B752C);   /* object 0 (Ryu) +0x26DC */
    if (!started && model && model_ready(model) && MEM16(0x4B75CA) != (uint16_t)want)
        give_variant(model, want);
}


/**
 * sub_001773F0
 * Original: 0x001773F0 - 0x00177555 (357 bytes, 105 insns)
 * Category: game_vtable
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_001773F0(void)
{
    RECOMP_ENTRY(0x001773F0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* frameless: caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    ebp = g_seh_ebp; /* fpo_leaf: inherit caller's frame */

loc_001773F0: ;
    eax = MEM32(esi);
    PUSH32(esp, ebx);
    PUSH32(esp, ebp);
    PUSH32(esp, edi);
    ecx = esi;
    { uint32_t _icall_esp = g_esp;
    { uint32_t _icall_target = MEM32(eax); PUSH32(esp, 0x001773F9u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x001773F7u); } /* indirect call */
    }

loc_001773F9: ;
    edx = MEM32(esi);
    { uint32_t _icall_esp = g_esp;
    {
        extern void ngb_sprite_range_dump(void);   /* src/pause_tab.c: debugging */
        ngb_sprite_range_dump();
    }
    costume_count_now();                      /* Costumes: how many this time */
    PUSH32(esp, (uint32_t)(s_n - 1));         /* Costumes: the last row */
    ecx = esi;
    { uint32_t _icall_target = MEM32(edx + 0x18); PUSH32(esp, 0x00177402u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x001773FFu); } /* indirect call */
    }

loc_00177402: ;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    ebp = 0; /* xor self */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_00177410;

    /* nop */

loc_00177410: ;
    eax = ZX8(MEM8(esi + 0x3D));
    _fa = (uint32_t)(MEM32(edi + table() + 8)) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;   /* Costumes: ours */
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(edi + 0x3E9D14), eax (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00177424; /* jne: not equal / not zero */

loc_0017741C: ;
    edx = MEM32(esi);
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, ebp);
    ecx = esi;
    { uint32_t _icall_target = MEM32(edx + 0xC); PUSH32(esp, 0x00177424u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x00177421u); } /* indirect call */
    }

loc_00177424: ;
    _fb = (uint32_t)(0xC) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    edi = edi + 0xC;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ebp++;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(12 * s_n) & 0xFFFFFFFFu;   /* Costumes: all of ours */
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, 0x3C (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_00177410; /* jb: below (unsigned <) */

loc_0017742D: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    eax = 0x74F;
    MEM32(0x45A7DC) = eax;
    edx = 0x6D5;
    MEM32(0x45A7E4) = edx;
    ecx = 0x6D6;
    MEM32(0x45A7E0) = ecx;
    MEM16(0x45A7F0) = 0xF5;
    eax = 1;
    MEM32(0x45A7D0) = eax;
    MEM32(0x45A7D4) = ebx;
    MEMF(0x45A7D8) = xmm0.f[0]; /* movss */
    edi = 0x6D8;
    MEM32(0x45A7E8) = edi;
    ebp = 0x6D7;
    MEM32(0x45A7EC) = ebp;
    edx = ebx;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, eax (32-bit) */
    MEM32(esi + 0x40) = ebx;
    MEM32(esi + 0x44) = ebx;
    MEM32(esi + 0x48) = ebx;
    MEM32(esi + 0x4C) = ebx;
    ecx = 0x14;
    if (CMP_EQ(_fa, _fb)) goto loc_001774A7; /* je: equal / zero */

loc_0017749E: ;
    MEM32(esi + 0x44) = eax;
    MEM32(esi + 0x48) = ebx;
    MEM32(esi + 0x4C) = ecx;

loc_001774A7: ;
    xmm2 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    eax = ebx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ebx (32-bit) */
    MEMF(esi + 0x50) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x54) = xmm0.f[0]; /* movss */
    MEM32(esi + 0x58) = ebx;
    MEM32(esi + 0x5C) = ebx;
    MEM32(esi + 0x60) = ebx;
    if (CMP_NE(_fa, _fb)) goto loc_001774CD; /* jne: not equal / not zero */

loc_001774C8: ;
    xmm1 = xmm0; /* movaps */
    goto loc_0017753E;

loc_001774CD: ;
    xmm0.f[0] = (float)(int32_t)MEM32(esi + 0x58); /* cvtsi2ss */
    xmm3 = XMM_SCALAR(MEMF(esi + 0x50)); /* movss */
    xmm1.f[0] = (float)(int32_t)eax; /* cvtsi2ss */
    eax = MEM32(esi + 0x60);
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(3) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 3 (32-bit) */
    xmm0.f[0] = xmm0.f[0] / xmm1.f[0]; /* divss */
    if (CMP_A(_fa, _fb)) goto loc_0017752D; /* ja: above (unsigned >) */

loc_001774E8: ;
    { uint32_t _jt = MEM32(eax * 4 + 0x177558); /* switch: 4 entries, 4 targets */
    if (_jt == 0x001774EFu) goto loc_001774EF;
    if (_jt == 0x001774FCu) goto loc_001774FC;
    if (_jt == 0x00177505u) goto loc_00177505;
    if (_jt == 0x00177515u) goto loc_00177515;
    g_seh_ebp = ebp; RECOMP_ITAIL(_jt); return; }

loc_001774EF: ;
    xmm1 = xmm0; /* movaps */
    xmm1.f[0] = xmm1.f[0] * xmm0.f[0]; /* mulss */
    xmm1.f[0] = xmm1.f[0] * xmm0.f[0]; /* mulss */
    goto loc_0017752A;

loc_001774FC: ;
    xmm1 = xmm0; /* movaps */
    xmm1.f[0] = xmm1.f[0] * xmm0.f[0]; /* mulss */
    goto loc_0017752A;

loc_00177505: ;
    xmm1 = xmm2; /* movaps */
    xmm1.f[0] = xmm1.f[0] - xmm0.f[0]; /* subss */
    xmm0 = xmm1; /* movaps */
    xmm0.f[0] = xmm0.f[0] * xmm1.f[0]; /* mulss */
    goto loc_0017751F;

loc_00177515: ;
    xmm1 = xmm2; /* movaps */
    xmm1.f[0] = xmm1.f[0] - xmm0.f[0]; /* subss */
    xmm0 = xmm1; /* movaps */

loc_0017751F: ;
    xmm0.f[0] = xmm0.f[0] * xmm1.f[0]; /* mulss */
    xmm1 = xmm2; /* movaps */
    xmm1.f[0] = xmm1.f[0] - xmm0.f[0]; /* subss */

loc_0017752A: ;
    xmm0 = xmm1; /* movaps */

loc_0017752D: ;
    xmm1 = XMM_SCALAR(MEMF(esi + 0x54)); /* movss */
    xmm1.f[0] = xmm1.f[0] - xmm3.f[0]; /* subss */
    xmm1.f[0] = xmm1.f[0] * xmm0.f[0]; /* mulss */
    xmm1.f[0] = xmm1.f[0] + xmm3.f[0]; /* addss */

loc_0017753E: ;
    POP32(esp, edi);
    POP32(esp, ebp);
    MEM32(esi + 0x58) = ebx;
    MEM32(esi + 0x60) = ebx;
    MEMF(esi + 0x50) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x54) = xmm2.f[0]; /* movss */
    MEM32(esi + 0x5C) = ecx;
    POP32(esp, ebx);
    esp += 4; return; /* ret */

}

/**
 * sub_00177570
 * Original: 0x00177570 - 0x00177780 (528 bytes, 137 insns)
 * CC: cdecl, 1 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_00177570(void)
{
    RECOMP_ENTRY(0x00177570u);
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

loc_00177570: ;
    _fb = (uint32_t)(0x58) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0x58;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    PUSH32(esp, ebx);
    PUSH32(esp, ebp);
    ebp = MEM32(esp + 0x64);
    eax = MEM32(ebp + 0x5C);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    if (CMP_NE(_fa, _fb)) goto loc_00177589; /* jne: not equal / not zero */

loc_00177582: ;
    xmm0 = XMM_SCALAR(MEMF(ebp + 0x54)); /* movss */
    goto loc_001775AF;

loc_00177589: ;
    ecx = MEM32(ebp + 0x54);
    edx = MEM32(ebp + 0x50);
    xmm0.f[0] = (float)(int32_t)MEM32(ebp + 0x58); /* cvtsi2ss */
    PUSH32(esp, ecx);
    PUSH32(esp, edx);
    xmm1.f[0] = (float)(int32_t)eax; /* cvtsi2ss */
    eax = MEM32(ebp + 0x60);
    PUSH32(esp, ecx);
    xmm0.f[0] = xmm0.f[0] / xmm1.f[0]; /* divss */
    MEMF(esp) = xmm0.f[0]; /* movss */
    PUSH32(esp, 0x001775ACu); RECOMP_ABI_CALL(0x00303C50u, sub_00303C50); /* call 0x00303C50 */

loc_001775AC: ;
    _fb = (uint32_t)(0xC) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0xC;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_001775AF: ;
    eax = 0x3E9D24;
    edi = 0x3E9D30;
    esi = 0x3E9D3C;
    edx = 0x3E9D0C;
    ecx = 0x3E9D18;
    MEMF(esp + 0x6C) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x3C) = eax;
    MEM32(esp + 0x40) = edi;
    MEM32(esp + 0x44) = esi;
    MEM32(esp + 0x48) = edx;
    MEM32(esp + 0x4C) = ecx;
    MEM32(esp + 0x50) = eax;
    MEM32(esp + 0x54) = edi;
    MEM32(esp + 0x58) = esi;
    MEM32(esp + 0x5C) = edx;
    MEM32(esp + 0x60) = ecx;
    MEM32(esp + 0x64) = eax;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    /* nop */

loc_00177600: ;
    eax = MEM32(ebp);
    ecx = ebp;
    { uint32_t _icall_esp = g_esp;
    { uint32_t _icall_target = MEM32(eax + 8); PUSH32(esp, 0x00177608u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x00177605u); } /* indirect call */
    }

loc_00177608: ;
    edx = MEM32(ebp);
    esi = ebx;
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esi = esi - eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    ecx = ebp;
    _fb = (uint32_t)(3) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esi = esi - 3;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    { uint32_t _icall_esp = g_esp;
    { uint32_t _icall_target = MEM32(edx + 0x14); PUSH32(esp, 0x00177617u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x00177614u); } /* indirect call */
    }

loc_00177617: ;
    fp_top() = RECOMP_FP_PC(fp_top() * (double)SMEM32(0x45A9B8)); /* fimul dword ptr [0x45a9b8] */
    PUSH32(esp, 0x00177622u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_00177622: ;
    edx = MEM32(0x45A9B8);
    xmm2 = XMM_ZERO(); /* xorps self = zero */
    ecx = edx;
    ecx = (uint32_t)((int32_t)ecx * (int32_t)esi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    ecx = ecx - eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = edx + edx;
    xmm1.f[0] = (float)(int32_t)ecx; /* cvtsi2ss */
    xmm0.f[0] = (float)(int32_t)eax; /* cvtsi2ss */
    xmm1.f[0] = xmm1.f[0] / xmm0.f[0]; /* divss */
    _fca = xmm1.f[0]; _fcb = xmm2.f[0]; /* comiss */
    if ((_fca < _fcb || (_fca != _fca || _fcb != _fcb))) goto loc_0017764B; /* jb: below (unsigned <) (xmm1.f[0] vs xmm2.f[0]) */

loc_00177646: ;
    xmm0 = xmm1; /* movaps */
    goto loc_00177652;

loc_0017764B: ;
    xmm0 = xmm2; /* movaps */
    xmm0.f[0] = xmm0.f[0] - xmm1.f[0]; /* subss */

loc_00177652: ;
    xmm3 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    xmm1 = xmm3; /* movaps */
    xmm1.f[0] = xmm1.f[0] - xmm0.f[0]; /* subss */
    xmm0 = xmm1; /* movaps */
    xmm0.f[0] = xmm0.f[0] - xmm3.f[0]; /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x45A9B4); /* mulss */
    xmm0.f[0] = xmm0.f[0] + xmm1.f[0]; /* addss */
    _fca = xmm2.f[0]; _fcb = xmm0.f[0]; /* comiss */
    if ((_fca <= _fcb || (_fca != _fca || _fcb != _fcb))) goto loc_0017767C; /* jbe: below or equal (unsigned <=) (xmm2.f[0] vs xmm0.f[0]) */

loc_00177679: ;
    xmm0 = xmm2; /* movaps */

loc_0017767C: ;
    xmm0.f[0] = xmm0.f[0] * MEMF(esp + 0x6C); /* mulss */
    _fca = xmm0.f[0]; _fcb = xmm2.f[0]; /* comiss */
    if ((_fca <= _fcb || (_fca != _fca || _fcb != _fcb))) goto loc_0017773F; /* jbe: below or equal (unsigned <=) (xmm0.f[0] vs xmm2.f[0]) */

loc_0017768B: ;
    /* Costumes: each entry once, at its nearest place round the list (with fewer than five the game's
     * list of eleven would show one beside itself) */
    if ((int32_t)esi < -(s_n - 1) / 2 || (int32_t)esi > s_n / 2)
        goto loc_0017773F;
    esi = table() + 12 * ((ebx + s_n - 3) % s_n);   /* Costumes: the entry (the game's list of five, round) */
    edx = MEM32(esi);
    eax = MEM32(0x977680);
    edi = MEM32(0x45A9A8);
    MEM32(esp + 0x10) = edx;
    edx = ((int32_t)eax < 0) ? 0xFFFFFFFF : 0; /* cdq */
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - edx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = (uint32_t)(((int32_t)(int32_t)(eax)) >> ((1) & 31u));
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sar result */
    _fb = (uint32_t)(edi) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + edi;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + ecx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = MEM32(esi + 4);
    MEM16(esp + 0x14) = LO16(eax);
    SET_LO16(eax, MEM16(0x45A9AC));
    MEM16(esp + 0x16) = LO16(eax);
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = 0;
    MEMF(esp + 0x2C) = xmm3.f[0]; /* movss */
    MEMF(esp + 0x34) = xmm2.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    if (!extra_flag()) {                      /* Costumes: an extra's, ours */
        PUSH32(esp, 0x001776EEu); RECOMP_ABI_CALL(0x001DB520u, sub_001DB520); /* call 0x001DB520 */
    }

loc_001776EE: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001776F7; /* jne: not equal / not zero */

loc_001776F2: ;
    _fb = (uint32_t)(5) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    MEM32(esp + 0x10) = MEM32(esp + 0x10) + 5;
    _fa = (uint32_t)(MEM32(esp + 0x10)) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_001776F7: ;
    _fa = (uint32_t)(MEM8(0x9776A8)) & 0xFFu; _fb = (uint32_t)(0x10) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* test MEM8(0x9776A8), 0x10 (8-bit) */
    xmm1 = XMM_SCALAR(MEMF(0x45A9B0)); /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(0x414BD0)); /* movss */
    MEM8(esp + 0x1A) = 0x11;
    MEMF(esp + 0x28) = xmm1.f[0]; /* movss */
    if (TEST_NZ(_fa, _fb)) goto loc_00177724; /* jne: not equal / not zero */

loc_00177721: ;
    xmm0 = xmm3; /* movaps */

loc_00177724: ;
    xmm0.f[0] = xmm0.f[0] * xmm1.f[0]; /* mulss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x414C90); /* mulss */
    edi = esp + 0x10;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    PUSH32(esp, 0x0017773Fu); RECOMP_ABI_CALL(0x00221340u, sub_00221340); /* call 0x00221340 */

loc_0017773F: ;
    ebx++;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fb = (uint32_t)(s_n + 6) & 0xFFFFFFFFu;   /* Costumes: ours */
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebx, 0xB (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_00177600; /* jb: below (unsigned <) */

loc_00177749: ;
    esi = MEM32(esp + 0x6C);
    PUSH32(esp, esi);
    PUSH32(esp, 0x00177753u); RECOMP_ABI_CALL(0x00177780u, sub_00177780); /* call 0x00177780 */

loc_00177753: ;
    PUSH32(esp, esi);
    ecx = ebp;
    PUSH32(esp, 0x0017775Bu); RECOMP_ABI_CALL(0x001778C0u, sub_001778C0); /* call 0x001778C0 */

loc_0017775B: ;
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebp);
    MEM32(0xC0CBE4) = 0x1E0;
    MEM32(0xC0CBE0) = 4;
    MEM8(0xC0CBE8) = 1;
    POP32(esp, ebx);
    _fb = (uint32_t)(0x58) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x58;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 8; return; /* ret 4 */

    #undef fp_push
    #undef fp_pop
    #undef fp_top
    #undef fp_st
    #undef fp_st1
}

/**
 * sub_001778C0
 * Original: 0x001778C0 - 0x0017796D (173 bytes, 44 insns)
 * CC: cdecl, 1 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_001778C0(void)
{
    RECOMP_ENTRY(0x001778C0u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_001778C0: ;
    eax = MEM32(ecx);
    _fb = (uint32_t)(0x54) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0x54;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    { uint32_t _icall_esp = g_esp;
    { uint32_t _icall_target = MEM32(eax + 8); PUSH32(esp, 0x001778C8u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x001778C5u); } /* indirect call */
    }

loc_001778C8: ;
    ecx = eax + eax * 2;
    ecx = MEM32(ecx * 4 + table() + 4);       /* Costumes: ours */
    if (!extra_flag()) {                      /* Costumes: an extra's, ours */
        PUSH32(esp, 0x001778D7u); RECOMP_ABI_CALL(0x001DB520u, sub_001DB520); /* call 0x001DB520 */
    }

loc_001778D7: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001778EC; /* jne: not equal / not zero */

loc_001778DC: ;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(edx, MEM8(0xBCE030));
    eax = 0x39;
    PUSH32(esp, edx);
    goto loc_001778F9;

loc_001778EC: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(eax, MEM8(0xBCE030));
    PUSH32(esp, eax);
    eax = 0x38;

loc_001778F9: ;
    PUSH32(esp, 0x001778FEu); RECOMP_ABI_CALL(0x001E6AE0u, sub_001E6AE0); /* call 0x001E6AE0 */

loc_001778FE: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00177967; /* je: equal / zero */

loc_00177905: ;
    ecx = (uint32_t)(int32_t)SMEM16(0x45A99C);
    edx = (uint32_t)(int32_t)SMEM16(0x45A9A0);
    PUSH32(esp, 2);
    PUSH32(esp, 0x1CE);
    PUSH32(esp, ecx);
    _fb = (uint32_t)(MEM32(0x977680)) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    edx = edx + MEM32(0x977680);
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = eax;
    PUSH32(esp, edx);
    eax = esp + 0x10;
    PUSH32(esp, 0x0017792Du); RECOMP_ABI_CALL(0x00168730u, sub_00168730); /* call 0x00168730 */

loc_0017792D: ;
    xmm0 = XMM_SCALAR(MEMF(0x45A998)); /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x68)); /* movss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x414A70); /* mulss */
    eax = esp + 0x10;
    PUSH32(esp, eax);
    MEM8(esp + 0x5E) = 0x22;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    PUSH32(esp, 0x00177964u); RECOMP_ABI_CALL(0x001E6D30u, sub_001E6D30); /* call 0x001E6D30 */

loc_00177964: ;
    _fb = (uint32_t)(0x14) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x14;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_00177967: ;
    _fb = (uint32_t)(0x54) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x54;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 8; return; /* ret 4 */

}

/**
 * sub_00177970
 * Original: 0x00177970 - 0x001779E9 (121 bytes, 40 insns)
 * CC: cdecl, 1 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_00177970(void)
{
    RECOMP_ENTRY(0x00177970u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_00177970: ;
    ecx = ZX8(MEM8(0xDB932E));
    ecx = (uint32_t)((int32_t)ecx * (int32_t)0x78);
    PUSH32(esp, esi);
    _fb = (uint32_t)(0xD219A0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + 0xD219A0;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esi = eax;
    eax = MEM32(esi);
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, ecx);
    ecx = esi;
    { uint32_t _icall_target = MEM32(eax + 0x20); PUSH32(esp, 0x0017798Bu); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x00177988u); } /* indirect call */
    }

loc_0017798B: ;
    eax = MEM32(esi + 0x18);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001779E5; /* jne: not equal / not zero */

loc_00177992: ;
    PUSH32(esp, edi);
    edi = ZX8(MEM8(esp + 0xC));
    edi = (uint32_t)((int32_t)edi * (int32_t)0x78);
    eax = MEM32(edi + 0xD219A8);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x510) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, 0x510 (32-bit) */
    edi = edi + 0xD219A8;
    if (TEST_Z(_fa, _fb)) goto loc_001779D7; /* je: equal / zero */

loc_001779AE: ;
    edx = MEM32(esi);
    ecx = esi;
    { uint32_t _icall_esp = g_esp;
    { uint32_t _icall_target = MEM32(edx + 8); PUSH32(esp, 0x001779B5u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x001779B2u); } /* indirect call */
    }

loc_001779B5: ;
    eax = eax + eax * 2;
    ecx = MEM32(eax * 4 + table() + 4);       /* Costumes: ours */
    if (!extra_flag()) {                      /* Costumes: an extra's, ours */
        PUSH32(esp, 0x001779C4u); RECOMP_ABI_CALL(0x001DB520u, sub_001DB520); /* call 0x001DB520 */
    }

loc_001779C4: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001779D7; /* jne: not equal / not zero */

loc_001779C9: ;
    PUSH32(esp, ebx);
    ebx = esi;
    PUSH32(esp, 0x001779D1u); RECOMP_ABI_CALL(0x001779F0u, sub_001779F0); /* call 0x001779F0 */

loc_001779D1: ;
    POP32(esp, ebx);
    POP32(esp, edi);
    POP32(esp, esi);
    esp += 8; return; /* ret 4 */

loc_001779D7: ;
    _fa = (uint32_t)(MEM32(edi)) & 0xFFFFFFFFu; _fb = (uint32_t)(0x220) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test MEM32(edi), 0x220 (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001779E4; /* je: equal / zero */

loc_001779DF: ;
    PUSH32(esp, 0x001779E4u); RECOMP_ABI_CALL(0x00177AB0u, sub_00177AB0); /* call 0x00177AB0 */

loc_001779E4: ;
    POP32(esp, edi);

loc_001779E5: ;
    POP32(esp, esi);
    esp += 8; return; /* ret 4 */

}

/**
 * sub_001779F0
 * Original: 0x001779F0 - 0x00177AB0 (192 bytes, 53 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: standard_frame
 */
void sub_001779F0(void)
{
    RECOMP_ENTRY(0x001779F0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* prologue saves caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_001779F0: ;
    PUSH32(esp, ebp);
    ebp = esp;
    g_ebp = ebp; /* publish frame for frameless callees */
    g_seh_ebp = ebp;
    esp = esp & 0xFFFFFFF0u;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0x68) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0x68;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = MEM32(ebx);
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    ecx = ebx;
    MEM8(ebx + 0x3C) = 1;
    { uint32_t _icall_esp = g_esp;
    { uint32_t _icall_target = MEM32(eax + 8); PUSH32(esp, 0x00177A06u); RECOMP_ICALL_SAFE_AT(_icall_target, _icall_esp, 0x00177A03u); } /* indirect call */
    }

loc_00177A06: ;
    ecx = eax + eax * 2;
    SET_LO8(edx, MEM8(ecx * 4 + table() + 8));   /* Costumes: ours */
    PUSH32(esp, 0x40);
    PUSH32(esp, 5);
    MEM8(ebx + 0x3D) = LO8(edx);
    costume_chosen();                         /* Costumes: cursed or not */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x00177A1Cu); RECOMP_ABI_CALL(0x001E3400u, sub_001E3400); /* call 0x001E3400 */

loc_00177A1C: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    eax = MEM32(0xC0CEF0);
    edx = 2;
    MEMF(esp + 0x18) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x1C) = 0;
    MEM32(esp + 0x20) = edx;
    ecx = 8;
    esi = 0x431160;
    edi = esp + 0x38;
    if (!g_df) { uint8_t *_d = (uint8_t*)XBOX_PTR(edi), *_s = (uint8_t*)XBOX_PTR(esi); uint32_t _n = ecx * 4;
      if (_d + _n <= _s || _s + _n <= _d) memcpy(_d, _s, _n);
      else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi + _i*4) = MEM32(esi + _i*4); }
      esi += ecx * 4; edi += ecx * 4; }
    else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi - _i*4) = MEM32(esi - _i*4); esi -= ecx * 4; edi -= ecx * 4; }
    ecx = 0; /* rep movsd */
    ecx = 8;
    esi = 0xC0CAD0;
    edi = esp + 0x58;
    if (!g_df) { uint8_t *_d = (uint8_t*)XBOX_PTR(edi), *_s = (uint8_t*)XBOX_PTR(esi); uint32_t _n = ecx * 4;
      if (_d + _n <= _s || _s + _n <= _d) memcpy(_d, _s, _n);
      else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi + _i*4) = MEM32(esi + _i*4); }
      esi += ecx * 4; edi += ecx * 4; }
    else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi - _i*4) = MEM32(esi - _i*4); esi -= ecx * 4; edi -= ecx * 4; }
    ecx = 0; /* rep movsd */
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(8) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 8 (32-bit) */
    MEM32(esp + 0x1C) = edx;
    MEM32(esp + 0x20) = 1;
    MEM32(esp + 0x24) = 0x10;
    if (CMP_AE(_fa, _fb)) goto loc_00177A94; /* jae: above or equal (unsigned >=) */

loc_00177A77: ;
    edi = eax + eax * 2;
    edi = edi << 5;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0xC0CBF0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    edi = edi + 0xC0CBF0;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = 0x18;
    esi = esp + 0x10;
    if (!g_df) { uint8_t *_d = (uint8_t*)XBOX_PTR(edi), *_s = (uint8_t*)XBOX_PTR(esi); uint32_t _n = ecx * 4;
      if (_d + _n <= _s || _s + _n <= _d) memcpy(_d, _s, _n);
      else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi + _i*4) = MEM32(esi + _i*4); }
      esi += ecx * 4; edi += ecx * 4; }
    else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi - _i*4) = MEM32(esi - _i*4); esi -= ecx * 4; edi -= ecx * 4; }
    ecx = 0; /* rep movsd */
    MEM32(0xC0CEF0) = MEM32(0xC0CEF0) + 1;
    _fa = (uint32_t)(MEM32(0xC0CEF0)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */

loc_00177A94: ;
    _fa = (uint32_t)(MEM32(ebx + 0x40)) & 0xFFFFFFFFu; _fb = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ebx + 0x40), edx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00177AAA; /* je: equal / zero */

loc_00177A99: ;
    MEM32(ebx + 0x44) = edx;
    MEM32(ebx + 0x48) = 0;
    MEM32(ebx + 0x4C) = 0x14;

loc_00177AAA: ;
    POP32(esp, edi);
    POP32(esp, esi);
    esp = ebp;
    POP32(esp, ebp);
    esp += 4; return; /* ret */

}

/**
 * sub_002EC9A0
 * Original: 0x002EC9A0 - 0x002ECB06 (358 bytes, 115 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
static void area_start_items(void)
{
    RECOMP_ENTRY(0x002EC9A0u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_002EC9A0: ;
    PUSH32(esp, ecx);
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    esi = eax;
    SET_LO8(eax, MEM8(0x589761));
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(edx, 0); /* xor self */
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fas = (int32_t)(int8_t)(_fa); /* xor result */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xFF (8-bit) */
    MEM8(esp + 0xB) = LO8(ebx);
    MEM16(0x5895E0) = 0x64;
    if (CMP_AE(_fa, _fb)) goto loc_002EC9C4; /* jae: above or equal (unsigned >=) */

loc_002EC9BF: ;
    MEM8(0x589760) = LO8(eax);

loc_002EC9C4: ;
    _fa = (uint32_t)(MEM8(0x589753)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0x589753), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002ECB02; /* jne: not equal / not zero */

loc_002EC9D0: ;
    PUSH32(esp, edi);
    eax = 0x5891D6;
    edi = 0x59;
    goto loc_002EC9E0;

    /* nop */

loc_002EC9E0: ;
    _fa = (uint32_t)(MEM16(eax + -6)) & 0xFFFFu; _fb = (uint32_t)(LO16(edi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(eax + -6), LO16(edi) (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002EC9F1; /* jne: not equal / not zero */

loc_002EC9E6: ;
    SET_LO8(ecx, MEM8(eax + -4));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_002EC9F1; /* jbe: below or equal (unsigned <=) */

loc_002EC9ED: ;
    MEM8(esp + 0xF) = LO8(ecx);

loc_002EC9F1: ;
    MEM16(eax + -6) = LO16(ebx);
    _fa = (uint32_t)(MEM16(eax + -2)) & 0xFFFFu; _fb = (uint32_t)(LO16(edi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(eax + -2), LO16(edi) (16-bit) */
    MEM8(eax + -4) = LO8(ebx);
    if (CMP_NE(_fa, _fb)) goto loc_002ECA08; /* jne: not equal / not zero */

loc_002EC9FE: ;
    SET_LO8(ecx, MEM8(eax));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_002ECA08; /* jbe: below or equal (unsigned <=) */

loc_002ECA04: ;
    MEM8(esp + 0xF) = LO8(ecx);

loc_002ECA08: ;
    MEM16(eax + -2) = LO16(ebx);
    _fa = (uint32_t)(MEM16(eax + 2)) & 0xFFFFu; _fb = (uint32_t)(LO16(edi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(eax + 2), LO16(edi) (16-bit) */
    MEM8(eax) = LO8(ebx);
    if (CMP_NE(_fa, _fb)) goto loc_002ECA1F; /* jne: not equal / not zero */

loc_002ECA14: ;
    SET_LO8(ecx, MEM8(eax + 4));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_002ECA1F; /* jbe: below or equal (unsigned <=) */

loc_002ECA1B: ;
    MEM8(esp + 0xF) = LO8(ecx);

loc_002ECA1F: ;
    MEM16(eax + 2) = LO16(ebx);
    _fa = (uint32_t)(MEM16(eax + 6)) & 0xFFFFu; _fb = (uint32_t)(LO16(edi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(eax + 6), LO16(edi) (16-bit) */
    MEM8(eax + 4) = LO8(ebx);
    if (CMP_NE(_fa, _fb)) goto loc_002ECA37; /* jne: not equal / not zero */

loc_002ECA2C: ;
    SET_LO8(ecx, MEM8(eax + 8));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_002ECA37; /* jbe: below or equal (unsigned <=) */

loc_002ECA33: ;
    MEM8(esp + 0xF) = LO8(ecx);

loc_002ECA37: ;
    MEM16(eax + 6) = LO16(ebx);
    MEM8(eax + 8) = LO8(ebx);
    _fb = (uint32_t)(0x10) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + 0x10;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x5893D6) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x5893D6 (32-bit) */
    if (CMP_L(_fas, _fbs)) goto loc_002EC9E0; /* jl: less (signed <) */

loc_002ECA48: ;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_002ECAAC; /* je: equal / zero */

loc_002ECA4C: ;
    _fa = (uint32_t)(MEM32(esi)) & 0xFFFFFFFFu; _fb = (uint32_t)(0x87000006u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esi), 0x87000006u (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_002ECAAC; /* je: equal / zero */

loc_002ECA54: ;
    eax = MEM32(esi);
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 4;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x87000001u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x87000001u (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_002ECA8B; /* je: equal / zero */

loc_002ECA60: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x87000004u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x87000004u (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002ECAA0; /* jne: not equal / not zero */

loc_002ECA67: ;
    ebx = MEM32(esi + 4);
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO16(eax, MEM16(esi));
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 4;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 4;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, eax);
    PUSH32(esp, 2);
    PUSH32(esp, 0x002ECA7Du); RECOMP_ABI_CALL(0x002FE290u, sub_002FE290); /* call 0x002FE290 */

loc_002ECA7D: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, 0x002ECA85u); RECOMP_ICALL_SAFE(0x00154300u, _icall_esp); /* manual call 0x00154300 */
    }

loc_002ECA85: ;
    SET_LO8(edx, 1);
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_002ECAA0;

loc_002ECA8B: ;
    SET_LO8(eax, MEM8(esi));
    SET_LO8(ecx, MEM8(0x589761));
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 4;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 0xFF (8-bit) */
    if (CMP_B(_fa, _fb)) goto loc_002ECAA0; /* jb: below (unsigned <) */

loc_002ECA9B: ;
    MEM8(0x589760) = LO8(eax);

loc_002ECAA0: ;
    _fa = (uint32_t)(MEM32(esi)) & 0xFFFFFFFFu; _fb = (uint32_t)(0x87000006u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esi), 0x87000006u (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002ECA54; /* jne: not equal / not zero */

loc_002ECAA8: ;
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002ECAE8; /* jne: not equal / not zero */

loc_002ECAAC: ;
    esi = 0; /* xor self */
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    edi = edi;

loc_002ECAB0: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO16(eax, MEM16(esi + 0x446CC8));
    PUSH32(esp, eax);
    PUSH32(esp, 2);
    PUSH32(esp, 0x002ECAC1u); RECOMP_ABI_CALL(0x002FE290u, sub_002FE290); /* call 0x002FE290 */

loc_002ECAC1: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fb = (uint32_t)(0xFFFF) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(eax), 0xFFFF (16-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_002ECAE8; /* jae: above or equal (unsigned >=) */

loc_002ECACA: ;
    SET_LO8(ecx, MEM8(esi + 0x446CCA));
    MEM16(esi + 0x5891D0) = LO16(eax);
    MEM8(esi + 0x5891D2) = LO8(ecx);
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 4;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(0x200) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 0x200 (32-bit) */
    if (CMP_L(_fas, _fbs)) goto loc_002ECAB0; /* jl: less (signed <) */

loc_002ECAE8: ;
    SET_LO8(eax, MEM8(esp + 0xF));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_002ECAFA; /* jbe: below or equal (unsigned <=) */

loc_002ECAF0: ;
    ebx = ZX8(LO8(eax));
    eax = edi;
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, 0x002ECAFAu); RECOMP_ICALL_SAFE(0x00154300u, _icall_esp); /* manual call 0x00154300 */
    }

loc_002ECAFA: ;
    MEM8(0x7F1A94) = 1;
    POP32(esp, edi);

loc_002ECB02: ;
    POP32(esp, esi);
    POP32(esp, ebx);
    POP32(esp, ecx);
    esp += 4; return; /* ret */

}


/* Load Game's Costume (#253): the game gives items through a costume's remap (sub_002FE290: the table at 0x447520,
 * {kind, item, costume, item}; costume 2's Dragon Sword is the Plasma Saber, the True Dragon Sword the Mk.II, and
 * the sheath on Ryu's back, 0x84, the saber's, 0xFC) --
 * New Game's first area gives the starting sword that way, but a loaded save keeps the bag it had (its "started"
 * flag, 0x589753, set), so a save made in another costume kept its sword. At each area start of a game under way,
 * the bag and the sword in Ryu's hands follow the costume worn now (0x589760): the remap's swords, and back (both
 * of them: the Final Mission's bag has the True Dragon Sword alone, and its Mk.II stayed in other costumes, #333).
 * The sheath follows the sword (#269), in the bag and in its slot of that copy (0x5895C0), and only when a sword
 * changed (either one: with the True Dragon Sword alone the Mk.II kept the plain sheath, #333): left as the
 * saber's with the Dragon Sword, a weapon change asks for the saber's sheath model, which that area never loaded, and
 * waits for it forever (as it would if the sheath alone changed: costume 2 with All Weapons' own Plasma Saber in the
 * bag keeps the player's Dragon Sword). */
static int rename_item(uint16_t from, uint16_t to)
{
    int n = 0, has_from = 0;
    /* (not when he has the other one too -- All Weapons' gifts, src/cheats.c, come past the remap: two of one
     * sword would stay as two rows -- nor a slot a cheat marked as its own) */
    for (uint32_t a = 0x5891D0; a < 0x5891D0 + 128 * 4; a += 4)
        if (MEM16(a) == to && MEM8(a + 2))
            return 0;
    for (uint32_t a = 0x5891D0; a < 0x5891D0 + 128 * 4; a += 4)
        if (MEM16(a) == from && MEM8(a + 2)) {
            if (MEM8(a + 3) & 0x80) {
                has_from = 1;
                continue;
            }
            MEM16(a) = to;
            n++;
        }
    if (n)
        MEM8(0x7F1A94) = 1;   /* the bag changed: its checksum made again (sub_00164F10), as after a give */
    if (!n || has_from)
        return n;
    /* in his hands: the saved game's copy (0x5895BA, what sub_002ED290 and sub_002FC190 read as this area starts,
     * before Ryu is made), and Ryu's own when he is there already (its checksum is another, 0x7F1A9C) */
    if (MEM16(0x5895BA) == from) {
        MEM16(0x5895BA) = to;
        n++;
    }
    if (MEM8(0x4B7640) < 0x20) {
        uint32_t p = 0x58A570 + MEM8(0x4B7640) * 0x210u;
        if (MEM16(p) == from) {
            MEM16(p) = to;
            MEM8(0x7F1A9C) = 1;
            n++;
        }
    }
    return n;
}

/* The sheath slot (hand + 6) matched to the sword in that hand slot: the game writes the saber's (0xFC) when the Plasma
 * Saber is drawn, the plain one (0x84) with the Dragon Sword; the Mk.II and the True Dragon Sword are the same two
 * models' swords (#333). A mismatch (#269: from 0.9.75 to 0.9.78, a save of the
 * saber's loaded in another costume kept the Dragon Sword with the saber's sheath, and a save made then keeps it) is
 * mended whatever the bag did. Only a slot holding one of the two sheaths is touched. */
static int sheath_follow(uint32_t hand)
{
    const uint16_t sword = MEM16(hand), sheath = MEM16(hand + 6);
    const uint16_t want = sword == 0x1 || sword == 0xC9 ? 0x84 : sword == 0xCE || sword == 0xF7 ? 0xFC : sheath;
    if ((sheath != 0x84 && sheath != 0xFC) || sheath == want)
        return 0;
    MEM16(hand + 6) = want;
    return 1;
}

static void costume_swords(void)
{
    if (!MEM8(0x589753) || MEM16(0xDB9C6E) == 0x19)   /* (a new game: given as the game does; 0x19: its own skip) */
        return;
    const unsigned worn = MEM8(0x589760);
    int n = 0, saber = 0;   /* saber: a sword became the saber's (1), or back (-1) */
    for (uint32_t e = 0x447520; e < 0x447520 + 8 * 32 && MEM16(e) != 0xFF; e += 8) {
        if (MEM16(e) != 2)
            continue;
        const uint16_t from = MEM16(e + 2), costume = MEM16(e + 4), to = MEM16(e + 6);
        if (to == 0xFC)
            continue;                                  /* (the sheath: with its sword, below) */
        int k = 0;
        if (worn == costume) {
            if ((k = rename_item(from, to)))
                saber = 1;
        } else if ((k = rename_item(to, from))) {
            saber = -1;
        }
        n += k;
    }
    if (saber) {                                       /* (the sheath in the bag, and in its slot when the
                                                          hand holds neither sword: as the bag's went) */
        const uint16_t from = saber > 0 ? 0x84 : 0xFC, to = saber > 0 ? 0xFC : 0x84;
        n += rename_item(from, to);
        const uint16_t hand = MEM16(0x5895BA);
        if (MEM16(0x5895C0) == from && hand != 0x1 && hand != 0xCE && hand != 0xC9 && hand != 0xF7) {
            MEM16(0x5895C0) = to;
            n++;
        }
    }
    n += sheath_follow(0x5895BA);
    if (MEM8(0x4B7640) < 0x20 && sheath_follow(0x58A570 + MEM8(0x4B7640) * 0x210u)) {
        MEM8(0x7F1A9C) = 1;                            /* (Ryu's own, when he is there already) */
        n++;
    }
    if (n) {
        fprintf(stderr, "[COSTUME] costume %u: %d of its swords changed\n", worn, n);
    }
}

void sub_002EC9A0(void)
{
    extern void ngb_cheats_area_started(void);   /* src/cheats.c: All Weapons waits for it (#268) */
    area_start_items();
    costume_swords();
    ngb_cheats_area_started();
}

/**
 * sub_002FC190 (the game's, below its wrapper)
 * Original: 0x002FC190 - 0x002FC317 (391 bytes, 91 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
static void fc190_orig(void)
{
    RECOMP_ENTRY(0x002FC190u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_002FC190: ;
    SET_LO8(eax, MEM8(0x589753));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_002FC316; /* je: equal / zero */

loc_002FC19D: ;
    SET_LO8(eax, MEM8(esp + 4));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0 (8-bit) */
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    if (CMP_EQ(_fa, _fb)) goto loc_002FC1F7; /* je: equal / zero */

loc_002FC1A8: ;
    eax = MEM32(0x572F80);
    ecx = MEM32(0x572F84);
    edx = MEM32(0x572F88);
    MEM32(0x4B5710) = eax;
    eax = MEM32(0x572F8C);
    MEM32(0x4B571C) = eax;
    SET_LO16(eax, MEM16(0x5896F0));
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fb = (uint32_t)(0xFFFF) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(eax), 0xFFFF (16-bit) */
    MEM32(0x4B5714) = ecx;
    ecx = 0x10;
    esi = 0x572F40;
    edi = 0x4B4E50;
    MEM32(0x4B5718) = edx;
    if (!g_df) { uint8_t *_d = (uint8_t*)XBOX_PTR(edi), *_s = (uint8_t*)XBOX_PTR(esi); uint32_t _n = ecx * 4;
      if (_d + _n <= _s || _s + _n <= _d) memcpy(_d, _s, _n);
      else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi + _i*4) = MEM32(esi + _i*4); }
      esi += ecx * 4; edi += ecx * 4; }
    else { uint32_t _i; for (_i = 0; _i < ecx; _i++) MEM32(edi - _i*4) = MEM32(esi - _i*4); esi -= ecx * 4; edi -= ecx * 4; }
    ecx = 0; /* rep movsd */
    if (CMP_EQ(_fa, _fb)) goto loc_002FC1F7; /* je: equal / zero */

loc_002FC1F1: ;
    MEM16(0x4B75D2) = LO16(eax);

loc_002FC1F7: ;
    SET_LO16(ecx, MEM16(0x58958A));
    SET_LO16(edx, MEM16(0x589588));
    MEM16(0x58A566) = LO16(ecx);
    MEM16(0x58A564) = LO16(edx);
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_002FC220;

    /* nop */
    edi = edi;

loc_002FC220: ;
    SET_LO16(ecx, MEM16(eax + 0x58959C));
    SET_LO16(edx, MEM16(eax + 0x58958C));
    MEM16(eax + 0x58A534) = LO16(ecx);
    MEM16(eax + 0x58A524) = LO16(edx);
    _fb = (uint32_t)(2) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + 2;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x10) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x10 (32-bit) */
    if (CMP_L(_fas, _fbs)) goto loc_002FC220; /* jl: less (signed <) */

loc_002FC244: ;
    SET_LO16(eax, MEM16(0x5895AE));
    SET_LO16(ecx, MEM16(0x5895AC));
    edx = MEM32(0x5895BA);
    SET_LO16(esi, MEM16(0x5896FC));
    _fa = (uint32_t)(MEM16(0x4B75CA)) & 0xFFFFu; _fb = (uint32_t)(LO16(esi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0x4B75CA), LO16(esi) (16-bit) */
    MEM16(0x58A56E) = LO16(eax);
    eax = MEM32(0x5895BE);
    MEM16(0x58A56C) = LO16(ecx);
    ecx = MEM32(0x5895C2);
    MEM32(0x58A570) = edx;
    edx = MEM32(0x5895C6);
    MEM32(0x58A574) = eax;
    MEM32(0x58A578) = ecx;
    MEM32(0x58A57C) = edx;
    ebx = 1;
    if (CMP_EQ(_fa, _fb)) goto loc_002FC2E9; /* je: equal / zero */

loc_002FC2A1: ;
    ecx = MEM32(0xC05E34);
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    eax = MEM32(0xC05E2C);
    edx = MEM32(0x4B752C);
    if (CMP_EQ(_fa, _fb)) goto loc_002FC2D5; /* je: equal / zero */

loc_002FC2B6: ;
    _fa = (uint32_t)(MEM8(eax)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(eax), 0 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_002FC2C3; /* je: equal / zero */

loc_002FC2BB: ;
    edi = MEM32(eax + 4);
    ecx--;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, edx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_002FC2CE; /* je: equal / zero */

loc_002FC2C3: ;
    _fb = (uint32_t)(0xB0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + 0xB0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002FC2B6; /* jne: not equal / not zero */

loc_002FC2CC: ;
    goto loc_002FC2D5;

loc_002FC2CE: ;
    _fa = (uint32_t)(MEM16(eax + 0xC)) & 0xFFFFu; _fb = (uint32_t)(0) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(eax + 0xC), 0 (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_002FC2E9; /* jne: not equal / not zero */

loc_002FC2D5: ;
    PUSH32(esp, 0);
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    PUSH32(esp, edx);
    MEM16(0x4B75CA) = LO16(esi);
    PUSH32(esp, 0x002FC2E6u); RECOMP_ABI_CALL(0x00308630u, sub_00308630); /* call 0x00308630 */

loc_002FC2E6: ;
    _fb = (uint32_t)(0x10) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x10;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_002FC2E9: ;
    POP32(esp, edi);
    POP32(esp, esi);
    MEM8(0x7F1A9C) = LO8(ebx);
    MEM8(0x7F1AA2) = LO8(ebx);
    MEM8(0x7F1AA3) = LO8(ebx);
    MEM8(0x7F1AA4) = LO8(ebx);
    MEM8(0x7F1AA5) = LO8(ebx);
    MEM8(0x7F1AA6) = LO8(ebx);
    MEM8(0x7F1AA7) = LO8(ebx);
    POP32(esp, ebx);

loc_002FC316: ;
    esp += 4; return; /* ret */

}

