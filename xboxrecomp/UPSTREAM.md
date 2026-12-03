# Where this copy comes from

This directory is [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) by sp00nznet (MIT, see
`LICENSE`), kept in the Ninja Gaiden Black repository with the changes made for this port. It is
based on upstream commit `1409a7d` (2026-09-30); the changes since were made on a `linux-vulkan`
branch (71 commits, plus the Windows work) and are not in upstream.

What the changes add, in short:

- **Linux / POSIX host**: the 4 GB guest window, vectored exception handling over `sigaction`, real
  thread suspension and a single virtual CPU scheduler for the guest's threads (`src/platform`).
- **Windows host on the same scheduler**: the virtual CPU ported to Windows (suspend and context
  redirect), placeholder-based guest memory reservation, per-thread IRQL with clang-mingw
  (`src/platform/win32_host.c`, `win32_vcpu.h`, `src/kernel/xbox_memory_layout.c`).
- **GPU**: xemu's NV2A model and Vulkan renderer (`src/nv2a_vk`, LGPL-2.1-or-later, imported
  verbatim and then extended): dirty-page tracking, render scale, shadow-map scale, SPIR-V and
  pipeline caches, texture dumping and replacement, frame pacing and presentation (mailbox, FIFO,
  adaptive V-Sync), an FPS overlay hook, and a pusher that takes the graphics lock once per batch of
  methods instead of swapping locks around every one and, while the model's own drawing is off, passes
  over the 3D object's drawing-only state in one step.
- **Audio**: the MCPX APU's voices resampled to 48 kHz, a stereo downmix with reverb, an SDL2 sink
  paced by the output device.
- **Kernel and lifter fixes** found running Ninja Gaiden Black: interrupt lines, thread objects,
  events, file and video calls; lifter flag joins, conversions, switch tables, and the decode of
  code that only a branch reaches past a switch's tables (a shared tail three cases jumped to was
  never lifted, and the cases fell through into one another: the Gobdeck's fire breath, #91);
  differential testing tools (`tools/`).

Its third-party sources are not stored here: `third_party/fetch.sh` fetches them at pinned
revisions.

The Apple Silicon macOS port imports `src/platform/mmio_decode_a64.h` from upstream
commit `eb0aa1d` (v0.14).

Ported from upstream on 2026-12-03 (adapted to this copy's translator): `c9c9701` (an MSVC offset frame,
`push ebp; lea ebp, [esp +/- N]`, owns a frame), `d8e24ad` (`RECOMP_STUB_LOG=1` names each unresolved
stub the first time it runs), the signed conditions after adc/sbb from `00e9518`, and the undefined-behaviour
fixes of `cebfc64` (neg in unsigned arithmetic) and `47ea2b6` (a register shift count masked to five bits).
Upstream's `57f47ff` (per-edge conditions at flag joins) was already here in another form; it never ran
for functions without a back edge, whose join planner read the flag states before they were computed --
fixed here instead.
Also from upstream on 2026-12-03: `7a8e7be` and `9c52620`, the MMX and SSE float helpers as SSE2 intrinsics on
x86-64 (other hosts keep the scalar loops), with their tests in `tests/mmx_helpers` and `tests/xmm_helpers`;
this runtime has no `XMM_CVT_PS2DQ`, so the XMM test compares that one against its own reference.

