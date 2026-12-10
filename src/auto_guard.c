/*
 * auto_guard.c -- Auto Guard, a cheat (Cheats > Auto Guard, #142): a hit Ryu could block is blocked, as if
 * Block were pressed as it lands.
 *
 * The game blocks a hit in sub_0001ACD0 (src/intercept.c), which picks Ryu's reaction to it: guarding (his
 * guard stance, state 3, 12 or 13 of the player block's +6) blocks it, and so does Block pressed that tick
 * (0x47A568) from most other states -- standing, walking, running, the end of an attack -- which then turns into
 * the guard's own reaction, sounds and push-back. A hit the attack's flags make unblockable (8; only state 13
 * keeps it out) still lands, there and here. Whether Block is taken that tick is decided here, in sub_00015FB0,
 * Ryu's move each tick: by his move's data (its kinds 0xB, 0xC and 0xD let a guard cut in, the last two from some
 * actions only) and after the first frames of a hit's reaction; and in a plain jump after its first frame (the
 * player object's +0x279C 1, his move 0 or 0x67: not the flips and jumps at an enemy, where a fight's jumps mostly
 * are). Auto Guard left the air out until 1.1.4. Where the button would be asked, the player block
 * is kept (s_could): with the cheat on, sub_0001ACD0 takes that as Block pressed. Nothing is pressed: his moves,
 * which also look at 0x47A568 to cancel into the guard, go on as the player has them.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"

int ngb_pc_setting(int which);   /* src/ingame_menu.c: 57 Auto Guard (a cheat) */

static uint32_t s_could;   /* the player block that could block this tick, 0 none */

/* Ryu (his object 0x4B4E50), on the ground or in the air (until 1.1.4 the air was left out) */
static int is_ryu(uint32_t obj)
{
    return obj == 0x4B4E50;
}

/* At the game's ask of the Block button */
static void guard_could(uint32_t block, uint32_t obj)
{
    if (is_ryu(obj))
        s_could = block;
}

/* sub_0001ACD0: this hit blocked as if Block were pressed. Guarding already (state 12, which a block made here
 * also leaves him in), as if it were held: there the game asks the button itself, and a second hit would land. */
int ngb_auto_guard(uint32_t block, int guarding)
{
    if (!ngb_pc_setting(57))
        return 0;
    return guarding ? is_ryu(MEM32(0xDBA5F8)) : block && s_could == block;
}

/* The game's sub_00015FB0 (generated, src/manual_functions.json), the guard's places kept (guard_could) */
/**
 * sub_00015FB0
 * Original: 0x00015FB0 - 0x00016268 (696 bytes, 230 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_00015FB0(void)
{
    RECOMP_ENTRY(0x00015FB0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* frameless: caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    ebp = g_seh_ebp; /* fpo_leaf: inherit caller's frame */

loc_00015FB0: ;
    PUSH32(esp, ebx);
    PUSH32(esp, ebp);
    PUSH32(esp, esi);
    esi = MEM32(0xDB9E9C);
    SET_LO16(eax, ZX8(MEM8(esi)));
    PUSH32(esp, edi);
    ebp = 0xFFFF;
    MEM16(0x47A55C) = LO16(eax);
    PUSH32(esp, 0x00015FCEu); RECOMP_ABI_CALL(0x00015F10u, sub_00015F10); /* call 0x00015F10 */

loc_00015FCE: ;
    edi = MEM32(0xDBA5F8);
    if (s_could == esi)   /* (this tick's, from here) */
        s_could = 0;
    eax = 0x243;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    PUSH32(esp, 6);
    MEM32(0x47A568) = ebx;
    MEM32(0xDBA5D0) = 0xFF;
    MEM32(0xDBA5D4) = 0x40;
    MEM32(0xDBA5D8) = ebx;
    MEM32(0xDBA5E4) = eax;
    MEM32(0xDB9E60) = eax;
    PUSH32(esp, 0x0001600Cu); RECOMP_ABI_CALL(0x0003C3D0u, sub_0003C3D0); /* call 0x0003C3D0 */

loc_0001600C: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016260; /* je: equal / zero */

loc_00016017: ;
    _fa = (uint32_t)(MEM32(esp + 0x14)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esp + 0x14), 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00016022; /* jne: not equal / not zero */

loc_0001601E: ;
    ebp = MEM32(eax);
    goto loc_0001602D;

loc_00016022: ;
    ecx = ZX8(MEM8(edi + 0x2799));
    ebp = MEM32(eax + ecx * 4 + 4);

loc_0001602D: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016256; /* je: equal / zero */

loc_00016035: ;
    PUSH32(esp, 0xB);
    PUSH32(esp, 0x0001603Cu); RECOMP_ABI_CALL(0x00039810u, sub_00039810); /* call 0x00039810 */

loc_0001603C: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001605A; /* je: equal / zero */

loc_00016043: ;
    guard_could(esi, edi);
    PUSH32(esp, 1);
    edx = 3;
    PUSH32(esp, 0x0001604Fu); RECOMP_ABI_CALL(0x0001B940u, sub_0001B940); /* call 0x0001B940 */

loc_0001604F: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161E3; /* jne: not equal / not zero */

loc_0001605A: ;
    PUSH32(esp, 0xC);
    PUSH32(esp, 0x00016061u); RECOMP_ABI_CALL(0x00039810u, sub_00039810); /* call 0x00039810 */

loc_00016061: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_000160A6; /* je: equal / zero */

loc_00016068: ;
    SET_LO8(eax, MEM8(esi + 5));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_0001606F: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x26) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x26 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_00016073: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x28) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x28 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_00016077: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x2A) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x2A (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_0001607B: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x46) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x46 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_0001607F: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x47) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x47 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_00016083: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xB8) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xB8 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_00016087: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xBE) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xBE (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001608F; /* je: equal / zero */

loc_0001608B: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xBF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xBF (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000160A6; /* jne: not equal / not zero */

loc_0001608F: ;
    guard_could(esi, edi);
    PUSH32(esp, 1);
    edx = 3;
    PUSH32(esp, 0x0001609Bu); RECOMP_ABI_CALL(0x0001B940u, sub_0001B940); /* call 0x0001B940 */

loc_0001609B: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161E3; /* jne: not equal / not zero */

loc_000160A6: ;
    PUSH32(esp, 0xD);
    PUSH32(esp, 0x000160ADu); RECOMP_ABI_CALL(0x00039810u, sub_00039810); /* call 0x00039810 */

loc_000160AD: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016122; /* je: equal / zero */

loc_000160B4: ;
    SET_LO8(eax, MEM8(esi + 5));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160BB: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160BF: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x26) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x26 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160C3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x28) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x28 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160C7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x2A) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x2A (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160CB: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(8) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 8 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160CF: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(9) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 9 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160D3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xA) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xA (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160D7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x18) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x18 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160DB: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x30) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x30 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160DF: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x46) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x46 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160E3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x47) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x47 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160E7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xB8) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xB8 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160EB: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x67) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x67 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160EF: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x68) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x68 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160F3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x6A) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x6A (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160F7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xD) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xD (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160FB: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x6E) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x6E (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_000160FF: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xBC) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xBC (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_00016103: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xBE) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xBE (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001610B; /* je: equal / zero */

loc_00016107: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xBF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xBF (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00016122; /* jne: not equal / not zero */

loc_0001610B: ;
    guard_could(esi, edi);
    PUSH32(esp, 1);
    edx = 3;
    PUSH32(esp, 0x00016117u); RECOMP_ABI_CALL(0x0001B940u, sub_0001B940); /* call 0x0001B940 */

loc_00016117: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161E3; /* jne: not equal / not zero */

loc_00016122: ;
    SET_LO16(eax, MEM16(edi + 0x2774));
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(eax), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016134; /* je: equal / zero */

loc_0001612E: ;
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fb = (uint32_t)(0x67) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(eax), 0x67 (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0001616A; /* jne: not equal / not zero */

loc_00016134: ;
    _fa = (uint32_t)(MEM8(edi + 0x279C)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(edi + 0x279C), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0001616A; /* jne: not equal / not zero */

loc_0001613D: ;
    _fa = (uint32_t)(MEM16(esi + 0x1FA)) & 0xFFFFu; _fb = (uint32_t)(1) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(esi + 0x1FA), 1 (16-bit) */
    if (CMP_B(_fa, _fb)) goto loc_0001616A; /* jb: below (unsigned <) */

loc_00016147: ;
    _fa = (uint32_t)(MEM8(esi + 0x640)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0x640), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0001616A; /* jne: not equal / not zero */

loc_0001614F: ;
    _fa = (uint32_t)(MEM8(esi + 0x6B0)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0x6B0), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0001616A; /* jne: not equal / not zero */

loc_00016157: ;
    guard_could(esi, edi);   /* (in the air) */
    PUSH32(esp, 1);
    edx = 3;
    PUSH32(esp, 0x00016163u); RECOMP_ABI_CALL(0x0001B940u, sub_0001B940); /* call 0x0001B940 */

loc_00016163: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161E3; /* jne: not equal / not zero */

loc_0001616A: ;
    SET_LO16(eax, MEM16(edi + 0x2774));
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(eax), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0001617C; /* je: equal / zero */

loc_00016176: ;
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fb = (uint32_t)(0x67) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(eax), 0x67 (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161ED; /* jne: not equal / not zero */

loc_0001617C: ;
    _fa = (uint32_t)(MEM8(edi + 0x279C)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(edi + 0x279C), 2 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016190; /* je: equal / zero */

loc_00016185: ;
    SET_LO8(eax, MEM8(esi + 4));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x48) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x48 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016190; /* je: equal / zero */

loc_0001618C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x49) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x49 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161ED; /* jne: not equal / not zero */

loc_00016190: ;
    _fa = (uint32_t)(MEM16(esi + 0x1E8)) & 0xFFFFu; _fb = (uint32_t)(0xA) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(esi + 0x1E8), 0xA (16-bit) */
    if (CMP_B(_fa, _fb)) goto loc_000161ED; /* jb: below (unsigned <) */

loc_0001619A: ;
    _fa = (uint32_t)(MEM8(esi + 0x640)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0x640), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161ED; /* jne: not equal / not zero */

loc_000161A2: ;
    _fa = (uint32_t)(MEM8(esi + 0x6B0)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0x6B0), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161ED; /* jne: not equal / not zero */

loc_000161AA: ;
    guard_could(esi, edi);
    PUSH32(esp, 1);
    edx = 3;
    PUSH32(esp, 0x000161B6u); RECOMP_ABI_CALL(0x0001B940u, sub_0001B940); /* call 0x0001B940 */

loc_000161B6: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_000161ED; /* je: equal / zero */

loc_000161BD: ;
    SET_LO8(eax, MEM8(esi + 4));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x48) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x48 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_000161C8; /* je: equal / zero */

loc_000161C4: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x49) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0x49 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161E3; /* jne: not equal / not zero */

loc_000161C8: ;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO16(edx, MEM16(esi + 0x1E8));
    PUSH32(esp, edx);
    edx = 3;
    PUSH32(esp, 0x000161DCu); RECOMP_ABI_CALL(0x0001B940u, sub_0001B940); /* call 0x0001B940 */

loc_000161DC: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161ED; /* jne: not equal / not zero */

loc_000161E3: ;
    MEM32(0x47A568) = 1;

loc_000161ED: ;
    eax = MEM32(ebp);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016256; /* je: equal / zero */

loc_000161F4: ;
    PUSH32(esp, 0x000161F9u); RECOMP_ABI_CALL(0x00016270u, sub_00016270); /* call 0x00016270 */

loc_000161F9: ;
    esi = eax;
    _fa = (uint32_t)(LO16(esi)) & 0xFFFFu; _fb = (uint32_t)(0xFFFF) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp LO16(esi), 0xFFFF (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00016219; /* jne: not equal / not zero */

loc_00016202: ;
    PUSH32(esp, 0x00016207u); RECOMP_ABI_CALL(0x00015F10u, sub_00015F10); /* call 0x00015F10 */

loc_00016207: ;
    eax = MEM32(ebp + 4);
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ebp = ebp + 4;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_000161F4; /* jne: not equal / not zero */

loc_00016211: ;
    POP32(esp, edi);
    SET_LO16(eax, LO16(esi));
    POP32(esp, esi);
    POP32(esp, ebp);
    POP32(esp, ebx);
    esp += 4; return; /* ret */

loc_00016219: ;
    eax = MEM32(0xDBA5F8);
    ebx = esi;
    PUSH32(esp, 0x00016225u); RECOMP_ABI_CALL(0x00034A10u, sub_00034A10); /* call 0x00034A10 */

loc_00016225: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00016211; /* je: equal / zero */

loc_00016229: ;
    _fa = (uint32_t)(MEM8(eax + 6)) & 0xFFu; _fb = (uint32_t)(0xB7) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(eax + 6), 0xB7 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00016211; /* jne: not equal / not zero */

loc_0001622F: ;
    eax = MEM32(0xDB9E9C);
    SET_LO8(edx, MEM8(eax + 0x6B0));
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), 0 (8-bit) */
    ecx = eax + 0x6B0;
    if (CMP_EQ(_fa, _fb)) goto loc_00016256; /* je: equal / zero */

loc_00016244: ;
    eax = ZX16(MEM16(eax + 0x6B8));
    PUSH32(esp, eax);
    eax = esi;
    PUSH32(esp, 0x00016253u); RECOMP_ABI_CALL(0x00030C60u, sub_00030C60); /* call 0x00030C60 */

loc_00016253: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_00016256: ;
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebp);
    eax = 0xFFFF;
    POP32(esp, ebx);
    esp += 4; return; /* ret */

loc_00016260: ;
    POP32(esp, edi);
    POP32(esp, esi);
    SET_LO16(eax, LO16(ebp));
    POP32(esp, ebp);
    POP32(esp, ebx);
    esp += 4; return; /* ret */

}

