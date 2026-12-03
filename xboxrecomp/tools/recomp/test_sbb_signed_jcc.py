"""A signed jcc after sbb/adc reads SF and OF, not the never-taken fallback.

A 64-bit clamp, `sub; sbb; js; jg` (Ninja Gaiden Black's 0x34C3BA), lifted its jg
to `_flags`: sbb's rules answered only jo/je/jne/js/jns. The lift keeps OF in _fb,
so jl/jge/jle/jg follow from it: jl is SF != OF, jle that or ZF.
"""
from tools.recomp.test_flag_join_backedge import _translate


def _jcc_after_sbb(opcode):
    image = (b"\x19\xD0"          # sbb eax, edx
             + bytes([opcode, 0x00])  # jcc +0
             + b"\xC3")           # ret
    return _translate(image)


def test_signed_jcc_after_sbb_reads_sf_and_of():
    want = {0x7C: "((_fas < 0) != (_fb != 0))",                         # jl
            0x7D: "((_fas < 0) == (_fb != 0))",                         # jge
            0x7E: "((_fa == 0) || ((_fas < 0) != (_fb != 0)))",         # jle
            0x7F: "((_fa != 0) && ((_fas < 0) == (_fb != 0)))"}         # jg
    for opcode, cond in want.items():
        code = _jcc_after_sbb(opcode)
        assert "_flags /*" not in code, code
        assert cond in code, (hex(opcode), code)
        # OF computed by the sbb itself, before the branch reads it
        assert code.index("_fb = (uint32_t)((((") < code.index(cond), code


if __name__ == "__main__":
    test_signed_jcc_after_sbb_reads_sf_and_of()
    print("ok")
