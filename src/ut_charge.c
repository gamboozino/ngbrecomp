/*
 * ut_charge.c -- Essence-Only Charging (Gameplay, #120): Ultimate Techniques charged by essence alone.
 *
 * Holding attack charges an Ultimate Technique. While Ryu is in a charging action (kind 0xB9: the
 * player block's +4, 0x4968B0 for the first player), sub_00023520 counts its frames in 0x5895E4 and
 * raises the charge level, 0x5895E2, each time the count reaches one of two marks (0x5895E6 and 0x5895E8,
 * about 100 and 220 frames, set by sub_00029140); the release then picks the plain attack, the
 * Ultimate Technique or the stronger one by that level (script opcode 0x83 in sub_00016300). Essence
 * absorbed while charging (sub_001E2EB0) raises the level at once and sets the count just past the mark
 * that level would have taken (0x65 or 0xDD). The Hurricane Packs brought the charge by time; before
 * them only essence charged.
 *
 * With the option on, the count's steps of a few frames are taken back each frame, so it never reaches a mark
 * by itself; essence's jumps are left alone, and so is everything else about the charge.
 *
 * Instant Charge (a cheat, setting 40, #52): while Ryu charges, the count is put on the next mark it has not
 * reached, so the game's own level-up follows on its next tick (its flash and sound, and no higher than the
 * weapon's highest level, which the game checks there): the strongest charge two ticks after the charge begins.
 * Essence-Only Charging then has nothing to hold back.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"

#include "ingame_menu.h"   /* 33 Essence-Only Charging, 40 Instant Charge */
extern ptrdiff_t g_xbox_mem_offset;

/* Whether Ryu is in the charging action now (kind 0xB9, the byte at the player block's +4). D-Pad Camera
 * While Charging (Controls, src/bindings.c, #150) asks this from the host's input reads, which can come
 * before the guest's memory is mapped. */
int ngb_ut_charging(void)
{
    if (!g_xbox_mem_offset)
        return 0;
    unsigned p = MEM8(0x4B7640);   /* the player the game is using (as in src/quick_select.c) */
    if (p >= 0x20)
        return 0;
    uint32_t b = 0x4968B0u + p * 0xDD0u + 4u;
    return MEM8(b) == 0xB9;   /* (a byte: the next one is not the high half -- B9 too while charging) */
}

/* An Essence or Ultimate Technique under way, from the charge's start to the technique's end: the quick menu
 * neither opens nor waits through it, as NG2's (src/quick_select.c); a charge let go before its first level is the
 * plain attack, which a menu may wait through. The release is the same kind (0x0B) whether it
 * is the plain attack or the technique (the Dragon Sword's 522 or 525/527), and the level is back to 0 the frame it
 * starts: it is a technique when the charge had a level as it ended. Its follow-through is kind 0xFF; anything else
 * ends it. The charge begins with a wind-up of kind 0xFF too, before the loop of 0xB9. The on-landing technique (Y pressed as Ryu lands, essence near) is the same charge, essence giving it its
 * level at once. */
static int s_technique;
static uint8_t s_charged;   /* the level the charge had last frame */
static int s_was_charging;   /* Ryu charging last frame */
static void ut_track(void)
{
    static uint8_t last;     /* the kind last frame */
    static int released;     /* in a release out of a charge (kind 0x0B after 0xB9), not a plain attack's 0x0B */
    unsigned p = MEM8(0x4B7640);
    uint8_t kind = p < 0x20 ? MEM8(0x4968B0u + p * 0xDD0u + 4u) : 0;
    uint16_t motion = MEM16(0x4B4E50 + 0x2788);   /* Ryu's motion (the bow's 1300-1319: of kind 0xFF too, not a charge) */
    if (kind == 0xB9) {
        s_charged = MEM8(0x5895E2);
        s_was_charging = 1;
        s_technique = 1;   /* (the whole charge, its level or not: NG2's own no menu while Y is held) */
    } else if (kind == 0x0B && s_was_charging) {
        s_technique = s_charged > 0;   /* the release: the technique, or let go uncharged the plain attack */
        s_was_charging = 0;
        released = 1;
    } else if (kind == 0xFF && last != 0xFF && !(last == 0x0B && released) && !(motion >= 1300 && motion <= 1319)) {
        s_technique = 1;   /* the charge's wind-up before its loop (the Dragon Sword's 514, 516); not a release's
                            * follow-through (523, 526), which goes as the release went (the bow, the same kind, is
                            * src/quick_select.c's own, held only: a tap's shot is any attack) */
    } else if (kind != 0x0B && kind != 0xFF) {
        s_technique = 0;
        s_was_charging = 0;
        s_charged = 0;
        released = 0;
    }
    if (kind == 0x0B && last != 0x0B && last != 0xB9)
        released = 0;   /* (a plain attack's own 0x0B) */
    last = kind;
}
int ngb_ut_technique(void)
{
    return s_technique;
}

/* Once a frame (src/cheats.c) */
void ngb_ut_charge_frame(void)
{
    ut_track();
    static uint16_t last;
    uint16_t t = MEM16(0x5895E4);
    uint16_t m1 = MEM16(0x5895E6), m2 = MEM16(0x5895E8);   /* the marks */
    if (ngb_pc_setting(40)) {
        /* (at a mark the game raises the level and steps past it; a weapon at its highest stays on the mark) */
        if (ngb_ut_charging() && m1 && m1 < m2 && (t < m1 || (t > m1 && t < m2)))
            MEM16(0x5895E4) = t = t < m1 ? m1 : m2;
    } else if (ngb_pc_setting(33) && t > last && t - last < 8) {
        /* a step of a frame or a few, not essence's jump nor a new charge's 0 */
        MEM16(0x5895E4) = t = last;
    }
    last = t;
}
