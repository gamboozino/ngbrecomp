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

/* The quick menu is blocked from the start of an Essence or Ultimate Technique's charge to the technique's end, as in
 * NG2 (src/quick_select.c). This tracker differentiates the technique from a charge let go before its first level, the
 * plain attack, whose lunge permits the quick menu like any attack.
 * By Ryu's action's kind (the player block's +4):
 * - 0xB9, the charge's loop: the whole charge, its level or not (NG2's own no menu while Y is held).
 * - 0xFF: the charge's wind-up before its loop (the Dragon Sword's 514, 516; 517 out of an attack); also a Y
 *   attack's start, let go there into the plain attack (518), and the follow-through of a release (523, 526),
 *   which goes as the release went. The bow, the same kind (Ryu's motions 1300-1319), is src/quick_select.c's own,
 *   held only: a tap's shot is any attack.
 * - 0x0B, an attack: a plain one, or the release out of the charge, the lunge or the technique.
 * An 0xFF straight out of a release (0x0B straight out of 0xB9) is its follow-through, any other its start. A
 * release is the technique when the charge had a level as it ended (the level is back to 0 the frame it starts). The
 * on-landing technique (Y pressed as Ryu lands, essence near) is the same charge, essence giving it its level at once. */
static int s_technique;
static void ut_track(void)
{
    static uint8_t last;      /* the kind last frame */
    static uint8_t level;     /* the charge's level as it last ran (the release starts with it back to 0) */
    static int from_charge;   /* the attack (0x0B) under way came straight out of the charge (0xB9) */
    static int follow;        /* the 0xFF under way came straight out of such a release: its follow-through */
    unsigned p = MEM8(0x4B7640);
    uint8_t kind = p < 0x20 ? MEM8(0x4968B0u + p * 0xDD0u + 4u) : 0;
    uint16_t motion = MEM16(0x4B4E50 + 0x2788);   /* Ryu's motion */
    int bow = motion >= 1300 && motion <= 1319;
    if (kind == 0xB9)
        level = MEM8(0x5895E2);
    if (kind == 0x0B && last != 0x0B)
        from_charge = last == 0xB9;
    if (kind == 0xFF && last != 0xFF)
        follow = last == 0x0B && from_charge;
    int release = (kind == 0x0B && from_charge) || (kind == 0xFF && follow);   /* a release out of the charge, or its follow-through */
    s_technique = kind == 0xB9 || (kind == 0xFF && !follow && !bow) || (release && level > 0);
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
