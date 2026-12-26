/*
 * pause_tab_hooks.c -- lifted guest functions hooked by the pause menu
 * and prompt replacement system (split from pause_tab.c).
 */
#include "pause_tab_internal.h"

/* ---------- the lifted functions ---------- */

/**
 * sub_00182240
 * Original: 0x00182240 - 0x001823D3 (403 bytes, 119 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_00182240(void)
{
    RECOMP_ENTRY(0x00182240u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_00182240: ;
    _fb = (uint32_t)(0x48) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0x48;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, 0 (32-bit) */
    eax = MEM32(0x41CCD8);
    PUSH32(esp, ebx);
    ebx = 2;
    MEM32(esp + 0x48) = eax;
    PUSH32(esp, esi);
    MEM8(esp + 0x44) = LO8(ebx);
    MEM8(esp + 0x45) = LO8(ebx);
    MEM8(esp + 0x46) = LO8(ebx);
    MEM8(esp + 0x47) = LO8(ebx);
    MEM8(esp + 0x48) = LO8(ebx);
    MEM8(esp + 0x49) = LO8(ebx);
    pt_rows();                                       /* Settings: */
    if (pt_tabs() == 7) MEM8(esp + 0x4A) = LO8(ebx); /* Settings: a seventh */
    if (CMP_EQ(_fa, _fb)) goto loc_00182278; /* je: equal / zero */

loc_0018226F: ;
    eax = ZX8(MEM8(edx + 1));
    MEM8(esp + eax + 0x44) = 3;

loc_00182278: ;
    SET_LO8(eax, MEM8(edx + 1));
    ecx = esp + 0x44;
    MEM32(esp + 0x10) = ecx;
    ecx = ZX8(LO8(eax));
    MEM32(esp + 0x20) = ecx;
    SET_LO8(ecx, MEM8(edx + 2));
    esi = ZX8(LO8(ecx));
    MEM32(esp + 0x24) = esi;
    esi = MEM32(0xDA41C8);
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 1 (32-bit) */
    MEM16(esp + 0x36) = LO16(ebx);
    MEM16(esp + 0x38) = 0;
    MEM32(esp + 0x28) = (uint32_t)pt_tabs();         /* Settings: was 6 */
    if (CMP_NE(_fa, _fb)) goto loc_001822CE; /* jne: not equal / not zero */

loc_001822B3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    SET_LO16(ecx, LO16(ebx));
    MEM16(esp + 0x3E) = LO16(ecx);
    if (CMP_NE(_fa, _fb)) goto loc_0018232A; /* jne: not equal / not zero */

loc_001822BF: ;
    SET_LO8(eax, MEM8(0xDA420A));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018232A; /* je: equal / zero */

loc_001822C8: ;
    SET_LO16(ecx, 0x11);
    goto loc_00182325;

loc_001822CE: ;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(3) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 3 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001822D8; /* jne: not equal / not zero */

loc_001822D3: ;
    SET_LO16(ecx, LO16(esi));
    goto loc_00182325;

loc_001822D8: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(eax) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001822E2; /* je: equal / zero */

loc_001822DC: ;
    SET_LO16(ecx, 9);
    goto loc_00182325;

loc_001822E2: ;
    _fa = (uint32_t)(MEM8(edx + 0xC)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(edx + 0xC), 0xFF (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001822EE; /* je: equal / zero */

loc_001822E8: ;
    SET_LO16(ecx, 5);
    goto loc_00182325;

loc_001822EE: ;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00182322; /* je: equal / zero */

loc_001822F2: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    SET_LO8(ecx, MEM8(0xDA420B));
    SET_LO8(edx, MEM8(0xDA420A));
    if (CMP_NE(_fa, _fb)) goto loc_00182322; /* jne: not equal / not zero */

loc_00182302: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(edx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(edx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00182310; /* je: equal / zero */

loc_00182306: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 0 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00182310; /* jne: not equal / not zero */

loc_0018230A: ;
    SET_LO16(ecx, 0xB);
    goto loc_00182325;

loc_00182310: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00182322; /* jne: not equal / not zero */

loc_00182314: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(edx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(edx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00182322; /* je: equal / zero */

loc_00182318: ;
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(0) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), 0 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00182322; /* jne: not equal / not zero */

loc_0018231C: ;
    SET_LO16(ecx, 0xC);
    goto loc_00182325;

loc_00182322: ;
    SET_LO16(ecx, 0); /* xor self */
    _fa = (uint32_t)(LO16(ecx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* xor result */

loc_00182325: ;
    MEM16(esp + 0x3E) = LO16(ecx);

loc_0018232A: ;
    edx = esp + 8;
    PUSH32(esp, edx);
    MEM16(esp + 0x38) = (uint16_t)pt_tabs();         /* Settings: was 6 */
    MEM32(esp + 0x30) = 0;
    MEM16(esp + 0xC) = LO16(ecx);
    MEM16(esp + 0xE) = LO16(ebx);
    PUSH32(esp, 0x0018234Du); RECOMP_ABI_CALL(0x0020B1D0u, sub_0020B1D0); /* call 0x0020B1D0 */

loc_0018234D: ;
    eax = esp + 0x14;
    PUSH32(esp, eax);
    PUSH32(esp, 0x00182357u); RECOMP_ABI_CALL(0x0020CDA0u, sub_0020CDA0); /* call 0x0020CDA0 */

loc_00182357: ;
    ecx = MEM32(0xDA41E8);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    POP32(esp, esi);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    eax = MEM32(0x42A8E4);
    POP32(esp, ebx);
    if (CMP_NE(_fa, _fb)) goto loc_001823A3; /* jne: not equal / not zero */

loc_0018236C: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ecx (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_0018237A; /* je: equal / zero */

loc_00182370: ;
    ecx = MEM32(0xDA4218);
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ecx, eax (32-bit) */
    if (TEST_NZ(_fa, _fb)) goto loc_001823C6; /* jne: not equal / not zero */

loc_0018237A: ;
    edx = MEM32(0xDA41E8);
    ecx = MEM32(0xDA4218);
    edx = edx | eax;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    ecx = ecx | eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    MEM32(0xDA41E8) = edx;
    MEM32(0xDA4218) = ecx;
    ecx = MEM32(esp + 0x44);
    PUSH32(esp, 0x0018239Fu); RECOMP_ABI_CALL(0x00379C29u, sub_00379C29); /* call 0x00379C29 */

loc_0018239F: ;
    _fb = (uint32_t)(0x48) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x48;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

loc_001823A3: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ecx (32-bit) */
    ecx = MEM32(0x42A904);
    if (TEST_Z(_fa, _fb)) goto loc_001823B3; /* je: equal / zero */

loc_001823AD: ;
    MEM32(0xDA41E8) = MEM32(0xDA41E8) & ecx;
    _fa = (uint32_t)(MEM32(0xDA41E8)) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */

loc_001823B3: ;
    edx = MEM32(0xDA4218);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, edx (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001823C6; /* je: equal / zero */

loc_001823BD: ;
    eax = edx;
    eax = eax & ecx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(0xDA4218) = eax;

loc_001823C6: ;
    ecx = MEM32(esp + 0x44);
    PUSH32(esp, 0x001823CFu); RECOMP_ABI_CALL(0x00379C29u, sub_00379C29); /* call 0x00379C29 */

loc_001823CF: ;
    _fb = (uint32_t)(0x48) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 0x48;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

}

/**
 * sub_0020CDA0
 * Original: 0x0020CDA0 - 0x0020D618 (2168 bytes, 487 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: standard_frame
 */
void sub_0020CDA0(void)
{
    RECOMP_ENTRY(0x0020CDA0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* prologue saves caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    #define fp_push(v) do { double _fp_value = (v); \
        g_fp_top = (g_fp_top + 7u) & 7u; \
        g_fp_stack[g_fp_top] = _fp_value; } while (0)
    #define fp_pop() (g_fp_top = (g_fp_top + 1u) & 7u)
    #define fp_top() g_fp_stack[g_fp_top]
    #define fp_st(i) g_fp_stack[(g_fp_top + (i)) & 7u]
    #define fp_st1() fp_st(1)

loc_0020CDA0: ;
    PUSH32(esp, ebp);
    ebp = esp;
    g_ebp = ebp; /* publish frame for frameless callees */
    g_seh_ebp = ebp;
    esp = esp & 0xFFFFFFF0u;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0xA4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 0xA4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    PUSH32(esp, ebx);
    ebx = MEM32(ebp + 8);
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    eax = ebx;
    esi = 0x8DB948;
    MEM32(esp + 0x98) = 0x17B;
    MEM32(esp + 0x9C) = 0x17A;
    MEM32(esp + 0xA0) = 0x178;
    MEM32(esp + 0xA4) = 0x17C;
    MEM32(esp + 0xA8) = 0x179;
    MEM32(esp + 0xAC) = 0x177;
    MEM32(esp + 0x80) = 0x181;
    MEM32(esp + 0x84) = 0x180;
    MEM32(esp + 0x88) = 0x17E;
    MEM32(esp + 0x8C) = 0x182;
    MEM32(esp + 0x90) = 0x17F;
    MEM32(esp + 0x94) = 0x17D;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020CE42u); RECOMP_ABI_CALL(0x0020C6F0u, sub_0020C6F0); /* call 0x0020C6F0 */

loc_0020CE42: ;

    esi = MEM32(0x8DB970);
    esi++;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(esp + 0x54) = eax;
    eax = MEM32(0x8DB844);
    MEM32(0x8DB970) = esi;
    ecx = ZX16(MEM16(ebx + 0x24));
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    MEM32(0x8DB8AC) = eax;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, edi (32-bit) */
    MEM32(0x8DB844) = edi;
    if (CMP_BE(_fa, _fb)) goto loc_0020CE86; /* jbe: below or equal (unsigned <=) */

loc_0020CE6F: ;
    edx = MEM32(ebx);

loc_0020CE71: ;
    _fa = (uint32_t)(MEM8(edx + eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(edx + eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020CE81; /* jne: not equal / not zero */

loc_0020CE77: ;
    MEM32(0x8DB844) = 1;

loc_0020CE81: ;
    eax++;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ecx (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_0020CE71; /* jb: below (unsigned <) */

loc_0020CE86: ;
    _fa = (uint32_t)(MEM32(ebx + 0x10)) & 0xFFFFFFFFu; _fb = EXIT_TAB; /* Settings: Exit's row */
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ebx + 0x10), 5 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020CE92; /* jne: not equal / not zero */

loc_0020CE8C: ;
    MEM32(0x8DB8B0) = edi;

loc_0020CE92: ;
    SET_LO16(ebx, MEM16(0x8DB962));
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    eax = MEM32(0x8DB934);
    _fb = (uint32_t)(0x2C) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(ebx, LO16(ebx) + 0x2C);
    _fa = (uint32_t)(LO16(ebx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    xmm1 = XMM_SCALAR(MEMF(0x414BF4)); /* movss */
    MEM32(esp + 0x10) = 0x16F;
    MEM16(esp + 0x14) = 0x34;
    MEM16(esp + 0x16) = LO16(ebx);
    MEM16(esp + 0x18) = 0x1D6;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x30) = xmm1.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020CF1B; /* jne: not equal / not zero */

loc_0020CF0D: ;
    xmm1 = XMM_SCALAR(MEMF(0x414AB4)); /* movss */
    MEMF(esp + 0x2C) = xmm1.f[0]; /* movss */

loc_0020CF1B: ;
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    ecx = MEM32(0x8F7DFC);
    if (CMP_NE(_fa, _fb)) goto loc_0020CF81; /* jne: not equal / not zero */

loc_0020CF2A: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020CF81; /* jae: above or equal (unsigned >=) */

loc_0020CF32: ;
    eax = MEM32(0x8F7DF4);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, edi);
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020CF53u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020CF53: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020CF79; /* je: equal / zero */

loc_0020CF60: ;
    eax = 0x1D6;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020CF6Cu); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020CF6C: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020CF79: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020CF81: ;
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    _fa = (uint32_t)(MEM32(0x8DB934)) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x8DB934), edi (32-bit) */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    xmm1 = XMM_SCALAR(MEMF(0x414BF4)); /* movss */
    MEM32(esp + 0x10) = 0x170;
    MEM16(esp + 0x14) = 0x27C;
    MEM16(esp + 0x16) = LO16(ebx);
    MEM16(esp + 0x18) = 0x1D6;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x30) = xmm1.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020CFF6; /* jne: not equal / not zero */

loc_0020CFE8: ;
    xmm1 = XMM_SCALAR(MEMF(0x414AB4)); /* movss */
    MEMF(esp + 0x2C) = xmm1.f[0]; /* movss */

loc_0020CFF6: ;
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D058; /* jne: not equal / not zero */

loc_0020CFFF: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D058; /* jae: above or equal (unsigned >=) */

loc_0020D007: ;
    edx = MEM32(0x8F7DF4);
    ebx = MEM32(0x8F7DF0);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    PUSH32(esp, edi);
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + edx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D02Au); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D02A: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D050; /* je: equal / zero */

loc_0020D037: ;
    eax = 0x1D6;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D043u); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D043: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020D050: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020D058: ;
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO16(ebx, MEM16(0x8DB962));
    _fb = (uint32_t)(0x16) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(ebx, LO16(ebx) + 0x16);
    _fa = (uint32_t)(LO16(ebx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    eax = 1;
    MEM32(0x8DB934) = eax;
    MEM32(esp + 0x10) = 0x171;
    MEM16(esp + 0x14) = LO16(edi);
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1A) = 0;
    edx = ebx + -4;
    MEM16(esp + 0x16) = LO16(edx);
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), eax (32-bit) */
    MEM8(esp + 0x1B) = LO8(eax);
    MEM8(esp + 0x1C) = LO8(eax);
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    if (CMP_NE(_fa, _fb)) goto loc_0020D124; /* jne: not equal / not zero */

loc_0020D0CD: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D124; /* jae: above or equal (unsigned >=) */

loc_0020D0D5: ;
    eax = MEM32(0x8F7DF4);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, edi);
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D0F6u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D0F6: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D11C; /* je: equal / zero */

loc_0020D103: ;
    eax = 0x1CC;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D10Fu); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D10F: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020D11C: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020D124: ;
    xmm1 = XMM_ZERO(); /* xorps self = zero */
    eax = ebx + 0xA;
    MEM16(esp + 0x16) = LO16(eax);
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    MEMF(esp + 0x34) = xmm1.f[0]; /* movss */
    xmm1 = XMM_SCALAR(MEMF(0x415E78)); /* movss */
    MEM32(esp + 0x10) = 0x172;
    MEM16(esp + 0x14) = 0xFF;
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x24) = xmm1.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020D1E6; /* jne: not equal / not zero */

loc_0020D18F: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D1E6; /* jae: above or equal (unsigned >=) */

loc_0020D197: ;
    eax = MEM32(0x8F7DF4);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    PUSH32(esp, edi);
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D1B8u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D1B8: ;
    ecx = MEM32(0x8F7DFC);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D1DE; /* je: equal / zero */

loc_0020D1C5: ;
    eax = 0x1CC;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D1D1u); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D1D1: ;
    ecx = MEM32(0x8F7DFC);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ecx;

loc_0020D1DE: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */

loc_0020D1E6: ;
    eax = MEM32(0x43B490);
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    _fb = (uint32_t)(0x4A) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ebx = ebx + 0x4A;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    MEMF(esp + 0x34) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(0x415E78)); /* movss */
    MEM32(esp + 0x10) = 0x173;
    MEM16(esp + 0x14) = 0xFF;
    MEM16(esp + 0x16) = LO16(ebx);
    MEM16(esp + 0x18) = 0x1CC;
    MEM8(esp + 0x1A) = 0;
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_0020D29C; /* jne: not equal / not zero */

loc_0020D252: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D29C; /* jae: above or equal (unsigned >=) */

loc_0020D25A: ;
    edx = MEM32(0x8F7DF4);
    ebx = MEM32(0x8F7DF0);
    esi = ecx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edi);
    PUSH32(esp, edi);
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + edx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D27Du); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D27D: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D29C; /* je: equal / zero */

loc_0020D284: ;
    ecx = MEM32(0x8F7DFC);
    eax = 0x1CC;
    edx = 0; /* xor self */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D296u); RECOMP_ABI_CALL(0x00221170u, sub_00221170); /* call 0x00221170 */

loc_0020D296: ;
    MEM32(0x8F7DFC) = MEM32(0x8F7DFC) + 1;
    _fa = (uint32_t)(MEM32(0x8F7DFC)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */

loc_0020D29C: ;
    SET_LO16(eax, MEM16(0x8DB962));
    SET_LO16(ecx, MEM16(0x977680));
    _fb = (uint32_t)(0xA) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(eax, LO16(eax) + 0xA);
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    MEM16(esp + 0x6A) = LO16(eax);
    eax = 0x80FFFFFFu;
    esi = esp + 0x58;
    ebx = 0x8F7DF0;
    MEM16(esp + 0x68) = LO16(edi);
    MEM16(esp + 0x6C) = LO16(ecx);
    MEM16(esp + 0x6E) = 0x17;
    MEM8(esp + 0x74) = 0;
    MEM32(esp + 0x78) = edi;
    MEM16(esp + 0x70) = LO16(edi);
    MEM32(esp + 0x5C) = 0xFFFFFF;
    MEM32(esp + 0x60) = eax;
    MEM32(esp + 0x64) = eax;
    MEM32(esp + 0x7C) = 1;
    MEM32(esp + 0x58) = eax;
    MEM16(esp + 0x72) = 0x1CB;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D307u); RECOMP_ABI_CALL(0x00222250u, sub_00222250); /* call 0x00222250 */

loc_0020D307: ;
    SET_LO16(eax, MEM16(0x8DB962));
    ecx = MEM32(ebp + 8);
    _fb = (uint32_t)(MEM16(0x43A038)) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(eax, LO16(eax) + MEM16(0x43A038));
    _fa = (uint32_t)(LO16(eax)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(MEM16(ecx + 0x24)) & 0xFFFFu; _fb = (uint32_t)(LO16(edi)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(ecx + 0x24), LO16(edi) (16-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_0020D5EA; /* jbe: below or equal (unsigned <=) */

loc_0020D323: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    ebx = MEM32(0x8F7DFC);
    MEMF(esp + 0x34) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    MEM16(esp + 0x16) = LO16(eax);
    MEM8(esp + 0x1B) = 1;
    MEM8(esp + 0x1C) = 1;
    MEM32(esp + 0x20) = edi;
    MEM32(esp + 0x38) = 0xFFFFFFFFu;
    MEMF(esp + 0x30) = xmm0.f[0]; /* movss */
    MEM8(esp + 0x1A) = 0x10;
    MEM32(esp + 0x40) = 0x8DB980;
    MEM32(esp + 0x4C) = 0x38;
    goto loc_0020D380;

loc_0020D372: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    /* nop */

loc_0020D380: ;
    eax = MEM32(ecx + 0x10);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    MEMF(esp + 0x48) = xmm0.f[0]; /* movss */
    MEM32(esp + 0x3C) = 0;
    if (CMP_NE(_fa, _fb)) goto loc_0020D39D; /* jne: not equal / not zero */

loc_0020D395: ;
    MEMF(esp + 0x44) = xmm0.f[0]; /* movss */
    goto loc_0020D3BD;

loc_0020D39D: ;
    /* Settings: the other tabs dimmed (0.6) while our page has the cursor, as the game dims them for its own pages
     * (0x8DB844: one of its pages in state 3, which ours never are) */
    ecx = MEM32(0x8DB844) || (pt_tabs() == 7 && (eax == PT_TAB || eax == 6) &&
                               (s_focus || ngb_pause_page_arriving(eax == PT_TAB ? 1 : 2)));
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    xmm0 = XMM_SCALAR(MEMF(0x414BF4)); /* movss */
    MEMF(esp + 0x44) = xmm0.f[0]; /* movss */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D3C3; /* je: equal / zero */

loc_0020D3B5: ;
    xmm0 = XMM_SCALAR(MEMF(0x414BB4)); /* movss */

loc_0020D3BD: ;
    MEMF(esp + 0x48) = xmm0.f[0]; /* movss */

loc_0020D3C3: ;
    _fa = (uint32_t)(MEM32(esp + 0x4C)) & 0xFFFFFFFFu; _fb = (uint32_t)(0x38) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esp + 0x4C), 0x38 (32-bit) */
    if (CMP_BE(_fa, _fb)) goto loc_0020D3EC; /* jbe: below or equal (unsigned <=) */

loc_0020D3CA: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, edi (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_0020D3EC; /* jb: below (unsigned <) */

loc_0020D3CE: ;
    edx = (uint32_t)(int32_t)SMEM16(0x43A03C);
    MEM32(esp + 0x3C) = edx;
    fp_push((double)SMEM32(esp + 0x3C)); /* fild */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMD(0x415E70)); /* fmul qword ptr [0x415e70] */
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D3E8u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_0020D3E8: ;
    MEM32(esp + 0x3C) = eax;

loc_0020D3EC: ;
    eax = pt_tabs() == 7 && edi == PT_TAB ? PT_SPRITE : pt_tabs() == 7 && edi == 6 ? pt_exit_plate() : MEM32(esp + edi * 4 + 0x98); /* Settings: */
    ecx = MEM32(esp + 0x40);
    SET_LO16(edx, (uint16_t)pt_tab_x((int)edi, (int16_t)MEM16(ecx))); /* Settings: */
    _fb = (uint32_t)(MEM16(esp + 0x3C)) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(edx, LO16(edx) + MEM16(esp + 0x3C));
    _fa = (uint32_t)(LO16(edx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x48)); /* movss */
    MEM32(esp + 0x10) = eax;
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x44)); /* movss */
    MEM16(esp + 0x14) = LO16(edx);
    MEM16(esp + 0x18) = 0x1CD;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    if (pt_tabs() == 7) { MEMF(esp + 0x24) *= PT_SCALE; MEMF(esp + 0x28) *= PT_SCALE; } /* Settings: */
    if (CMP_NE(_fa, _fb)) goto loc_0020D4C8; /* jne: not equal / not zero */

loc_0020D43A: ;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D4C8; /* jae: above or equal (unsigned >=) */

loc_0020D446: ;
    ecx = MEM32(0x8F7DF4);
    esi = ebx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + ecx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = ebx;
    ebx = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, 0);
    PUSH32(esp, 0);
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D46Du); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D46D: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D4C2; /* je: equal / zero */

loc_0020D474: ;
    esi = MEM32(0xC0CF14);
    eax = MEM32(0x8F7DFC);
    edx = MEM32(esi + 4);
    ecx = esp + 0x50;
    PUSH32(esp, ecx);
    eax = eax << 0x11;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, edx);
    eax = eax | 0x734;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    PUSH32(esp, esi);
    MEM32(esp + 0x5C) = eax;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D49Au); RECOMP_ABI_CALL(0x00222DB0u, sub_00222DB0); /* call 0x00222DB0 */

loc_0020D49A: ;
    ecx = 1;
    edx = 0xC0CF10;
    ebx = eax;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D4ABu); RECOMP_ABI_CALL(0x00222DE0u, sub_00222DE0); /* call 0x00222DE0 */

loc_0020D4AB: ;
    MEM32(esi + 4) = ebx;
    eax = MEM32(ebx + 4);
    MEM32(eax) = ebx;
    ebx = MEM32(0x8F7DFC);
    ebx++;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ebx;
    goto loc_0020D4C8;

loc_0020D4C2: ;
    ebx = MEM32(0x8F7DFC);

loc_0020D4C8: ;
    /* Settings: the chosen tab's glowing letters only while the cursor is on the tabs, as the game drops them
     * when one of its own pages has it (0x8DB844, as for the dimming above) */
    eax = MEM32(0x8DB844) || (pt_tabs() == 7 && (edi == PT_TAB || edi == 6) &&
                              (s_focus || ngb_pause_page_arriving(edi == PT_TAB ? 1 : 2)));
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D5C1; /* jne: not equal / not zero */

loc_0020D4D5: ;
    ecx = MEM32(ebp + 8);
    _fa = (uint32_t)(MEM32(ecx + 0x10)) & 0xFFFFFFFFu; _fb = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ecx + 0x10), edi (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D5C1; /* jne: not equal / not zero */

loc_0020D4E1: ;
    eax = MEM32(esp + 0x40);
    SET_LO16(ecx, (uint16_t)pt_tab_x((int)edi, (int16_t)MEM16(eax))); /* Settings: */
    _fb = (uint32_t)(MEM16(esp + 0x3C)) & 0xFFFFu; _fbs = (int32_t)(int16_t)(_fb); /* add source, before the write */
    SET_LO16(ecx, LO16(ecx) + MEM16(esp + 0x3C));
    _fa = (uint32_t)(LO16(ecx)) & 0xFFFFu; _fas = (int32_t)(int16_t)(_fa); /* add result */
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    _fa = (uint32_t)(MEM32(0x43B490)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0x43B490), 1 (32-bit) */
    edx = pt_tabs() == 7 && edi == PT_TAB ? PT_SPRITE + 1 : MEM32(esp + (pt_tabs() == 7 && edi == 6 ? 5 : edi) * 4 + 0x80); /* Settings: */
    MEMF(esp + 0x2C) = xmm0.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(esp + 0x44)); /* movss */
    MEM32(esp + 0x10) = edx;
    MEM16(esp + 0x14) = LO16(ecx);
    MEM16(esp + 0x18) = 0x1CE;
    MEMF(esp + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esp + 0x24) = xmm0.f[0]; /* movss */
    if (pt_tabs() == 7) { MEMF(esp + 0x24) *= PT_SCALE; MEMF(esp + 0x28) *= PT_SCALE; } /* Settings: */
    if (CMP_NE(_fa, _fb)) goto loc_0020D5C1; /* jne: not equal / not zero */

loc_0020D531: ;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fb = (uint32_t)(MEM32(0x8F7DF8)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebx, MEM32(0x8F7DF8) (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_0020D5C1; /* jae: above or equal (unsigned >=) */

loc_0020D53D: ;
    ecx = MEM32(0x8F7DF4);
    esi = ebx;
    esi = (uint32_t)((int32_t)esi * (int32_t)0x70);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + ecx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = ebx;
    ebx = MEM32(0x8F7DF0);
    ecx = ecx << 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, 0);
    PUSH32(esp, 0);
    _fb = (uint32_t)(ebx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + ebx;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = esp + 0x18;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D564u); RECOMP_ABI_CALL(0x002216B0u, sub_002216B0); /* call 0x002216B0 */

loc_0020D564: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0020D5BB; /* je: equal / zero */

loc_0020D56B: ;
    esi = MEM32(0xC0CF14);
    edx = MEM32(0x8F7DFC);
    ecx = MEM32(esi + 4);
    eax = esp + 0x50;
    PUSH32(esp, eax);
    edx = edx << 0x11;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    PUSH32(esp, ecx);
    edx = edx | 0x738;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    PUSH32(esp, esi);
    MEM32(esp + 0x5C) = edx;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D593u); RECOMP_ABI_CALL(0x00222DB0u, sub_00222DB0); /* call 0x00222DB0 */

loc_0020D593: ;
    ecx = 1;
    edx = 0xC0CF10;
    ebx = eax;
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D5A4u); RECOMP_ABI_CALL(0x00222DE0u, sub_00222DE0); /* call 0x00222DE0 */

loc_0020D5A4: ;
    MEM32(esi + 4) = ebx;
    edx = MEM32(ebx + 4);
    MEM32(edx) = ebx;
    ebx = MEM32(0x8F7DFC);
    ebx++;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    MEM32(0x8F7DFC) = ebx;
    goto loc_0020D5C1;

loc_0020D5BB: ;
    ebx = MEM32(0x8F7DFC);

loc_0020D5C1: ;
    ecx = MEM32(esp + 0x4C);
    esi = MEM32(esp + 0x40);
    eax = 2;
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    ecx = ecx + eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    MEM32(esp + 0x4C) = ecx;
    ecx = MEM32(ebp + 8);
    _fb = (uint32_t)(eax) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esi = esi + eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = ZX16(MEM16(ecx + 0x24));
    edi++;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, eax (32-bit) */
    MEM32(esp + 0x40) = esi;
    if (CMP_B(_fa, _fb)) goto loc_0020D372; /* jb: below (unsigned <) */

loc_0020D5EA: ;
    _fa = (uint32_t)(MEM32(ecx + 0x10)) & 0xFFFFFFFFu; _fb = (uint32_t)(2) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(ecx + 0x10), 2 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0020D60D; /* jne: not equal / not zero */

loc_0020D5F0: ;
    PUSH32(esp, ecx);
    PUSH32(esp, 0x8DB948);
    g_ebp = ebp; /* frame stays current across calls */
    g_seh_ebp = ebp;
    PUSH32(esp, 0x0020D5FBu); RECOMP_ABI_CALL(0x00214750u, sub_00214750); /* call 0x00214750 */

loc_0020D5FB: ;
    ecx = MEM32(esp + 0x5C);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    ecx = ecx | eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    eax = ecx;
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebx);
    esp = ebp;
    POP32(esp, ebp);
    { uint32_t r_ = eax; kc_tab_keys(); eax = r_; }   /* Settings: Q and E on the keyboard */
    esp += 4; return; /* ret */

loc_0020D60D: ;
    eax = MEM32(esp + 0x54);
    POP32(esp, edi);
    POP32(esp, esi);
    POP32(esp, ebx);
    esp = ebp;
    POP32(esp, ebp);
    { uint32_t r_ = eax; kc_tab_keys(); eax = r_; }   /* Settings: Q and E on the keyboard */
    esp += 4; return; /* ret */

    #undef fp_push
    #undef fp_pop
    #undef fp_top
    #undef fp_st
    #undef fp_st1
}

/**
 * sub_0021A960
 * Original: 0x0021A960 - 0x0021A9A9 (73 bytes, 35 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_0021A960(void)
{
    RECOMP_ENTRY(0x0021A960u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_0021A960: ;
    /* Settings: our sprites. */
    if ((eax & 0xFFFF) >= PT_SPRITE && (eax & 0xFFFF) < PT_SPRITE + PT_N && s_ready == 1) {
        eax = s_defs + ((eax & 0xFFFF) - PT_SPRITE) * 0x18;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == TL_SPRITE && s_tl_def) {     /* the item page: the talisman equipped or not */
        eax = s_tl_def;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == DLG_SPRITE && s_dlg_def) {   /* Settings: the Are you sure? box */
        eax = s_dlg_def;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == OV_SPRITE && s_ov_def) {     /* Settings: the Controls panel */
        eax = s_ov_def;
        esp += 4; return;
    }
#ifdef __ANDROID__
    if ((eax & 0xFFFF) == SAVES_SPRITE && s_saves_def) { /* RECOMP SETTINGS: Saves category word */
        eax = s_saves_def;
        esp += 4; return;
    }
#endif
    if ((eax & 0xFFFF) >= SL_SPRITE && (eax & 0xFFFF) < SL_SPRITE + SL_N && s_sl_defs) {   /* the page's slices */
        eax = s_sl_defs + ((eax & 0xFFFF) - SL_SPRITE) * 0x18;
        esp += 4; return;
    }
    if ((eax & 0xFFFF) == GL_SPRITE && s_gl_def) {     /* the chosen row's blue */
        eax = s_gl_def;
        esp += 4; return;
    }
    if (((eax & 0xFFFF) == GH_SPRITE || (eax & 0xFFFF) == GH_SPRITE + 1) && s_gh_def) {   /* the chosen category's */
        eax = s_gh_def + ((eax & 0xFFFF) - GH_SPRITE) * 0x18;
        esp += 4; return;
    }
    if (((eax & 0xFFFF) == SM_SPRITE || (eax & 0xFFFF) == SM_SPRITE2) && s_sm_def[0]) {   /* RECOMP SETTINGS' scroll marks */
        eax = s_sm_def[(eax & 0xFFFF) == SM_SPRITE2];
        esp += 4; return;
    }
    if ((eax & 0xFFFF) >= CP_SPRITE && (eax & 0xFFFF) < CP_SPRITE + 2 && s_cp_def[(eax & 0xFFFF) - CP_SPRITE]) {
        eax = s_cp_def[(eax & 0xFFFF) - CP_SPRITE];      /* Settings: an extra costume's picture */
        esp += 4; return;
    }
    if ((eax & 0xFFFF) >= TK_SPRITE && (eax & 0xFFFF) < TK_SPRITE + 2 && s_tk_defs) {   /* Settings: Q, E */
        eax = s_tk_defs + ((eax & 0xFFFF) - TK_SPRITE) * 0x18;
        esp += 4; return;
    }
    PUSH32(esp, esi);
    esi = eax;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp esi, 0 (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_0021A96B; /* jge: greater or equal (signed >=) */

loc_0021A967: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    POP32(esp, esi);
    esp += 4; return; /* ret */

loc_0021A96B: ;
    eax = 0x452A6C;
    PUSH32(esp, edi);

loc_0021A971: ;
    ecx = MEM32(eax + -32);
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0021A98A; /* je: equal / zero */

loc_0021A978: ;
    edx = MEM32(eax);
    ecx = ZX16(LO16(esi));
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, ecx (32-bit) */
    if (CMP_A(_fa, _fb)) goto loc_0021A98A; /* ja: above (unsigned >) */

loc_0021A981: ;
    edi = MEM32(eax + 4);
    _fb = (uint32_t)(edx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    edi = edi + edx;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, ecx (32-bit) */
    if (CMP_A(_fa, _fb)) goto loc_0021A999; /* ja: above (unsigned >) */

loc_0021A98A: ;
    _fb = (uint32_t)(0x34) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + 0x34;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x45A7F4) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x45A7F4 (32-bit) */
    if (CMP_L(_fas, _fbs)) goto loc_0021A971; /* jl: less (signed <) */

loc_0021A994: ;
    POP32(esp, edi);
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    POP32(esp, esi);
    esp += 4; return; /* ret */

loc_0021A999: ;
    ecx = MEM32(eax);
    edx = MEM32(eax + -16);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esi = esi - ecx;
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    ecx = esi + esi * 2;
    POP32(esp, edi);
    eax = edx + ecx * 8;
    POP32(esp, esi);
    esp += 4; return; /* ret */

}

/**
 * sub_001805C0
 * Original: 0x001805C0 - 0x00180DA5 (2021 bytes, 512 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_001805C0(void)
{
    RECOMP_ENTRY(0x001805C0u);
    ngb_menu_mark();                                 /* Settings: a menu is up */
    {
        void ngb_aspect_menu_running(void);         /* src/pc_menu.c: the menus' 16:9 mode */
        ngb_aspect_menu_running();
    }
    uint32_t ebp = 0;
    ebp = g_ebp;  /* frameless: caller's frame */
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;
    ebp = g_seh_ebp; /* fpo_leaf: inherit caller's frame */

loc_001805C0: ;
    PUSH32(esp, ecx);
    PUSH32(esp, ebx);
    PUSH32(esp, esi);
    esi = MEM32(esp + 0x10);
    SET_LO8(eax, MEM8(esi + 0x13));
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    MEM32(esp + 8) = ebx;
    if (CMP_EQ(_fa, _fb)) goto loc_001805F1; /* je: equal / zero */

loc_001805D4: ;
    SET_LO8(eax, MEM8(esi + 0x11));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001805E0; /* je: equal / zero */

loc_001805DB: ;
    SET_LO8(eax, LO8(eax) - 1);
    _fa = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fb = (_fa == 0x7Fu); /* dec result/SF/OF; CF unchanged */
    MEM8(esi + 0x11) = LO8(eax);

loc_001805E0: ;
    _fa = (uint32_t)(MEM8(esi + 0x11)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0x11), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001805F1; /* jne: not equal / not zero */

loc_001805E5: ;
    eax = MEM32(esi + 0x18);
    eax = eax & 0xFFFFFFFCu;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM8(esi + 0x13) = LO8(ebx);
    MEM32(esi + 0x18) = eax;

loc_001805F1: ;
    _fa = (uint32_t)(MEM32(esi + 0x18)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esi + 0x18), ebx (32-bit) */
    PUSH32(esp, ebp);
    PUSH32(esp, edi);
    if (CMP_EQ(_fa, _fb)) goto loc_001806E2; /* je: equal / zero */

loc_001805FC: ;
    ebp = MEM32(0xDA4218);
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFF00u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ebp, 0xFFFFFF00u (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_00180632; /* je: equal / zero */

loc_0018060A: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0x80000000u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, 0x80000000u (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180616: ;
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180632; /* je: equal / zero */

loc_0018061D: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180625: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(0x10) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), 0x10 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180632: ;
    eax = MEM32(0xDA3E40);
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xA) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xA (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018066E; /* jne: not equal / not zero */

loc_0018063E: ;
    _fa = (uint32_t)(MEM32(0xDA4810)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA4810), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018066E; /* je: equal / zero */

loc_00180646: ;
    ecx = 9;
    PUSH32(esp, 0x00180650u); RECOMP_ABI_CALL(0x000324C0u, sub_000324C0); /* call 0x000324C0 */

loc_00180650: ;
    ecx = ZX8(MEM8(0xDB932E));
    ecx = (uint32_t)((int32_t)ecx * (int32_t)0x78);
    edx = MEM32(ecx + 0xD219A8);
    eax = eax | 0x220;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test edx, eax (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_0018066E; /* je: equal / zero */

loc_00180669: ;
    edi = 1;

loc_0018066E: ;
    eax = MEM32(0x42A8CC);
    PUSH32(esp, 0x00180678u); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_00180678: ;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA41C0), 1 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180685: ;
    SET_LO8(ecx, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 3 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018069A; /* je: equal / zero */

loc_0018068D: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), 4 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_0018069A; /* je: equal / zero */

loc_00180692: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_0018069A: ;
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001806B2; /* jne: not equal / not zero */

loc_0018069E: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0x7FFFFFFF) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ebp, 0x7FFFFFFF (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001806B2; /* je: equal / zero */

loc_001806A6: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test ebp, 1 (32-bit) */
    if (TEST_NZ(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_001806B2: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(8) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 8 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001806BF; /* je: equal / zero */

loc_001806B7: ;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_001806BF: ;
    MEM8(esi + 0xD) = 1;
    MEM32(0xDA421C) = 0xFFFFFFFFu;
    _fa = (uint32_t)(MEM8(esi + 1)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 1), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001806E2; /* jne: not equal / not zero */

loc_001806D3: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001806E2; /* je: equal / zero */

loc_001806DB: ;
    MEM8(0xDA420A) = 0x80;

loc_001806E2: ;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA41C0), ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018097B; /* jne: not equal / not zero */

loc_001806EE: ;
    SET_LO8(edx, MEM8(esi + 2));
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(MEM8(esi + 1)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), MEM8(esi + 1) (8-bit) */
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    if (CMP_EQ(_fa, _fb)) goto loc_0018078B; /* je: equal / zero */

loc_001806FD: ;
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    MEM8(0xDA2A61) = LO8(ebx);
    if (CMP_NE(_fa, _fb)) goto loc_00180761; /* jne: not equal / not zero */

loc_00180752: ;
    SET_LO8(ebx, MEM8(0xBBBA40));
    PUSH32(esp, 0x0018075Du); RECOMP_ABI_CALL(0x00184360u, sub_00184360); /* call 0x00184360 */

loc_0018075D: ;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_0018078B;

loc_00180761: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018076C; /* jne: not equal / not zero */

loc_00180765: ;
    PUSH32(esp, 0x0018076Au); RECOMP_ABI_CALL(0x00184400u, sub_00184400); /* call 0x00184400 */

loc_0018076A: ;
    goto loc_0018078B;

loc_0018076C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180777; /* jne: not equal / not zero */

loc_00180770: ;
    PUSH32(esp, 0x00180775u); RECOMP_ABI_CALL(0x001844C0u, sub_001844C0); /* call 0x001844C0 */

loc_00180775: ;
    goto loc_0018078B;

loc_00180777: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018078B; /* jne: not equal / not zero */

loc_0018077B: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(eax, MEM8(0xDA3E44));
    PUSH32(esp, eax);
    PUSH32(esp, 0x00180788u); RECOMP_ABI_CALL(0x00184550u, sub_00184550); /* call 0x00184550 */

loc_00180788: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_0018078B: ;
    _fa = (uint32_t)(MEM8(esi + 0xD)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0xD), LO8(ebx) (8-bit) */
    edi = MEM32(esi + 0x28);
    if (CMP_EQ(_fa, _fb)) goto loc_001807A2; /* je: equal / zero */

loc_00180793: ;
    MEM8(esi + 0xD) = LO8(ebx);
    ecx = ZX8(MEM8(edi + 8));
    MEM32(esi + 0x1C) = ecx;
    goto loc_0018094B;

loc_001807A2: ;
    SET_LO8(eax, MEM8(esi + 0xC));
    ebp = 0; /* xor self */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xFF (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180816; /* jne: not equal / not zero */

loc_001807AB: ;
    _fa = (uint32_t)(MEM8(esi + 1)) & 0xFFu; _fb = EXIT_TAB & 0xFFu; /* Settings: Exit's row */
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 1), Exit's */
    if (CMP_EQ(_fa, _fb)) goto loc_00180816; /* je: equal / zero */

loc_001807B1: ;
    eax = MEM32(0x42A5E0);
    PUSH32(esp, 0x001807BBu); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_001807BB: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(7) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 7 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180816; /* jne: not equal / not zero */

loc_001807C0: ;
    edx = MEM32(esi + 0x2C);
    SET_LO8(eax, MEM8(edx + 1));
    MEM8(esi + 0xC) = LO8(eax);
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    ebp = 1;

loc_00180816: ;
    SET_LO8(eax, MEM8(esi + 0xC));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 0xFF (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_00180821: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018093C; /* jne: not equal / not zero */

loc_00180829: ;
    eax = MEM32(esi + 0x2C);
    SET_LO8(eax, MEM8(eax + 3));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018083C; /* jne: not equal / not zero */

loc_00180833: ;
    _fa = (uint32_t)(MEM16(0xDA2C60)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2C60), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180856; /* je: equal / zero */

loc_0018083C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180849; /* jne: not equal / not zero */

loc_00180840: ;
    _fa = (uint32_t)(MEM16(0xDA3D86)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA3D86), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180856; /* je: equal / zero */

loc_00180849: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(6) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 6 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180861; /* jne: not equal / not zero */

loc_0018084D: ;
    _fa = (uint32_t)(MEM16(0xDA2B02)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2B02), LO16(ebx) (16-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180861; /* jne: not equal / not zero */

loc_00180856: ;
    MEM32(0xDA41C0) = ebx;
    goto loc_00180CBC;

loc_00180861: ;
    SET_LO8(ecx, MEM8(esi + 2));
    _fa = (uint32_t)(LO8(ecx)) & 0xFFu; _fb = (uint32_t)(MEM8(esi + 1)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(ecx), MEM8(esi + 1) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180878; /* jne: not equal / not zero */

loc_00180869: ;
    PUSH32(esp, 0x40);
    PUSH32(esp, 6);
    PUSH32(esp, 0x00180872u); RECOMP_ABI_CALL(0x001E3400u, sub_001E3400); /* call 0x001E3400 */

loc_00180872: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */

loc_00180878: ;
    SET_LO8(edx, MEM8(esi + 0xC));
    eax = MEM32(esi + 0x2C);
    MEM8(esi) = LO8(edx);
    ecx = MEM32(0xDA41C0);
    ecx++;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, ebx (32-bit) */
    MEM32(0xDA41C0) = ecx;
    SET_LO8(eax, MEM8(eax + 3));
    MEM8(0xDA4200) = LO8(eax);
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEM8(0xDA4211) = 1;
    MEM32(0xDA4218) = 2;
    MEM8(0xDA4213) = 1;
    MEM8(0xDA420D) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180903: ;
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018091C; /* jne: not equal / not zero */

loc_0018090A: ;
    SET_LO8(ebx, MEM8(0xBBBA40));
    PUSH32(esp, 0x00180915u); RECOMP_ABI_CALL(0x00184360u, sub_00184360); /* call 0x00184360 */

loc_00180915: ;
    ebx = 0; /* xor self */
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    goto loc_00180CBC;

loc_0018091C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(1) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 1 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0018092A; /* jne: not equal / not zero */

loc_00180920: ;
    PUSH32(esp, 0x00180925u); RECOMP_ABI_CALL(0x00184400u, sub_00184400); /* call 0x00184400 */

loc_00180925: ;
    goto loc_00180CBC;

loc_0018092A: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180C7A; /* jne: not equal / not zero */

loc_00180932: ;
    PUSH32(esp, 0x00180937u); RECOMP_ABI_CALL(0x001844C0u, sub_001844C0); /* call 0x001844C0 */

loc_00180937: ;
    goto loc_00180CBC;

loc_0018093C: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(7) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 7 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180944: ;
    edx = ZX8(MEM8(edi + 8));
    MEM32(esi + 0x1C) = edx;

loc_0018094B: ;
    edx = MEM32(0xDA41E8);
    ecx = MEM32(0xDA4218);
    eax = 0x7FFFFFFF;
    edx = edx & eax;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ecx = ecx & eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(0xDA41C8) = 3;
    MEM32(0xDA41E8) = edx;
    MEM32(0xDA4218) = ecx;
    goto loc_00180CBC;

loc_0018097B: ;
    eax = MEM32(0xDA421C);
    ecx = MEM32(0xDA3E40);
    ebp = 0; /* xor self */
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFF) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xFF (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_001809B4; /* je: equal / zero */

loc_0018098F: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(4) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 4 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180999; /* je: equal / zero */

loc_00180994: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(9) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 9 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001809C2; /* jne: not equal / not zero */

loc_00180999: ;
    eax = ZX8(MEM8(0xDB932E));
    eax = (uint32_t)((int32_t)eax * (int32_t)0x78);
    _fa = (uint32_t)(MEM32(eax + 0xD219A8)) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFF30) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test MEM32(eax + 0xD219A8), 0xFF30 (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_001809C2; /* je: equal / zero */

loc_001809AF: ;
    ebp = 1;

loc_001809B4: ;
    MEM8(esi + 0xD) = 1;
    MEM32(0xDA421C) = 0xFFFFFFFFu;

loc_001809C2: ;
    _fa = (uint32_t)(MEM8(esi + 0xD)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0xD), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A8B; /* je: equal / zero */

loc_001809CB: ;
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xA) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0xA (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_001809FD; /* jne: not equal / not zero */

loc_001809D2: ;
    _fa = (uint32_t)(MEM32(0xDA4810)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA4810), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A25; /* je: equal / zero */

loc_001809DA: ;
    ecx = 9;
    PUSH32(esp, 0x001809E4u); RECOMP_ABI_CALL(0x000324C0u, sub_000324C0); /* call 0x000324C0 */

loc_001809E4: ;
    ecx = ZX8(MEM8(0xDB932E));
    ecx = (uint32_t)((int32_t)ecx * (int32_t)0x78);
    edx = MEM32(ecx + 0xD219A8);
    eax = eax | 0x220;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test edx, eax (32-bit) */
    goto loc_00180A1E;

loc_001809FD: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(9) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 9 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180A25; /* jne: not equal / not zero */

loc_00180A02: ;
    _fa = (uint32_t)(MEM32(0xDA4810)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA4810), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A25; /* je: equal / zero */

loc_00180A0A: ;
    edx = ZX8(MEM8(0xDB932E));
    edx = (uint32_t)((int32_t)edx * (int32_t)0x78);
    _fa = (uint32_t)(MEM32(edx + 0xD219A8)) & 0xFFFFFFFFu; _fb = (uint32_t)(0xF20) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test MEM32(edx + 0xD219A8), 0xF20 (32-bit) */

loc_00180A1E: ;
    if (TEST_Z(_fa, _fb)) goto loc_00180A25; /* je: equal / zero */

loc_00180A20: ;
    edi = 1;

loc_00180A25: ;
    eax = MEM32(0x42A8CC);
    PUSH32(esp, 0x00180A2Fu); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_00180A2F: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A48; /* je: equal / zero */

loc_00180A37: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(8) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 8 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180A48; /* je: equal / zero */

loc_00180A3C: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180A48; /* jne: not equal / not zero */

loc_00180A40: ;
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edi, ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_00180A48: ;
    eax = MEM32(esi + 0x28);
    MEM8(esi + 0xD) = LO8(ebx);
    ecx = ZX8(MEM8(eax + 8));
    MEM32(esi + 0x1C) = ecx;
    edx = MEM32(0xDA41E8);
    ecx = MEM32(0xDA4218);
    eax = 0x7FFFFFFF;
    edx = edx & eax;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ecx = ecx & eax;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(0xDA41C8) = 3;
    MEM32(0xDA41E8) = edx;
    MEM32(0xDA4218) = ecx;
    MEM32(0xDA41C0) = ebx;
    goto loc_00180CBC;

loc_00180A8B: ;
    SET_LO8(eax, MEM8(esi + 1));
    _fa = (uint32_t)(MEM8(esi + 2)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 2), LO8(eax) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180A97: ;
    _fa = (uint32_t)(MEM8(0xDA420A)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA420A), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180AA3: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180AC7; /* je: equal / zero */

loc_00180AA7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180AB2; /* je: equal / zero */

loc_00180AAB: ;
    ebp = 3;
    goto loc_00180AE4;

loc_00180AB2: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180AC7; /* je: equal / zero */

loc_00180AB6: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180ABE: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(4) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 4 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180AC7: ;
    SET_LO8(eax, MEM8(0xDA4201));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(2) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 2 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180AD7; /* jne: not equal / not zero */

loc_00180AD0: ;
    ebp = 1;
    goto loc_00180AE4;

loc_00180AD7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180ADF: ;
    ebp = 2;

loc_00180AE4: ;
    eax = MEM32(0x42A898);
    edi = MEM32(esi + 0x28);
    PUSH32(esp, 0x00180AF1u); RECOMP_ABI_CALL(0x0017CDE0u, sub_0017CDE0); /* call 0x0017CDE0 */

loc_00180AF1: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(1) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 1 (32-bit) */
    edx = MEM32(esi + 0x2C);
    MEM32(esp + 0x18) = edx;
    if (CMP_NE(_fa, _fb)) goto loc_00180B1E; /* jne: not equal / not zero */

loc_00180AFD: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebp) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ebp (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B05: ;
    eax = ZX8(MEM8(esi + 1));
    ecx = ZX8(MEM8(edi + 2));
    eax++;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x80000000u); /* inc result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ecx (32-bit) */
    if (CMP_LE(_fas, _fbs)) goto loc_00180B3E; /* jle: less or equal (signed <=) */

loc_00180B12: ;
    edx = ZX8(MEM8(edi + 1));
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    edx = edx - ecx;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = edx + eax + -1;
    goto loc_00180B3E;

loc_00180B1E: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(2) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 2 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180B8B; /* jne: not equal / not zero */

loc_00180B23: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ebp) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* test eax, ebp (32-bit) */
    if (TEST_Z(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B27: ;
    eax = ZX8(MEM8(esi + 1));
    ecx = ZX8(MEM8(edi + 1));
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, ecx (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_00180B3E; /* jge: greater or equal (signed >=) */

loc_00180B34: ;
    edx = ZX8(MEM8(edi + 2));
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    edx = edx - ecx;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    eax = edx + eax + 1;

loc_00180B3E: ;
    _fa = (uint32_t)(MEM8(esi + 2)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 2), LO8(eax) (8-bit) */
    MEM8(esi + 1) = LO8(eax);
    if (CMP_EQ(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B46: ;
    PUSH32(esp, 0x40);
    PUSH32(esp, 1);
    PUSH32(esp, 0x00180B4Fu); RECOMP_ABI_CALL(0x001E3400u, sub_001E3400); /* call 0x001E3400 */

loc_00180B4F: ;
    eax = MEM32(0xDA3E40);
    eax = MEM32(eax * 4 + 0x42A280);
    SET_LO8(edx, MEM8(esi));
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    MEM32(esp + 0x10) = 1;
    PUSH32(esp, 0x00180B6Du); RECOMP_ABI_CALL(0x0017D8D0u, sub_0017D8D0); /* call 0x0017D8D0 */

loc_00180B6D: ;
    eax = MEM32(eax + 0xC);
    SET_LO8(edx, MEM8(esi + 1));
    PUSH32(esp, 0x00180B78u); RECOMP_ABI_CALL(0x0017D8F0u, sub_0017D8F0); /* call 0x0017D8F0 */

loc_00180B78: ;
    MEM32(esi + 0x2C) = eax;
    SET_LO8(eax, LO8(edx));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = EXIT_TAB & 0xFFu; /* Settings: Exit's row */
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), Exit's */
    if (CMP_EQ(_fa, _fb)) goto loc_00180B8B; /* je: equal / zero */

loc_00180B81: ;
    ecx = MEM32(esp + 0x18);
    SET_LO8(edx, MEM8(ecx + 1));
    MEM8(esi + 0xC) = LO8(edx);

loc_00180B8B: ;
    SET_LO8(eax, MEM8(esi + 2));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(MEM8(esi + 1)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), MEM8(esi + 1) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180CBC; /* je: equal / zero */

loc_00180B97: ;
    _fa = (uint32_t)(MEM8(esi + 0xC)) & 0xFFu; _fb = (uint32_t)(0xFF) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esi + 0xC), 0xFF (8-bit) */
    MEM8(0xDA2A61) = LO8(ebx);
    if (CMP_EQ(_fa, _fb)) goto loc_00180C91; /* je: equal / zero */

loc_00180BA7: ;
    eax = MEM32(esi + 0x2C);
    SET_LO8(eax, MEM8(eax + 3));
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180BBA; /* jne: not equal / not zero */

loc_00180BB1: ;
    _fa = (uint32_t)(MEM16(0xDA2C60)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2C60), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BDA; /* je: equal / zero */

loc_00180BBA: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(4) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 4 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180BC7; /* jne: not equal / not zero */

loc_00180BBE: ;
    _fa = (uint32_t)(MEM16(0xDA3D86)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA3D86), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BDA; /* je: equal / zero */

loc_00180BC7: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(6) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 6 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180BD4; /* jne: not equal / not zero */

loc_00180BCB: ;
    _fa = (uint32_t)(MEM16(0xDA2B02)) & 0xFFFFu; _fb = (uint32_t)(LO16(ebx)) & 0xFFFFu;
    _fas = (int32_t)(int16_t)(_fa); _fbs = (int32_t)(int16_t)(_fb); /* cmp MEM16(0xDA2B02), LO16(ebx) (16-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BDA; /* je: equal / zero */

loc_00180BD4: ;
    _fa = (uint32_t)(MEM32(esp + 0x10)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esp + 0x10), ebx (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180BFB; /* je: equal / zero */

loc_00180BDA: ;
    MEM32(0xDA41C0) = MEM32(0xDA41C0) - 1;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    MEM8(esi) = LO8(ebx);
    MEM8(esi + 3) = LO8(ebx);
    MEM8(esi + 4) = LO8(ebx);
    MEM16(esi + 6) = LO16(ebx);
    MEM16(esi + 8) = LO16(ebx);
    MEM8(esi + 0x14) = LO8(ebx);
    MEM8(esi + 0x11) = LO8(ebx);
    MEM32(esi + 0x18) = ebx;
    goto loc_00180C0C;

loc_00180BFB: ;
    _fa = (uint32_t)(MEM8(0xDA4200)) & 0xFFu; _fb = (uint32_t)(LO8(eax)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(0xDA4200), LO8(eax) (8-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180903; /* je: equal / zero */

loc_00180C07: ;
    MEM8(0xDA4200) = LO8(eax);

loc_00180C0C: ;
    xmm0 = XMM_ZERO(); /* xorps self = zero */
    MEM8(0xDA4201) = LO8(ebx);
    MEM8(0xDA4202) = LO8(ebx);
    MEM8(0xDA4203) = LO8(ebx);
    MEM8(0xDA4204) = LO8(ebx);
    MEM16(0xDA4206) = LO16(ebx);
    MEM16(0xDA4208) = LO16(ebx);
    MEM8(0xDA4214) = LO8(ebx);
    MEM8(0xDA4211) = 1;
    MEM32(0xDA4218) = 2;
    MEM8(0xDA4213) = 1;
    MEM8(0xDA420D) = LO8(ebx);
    MEM8(0xDA420A) = LO8(ebx);
    MEM8(0xDA420B) = LO8(ebx);
    MEMF(0xDA4220) = xmm0.f[0]; /* movss */
    MEMF(0xDA4224) = xmm0.f[0]; /* movss */
    goto loc_00180903;

loc_00180C7A: ;
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(eax), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180CBC; /* jne: not equal / not zero */

loc_00180C7E: ;
    ecx = 0; /* xor self */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(ecx, MEM8(0xDA3E44));
    PUSH32(esp, ecx);
    PUSH32(esp, 0x00180C8Cu); RECOMP_ABI_CALL(0x00184550u, sub_00184550); /* call 0x00184550 */

loc_00180C8C: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180CBC;

loc_00180C91: ;
    MEM32(0xDA41C0) = MEM32(0xDA41C0) - 1;
    _fa = (uint32_t)(MEM32(0xDA41C0)) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    MEM8(esi) = LO8(ebx);
    MEM8(esi + 3) = LO8(ebx);
    MEM8(esi + 4) = LO8(ebx);
    MEM16(esi + 6) = LO16(ebx);
    MEM16(esi + 8) = LO16(ebx);
    MEM8(esi + 0x14) = LO8(ebx);
    MEM8(esi + 0x11) = LO8(ebx);
    MEM32(esi + 0x18) = ebx;
    SET_LO8(edx, MEM8(0xDA4201));
    MEM8(0xDA4202) = LO8(edx);

loc_00180CBC: ;
    edi = MEM32(0xDA41C0);
    edx = esi;
    PUSH32(esp, 0x00180CC9u); RECOMP_ABI_CALL(0x00182240u, sub_00182240); /* call 0x00182240 */

loc_00180CC9: ;
    SET_LO8(eax, MEM8(0xDA41D1));
    MEM8(esp + 0x18) = LO8(eax);
    eax = ZX8(LO8(eax));
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(5) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 5 (32-bit) */
    POP32(esp, edi);
    POP32(esp, ebp);
    if (eax == PT_TAB && pt_tabs() == 7) { pt_draw(); goto loc_00180D2E; } /* Settings: then as Exit */
    if (eax == 6 && pt_tabs() == 7) { pt_exit_draw(); goto loc_00180D2E; } /* Settings: Exit's page, ours */
    if (CMP_A(_fa, _fb)) goto loc_00180D3B; /* ja: above (unsigned >) */

loc_00180CDC: ;
    { uint32_t _jt = MEM32(eax * 4 + 0x180DA8); /* switch: 6 entries, 6 targets */
    if (_jt == 0x00180CE3u) goto loc_00180CE3;
    if (_jt == 0x00180CF2u) goto loc_00180CF2;
    if (_jt == 0x00180D01u) goto loc_00180D01;
    if (_jt == 0x00180D10u) goto loc_00180D10;
    if (_jt == 0x00180D1Fu) goto loc_00180D1F;
    if (_jt == 0x00180D2Eu) goto loc_00180D2E;
    g_seh_ebp = ebp; RECOMP_ITAIL(_jt); return; }

loc_00180CE3: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180CEDu); RECOMP_ABI_CALL(0x00180DC0u, sub_00180DC0); /* call 0x00180DC0 */

loc_00180CED: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180CF2: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180CFCu); RECOMP_ABI_CALL(0x001818E0u, sub_001818E0); /* call 0x001818E0 */

loc_00180CFC: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D01: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180D0Bu); RECOMP_ABI_CALL(0x00181380u, sub_00181380); /* call 0x00181380 */

loc_00180D0B: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D10: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180D1Au); RECOMP_ABI_CALL(0x00181C00u, sub_00181C00); /* call 0x00181C00 */

loc_00180D1A: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D1F: ;
    PUSH32(esp, 0xDA4200);
    PUSH32(esp, 0x00180D29u); RECOMP_ABI_CALL(0x00181F40u, sub_00181F40); /* call 0x00181F40 */

loc_00180D29: ;
    _fb = (uint32_t)(4) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 4;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    goto loc_00180D3B;

loc_00180D2E: ;
    SET_LO8(eax, 0); /* xor self */
    _fa = (uint32_t)(LO8(eax)) & 0xFFu; _fas = (int32_t)(int8_t)(_fa); /* xor result */
    MEM8(0xDA4213) = LO8(ebx);
    PUSH32(esp, 0x00180D3Bu); RECOMP_ABI_CALL(0x001828B0u, sub_001828B0); /* call 0x001828B0 */

loc_00180D3B: ;
    _fa = (uint32_t)(MEM8(esp + 0x10)) & 0xFFu; _fb = (uint32_t)(3) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp MEM8(esp + 0x10), 3 (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D4B; /* jne: not equal / not zero */

loc_00180D42: ;
    _fa = (uint32_t)(MEM32(0xDA41C8)) & 0xFFFFFFFFu; _fb = (uint32_t)(3) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(0xDA41C8), 3 (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D91; /* jne: not equal / not zero */

loc_00180D4B: ;
    ecx = ZX8(MEM8(0x589764));
    SET_LO8(edx, MEM8(0xDB9413));
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0x31) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0x31 (32-bit) */
    if (CMP_G(_fas, _fbs)) ecx = ebx; /* cmovg */
    _fa = (uint32_t)(LO8(edx)) & 0xFFu; _fb = (uint32_t)(LO8(ebx)) & 0xFFu;
    _fas = (int32_t)(int8_t)(_fa); _fbs = (int32_t)(int8_t)(_fb); /* cmp LO8(edx), LO8(ebx) (8-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D69; /* jne: not equal / not zero */

loc_00180D64: ;
    eax = 1;

loc_00180D69: ;
    eax = (uint32_t)((int32_t)eax * (int32_t)0x32);
    _fb = (uint32_t)(ecx) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + ecx;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    eax = MEM32(eax * 4 + 0x428F98);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0x80000000u) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0x80000000u (32-bit) */
    if (CMP_B(_fa, _fb)) goto loc_00180D81; /* jb: below (unsigned <) */

loc_00180D7C: ;
    _fb = (uint32_t)(0x80000000u) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0x80000000u;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */

loc_00180D81: ;
    ecx = eax;
    PUSH32(esp, 0x00180D88u); RECOMP_ABI_CALL(0x0031F6E0u, sub_0031F6E0); /* call 0x0031F6E0 */

loc_00180D88: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00180D91; /* je: equal / zero */

loc_00180D8C: ;
    PUSH32(esp, 0x00180D91u); RECOMP_ABI_CALL(0x00184820u, sub_00184820); /* call 0x00184820 */

loc_00180D91: ;
    _fa = (uint32_t)(MEM32(esi + 0x18)) & 0xFFFFFFFFu; _fb = (uint32_t)(ebx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp MEM32(esi + 0x18), ebx (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180D9E; /* jne: not equal / not zero */

loc_00180D96: ;
    eax = MEM32(esi + 0x1C);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00180DA1; /* jne: not equal / not zero */

loc_00180D9E: ;
    eax = eax | 0xFFFFFFFFu;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */

loc_00180DA1: ;
    POP32(esp, esi);
    POP32(esp, ebx);
    POP32(esp, ecx);
    esp += 4; return; /* ret */

}

/**
 * sub_002216B0
 * Original: 0x002216B0 - 0x00221C6A (1466 bytes, 381 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
static void sprite_submit(void);

static int sprite_log(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("NGB_SPRITE_LOG") != NULL;
    return on;
}

/* Every sprite the game queues passes here: the letters of its menus are
 * noted for the mouse (src/menu_mouse.c), with where they were put. */
void ngb_menu_glyph(float x0, float y0, float x1, float y1, float bright, uint32_t z);
extern uint32_t ngb_font_tex[];
extern int ngb_font_tex_n;

/* The sprite's texture coordinates drawn in from its edges. The game's
 * sprites map texels to the console's pixels one to one, so a pixel never
 * samples past a sprite's edge; drawn larger, the pixels along the edge
 * sample there, and bilinear filtering blends in what lies beyond -- the
 * next picture in the texture, or (wrapping) the far edge: thin lines along
 * the seams of a menu's pieces and around its plates. Taking each edge in
 * by half a texel less half a pixel keeps every sample within the sprite,
 * and leaves the console's 1x as it was. A quad is four vertices of seven
 * dwords: x y z rhw colour u v. NGB_NO_EDGE_INSET=1 leaves them.
 * An axis-aligned quad is left to the renderer's QuadSnap (src/d3d/vk/backend.cpp), which clamps the
 * coordinates to what the console's pixel centres sample without moving them: taken in here as well,
 * the picture was stretched by a texel, its outer pixels cut off -- the left side of round letters
 * flat, the HUD's frames cropped (#312). Only with NGB_D3D_NO_QUADSNAP=1, or a turned quad, are they
 * taken in here. */

static int quad_snapped(uint32_t verts)
{
    static int nosnap = -1;
    if (nosnap < 0)
        nosnap = getenv("NGB_D3D_NO_QUADSNAP") != NULL;
    if (nosnap)
        return 0;
    float x0 = MEMF(verts), x1 = x0, y0 = MEMF(verts + 4), y1 = y0;
    for (int v = 1; v < 4; v++) {
        float x = MEMF(verts + v * 28), y = MEMF(verts + v * 28 + 4);
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    if (x1 - x0 < 1.0f || y1 - y0 < 1.0f)
        return 0;
    for (int v = 0; v < 4; v++) {   /* every corner on the box, within a hundredth of a pixel, as QuadSnap */
        float x = MEMF(verts + v * 28), y = MEMF(verts + v * 28 + 4);
        if (!((fabsf(x - x0) <= 0.01f || fabsf(x - x1) <= 0.01f) && (fabsf(y - y0) <= 0.01f || fabsf(y - y1) <= 0.01f)))
            return 0;
    }
    return 1;
}

static void edge_inset(uint32_t p, uint32_t verts)
{
    static int off = -1;
    if (off < 0)
        off = getenv("NGB_NO_EDGE_INSET") != NULL;
    int scale = ngb_pc_setting(0);
    if (scale <= 1 || off || quad_snapped(verts))
        return;
    uint32_t def = sprite_def(MEM32(p) & 0xFFFF);
    if (!def)
        return;
    uint32_t hdr = MEM32(0x8DBB28 + MEM32(def + 0x10) * 8);
    if (!hdr)
        return;
    uint32_t fmt = MEM32(hdr + 0xC);
    float tw = (float)(1 << (fmt >> 20 & 0xF)), th = (float)(1 << (fmt >> 24 & 0xF));
    for (int axis = 0; axis < 2; axis++) {
        uint32_t off = 20 + 4 * axis;
        float lo = MEMF(verts + off), hi = lo;
        for (int v = 1; v < 4; v++) {
            float t = MEMF(verts + v * 28 + off);
            if (t < lo) lo = t;
            if (t > hi) hi = t;
        }
        float size = axis ? th : tw, d = 0.5f / size * (1.0f - 1.0f / scale);
        if (hi - lo < 4 * d || hi > 4.0f || lo < -4.0f)  /* tiny, or not 0-1 coordinates */
            continue;
        for (int v = 0; v < 4; v++) {
            float t = MEMF(verts + v * 28 + off);
            MEMF(verts + v * 28 + off) = t == lo ? t + d : t == hi ? t - d : t;
        }
    }
}

void ngb_aspect_tick(void);   /* src/pc_menu.c */

void sub_002216B0(void)
{
    ngb_aspect_tick();
    uint32_t p = eax, verts = esi, def = 0;
    if (ngb_font_tex_n && (MEM32(p) & 0xFFFF) < 0x200) {
        def = sprite_def(MEM32(p) & 0xFFFF);
        int glyph = 0;
        for (int i = 0; def && i < ngb_font_tex_n; i++)
            glyph |= ngb_font_tex[i] == MEM32(def + 0x10);
        if (!glyph)
            def = 0;
    }
    if (!def && (MEM32(p) & 0xFFFF) == 0xC5) {        /* the title's PRESS START BUTTON */
        extern void ngb_responsive_title(void);
        ngb_title_seen();                              /* (src/ingame_menu.c: Return to Main Menu) */
        ngb_responsive_title();                        /* (src/responsive.c: Start taken at once) */
    }
    if (!def && (MEM32(p) & 0xFFFF) == 0x146) {       /* GAME OVER's words: Menus and Screens boxes the screen from its */
        ngb_gameover_seen();                           /* first frame, over the dying game (src/ingame_menu.c) */
    }
    ngb_gp_poll();                                     /* the game's art for the prompts, once loaded */
    ps_check(MEM32(p) & 0xFFFF);                       /* a PlayStation pad's buttons (#113) */
    hold_check(MEM32(p) & 0xFFFF);                     /* the techniques' "hold" icons too (#125) */
    kc_check(MEM32(p) & 0xFFFF);                       /* keys for the button icons (font glyphs too) */
    {   /* Our pages (Settings, Exit): the Weapon page's category strip (sprites 0x186-0x187, a dark band
         * with a light underline) is still drawn under them; above 1x its underline showed as a line
         * across the blade and through our page. Not drawn there. */
        uint32_t id = MEM32(p) & 0xFFFF;
        if ((id == 0x186 || id == 0x187) && pt_tabs() == 7 && (MEM8(0xDA41D1) == PT_TAB || MEM8(0xDA41D1) == 6) &&
            ngb_menu_up()) {
            eax = 0;
            esp += 4;
            return;
        }
    }
    if ((MEM32(p) & 0xFFFF) == 0x16F) {               /* the L plate: how bright, for the keys over it (#215) */
        s_tab_bright = MEMF(p + 0x1C);
        s_tab_alpha = MEMF(p + 0x20);
    }
    if ((MEM32(p) & 0xFFFF) == 0x17B || (MEM32(p) & 0xFFFF) == 0x177)   /* Weapon's and Exit's plates: where */
        kc_tab_seen(MEM32(p) & 0xFFFF, MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4), MEMF(verts + 15 * 4),
                    MEMF(p + 0x1C), MEMF(p + 0x20));
    if (!def && ngb_recomp_menu_active()) {
        rp_check(MEM32(p) & 0xFFFF);                   /* RECOMP SETTINGS' header and words */
        if (rp_skip(MEM32(p) & 0xFFFF)) {              /* and four categories, not six */
            eax = 0;
            esp += 4;
            return;
        }
#ifdef __ANDROID__
        if (!s_rp_emitting) {
            uint32_t rpid = MEM32(p) & 0xFFFF;
            rp_saves_capture(p);
            if (ngb_recomp_saves_state() == 2 && rpid >= 0x242 && rpid <= 0x248 + 5)
                MEMF(p + 0x1C) = 0.5f;                 /* dim rows 0..5 while inside Saves */
        }
#endif
    }
    sprite_submit();
#ifdef __ANDROID__
    if (!def && !s_rp_emitting && ngb_recomp_menu_active() && (MEM32(p) & 0xFFFF) == 0x248 + 5)
        s_rp_pending = 1;
#endif
    if (eax && (MEM32(p) & 0xFFFF) >= SL_SPRITE && (MEM32(p) & 0xFFFF) < SL_SPRITE + SL_N)
        sl_verts((MEM32(p) & 0xFFFF) - SL_SPRITE, verts);   /* (the page's slices: their places to the fraction) */
    if (eax && s_ov_open > 0 && (MEM32(p) & 0xFFFF) != OV_SPRITE) {   /* the Controls panel: what is under it */
        float cx = (MEMF(verts) + MEMF(verts + 7 * 4)) / 2, cy = (MEMF(verts + 4) + MEMF(verts + 15 * 4)) / 2;
        if (cx >= 42 && cx < 690 && cy >= OV_Y - 8 && cy < OV_Y + OV_H * OV_S + 4)
            for (int v = 0; v < 4; v++) {              /* (the page's frame too) not drawn: off the screen */
                MEMF(verts + v * 28) = -4096.0f;
                MEMF(verts + v * 28 + 4) = -4096.0f;
            }
    }
    if (eax && !def && (s_tab_first[2] > 0 || ENV_ONCE("NGB_SPRITE_AT_ANY")) && ENV_ONCE("NGB_SPRITE_AT")) {   /* debugging: sprites at console row y (pause menu) */
        static int n;
        float y = (float)atof(ENV_ONCE("NGB_SPRITE_AT")), y0 = MEMF(verts + 4), y1 = MEMF(verts + 15 * 4);
        uint32_t d = sprite_def(MEM32(p) & 0xFFFF);
        static uint32_t seen[256];
        static int ns;
        uint32_t key = (MEM32(p) & 0xFFFF) << 16 ^ (uint32_t)lroundf(y0 * 7 + y1 * 13);
        int k = 0;
        while (k < ns && seen[k] != key) k++;
        if (k == ns && ns < 256 && n < 200 && ((fabsf(y0 - y) < 1.5f || fabsf(y1 - y) < 1.5f) ||
                       (y0 < y && y1 > y && MEMF(verts + 7 * 4) - MEMF(verts) > 150))) {
            seen[ns++] = key;
            n++;
            fprintf(stderr, "[AT] %04X tex %X x %.1f..%.1f y %.2f..%.2f v %.4f..%.4f def v %.4f..%.4f size %u\n",
                    MEM32(p) & 0xFFFF, d ? MEM32(d + 0x10) : 0, MEMF(verts), MEMF(verts + 7 * 4), y0, y1,
                    MEMF(verts + 24), MEMF(verts + 15 * 4 + 20), d ? MEMF(d + 4) : 0, d ? MEMF(d + 12) : 0,
                    d ? MEM16(d + 0x16) : 0);
        }
    }
    if (eax)
        edge_inset(p, verts);
    if (!def && eax && ENV_ONCE("NGB_SPRITE_DUMP")) {    /* debugging: a sprite's texture as PPM, once */
        static char done[0x800];
        uint32_t id = MEM32(p) & 0xFFFF, d = id < 0x800 && !done[id] ? sprite_def(id) : 0;
        char want[16];
        snprintf(want, sizeof want, ",%X,", id);
        char list[256];
        snprintf(list, sizeof list, ",%s,", ENV_ONCE("NGB_SPRITE_DUMP"));
        if (d && strstr(list, want)) {
            done[id] = 1;
            uint32_t ti = MEM32(d + 0x10);
            int w, h;
            uint32_t *px = read_texture(MEM32(0x8DBB28 + ti * 8), MEM32(0x8DBB2C + ti * 8), &w, &h);
            char path[96];
            snprintf(path, sizeof path, "sprite_%04X.ppm", id);   /* in the working directory */
            FILE *f = px ? fopen(path, "wb") : NULL;
            if (f) {
                fprintf(f, "P6\n%d %d\n255\n", w, h * 2);
                for (int i = 0; i < w * h; i++) {          /* colour over grey, then the alpha */
                    float a = (px[i] >> 24) / 255.0f;
                    for (int c = 2; c >= 0; c--)
                        fputc((int)lroundf((px[i] >> (8 * c) & 255) * a + 96 * (1 - a)), f);
                }
                for (int i = 0; i < w * h; i++)
                    for (int c = 0; c < 3; c++)
                        fputc(px[i] >> 24, f);
                fclose(f);
                fprintf(stderr, "[SPRITE] %04X texture %X %dx%d dumped; def uv %.3f %.3f %.3f %.3f size %u %u\n", id, ti, w, h,
                        MEMF(d), MEMF(d + 4), MEMF(d + 8), MEMF(d + 12), MEM16(d + 0x14), MEM16(d + 0x16));
            }
            free(px);
        }
    }
    if (!def && eax && sprite_log()) {
        static uint32_t seen[2048];
        static int ns;
        uint32_t id = MEM32(p) & 0xFFFF, d = sprite_def(id);
        int k = 0;
        while (k < ns && seen[k] != id) k++;
        if (k == ns && ns < 2048 && d) {
            seen[ns++] = id;
            uint32_t ti = MEM32(d + 0x10), hdr = MEM32(0x8DBB28 + ti * 8);
            fprintf(stderr, "[SPRITE] %04X tex %X data %08X fmt %08X uv %.3f %.3f %.3f %.3f at %.0f,%.0f-%.0f,%.0f\n",
                    id, ti, hdr ? MEM32(hdr + 4) : 0, hdr ? MEM32(hdr + 0xC) : 0,
                    MEMF(d), MEMF(d + 4), MEMF(d + 8), MEMF(d + 12),
                    MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4), MEMF(verts + 15 * 4));
        }
    }
    if (!def && eax && ngb_menu_up()) {                /* a button prompt's icon */
        uint32_t id = MEM32(p) & 0xFFFF;
        static const uint8_t button[6] = { 0x04, 0x08, 0x02, 0x01, 0x40, 0x80 };  /* X Y B A LT RT */
        uint32_t d = id >= 5 && id <= 10 ? sprite_def(id) : 0;
        if (d && MEM32(d + 0x10) == 0)
            ngb_menu_add_item(MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4),
                              MEMF(verts + 15 * 4), 1.0f, 0x8B000000u, button[id - 5], 3);
    }
    if (!def && eax && ngb_menu_up()) {                /* a pause menu tab: where it is */
        static const uint16_t tab_id[7] = { 0x17B, 0x17A, 0x178, 0x17C, 0x179, PT_SPRITE, 0x177 };
        uint32_t id = MEM32(p) & 0xFFFF;
        if (id == PT_EXIT)
            id = tab_id[6];
        for (int t = 0; t < 7; t++)
            if (id == tab_id[t]) {
                ngb_menu_add_item(MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4),
                                  MEMF(verts + 15 * 4), t == MEM8(0xDA41D1) ? 1.0f : 0.4f,
                                  0x7AB00000u, (uint32_t)t, 1);
                break;
            }
    }
    const uint32_t sid = MEM32(p) & 0xFFFF;
    if (!def && eax && ngb_menu_up() && ngb_engine_row() >= 0 &&
        !(sid >= SL_SPRITE && sid < SL_SPRITE + SL_N)) {   /* plates and the like */
        float x0 = MEMF(verts), y0 = MEMF(verts + 4), x1 = MEMF(verts + 7 * 4), y1 = MEMF(verts + 15 * 4);
        float w = x1 - x0, h = y1 - y0;
        if (w > 8 && h > 8 && w < 600 && h < 200) {
            uint32_t g = 0x5B000000u | (MEM16(p + 8) & 0xFFF) << 12 |
                         ((uint32_t)lroundf(w / 4) & 0x3F) << 6 | ((uint32_t)lroundf(h / 4) & 0x3F);
            ngb_menu_add_item(x0, y0, x1, y1, MEMF(p + 0x1C) * MEMF(p + 0x20), g,
                              (uint32_t)lroundf(y0) << 16 | ((uint32_t)lroundf(x0) & 0xFFFF), 2);
        }
    }
    if (def && eax) {
        uint32_t tex = MEM32(def + 0x10);
        for (int i = 0; i < ngb_font_tex_n; i++)
            if (ngb_font_tex[i] == tex) {
                ngb_menu_glyph(MEMF(verts), MEMF(verts + 4), MEMF(verts + 7 * 4),
                               MEMF(verts + 15 * 4), MEMF(p + 0x1C) * MEMF(p + 0x20),
                               MEM16(p + 8));
                break;
            }
    }
}

static void sprite_submit(void)
{
    RECOMP_ENTRY(0x002216B0u);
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

loc_002216B0: ;
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    esp = esp - 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    PUSH32(esp, ebx);
    PUSH32(esp, ebp);
    ebp = MEM32(esp + 0x18);
    PUSH32(esp, edi);
    edi = eax;
    eax = MEM32(edi);
    ebx = ecx;
    PUSH32(esp, 0x002216C5u); RECOMP_ABI_CALL(0x0021A960u, sub_0021A960); /* call 0x0021A960 */

loc_002216C5: ;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00221C61; /* je: equal / zero */

loc_002216CD: ;
    ecx = MEM32(eax + 0x10);
    if (ecx >= PT_TEX && ecx < PT_TEX + PT_N && s_ready == 1) { /* Settings: ours */
        ecx = s_entries + (ecx - PT_TEX) * 8;
        goto pt_entry;
    }
    if (ecx == TL_TEX && s_tl_entry) {                 /* the item page's talisman word */
        ecx = s_tl_entry;
        goto pt_entry;
    }
    if (ecx == DLG_TEX && s_dlg_entry) {               /* Settings: the box's */
        ecx = s_dlg_entry;
        goto pt_entry;
    }
    if (ecx == OV_TEX && s_ov_entry) {                 /* Settings: the Controls panel's */
        ecx = s_ov_entry;
        goto pt_entry;
    }
#ifdef __ANDROID__
    if (ecx == SAVES_TEX && s_saves_entry) {           /* RECOMP SETTINGS: Saves category word */
        ecx = s_saves_entry;
        goto pt_entry;
    }
#endif
    if (ecx == GL_TEX && s_gl_entry) {                 /* the chosen row's blue */
        ecx = s_gl_entry;
        goto pt_entry;
    }
    if (ecx >= PGT_TEX && ecx < PGT_TEX + PGT_N && s_pgt_entry[ecx - PGT_TEX]) {   /* the page's tiles */
        ecx = s_pgt_entry[ecx - PGT_TEX];
        goto pt_entry;
    }
    if (ecx == SB_TEX && s_sb_entry) {                 /* the bare strip, for the slide */
        ecx = s_sb_entry;
        goto pt_entry;
    }
    if (ecx == GH_TEX && s_gh_entry) {                 /* the chosen category's */
        ecx = s_gh_entry;
        goto pt_entry;
    }
    if ((ecx == SM_TEX || ecx == SM_TEX2) && s_sm_entry[1]) {   /* RECOMP SETTINGS' scroll marks */
        ecx = s_sm_entry[ecx == SM_TEX2];
        goto pt_entry;
    }
    if (ecx >= CP_TEX && ecx < CP_TEX + 2 && s_cp_entry[ecx - CP_TEX]) {   /* Settings: an extra costume's */
        ecx = s_cp_entry[ecx - CP_TEX];
        goto pt_entry;
    }
    if (ecx == TK_TEX && s_tk_entry) {                 /* Settings: the Q and E keys' */
        ecx = s_tk_entry;
        goto pt_entry;
    }
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0x516) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0x516 (32-bit) */
    if (CMP_AE(_fa, _fb)) goto loc_00221C61; /* jae: above or equal (unsigned >=) */

loc_002216DC: ;
    ecx = ecx * 8 + 0x8DBB28;
pt_entry: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_EQ(_fa, _fb)) goto loc_00221C61; /* je: equal / zero */

loc_002216EB: ;
    edx = MEM32(ecx);
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0 (32-bit) */
    MEM32(ebx) = edx;
    if (CMP_EQ(_fa, _fb)) goto loc_00221C61; /* je: equal / zero */

loc_002216F7: ;
    _fa = (uint32_t)(ebp) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ebp, 0 (32-bit) */
    ecx = MEM32(ecx + 4);
    MEM32(ebx + 4) = ecx;
    edx = MEM32(edi + 0x10);
    MEM32(ebx + 8) = edx;
    ecx = (uint32_t)(int32_t)SMEM16(edi + 4);
    edx = (uint32_t)(int32_t)SMEM16(edi + 6);
    SET_LO16(ebx, MEM16(eax + 0x14));
    xmm4.f[0] = (float)(int32_t)ecx; /* cvtsi2ss */
    SET_LO16(ecx, MEM16(eax + 0x16));
    xmm5.f[0] = (float)(int32_t)edx; /* cvtsi2ss */
    edx = (uint32_t)(int32_t)SMEM8(edi + 0xB);
    MEM16(esp + 0xC) = LO16(ecx);
    ecx = (uint32_t)(int32_t)SMEM8(edi + 0xC);
    if (CMP_NE(_fa, _fb)) goto loc_002217BD; /* jne: not equal / not zero */

loc_00221730: ;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_00221740; /* jne: not equal / not zero */

loc_00221735: ;
    xmm3 = XMM_SCALAR(MEMF(eax + 8)); /* movss */
    xmm1 = XMM_SCALAR(MEMF(eax)); /* movss */
    goto loc_00221749;

loc_00221740: ;
    xmm3 = XMM_SCALAR(MEMF(eax)); /* movss */
    xmm1 = XMM_SCALAR(MEMF(eax + 8)); /* movss */

loc_00221749: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0022175A; /* jne: not equal / not zero */

loc_0022174E: ;
    xmm0 = XMM_SCALAR(MEMF(eax + 4)); /* movss */
    xmm2 = XMM_SCALAR(MEMF(eax + 0xC)); /* movss */
    goto loc_00221764;

loc_0022175A: ;
    xmm0 = XMM_SCALAR(MEMF(eax + 0xC)); /* movss */
    xmm2 = XMM_SCALAR(MEMF(eax + 4)); /* movss */

loc_00221764: ;
    MEMF(esi + 0x18) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x30) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x34) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x50) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x68) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x6C) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x14) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x4C) = xmm3.f[0]; /* movss */
    xmm0 = XMM_SCALAR(MEMF(eax + 8)); /* movss */
    xmm0.f[0] = xmm0.f[0] - MEMF(eax); /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(edi + 0x14); /* mulss */
    edx = ZX16(LO16(ebx));
    xmm1.f[0] = (float)(int32_t)edx; /* cvtsi2ss */
    xmm0.f[0] = xmm0.f[0] * xmm1.f[0]; /* mulss */
    xmm1 = XMM_SCALAR(MEMF(eax + 0xC)); /* movss */
    xmm1.f[0] = xmm1.f[0] - MEMF(eax + 4); /* subss */
    eax = ZX16(MEM16(esp + 0xC));
    xmm2.f[0] = (float)(int32_t)eax; /* cvtsi2ss */
    goto loc_00221850;

loc_002217BD: ;
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0xFFFFFFFFu (32-bit) */
    xmm2 = XMM_SCALAR(MEMF(ebp)); /* movss */
    xmm3 = XMM_SCALAR(MEMF(ebp + 4)); /* movss */
    xmm0 = XMM_SCALAR(MEMF(ebp + 8)); /* movss */
    xmm1 = XMM_SCALAR(MEMF(ebp + 0xC)); /* movss */
    if (CMP_NE(_fa, _fb)) goto loc_00221805; /* jne: not equal / not zero */

loc_002217D6: ;
    MEMF(esi + 0x68) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x4C) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x30) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x14) = xmm0.f[0]; /* movss */

loc_002217EA: ;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0xFFFFFFFFu) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0xFFFFFFFFu (32-bit) */
    if (CMP_NE(_fa, _fb)) goto loc_0022181B; /* jne: not equal / not zero */

loc_002217EF: ;
    MEMF(esi + 0x18) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x34) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x50) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x6C) = xmm3.f[0]; /* movss */
    goto loc_0022182F;

loc_00221805: ;
    MEMF(esi + 0x68) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x4C) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x30) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x14) = xmm2.f[0]; /* movss */
    goto loc_002217EA;

loc_0022181B: ;
    MEMF(esi + 0x18) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x34) = xmm3.f[0]; /* movss */
    MEMF(esi + 0x50) = xmm1.f[0]; /* movss */
    MEMF(esi + 0x6C) = xmm1.f[0]; /* movss */

loc_0022182F: ;
    edx = ZX16(MEM16(esp + 0xC));
    xmm0.f[0] = xmm0.f[0] - xmm2.f[0]; /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(edi + 0x14); /* mulss */
    ecx = ZX16(LO16(ebx));
    xmm2.f[0] = (float)(int32_t)ecx; /* cvtsi2ss */
    xmm0.f[0] = xmm0.f[0] * xmm2.f[0]; /* mulss */
    xmm1.f[0] = xmm1.f[0] - xmm3.f[0]; /* subss */
    xmm2.f[0] = (float)(int32_t)edx; /* cvtsi2ss */

loc_00221850: ;
    eax = MEM32(esp + 0x18);
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    xmm1.f[0] = xmm1.f[0] * MEMF(edi + 0x18); /* mulss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x43B494); /* mulss */
    xmm1.f[0] = xmm1.f[0] * xmm2.f[0]; /* mulss */
    if (CMP_EQ(_fa, _fb)) goto loc_0022189B; /* je: equal / zero */

loc_00221869: ;
    ecx = MEM32(eax);
    fp_push((double)SMEM32(eax)); /* fild */
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp ecx, 0 (32-bit) */
    if (CMP_GE(_fas, _fbs)) goto loc_00221877; /* jge: greater or equal (signed >=) */

loc_00221871: ;
    fp_top() = RECOMP_FP_PC(fp_top() + MEMF(0x4148E4)); /* fadd dword ptr [0x4148e4] */

loc_00221877: ;
    edx = MEM32(eax + 4);
    MEMF(esp + 0xC) = (float)fp_top(); fp_pop(); /* fstp */
    _fa = (uint32_t)(edx) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp edx, 0 (32-bit) */
    fp_push((double)SMEM32(eax + 4)); /* fild */
    if (CMP_GE(_fas, _fbs)) goto loc_0022188B; /* jge: greater or equal (signed >=) */

loc_00221885: ;
    fp_top() = RECOMP_FP_PC(fp_top() + MEMF(0x4148E4)); /* fadd dword ptr [0x4148e4] */

loc_0022188B: ;
    xmm0 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    MEMF(esp + 0x10) = (float)fp_top(); fp_pop(); /* fstp */
    xmm1 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */

loc_0022189B: ;
    xmm6 = XMM_ZERO(); /* xorps self = zero */
    _fca = xmm6.f[0]; _fcb = xmm0.f[0]; /* comiss */
    if ((_fca >= _fcb)) goto loc_00221C61; /* jae: above or equal (unsigned >=) (xmm6.f[0] vs xmm0.f[0]) */

loc_002218A7: ;
    _fca = xmm6.f[0]; _fcb = xmm1.f[0]; /* comiss */
    if ((_fca >= _fcb)) goto loc_00221C61; /* jae: above or equal (unsigned >=) (xmm6.f[0] vs xmm1.f[0]) */

loc_002218B0: ;
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    SET_LO8(eax, MEM8(edi + 0xA));
    eax = eax & 0xF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    if ((_fa == 0)) goto loc_002218EE; /* je: equal / zero */

loc_002218BD: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_002218D5; /* je: equal / zero */

loc_002218C0: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    xmm3 = XMM_SCALAR(MEMF(0x4148C0)); /* movss */
    if ((_fa != 0)) goto loc_00221918; /* jne: not equal / not zero */

loc_002218CB: ;
    xmm4.f[0] = xmm4.f[0] - xmm0.f[0]; /* subss */
    xmm4.f[0] = xmm4.f[0] - xmm3.f[0]; /* subss */
    goto loc_002218FE;

loc_002218D5: ;
    xmm2 = XMM_SCALAR(MEMF(0x4148C0)); /* movss */
    xmm3 = xmm0; /* movaps */
    xmm3.f[0] = xmm3.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] - xmm3.f[0]; /* subss */
    xmm4.f[0] = xmm4.f[0] - xmm2.f[0]; /* subss */
    goto loc_002218F6;

loc_002218EE: ;
    xmm4.f[0] = xmm4.f[0] - MEMF(0x4148C0); /* subss */

loc_002218F6: ;
    xmm3 = XMM_SCALAR(MEMF(0x4148C0)); /* movss */

loc_002218FE: ;
    xmm2 = xmm4; /* movaps */
    xmm2.f[0] = xmm2.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi) = xmm4.f[0]; /* movss */
    MEMF(esi + 0x1C) = xmm2.f[0]; /* movss */
    MEMF(esi + 0x38) = xmm4.f[0]; /* movss */
    MEMF(esi + 0x54) = xmm2.f[0]; /* movss */

loc_00221918: ;
    eax = ZX8(MEM8(edi + 0xA));
    eax = eax >> 4;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    if ((_fa == 0)) goto loc_0022193B; /* je: equal / zero */

loc_00221924: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_00221930; /* je: equal / zero */

loc_00221927: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_0022195A; /* jne: not equal / not zero */

loc_0022192A: ;
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    goto loc_0022193B;

loc_00221930: ;
    xmm0 = xmm1; /* movaps */
    xmm0.f[0] = xmm0.f[0] * xmm3.f[0]; /* mulss */
    xmm5.f[0] = xmm5.f[0] - xmm0.f[0]; /* subss */

loc_0022193B: ;
    xmm5.f[0] = xmm5.f[0] - xmm3.f[0]; /* subss */
    xmm0 = xmm5; /* movaps */
    MEMF(esi + 4) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x20) = xmm0.f[0]; /* movss */
    xmm0.f[0] = xmm0.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi + 0x3C) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x58) = xmm0.f[0]; /* movss */

loc_0022195A: ;
    xmm0 = XMM_SCALAR(MEMF(0x4148C8)); /* movss */
    MEMF(esi + 8) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x24) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x40) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x5C) = xmm6.f[0]; /* movss */
    MEMF(esi + 0xC) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x28) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x44) = xmm0.f[0]; /* movss */
    MEMF(esi + 0x60) = xmm0.f[0]; /* movss */
    eax = ZX8(MEM8(edi + 0x2B));
    MEM32(esp + 0x10) = eax;
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x20)); /* fmul dword ptr [edi + 0x20] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B498)); /* fmul dword ptr [0x43b498] */
    PUSH32(esp, 0x002219A4u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_002219A4: ;
    ecx = ZX8(MEM8(edi + 0x2A));
    MEM32(esp + 0x10) = ecx;
    ebx = eax;
    ebx = ebx << 8;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x1C)); /* fmul dword ptr [edi + 0x1c] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B49C)); /* fmul dword ptr [0x43b49c] */
    PUSH32(esp, 0x002219C3u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_002219C3: ;
    edx = ZX8(MEM8(edi + 0x29));
    MEM32(esp + 0x10) = edx;
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx | eax;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    ebx = ebx << 8;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x1C)); /* fmul dword ptr [edi + 0x1c] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B49C)); /* fmul dword ptr [0x43b49c] */
    PUSH32(esp, 0x002219E7u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_002219E7: ;
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx | eax;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    eax = MEM32(edi + 0x28);
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx << 8;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0 (32-bit) */
    MEM32(esp + 0x10) = eax;
    fp_push((double)SMEM32(esp + 0x10)); /* fild */
    if (CMP_GE(_fas, _fbs)) goto loc_00221A0B; /* jge: greater or equal (signed >=) */

loc_00221A05: ;
    fp_top() = RECOMP_FP_PC(fp_top() + MEMF(0x4148E4)); /* fadd dword ptr [0x4148e4] */

loc_00221A0B: ;
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(edi + 0x1C)); /* fmul dword ptr [edi + 0x1c] */
    fp_top() = RECOMP_FP_PC(fp_top() * MEMF(0x43B49C)); /* fmul dword ptr [0x43b49c] */
    PUSH32(esp, 0x00221A19u); RECOMP_ABI_CALL(0x0036FDB8u, sub_0036FDB8); /* call 0x0036FDB8 */

loc_00221A19: ;
    eax = eax & 0xFF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    ebx = ebx | eax;
    _fa = (uint32_t)(ebx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* or result */
    ecx = ebx;
    edx = ebx;
    MEM32(esi + 0x10) = ebx;
    MEM32(esi + 0x2C) = ebx;
    MEM32(esi + 0x48) = ecx;
    MEM32(esi + 0x64) = edx;
    xmm0 = XMM_SCALAR(MEMF(edi + 0x24)); /* movss */
    _fca = xmm0.f[0]; _fcb = MEMF(0x414904); /* comiss */
    if ((_fca > _fcb)) goto loc_00221A50; /* ja: above (unsigned >) (xmm0.f[0] vs MEMF(0x414904)) */

loc_00221A3E: ;
    xmm0 = XMM_SCALAR(MEMF(0x414980)); /* movss */
    _fca = xmm0.f[0]; _fcb = MEMF(edi + 0x24); /* comiss */
    if ((_fca <= _fcb || (_fca != _fca || _fcb != _fcb))) goto loc_00221C23; /* jbe: below or equal (unsigned <=) (xmm0.f[0] vs MEMF(edi + 0x24)) */

loc_00221A50: ;
    fp_push(MEMF(edi + 0x24)); /* fld float */
    ecx = ZX8(MEM8(edi + 0xA));
    { double _t = fp_top(); fp_push(_t); } /* fld st(0) */
    eax = ecx;
    fp_top() = sin(fp_top()); /* fsin */
    eax = eax & 0xF;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    MEMF(esp + 0x10) = (float)fp_top(); fp_pop(); /* fstp */
    fp_top() = cos(fp_top()); /* fcos */
    MEMF(esp + 0xC) = (float)fp_top(); fp_pop(); /* fstp */
    if ((_fa == 0)) goto loc_00221A93; /* je: equal / zero */

loc_00221A6F: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_00221A7C; /* je: equal / zero */

loc_00221A72: ;
    eax--;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_00221A99; /* jne: not equal / not zero */

loc_00221A75: ;
    xmm1 = XMM_SCALAR(MEMF(esi + 0x1C)); /* movss */
    goto loc_00221A9F;

loc_00221A7C: ;
    xmm1 = XMM_SCALAR(MEMF(esi + 0x1C)); /* movss */
    xmm1.f[0] = xmm1.f[0] - MEMF(esi); /* subss */
    xmm1.f[0] = xmm1.f[0] * MEMF(0x4148C0); /* mulss */
    xmm1.f[0] = xmm1.f[0] + MEMF(esi); /* addss */
    goto loc_00221A9F;

loc_00221A93: ;
    xmm1 = XMM_SCALAR(MEMF(esi)); /* movss */
    goto loc_00221A9F;

loc_00221A99: ;
    xmm1 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */

loc_00221A9F: ;
    ecx = ecx >> 4;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    ecx = ecx - 0;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    if ((_fa == 0)) goto loc_00221ACD; /* je: equal / zero */

loc_00221AA7: ;
    ecx--;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa == 0)) goto loc_00221AB4; /* je: equal / zero */

loc_00221AAA: ;
    ecx--;
    _fa = (uint32_t)(ecx) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fb = (_fa == 0x7FFFFFFFu); /* dec result/SF/OF; CF unchanged */
    if ((_fa != 0)) goto loc_00221AD4; /* jne: not equal / not zero */

loc_00221AAD: ;
    xmm0 = XMM_SCALAR(MEMF(esi + 0x3C)); /* movss */
    goto loc_00221ADA;

loc_00221AB4: ;
    xmm0 = XMM_SCALAR(MEMF(esi + 0x3C)); /* movss */
    xmm0.f[0] = xmm0.f[0] - MEMF(esi + 4); /* subss */
    xmm0.f[0] = xmm0.f[0] * MEMF(0x4148C0); /* mulss */
    xmm0.f[0] = xmm0.f[0] + MEMF(esi + 4); /* addss */
    goto loc_00221ADA;

loc_00221ACD: ;
    xmm0 = XMM_SCALAR(MEMF(esi + 4)); /* movss */
    goto loc_00221ADA;

loc_00221AD4: ;
    xmm0 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */

loc_00221ADA: ;
    xmm3 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm2 = XMM_SCALAR(MEMF(esp + 0x10)); /* movss */
    xmm5 = XMM_SCALAR(MEMF(esi)); /* movss */
    xmm6 = XMM_SCALAR(MEMF(esi + 4)); /* movss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    xmm4 = xmm6; /* movaps */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm6.f[0] = xmm6.f[0] * xmm3.f[0]; /* mulss */
    xmm7 = xmm5; /* movaps */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] + xmm7.f[0]; /* addss */
    xmm4.f[0] = xmm4.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi) = xmm4.f[0]; /* movss */
    xmm4 = XMM_ZERO(); /* xorps self = zero */
    xmm7 = xmm4; /* movaps */
    xmm7.f[0] = xmm7.f[0] - xmm5.f[0]; /* subss */
    xmm5 = XMM_SCALAR(MEMF(esi + 0x1C)); /* movss */
    xmm7.f[0] = xmm7.f[0] + xmm6.f[0]; /* addss */
    xmm6 = XMM_SCALAR(MEMF(esi + 0x20)); /* movss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    MEMF(esp + 0xC) = xmm6.f[0]; /* movss */
    xmm6.f[0] = xmm6.f[0] * xmm2.f[0]; /* mulss */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm7.f[0] = xmm7.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 4) = xmm7.f[0]; /* movss */
    xmm7 = xmm5; /* movaps */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm7.f[0]; /* addss */
    xmm6.f[0] = xmm6.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi + 0x1C) = xmm6.f[0]; /* movss */
    xmm6 = xmm4; /* movaps */
    xmm6.f[0] = xmm6.f[0] - xmm5.f[0]; /* subss */
    xmm5 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm5.f[0]; /* addss */
    xmm5 = XMM_SCALAR(MEMF(esi + 0x38)); /* movss */
    xmm6.f[0] = xmm6.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 0x20) = xmm6.f[0]; /* movss */
    xmm6 = XMM_SCALAR(MEMF(esi + 0x3C)); /* movss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    MEMF(esp + 0xC) = xmm6.f[0]; /* movss */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm6.f[0] = xmm6.f[0] * xmm2.f[0]; /* mulss */
    xmm7 = xmm5; /* movaps */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm7.f[0]; /* addss */
    xmm6.f[0] = xmm6.f[0] + xmm1.f[0]; /* addss */
    MEMF(esi + 0x38) = xmm6.f[0]; /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm6 = xmm4; /* movaps */
    xmm6.f[0] = xmm6.f[0] - xmm5.f[0]; /* subss */
    xmm5 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm5.f[0]; /* addss */
    xmm5 = XMM_SCALAR(MEMF(esi + 0x54)); /* movss */
    xmm6.f[0] = xmm6.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 0x3C) = xmm6.f[0]; /* movss */
    xmm6 = XMM_SCALAR(MEMF(esi + 0x58)); /* movss */
    xmm5.f[0] = xmm5.f[0] - xmm1.f[0]; /* subss */
    xmm6.f[0] = xmm6.f[0] - xmm0.f[0]; /* subss */
    MEMF(esp + 0xC) = xmm6.f[0]; /* movss */
    xmm7 = xmm5; /* movaps */
    xmm6.f[0] = xmm6.f[0] * xmm2.f[0]; /* mulss */
    xmm7.f[0] = xmm7.f[0] * xmm3.f[0]; /* mulss */
    xmm6.f[0] = xmm6.f[0] + xmm7.f[0]; /* addss */
    xmm6.f[0] = xmm6.f[0] + xmm1.f[0]; /* addss */
    xmm1 = XMM_SCALAR(MEMF(esp + 0xC)); /* movss */
    xmm5.f[0] = xmm5.f[0] * xmm2.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] - xmm5.f[0]; /* subss */
    xmm1.f[0] = xmm1.f[0] * xmm3.f[0]; /* mulss */
    xmm4.f[0] = xmm4.f[0] + xmm1.f[0]; /* addss */
    xmm4.f[0] = xmm4.f[0] + xmm0.f[0]; /* addss */
    MEMF(esi + 0x54) = xmm6.f[0]; /* movss */
    MEMF(esi + 0x58) = xmm4.f[0]; /* movss */

loc_00221C23: ;
    edi = MEM32(edi);
    eax = edi + -263;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(7) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 7 (32-bit) */
    if (CMP_A(_fa, _fb)) goto loc_00221C55; /* ja: above (unsigned >) */

loc_00221C30: ;
    eax = ZX8(MEM8(eax + 0x221C74));
    { uint32_t _jt = MEM32(eax * 4 + 0x221C6C); /* switch: 2 entries, 2 targets */
    if (_jt == 0x00221C3Eu) goto loc_00221C3E;
    if (_jt == 0x00221C50u) goto loc_00221C50;
    g_seh_ebp = ebp; RECOMP_ITAIL(_jt); return; }

loc_00221C3E: ;
    ecx = MEM32(esi + 0x38);
    POP32(esp, edi);
    POP32(esp, ebp);
    MEM32(esi + 0x54) = ecx;
    eax = 1;
    POP32(esp, ebx);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

loc_00221C50: ;
    edx = MEM32(esi + 0x1C);
    MEM32(esi) = edx;

loc_00221C55: ;
    POP32(esp, edi);
    POP32(esp, ebp);
    eax = 1;
    POP32(esp, ebx);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

loc_00221C61: ;
    POP32(esp, edi);
    POP32(esp, ebp);
    eax = 0; /* xor self */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    POP32(esp, ebx);
    _fb = (uint32_t)(8) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    esp = esp + 8;
    _fa = (uint32_t)(esp) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    esp += 4; return; /* ret */

    #undef fp_push
    #undef fp_pop
    #undef fp_top
    #undef fp_st
    #undef fp_st1
}


/* Text in the game's own menu letters as a premultiplied BGRA picture (src/fps_text.c, the frame counter): white,
 * with the soft dark shadow down and right the game's text has, the capital cap pixels tall. 0 while the font is
 * not loaded. */
int ngb_game_text_picture(const char *s, float cap, uint32_t *out, int maxw, int maxh, int *ow, int *oh)
{
    float cell[4];
    if (!game_font_ready() || glyph('H', cell) < 0 || cap < 4)
        return 0;
    float px = cap / 0.66f, k = cap / s_cap_h;        /* (game_text's scale: the capital px * 0.66 tall) */
    int shadow = cap >= 18 ? 2 : 1, pad = (int)ceilf(cap * 0.2f) + shadow + 2;
    float base = pad + (s_cap_top + s_cap_h) * k;
    int w = (int)ceilf(game_text(NULL, 0, 0, s, px, 1.0f, 0, 0)) + 2 * pad;
    int h = (int)ceilf(base + (cell[3] - cell[1] - s_cap_top - s_cap_h) * k) + pad;
    if (w > maxw) w = maxw;
    if (h > maxh) h = maxh;
    uint8_t *m = calloc((size_t)w * h, 1);
    float *sh = malloc(sizeof *sh * w * h);
    if (!m || !sh) {
        free(m);
        free(sh);
        return 0;
    }
    game_text(m, w, h, s, px, 1.0f, (float)pad, base);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            sh[y * w + x] = x >= shadow && y >= shadow ? m[(y - shadow) * w + x - shadow] / 255.0f : 0;
    box_blur(sh, w, h, shadow);
    for (int i = 0; i < w * h; i++) {
        float a = m[i] / 255.0f, s2 = fminf(sh[i] * 1.6f, 1.0f) * 0.9f, oa = a + s2 * (1 - a);
        uint32_t white = (uint32_t)lroundf(a * 255);       /* premultiplied: the shadow adds no colour */
        out[i] = (uint32_t)lroundf(oa * 255) << 24 | white << 16 | white << 8 | white;
    }
    free(sh);
    free(m);
    *ow = w;
    *oh = h;
    return 1;
}
