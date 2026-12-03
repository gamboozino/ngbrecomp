"""A join that is also a switch arm is not planned per edge.

The switch's jmp lifts to one goto per arm, and a predecessor's per-edge assignment goes before its last statement:
it ran on none of the switch's edges, so the join read a variable that edge never set. Such a join keeps the
fallback (a review of the per-edge planning, 2026-12-03; upstream's 57f47ff excludes the same entries).
"""
from tools.recomp import config
from tools.recomp.translator import FunctionTranslator


def test_switch_arm_join_keeps_the_fallback():
    base = 0x10000
    table = base + 12
    arms = [base + 24, base + 26, base + 28]
    code = b"\x83\xE0\x03" + b"\xFF\x24\x85" + table.to_bytes(4, "little")   # and eax,3; jmp [eax*4+table]
    code += b"\x90" * (12 - len(code))
    code += b"".join(a.to_bytes(4, "little") for a in arms)
    code += b"\x85\xC9" + b"\x74\x01" + b"\xC3" + b"\x42\xC3"                # arm 0: test ecx,ecx; J: je; ret ...
    config._install([config.Section(".text", base, len(code), 0, len(code), True)],
                    entry_point=base, kernel_thunk_addr=base, origin="t")
    db = {base: {"start": f"0x{base:08X}", "end": base + len(code), "_addr": base, "size": len(code)}}
    out = FunctionTranslator(code, db).translate_function(base, db[base])
    assert "_jcv_" not in out, out
