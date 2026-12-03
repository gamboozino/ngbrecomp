"""8/16-bit arithmetic: CF from the source at the operand's width, shl defined for any count.

capstone gives `66 83 /x ib` (add/sub/adc/sbb ax, imm8) the immediate sign-extended to 32 bits, 0xFFFFFFFF for -1,
and CF was computed from that: `add ax, -1` with ax 5 gave CF 0 (x86: 1), `sub ax, -1` gave CF 1 for every ax.
An 8/16-bit shl by its width or more shifted by a negative amount for CF, and its write overflowed int.
"""
from tools.recomp.test_flag_join_backedge import _translate


def _code(insn):
    return _translate(insn + b"\x83\xD2\x00" + b"\xC3")   # adc edx, 0 (reads CF), ret


def test_add_sub_imm8_at_16_bits_mask_the_source():
    for op in (b"\x66\x83\xC0\xFF", b"\x66\x83\xE8\xFF"):   # add ax, -1 / sub ax, -1
        code = _code(op)
        assert "& 0xFFFFu)" in code.split("adc")[0] or "0xFFFFu)" in code, code
        assert "(uint64_t)(0xFFFFFFFF" not in code and "< (uint32_t)(0xFFFFFFFF" not in code, code


def test_sbb_adc_imm8_at_16_bits_mask_the_source():
    for op in (b"\x66\x83\xD8\xFF", b"\x66\x83\xD0\xFF"):   # sbb ax, -1 / adc ax, -1
        code = _code(op)
        assert "& 0xFFFFu)" in code, code


def test_narrow_shl_by_register_is_defined():
    code = _code(b"\x66\xD3\xE0")                          # shl ax, cl
    assert "(uint64_t)(LO16(eax)) <<" in code, code          # CF from the 64-bit shift
    assert "(uint32_t)(LO16(eax)) <<" in code, code          # the write in unsigned arithmetic
    assert ">> (16 - (" not in code, code


if __name__ == "__main__":
    test_add_sub_imm8_at_16_bits_mask_the_source()
    test_sbb_adc_imm8_at_16_bits_mask_the_source()
    test_narrow_shl_by_register_is_defined()
    print("ok")
