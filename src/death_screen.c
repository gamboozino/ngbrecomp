/*
 * death_screen.c -- Skip Death Screen and Auto Chapter Screen (Gameplay, #283, #205).
 *
 * Ryu's death ends the stage (0xDB9894 = 0x80) and sub_002E06E0 runs the Game Over: GAME OVER over the falling
 * Ryu, the picture fading to black, then "Continue? Yes No". Its menu (sub_00202390 from sub_002026F0, the object
 * at 0x8DB138: +0xC a count of frames, +0xE the state, 1 shown, 2 the choice, 4 Yes and 5 No chosen) waits in
 * state 1 for its 100 frames and for the Game Over's own count (0x424050, counted up to 180 for sub_000FDEB0 by
 * sub_000FDFE0 and then -1, where Ryu is set up again); Yes or No then waits 90 frames more, a flash and a fade:
 * 6 s from the death to the choice, 1.5 s from the choice to the load (measured). The stage then loads behind a card of the game's lore
 * (0x8DB160, sub_002041E0: 1 its text read, 2 a fade-in counted down in 0x8DB6B8 from 200 frames, 3 waiting for A,
 * X or Start once the load is done -- 0xD52F2D cleared, then 0x8DB248 set as it is drawn --, 4 and 5 a fade-out),
 * which comes with a Load Game too. Then the chapter's card: sub_002DF930 shows it (0x8DB028 = 6, then 2 the
 * fade-in, 3 shown; sub_001F3AD0; 0x8DAF24 set, the card itself taking no button) and waits for A, X or Start,
 * read from the pad every frame, at the start of every stage.
 *
 * Skip Death Screen (54, skip_death_screen): the Game Over's count goes from its first frames to 59 (the game's own
 * next step makes it 60, where it quiets the stage's sounds, kept) and then to its end, and the menu's waits in state 1 and after the choice are cut to a
 * frame, and Continue? is answered Yes for the player as soon as it is shown (as the NG2 port's option): the stage
 * starts again at once. The lore card after the Yes then goes on by itself; the chapter card waits for a button
 * unless Auto Chapter Screen is on too (#341: Skip Death Screen alone moved it on, Auto Chapter Screen off). A
 * Talisman of Rebirth brings Ryu back before any of this (src/cheats.c's sub_002FD3E0) and is left as it is.
 *
 * Auto Chapter Screen (55, auto_chapter_screen): the chapter card goes on by itself once shown (after its fade-in:
 * its words are seen), and the lore card after any load once the load is done.
 *
 * Both cards are pressed on for the player: A among the player's new presses (0xD219A8, 0x78 a player) as the
 * game has just made them from the pad (sub_0030DA60, then sub_0030DE40, the pads' rumble, kept here: listed in
 * src/manual_functions.json, its body the lifted one), for the card's wait to read; the next input replaces them.
 * While the cards wait the stage is not running, so nothing else takes the press.
 *
 * Both cards show their Proceed while the stage still loads behind them, and the game drops a press made then (the
 * chapter card's load measured at 2.3 s after it was shown, 0xD52F2D still set): the button looked dead. A, X or
 * Start pressed on a card before it takes them (in its fade-in too, after its first half second) is kept, and
 * pressed for the player once the load is done.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"

#include "ingame_menu.h"   /* 54 Skip Death Screen, 55 Auto Chapter Screen */

static int s_continued;   /* Yes chosen at the Game Over with Skip Death Screen on: the reload's lore card goes on */

/* The lore card goes on by itself once loaded: Auto Chapter Screen, or the reload after Skip Death Screen's Yes */
static int lore_goes_on(void)
{
    return ngb_pc_setting(55) || (ngb_pc_setting(54) && s_continued);
}

/* The chapter card goes on by itself once shown: Auto Chapter Screen only (#341) */
static int chapter_goes_on(void)
{
    return ngb_pc_setting(55);
}

/* Skip Death Screen: the Game Over's waits, at its menu's state */
static void game_over_frame(uint16_t state)
{
    int32_t count = (int32_t)MEM32(0x424050);
    if (count > 0 && count < 0x3B)                    /* (sub_000FDEB0 quiets the stage at exactly 60: */
        MEM32(0x424050) = 0x3B;                       /* the game's own step takes it there, either order) */
    else if (count > 0x3C && count < 0xB3)            /* its next step ends it */
        MEM32(0x424050) = 0xB3;
    if ((state == 1 || state == 4 || state == 5) && MEM16(0x8DB144) > 1)
        MEM16(0x8DB144) = 1;
    if (state == 4)                                   /* Yes */
        s_continued = 1;
}

/* Each frame the game draws (src/cheats.c's ngb_frame_tick), on the game's thread */
void ngb_death_frame(void)
{
    uint8_t stage = MEM8(0xDB9894);
    if (stage == 2 || stage == 3)                     /* in play again */
        s_continued = 0;
    if (stage == 0x80 && MEM16(0x8DB146) && ngb_pc_setting(54))
        game_over_frame(MEM16(0x8DB146));
    if (stage == 1 && MEM32(0x8DB160) == 2 && lore_goes_on() && !MEM8(0xD52F2D) && MEM32(0x8DB6B8) > 1)
        MEM32(0x8DB6B8) = 1;                          /* the lore card, loaded: its fade-in's last frame */
}

/* The pads just read (sub_0030DA60): a card waiting for A gets it */
static void cards_input(void)
{
    if (MEM8(0xDB9894) == 0x80 && MEM16(0x8DB146) == 2 && ngb_pc_setting(54)) {
        /* the Game Over's Continue?: Yes, as NG2's. The menu moves its cursor on a direction's repeat
         * (+0x10, 0xC000C: still held from the fight) before it reads A, so the cursor is put on Yes and
         * the repeat taken away first: A must never pick No (back to the title) */
        uint32_t pad = MEM8(0xDB932E) * 0x78u + 0xD219A8;
        MEM16(0x8DB148) = 0;
        MEM32(pad + 8) &= ~0xC000Cu;
        MEM32(pad) |= 0x100;
        return;
    }
    /* A, X or Start pressed on a card before it took them (fading in, still loading), for each card; not in the first
     * half second it is up (presses mashed through what came before it: its words are for reading) */
    static int kept[2], up[2];
    const uint32_t pad = MEM8(0xDB932E) * 0x78u + 0xD219A8;
    if (MEM8(0xDB9894) != 1) {                        /* only while a stage starts, where the cards are */
        kept[0] = kept[1] = up[0] = up[1] = 0;
        return;
    }
    const uint32_t ls = MEM32(0x8DB160), cs = MEM32(0x8DB028);   /* (2 fading in, 3 shown) */
    const int on[2] = { ls == 2 || ls == 3, (cs == 2 || cs == 3) && MEM32(0x8DAF24) != 0 };
    const int ready[2] = { ls == 3 && MEM32(0x8DB248) != 0, cs == 3 && MEM32(0x8DAF24) && !MEM8(0xD52F2D) };
    const int goes_on[2] = { lore_goes_on(), chapter_goes_on() };   /* (the lore card, the chapter's) */
    for (int c = 0; c < 2; c++) {
        if (!on[c]) {
            kept[c] = up[c] = 0;
            continue;
        }
        if (up[c] < 30)
            up[c]++;
        else if (!ready[c] && (MEM32(pad) & 0x510))
            kept[c] = 1;
        if (ready[c] && (kept[c] || goes_on[c])) {
            MEM32(pad) |= 0x100;
            kept[c] = 0;
        }
    }
}

/**
 * sub_0030DE40
 * Original: 0x0030DE40 - 0x0030DE90 (80 bytes, 34 insns)
 * Category: game_input
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_0030DE40(void)
{
    RECOMP_ENTRY(0x0030DE40u);
    cards_input();
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_0030DE40: ;
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    esi = 0xD217FC;
    ebx = 4;
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    /* nop */

loc_0030DE50: ;
    eax = MEM32(esi);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_0030DE65; /* jbe: below or equal (unsigned <=) */

loc_0030DE56: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEM32(esi) = eax;
    if (CMP_NE(_fa, _fb)) goto loc_0030DE65; /* jne: not equal / not zero */

loc_0030DE5D: ;
    MEM16(esi + -9) = LO16(edi);
    MEM16(esi + -11) = LO16(edi);

loc_0030DE65: ;
    ecx = MEM32(esi + -4);
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, edi (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0030DE83; /* je: equal / zero */

loc_0030DE6C: ;
    edx = MEM32(esi + -77);
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0x3E5) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0x3E5 (32-bit) */
    eax = esi + -77;
    if (CMP_EQ(_fa, _fb)) goto loc_0030DE83; /* je: equal / zero */

loc_0030DE7A: ;
    PUSH32(esp, eax);
    PUSH32(esp, ecx);
    MEM32(eax) = edi;
    PUSH32(esp, 0x0030DE83u); RECOMP_ABI_CALL(0x003DBBDEu, sub_003DBBDE); /* call 0x003DBBDE */

loc_0030DE83: ;
    _fb = (uint32_t)(0x80) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 0x80;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ebx--;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_0030DE50; /* jne: not equal / not zero */

loc_0030DE8C: ;
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebx);
    esp += 4; return; /* ret */

}

