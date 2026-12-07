/*
 * keep_60fps.c -- Keep 60 FPS (Display, setting 58, #193): the scenes the game shows at half rate shown at 60.
 *
 * The game's logic runs in ticks of 1/60 s: sub_0030C9D0, once a frame, runs MEM32(0xD21E70) of them (the count
 * of this frame at 0xD21E48, the one running at 0xD21E40). Some scenes ask for two a frame, the game's own 30 FPS,
 * and with them the presentation interval two (0x97767C, the one asked for: 5 TWO_OR_IMMEDIATE, 4 ONE_OR_IMMEDIATE,
 * 7 none; applied after the ticks by sub_0030CDB0 into 0x977104 and Direct3D's 0x3D85D4): the game keeps its speed
 * and shows every other tick. They are an object's state (sub_0005C640, on map 0x10: by #193 the engines Ryu hits
 * in Chapter 3), parts of a few in-game cutscenes (sub_00233F70, sub_0016B420, sub_00265DD0, by the event's time)
 * and two of the camera moves in the table at 0x445530 (sub_002BC990, sub_002BCE40). With the option on, a frame
 * runs one tick and the interval stays one: every tick shown, at the same speed. The game's requests are left as
 * they are, so turning it off in such a scene goes back to the half rate. The body is the lifted one (listed in
 * src/manual_functions.json).
 *
 * Not changed: Ryu's death before Game Over is slow motion, not a half rate -- one tick a frame, the frame held two
 * vblanks by sub_00312D90 (from sub_00312CA0, 180 ticks): shown at 60 it would only be faster.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"

int ngb_pc_setting(int which);   /* src/ingame_menu.c: 58 Keep 60 FPS */

static int s_held;   /* a half-rate frame shown at full rate since the option was last seen off */

/* The ticks this frame: one where the game asked for more */
static uint32_t keep60_ticks(uint32_t ticks)
{
    if (ticks > 1 && ngb_pc_setting(58)) {
        s_held = 1;
        return 1;
    }
    return ticks;
}

/* After the ticks, before sub_0030CDB0 applies the interval asked for: two asked for (or in use, from a frame
 * before the option was on) becomes one; with the option turned off in a half-rate scene, two again */
static void keep60_interval(void)
{
    if (ngb_pc_setting(58)) {
        if (MEM32(0x97767C) == 5 || (MEM32(0x97767C) == 7 && MEM32(0x977104) == 5))
            MEM32(0x97767C) = 4;
    } else if (s_held) {
        s_held = 0;
        if (MEM32(0xD21E70) > 1 && MEM32(0x977104) == 4 && MEM32(0x97767C) == 7)
            MEM32(0x97767C) = 5;
    }
}

/**
 * sub_0030C9D0
 * Original: 0x0030C9D0 - 0x0030CAED (285 bytes, 81 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_0030C9D0(void)
{
    RECOMP_ENTRY(0x0030C9D0u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_0030C9D0: ;
    eax = keep60_ticks(MEM32(0xD21E70));   /* PC: Keep 60 FPS */
    PUSH32(esp, edi);
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEM32(0xD21E48) = eax;
    MEM32(0xD21E40) = edx;
    if (CMP_LE(_fas, _fbs)) goto loc_0030CAE1; /* jle: less or equal (signed <=) */

loc_0030C9ED: ;
    ecx = MEM32(0xD21E50);
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    ebx = 0x12;
    /* nop */

loc_0030CA00: ;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, edi (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0030CA19; /* je: equal / zero */

loc_0030CA04: ;
    PUSH32(esp, 0x0030CA09u); RECOMP_ABI_CALL(0x0030D990u, sub_0030D990); /* call 0x0030D990 */

loc_0030CA09: ;
    PUSH32(esp, 0x0030CA0Eu); RECOMP_ABI_CALL(0x0030DA60u, sub_0030DA60); /* call 0x0030DA60 */

loc_0030CA0E: ;
    PUSH32(esp, 0x0030CA13u); RECOMP_ABI_CALL(0x0030DE40u, sub_0030DE40); /* call 0x0030DE40 */

loc_0030CA13: ;
    ecx = MEM32(0xD21E50);

loc_0030CA19: ;
    MEM32(0xD21E4C) = edi;
    _fa = (uint32_t)(MEM32(0xD21E4C)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xD21E4C), ebx (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_0030CAA1; /* jge: greater or equal (signed >=) */

loc_0030CA27: ;
    goto loc_0030CA30;

    /* nop */

loc_0030CA30: ;
    esi = MEM32(0xD21E4C);
    esi = esi << 5;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0xD21C00) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + 0xD21C00;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    { uint64_t _tsc = xbox_ReadTimeStampCounter();
      eax = (uint32_t)_tsc; edx = (uint32_t)(_tsc >> 32); }  /* rdtsc */
    MEM32(esi + ecx * 8 + 0x10) = eax;
    MEM32(esi + ecx * 8 + 0x14) = edx;
    eax = MEM32(esi);
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* test LO8(eax), 1 (8-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_0030CA8C; /* je: equal / zero */

loc_0030CA4F: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0x20) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* test LO8(eax), 0x20 (8-bit) */
    if (TEST_NZ(_fa, _fb)) goto loc_0030CA8C; /* jne: not equal / not zero */

loc_0030CA53: ;
    eax = MEM32(esi + 4);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    if (CMP_LE(_fas, _fbs)) goto loc_0030CA5D; /* jle: less or equal (signed <=) */

loc_0030CA5A: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    goto loc_0030CA5F;

loc_0030CA5D: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */

loc_0030CA5F: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEM32(esi + 4) = eax;
    if (CMP_NE(_fa, _fb)) goto loc_0030CA8C; /* jne: not equal / not zero */

loc_0030CA66: ;
    eax = MEM32(esi + 8);
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, eax);
    PUSH32(esp, 0x0030CA6Fu); RECOMP_ICALL_SAFE(0x0032A293u, _icall_esp); /* manual call 0x0032A293 */
    }

loc_0030CA6F: ;
    _fa = (uint32_t)(MEM8(esi)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* test MEM8(esi), 1 (8-bit) */
    if (TEST_NZ(_fa, _fb)) goto loc_0030CA86; /* jne: not equal / not zero */

loc_0030CA74: ;
    eax = MEM32(esi + 8);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEM32(esi) = edi;
    if (CMP_EQ(_fa, _fb)) goto loc_0030CA86; /* je: equal / zero */

loc_0030CA7D: ;
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, eax);
    PUSH32(esp, 0x0030CA83u); RECOMP_ICALL_SAFE(0x0032A280u, _icall_esp); /* manual call 0x0032A280 */
    }

loc_0030CA83: ;
    MEM32(esi + 8) = edi;

loc_0030CA86: ;
    ecx = MEM32(0xD21E50);

loc_0030CA8C: ;
    edx = MEM32(0xD21E4C);
    edx++;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0xD21E4C) = edx;
    _fa = (uint32_t)(MEM32(0xD21E4C)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xD21E4C), ebx (32-bit) */
    if (CMP_L(_fas, _fbs)) goto loc_0030CA30; /* jl: less (signed <) */

loc_0030CAA1: ;
    { uint64_t _tsc = xbox_ReadTimeStampCounter();
      eax = (uint32_t)_tsc; edx = (uint32_t)(_tsc >> 32); }  /* rdtsc */
    MEM32(ecx * 8 + 0xD21E60) = eax;
    eax = MEM32(0xD21E44);
    MEM32(ecx * 8 + 0xD21E64) = edx;
    edx = MEM32(0xD21E40);
    ecx = ecx ^ 1;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    eax++;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0xD21E44) = eax;
    eax = MEM32(0xD21E48);
    edx++;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edx (32-bit) */
    MEM32(0xD21E50) = ecx;
    MEM32(0xD21E40) = edx;
    if (CMP_G(_fas, _fbs)) goto loc_0030CA00; /* jg: greater (signed >) */

loc_0030CADF: ;
    POP32(esp, esi);
    POP32(esp, ebx);

loc_0030CAE1: ;
    MEM32(0xD21E4C) = 0xFFFFFFFFu;
    keep60_interval();   /* PC: Keep 60 FPS */
    POP32(esp, edi);
    esp += 4; return; /* ret */

}

