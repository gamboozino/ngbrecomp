/*
 * native_fps.c -- the game's own renderer run more than once a tick: Display > Frame Rate (setting 65, 1 120 FPS,
 * 2 Variable), as the NG2 port's.
 *
 * The game's logic and its drawing are apart: in a tick the tasks (0xD21C00, 18 of them, sub_0030C9D0) move things and
 * put what is seen into render lists (0x954698), each thing with its matrix copied into a table made anew each frame
 * (0x957100, 64 bytes each, the count at 0x977108). Task 14, sub_001CA790, then walks the lists (sub_00308CE0), each
 * node's callback drawing it, and empties them. Walked again before they are emptied, they draw the same tick again.
 *
 * Each picture of a tick but its last is such a walk, with the camera and the things' matrices placed part of the
 * way from the last tick to this one or on past it (the right stick read again for it), and shown when the display
 * is due one (src/d3d/hle.cpp, vfr_pace.h); the last is the game's own walk and its Swap. The renderer draws the extra
 * ones with render targets of their own (an effect building on its last picture steps once a tick in each).
 *
 * Tests: NGB_NATIVE_LOG=1 how it goes, every 300 ticks; NGB_NATIVE_T=<t> the tick's first picture at t (0 the last
 * tick's again: it must match that tick's own picture); NGB_NATIVE_NOLIVE=1 no stick read again; NGB_NATIVE_NOSHADOW=1
 * the shadow's matrices left as the tick made them; NGB_NATIVE_NONORMALS=1 normals by the stretched matrices;
 * NGB_TEST_PICTURE_BURN_US=<us>[:<spike us>:<n>] each picture that much longer to make (one in n by the spike), as on a
 * slower PC.
 */
#define RECOMP_GENERATED_CODE
#include "recomp_funcs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#undef far     /* (windows.h has it a word of its own) */
#undef near

static int s_more;      /* the walk running is not the tick's last */

/* The frame's start, as sub_0030E140 has it: the Clear, the states' copies and their defaults */
static void pass_begin(void)
{
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, 0);              /* stencil */
    PUSH32(esp, 0x3F800000);     /* z */
    PUSH32(esp, MEM32(0x977158));
    PUSH32(esp, 0xF3);
    PUSH32(esp, 0);
    PUSH32(esp, 0);
    PUSH32(esp, 0x001CA7D9u); RECOMP_ICALL_SAFE(0x003CA270u, _icall_esp);
    }
    esi = 0x9776C8;
    PUSH32(esp, 0x001CA7D9u); RECOMP_ABI_CALL(0x0030D380u, sub_0030D380);
    PUSH32(esp, 0x001CA7D9u); RECOMP_ABI_CALL(0x0030CEE0u, sub_0030CEE0);
}

static void pass_walk(void)
{
    esi = 0;
    PUSH32(esp, 0x001CA7D9u); RECOMP_ABI_CALL(0x00308CE0u, sub_00308CE0);
}

/* ---- a picture between two ticks ----
 *
 * The camera: its eye, target, angles, roll and field of view (0x977E00..0x977E38, written by the game's camera in the
 * tick); sub_00042690 makes every matrix of it and hands them to Direct3D, and needs nothing else. The things: the
 * table of matrices, matched with the last tick's by their order -- some hundred places of the game write it, each its own
 * copy of the code, so no name comes with them. One without a match stays where the tick has it. */
#define MTX 0x957100u
#define MTX_N 0x977108u
#define MTX_MAX 2048
#define CAM 0x977E00u
#define CAM_SIZE 0x40u

typedef struct { uint8_t cam[CAM_SIZE]; float m[MTX_MAX][16]; uint32_t n, tick; float caster[3]; } Tick;
static Tick s_was, s_now;
static int64_t s_last_from;           /* the tick's last picture: when its drawing began, 0 not one of these */
static int s_last_extra;
/* (NGB_NATIVE_LOG, #369) where the walks' time went, the tick's own and the extra ones apart, and of each the slow
 * ones again (half as long again as the tick's own usually take): they come in short bursts, which the averages hide */
int64_t vcpu_away_us(void), vcpu_run_us(void);   /* xboxrecomp platform/vcpu.c */
int64_t nv2a_present_now_us(void);
int64_t nv2a_vk_mmio_us(int on);      /* xboxrecomp nv2a_host.c: this thread's time in the GPU's registers */
static int s_log;                     /* NGB_NATIVE_LOG */
/* the thread running; waiting for the title's other threads to give the virtual CPU back; in D3D_BlockOnTime
 * (src/d3d/d3d_orig.c), for room in the push buffer; in the GPU's registers (the kick-offs, and what they wait on);
 * what it wrote to the push buffer, bytes */
enum { W_RUN, W_AWAY, W_ROOM, W_REGS, W_BYTES, W_N };
static struct { int64_t v[W_N], wall, most, from; int n, held, rooms; } s_where[2][2];   /* [extra][slow] */
static int64_t s_w0[W_N], s_room_us;
static int s_rooms, s_rooms0;
static double s_own_usual;
static int64_t s_tick_vb;             /* the tick's vblank */
int ngb_native_log_active(void) { return s_log; }
void ngb_native_d3d_wait(int64_t us) { s_room_us += us; s_rooms++; }
static void where_now(int64_t v[W_N])
{
    const uint32_t dev = MEM32(0x3D83C8);     /* (Direct3D's: +0 where it writes in its ring) */
    v[W_RUN] = vcpu_run_us();
    v[W_AWAY] = vcpu_away_us();
    v[W_ROOM] = s_room_us;
    v[W_REGS] = nv2a_vk_mmio_us(1);
    v[W_BYTES] = dev ? MEM32(dev) : 0;
}
static void where_begin(void)
{
    if (!s_log) return;
    s_rooms0 = s_rooms;
    where_now(s_w0);
}
static void where_end(int extra, int64_t wall)
{
    if (!s_log) return;
    int64_t v[W_N];
    where_now(v);
    for (int i = 0; i < W_N; i++) v[i] -= s_w0[i];
    if (!s_w0[W_RUN]) v[W_RUN] = 0;           /* (not counted yet: Windows' first 100 ms) */
    const uint32_t dev = MEM32(0x3D83C8);
    if (v[W_BYTES] < 0 && dev) v[W_BYTES] += MEM32(dev + 0x44);   /* (round the ring's end, where it turned back) */
    const int64_t from = nv2a_present_now_us() - s_tick_vb - wall;
    const int slow = s_own_usual > 0 && wall > s_own_usual * 1.5;
    for (int q = 0; q <= slow; q++) {
        for (int i = 0; i < W_N; i++) s_where[extra][q].v[i] += v[i];
        s_where[extra][q].wall += wall;
        s_where[extra][q].from += from;
        s_where[extra][q].rooms += s_rooms - s_rooms0;
        s_where[extra][q].n++;
        if (wall > s_where[extra][q].most) s_where[extra][q].most = wall;
        if (v[W_RUN] > 0 && wall > v[W_RUN] * 3 / 2) s_where[extra][q].held++;
    }
    if (!extra) s_own_usual += ((double)(wall < 16667 ? wall : 16667) - s_own_usual) * (s_own_usual > 0 ? 0.05 : 1);
}
static void where_log(void)
{
    for (int e = 0; e < 2; e++)
        for (int q = 0; q < 2; q++) {
            if (q && !s_where[e][q].n) continue;
            const double k = s_where[e][q].n ? 1000.0 * s_where[e][q].n : 1;
            const int64_t *v = s_where[e][q].v;
            char run[32] = "unknown";      /* (Wine does not count a thread's cycles) */
            if (v[W_RUN] > 0) snprintf(run, sizeof run, "%.2f", v[W_RUN] / k);
            fprintf(stderr, "[NATIVE] %s walks%s: %d, %.2f ms each: %s running, %.2f waiting for the game's other threads, "
                    "%.2f for room in the push buffer (%d times), %.2f in the GPU's registers; %.0f KB written, begun %.1f ms "
                    "after the tick; the longest %.2f, %d held up\n", e ? "extra" : "own", q ? ", the slow ones" : "",
                    s_where[e][q].n, s_where[e][q].wall / k, run, v[W_AWAY] / k, v[W_ROOM] / k, s_where[e][q].rooms,
                    v[W_REGS] / k, v[W_BYTES] / k / 1.024, s_where[e][q].from / k, s_where[e][q].most / 1000.0,
                    s_where[e][q].held);
        }
    memset(s_where, 0, sizeof s_where);
}
static int walking;                   /* the meshes' walk is on, ended after the tick's last */
static int s_put_back;                /* the last walk is of a picture ahead: the tick's camera put back after it */
static uint16_t s_pair[MTX_MAX];      /* of each of this tick's, the last one's + 1, or 0 */

int64_t nv2a_present_now_us(void);
void ngb_wait_us(int64_t us);         /* src/d3d/hle.cpp */
void ngb_load_span(int on);           /* src/d3d/d3d.c: time out of the game's measure of its load */
extern volatile int64_t nv2a_vblank_us;
/* src/d3d/hle.cpp: the tick's pictures planned (its work before them took logic_us), how many, and when and how far
 * along each is (how long a tick is in `until`); an extra one begun, shown at; what is drawn so far shown as one; what
 * drawing one took, and is taken to */
int ngb_native_on(void);
int ngb_native_plan(int paired, int64_t logic_us, int64_t *at, float *t, int64_t *until);
void ngb_native_extra_begin(int64_t at_us);
void ngb_native_show(int64_t at_us);
void ngb_native_cost(int extra, int64_t us);
int64_t ngb_native_one(void);
int64_t ngb_native_step(void);

static float s_far[MTX_MAX];          /* how much of the way past this tick each is taken, 0..1: a body's parts alike */
static uint8_t s_snap[MTX_MAX];       /* no way between the two ticks' (its body's pose or place jumped): the nearer one's */
static uint8_t s_inv[MTX_MAX];        /* one that is the inverse of the one before it (some parts have both) */

static float moved2(const float *a, const float *b)
{
    float x = a[12] - b[12], y = a[13] - b[13], z = a[14] - b[14];
    return x * x + y * y + z * z;
}

static float near_by(const float *a, const float *b)   /* how unlike two matrices are, 1 at most */
{
    float t = moved2(a, b) / 2.25f, r = 0, size = 0;
    if (!(t < 1)) return 1;
    for (int i = 0; i < 11; i++) if ((i & 3) != 3) r += (a[i] - b[i]) * (a[i] - b[i]), size += a[i] * a[i];
    if (!(size > 1e-12f)) return 1;
    t += r / (size * 0.6f);
    return t < 1 ? t : 1;
}

static int is_inverse(const float *a, const float *b)   /* a b = 1 */
{
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 3; k++) {
            float v = i == 3 ? b[12 + k] : 0;
            for (int q = 0; q < 3; q++) v += a[i * 4 + q] * b[q * 4 + k];
            if (!(fabsf(v - (i == k)) < 0.01f)) return 0;
        }
    return 1;
}

/* Each as the one before it in the list has it: a body's parts follow each other there, and from one to the next little
 * changes in a tick however fast the body turns. In a somersault every part is far from where it was, and by their
 * places alone a hand was taken for a foot: drawn part of the way between the two, long white blades came out of Ryu.
 * The inverses (in inv) are passed over. */
static void beside(const Tick *k, uint8_t *inv, float (*rel)[16])
{
    for (int i = 0, was = -1; i < (int)k->n; i++) {
        const float *m = k->m[i];
        inv[i] = i && !inv[i - 1] && moved2(m, k->m[i - 1]) > 1e-4f && is_inverse(m, k->m[i - 1]);
        if (inv[i]) continue;
        rel[i][15] = was >= 0;
        if (was >= 0) {
            const float *b = k->m[was];
            for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) {
                rel[i][r * 4 + c] = 0;
                for (int q = 0; q < 3; q++) rel[i][r * 4 + c] += (r == 3 ? m[12 + q] - b[12 + q] : m[r * 4 + q]) * b[c * 4 + q];
            }
        }
        was = i;
    }
}
static uint8_t s_inv_was[MTX_MAX];
static float s_rel[MTX_MAX][16], s_rel_was[MTX_MAX][16];

static float unlike(int i, int j)     /* this tick's i, the last one's j */
{
    if (s_inv[i] || s_inv_was[j]) return s_inv[i] && s_inv_was[j] ? 0 : 1;
    float a = near_by(s_now.m[i], s_was.m[j]);
    if (a < 0.02f || !s_rel[i][15] || !s_rel_was[j][15]) return a;
    float b = near_by(s_rel[i], s_rel_was[j]) + 10 * moved2(s_rel[i], s_rel_was[j]);   /* (0.3 off: no longer the same) */
    b = 0.3f * a + 0.7f * (b < 1 ? b : 1);
    return a < b ? a : b;
}

/* As many as the tick before, the inverses at the same places, and of the others half (nine of ten without any inverse)
 * where they were or beside what they were beside: the same list, each with its own (one that is now elsewhere
 * altogether is another thing: no pair). Not if one is just where another was: something went and all after it moved up */
static int same_list(void)
{
    if (s_now.n != s_was.n || memcmp(s_inv, s_inv_was, s_now.n)) return 0;
    uint32_t odd = 0, inv = 0;
    for (uint32_t i = 0; i < s_now.n; i++) {
        inv += s_inv[i];
        float c = unlike((int)i, (int)i);
        if (c > 0.5f) {
            odd++;
            for (uint32_t j = i > 128 ? i - 128 : 0; j < s_was.n && j <= i + 128; j++)
                if (j != i && !s_inv_was[j] && near_by(s_now.m[i], s_was.m[j]) < 0.02f) {
                    memset(s_pair, 0, s_now.n * sizeof *s_pair);
                    return 0;
                }
        }
        s_pair[i] = c < 0.99f || moved2(s_now.m[i], s_was.m[i]) < 9 ? (uint16_t)(i + 1) : 0;
    }
    if (odd * (inv > 1 ? 2 : 10) <= s_now.n - inv) return 1;
    memset(s_pair, 0, s_now.n * sizeof *s_pair);
    return 0;
}

/* This tick's with the last one's, in order: what came and went is left out, all else is a pair, however far a part
 * turned in the tick (a foot in a somersault). The two ends are mostly the same; the middle by the cheapest way
 * through, a pair costing how unlike it is and one left out 0.55: two that have nothing in common are still a pair then,
 * and dropped after unless they are close by. The inverses go with the one before them. */
#define REACH 128
static unsigned match(void)
{
    static float cost[2][2 * REACH + 3];
    static uint8_t way[MTX_MAX + 1][2 * REACH + 3];
    static uint16_t in[MTX_MAX], iw[MTX_MAX];   /* the two lists without the inverses */
    int n = 0, w = 0, lo = 0;
    memset(s_pair, 0, s_now.n * sizeof *s_pair);
    beside(&s_now, s_inv, s_rel);
    beside(&s_was, s_inv_was, s_rel_was);
    if (!same_list()) {
        for (uint32_t k = 0; k < s_now.n; k++) if (!s_inv[k]) in[n++] = (uint16_t)k;
        for (uint32_t k = 0; k < s_was.n; k++) if (!s_inv_was[k]) iw[w++] = (uint16_t)k;
    }
    while (lo < n && lo < w && near_by(s_now.m[in[lo]], s_was.m[iw[lo]]) < 0.02f) s_pair[in[lo]] = (uint16_t)(iw[lo] + 1), lo++;
    while (n > lo && w > lo && near_by(s_now.m[in[n - 1]], s_was.m[iw[w - 1]]) < 0.02f) n--, w--, s_pair[in[n]] = (uint16_t)(iw[w] + 1);
    int N = n - lo, W = w - lo;
    const float LEFT = 0.55f, NO = 1e9f;
    /* row i: i of this tick's done; column c: j = i + c - REACH - 1 of the last one's */
    for (int i = 0; i <= N; i++) {
        float *c = cost[i & 1], *u = cost[~i & 1];
        c[0] = c[2 * REACH + 2] = NO;
        for (int q = 1; q <= 2 * REACH + 1; q++) {
            int j = i + q - REACH - 1;
            c[q] = NO;
            if (j < 0 || j > W) continue;
            if (!i && !j) { c[q] = 0; continue; }
            if (i && j && u[q] < NO) c[q] = u[q] + unlike(in[lo + i - 1], iw[lo + j - 1]), way[i][q] = 0;
            if (i && u[q + 1] + LEFT < c[q]) c[q] = u[q + 1] + LEFT, way[i][q] = 1;
            if (j && c[q - 1] + LEFT < c[q]) c[q] = c[q - 1] + LEFT, way[i][q] = 2;
        }
    }
    int i = N, j = W;
    if (W - N <= REACH && N - W <= REACH)
        while (i > 0 || j > 0) {
            int k = way[i][j - i + REACH + 1];
            if (k == 0) {
                int a = in[lo + --i], b = iw[lo + --j];
                if (unlike(a, b) < 0.99f || moved2(s_now.m[a], s_was.m[b]) < 1) s_pair[a] = (uint16_t)(b + 1);
            }
            else if (k == 1) i--;
            else j--;
        }
    unsigned got = 0;
    n = (int)s_now.n;
    for (i = 0; i < n; i++) {
        if (s_inv[i]) s_pair[i] = s_pair[i - 1];
        got += s_pair[i] != 0;
    }
    /* Bodies: those next to each other in the list and in the room. Moved on along straight lines, so that two parts
     * still meet at their joint; a fast turn grows along a line, so then the body goes less far, as a whole: 15% at
     * most. One that is elsewhere at once (3 units) stays; so does, between the ticks too, one with a part turned over
     * 120 degrees: its pose jumped (a landing), and each part going its own way round came apart (Ryu's sword out of
     * its sheath). */
    for (i = 0; i < n;) {
        int to = i + 1, at = i;
        float most = 0, turn = 1;
        for (int k = i; k < n; k++) {
            if (k > i && !s_inv[k]) {
                if (moved2(s_now.m[k], s_now.m[at]) > 9) break;
                at = k;
            }
            to = k + 1;
            if (s_inv[k] || !s_pair[k]) continue;
            const float *a = s_was.m[s_pair[k] - 1], *b = s_now.m[k];
            float d = moved2(a, b), dot = 0, aa = 0, bb = 0;
            if (d > most) most = d;
            for (int r = 0; r < 3; r++) {
                dot = aa = bb = 0;
                for (int q = 0; q < 3; q++) dot += a[r * 4 + q] * b[r * 4 + q], aa += a[r * 4 + q] * a[r * 4 + q], bb += b[r * 4 + q] * b[r * 4 + q];
                float co = aa * bb > 1e-20f ? dot / sqrtf(aa * bb) : 1;
                if (co < turn) turn = co;
            }
        }
        float far = 1, kk = 0.1612f / fmaxf(1 - turn, 1e-6f);   /* 1 + 2 k (1 + k) (1 - cos) = 1.15^2 */
        if (kk < 0.75f) far = (sqrtf(1 + 4 * kk) - 1) / 2 / 0.5f;
        if (!(most < 9)) far = 0;
        int snap = !(most < 9) || turn < -0.5f;
        if (snap) far = 0;
        for (int k = i; k < to; k++) s_far[k] = far, s_snap[k] = (uint8_t)snap;
        i = to;
    }
    return got;
}

static void inverse(const float *a, float *o)   /* (the last row a place, the rows before it any axes) */
{
    float c[3][3], det = 0;
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 3; k++) {
            int i1 = (i + 1) % 3, i2 = (i + 2) % 3, k1 = (k + 1) % 3, k2 = (k + 2) % 3;
            c[i][k] = a[i1 * 4 + k1] * a[i2 * 4 + k2] - a[i1 * 4 + k2] * a[i2 * 4 + k1];
        }
    for (int k = 0; k < 3; k++) det += a[k] * c[0][k];
    if (!(fabsf(det) > 1e-12f)) det = 1;
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) o[i * 4 + k] = c[k][i] / det;
    for (int k = 0; k < 3; k++) o[12 + k] = -(a[12] * o[k] + a[13] * o[4 + k] + a[14] * o[8 + k]);
    o[3] = o[7] = o[11] = 0; o[15] = 1;
}

static float f_at(const uint8_t *c, unsigned o) { float f; memcpy(&f, c + (o - 0xE00), 4); return f; }

static int camera_cut(void)
{
    float d = 0, a = 0, b = 0, ab = 0;
    for (unsigned o = 0xE00; o < 0xE0C; o += 4) {
        float e0 = f_at(s_was.cam, o), e1 = f_at(s_now.cam, o);
        float l0 = f_at(s_was.cam, o + 16) - e0, l1 = f_at(s_now.cam, o + 16) - e1;
        d += (e1 - e0) * (e1 - e0); a += l0 * l0; b += l1 * l1; ab += l0 * l1;
    }
    return !(d < 9) || !(ab > 0.87f * sqrtf(a * b));   /* 3 units, 30 degrees */
}

static Tick s_before;                 /* the tick before the last: its camera only */
static int s_have_before;

/* The camera t of the way from the last tick to this one. Past it (t > 1): on as it went, its step changing as it last
 * changed -- the game eases its camera (a turn keeps 0.87 of its speed a tick and takes 0.13 of the stick's) */
/* The stick since the tick read it. The game's camera takes up the stick through a curve (sub_000479B0: past a dead
 * zone, 2x^3 - x^4), 0.275 degrees of turn and 0.203 of tilt a tick for each tick it is fully pushed (measured). */
#define TURN 0.275f
#define TILT 0.203f
extern uint32_t ngb_follow_tick;       /* src/camera.c */
int ngb_look_now(short *x, short *y);  /* src/bindings.c */
float ngb_bind_camera_boost(void);
static float s_turn, s_tilt;           /* radians a tick more than the tick's own stick gave */

static int stick_of(int v)             /* sub_0030DA60: the pad's as the game keeps it, -127..127 */
{
    int m = v < 0 ? -v : v;
    m = (m > 0x6FFF ? 0x6FFF : m) - 0x3000;
    m = m < 0 ? 0 : m * 2 >> 8;
    return v < 0 ? -m : m;
}
static float push(int v) { float x = v / 127.0f, m = fabsf(x); return x * m * m * 2 - x * m * m * m; }

static void look_live(void)
{
    static int off = -1;
    short x, y;
    s_turn = s_tilt = 0;
    if (off < 0) off = getenv("NGB_NATIVE_NOLIVE") != NULL;   /* TEST */
    /* (the tick's count goes up between its camera and here, or not) */
    if (off || s_now.tick - ngb_follow_tick > 1 || !ngb_look_now(&x, &y)) return;
    uint32_t st = 0xD219CC + MEM8(0xDB932E) * 0x78u;
    s_turn = TURN / 57.29578f * ngb_bind_camera_boost() * (push(stick_of(x)) - push((int16_t)MEM16(st + 2)));
    s_tilt = TILT / 57.29578f * (push(stick_of(y)) - push((int16_t)MEM16(st)));
}

static float ahead(float o, float a, float b, float t)
{
    if (t <= 1) return a + (b - a) * t;
    float step = b - a, was = a - o, grow = s_have_before ? (step - was) * 0.87f : 0;
    float most = fabsf(step);
    if (grow > most) grow = most;
    if (grow < -most) grow = -most;
    return b + (step + grow) * (t - 1);
}

/* An angle: the stick adds 0.005 a tick to its step and the game's own swings 0.025, so one longer by more is a jump
 * (the camera freed from a wall), over in that tick: on as before it */
static float ahead_turn(float o, float a, float b, float t)
{
    if (t > 1 && s_have_before && fabsf(b - a) > fabsf(a - o) + 0.03f * ngb_bind_camera_boost()) {
        float was = a - o;
        return fabsf(was) < 0.06f ? b + was * (t - 1) : b;
    }
    return ahead(o, a, b, t);
}

static void place_camera(uint8_t *cam, float t)
{
    memcpy(cam, s_now.cam, CAM_SIZE);
    if (t == 1) return;
    float v[3][3], at[3][3];          /* eye from the target (turned, not moved straight, about it), and the target */
    const uint8_t *c[3] = { s_before.cam, s_was.cam, s_now.cam };
    float yaw[3], pit[3], len[3];
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < 3; i++) at[k][i] = f_at(c[k], 0xE10 + i * 4), v[k][i] = f_at(c[k], 0xE00 + i * 4) - at[k][i];
        len[k] = sqrtf(v[k][0] * v[k][0] + v[k][1] * v[k][1] + v[k][2] * v[k][2]);
        yaw[k] = atan2f(v[k][0], v[k][2]);
        pit[k] = len[k] > 1e-6f ? asinf(fmaxf(-1, fminf(1, v[k][1] / len[k]))) : 0;
        if (k) yaw[k] = yaw[k - 1] + remainderf(yaw[k] - yaw[k - 1], 6.28318531f);
    }
    float y = ahead_turn(yaw[0], yaw[1], yaw[2], t), p = ahead_turn(pit[0], pit[1], pit[2], t), l = ahead(len[0], len[1], len[2], t);
    if (t > 1) y += s_turn * (t - 1), p = fmaxf(-1.5f, fminf(1.5f, p + s_tilt * (t - 1)));
    float e[3] = { l * cosf(p) * sinf(y), l * sinf(p), l * cosf(p) * cosf(y) };
    for (int i = 0; i < 3; i++) {
        float g = ahead(at[0][i], at[1][i], at[2][i], t), x = g + e[i];
        memcpy(cam + 0x10 + i * 4, &g, 4);
        memcpy(cam + i * 4, &x, 4);
    }
    for (unsigned o = 0x20; o <= 0x24; o += 4) {   /* the same turn as angles, 0x10000 a turn */
        int32_t q[3];
        for (int k = 0; k < 3; k++) memcpy(&q[k], c[k] + o, 4);
        float b0 = -(float)(int16_t)(q[1] - q[0]), b2 = (float)(int16_t)(q[2] - q[1]);
        int32_t r = q[1] + (int32_t)lrintf(ahead(s_have_before ? b0 : 0, 0, b2, t));   /* (from the last tick's: whole turns kept) */
        memcpy(cam + o, &r, 4);
    }
    for (unsigned o = 0x2C; o <= 0x30; o += 4) {   /* roll, field of view */
        float r = ahead(f_at(c[0], 0xE00 + o), f_at(c[1], 0xE00 + o), f_at(c[2], 0xE00 + o), t);
        memcpy(cam + o, &r, 4);
    }
}

/* The shadow on the ground: task 12 (sub_001D5420) draws it from the light once a tick and leaves two matrices for what
 * it falls on, each turned over for the shader: the ground's to the screen, by the tick's camera (0xC08D40), and its to
 * the shadow's picture (0xC078B8, the light's alone 0xC08D00). Drawn from another camera it needs the first made anew,
 * and the second has the shadow along with who casts it (0x4B4E50, 0x2800 each, at +0x950; which one 0x8CE038). */
static float s_sh_screen[16], s_sh_light[16], s_sh_vp[16];

static void invert4(const float *a, float *o)
{
    double m[4][8];
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) m[i][k] = a[i * 4 + k], m[i][4 + k] = i == k;
    for (int c = 0; c < 4; c++) {
        int p = c;
        for (int i = c + 1; i < 4; i++) if (fabs(m[i][c]) > fabs(m[p][c])) p = i;
        if (fabs(m[p][c]) < 1e-12) { memset(o, 0, 64); return; }
        for (int k = 0; k < 8; k++) { double v = m[c][k]; m[c][k] = m[p][k]; m[p][k] = v; }
        double d = 1 / m[c][c];
        for (int k = 0; k < 8; k++) m[c][k] *= d;
        for (int i = 0; i < 4; i++) if (i != c) { double f = m[i][c]; for (int k = 0; k < 8; k++) m[i][k] -= f * m[c][k]; }
    }
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) o[i * 4 + k] = (float)m[i][4 + k];
}

static void shadow_keep(void)
{
    memcpy(s_sh_screen, (void *)XBOX_PTR(0xC08D40), 64);
    memcpy(s_sh_light, (void *)XBOX_PTR(0xC078B8), 64);
    memcpy(s_sh_vp, (void *)XBOX_PTR(0x977D60), 64);
    memcpy(s_now.caster, (void *)XBOX_PTR(0x4B4E50 + MEM8(0x8CE038) * 0x2800u + 0x950), 12);
}

static void shadow_place(float t)      /* after the camera's matrices are made */
{
    float *scr = (float *)XBOX_PTR(0xC08D40), *li = (float *)XBOX_PTR(0xC078B8);
    static int off = -1;
    if (off < 0) off = getenv("NGB_NATIVE_NOSHADOW") != NULL;   /* TEST */
    memcpy(scr, s_sh_screen, 64);
    memcpy(li, s_sh_light, 64);
    if (t == 1 || off) return;
    const float *vp = (const float *)XBOX_PTR(0x977D60), *l = (const float *)XBOX_PTR(0xC08D00);
    float inv[16], c[16], d[3], far = 0;
    invert4(s_sh_vp, inv);
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) {
        c[i * 4 + k] = 0;
        for (int q = 0; q < 4; q++) c[i * 4 + k] += inv[i * 4 + q] * vp[q * 4 + k];
    }
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) {
        scr[i * 4 + k] = 0;
        for (int q = 0; q < 4; q++) scr[i * 4 + k] += c[q * 4 + i] * s_sh_screen[q * 4 + k];
    }
    for (int i = 0; i < 3; i++) d[i] = (s_now.caster[i] - s_was.caster[i]) * (t - 1), far += d[i] * d[i];
    if (far < 9) for (int k = 0; k < 4; k++) li[k * 4 + 3] -= d[0] * l[k] + d[1] * l[4 + k] + d[2] * l[8 + k];
}

/* Part of the way through a turn of over 60 degrees: along the arc (along a line it shrinks, to nothing at a half turn),
 * its place on the line all the same. 0: not such a turn. */
static int turned(const float *a, const float *b, float t, float *o)
{
    float ra[3][3], rb[3][3], len[3], d[3][3], tr = 0;
    for (int k = 0; k < 3; k++) {
        float x = 0, y = 0, xy = 0;
        for (int q = 0; q < 3; q++) x += a[k * 4 + q] * a[k * 4 + q], y += b[k * 4 + q] * b[k * 4 + q];
        if (!(x > 1e-12f) || !(y > 1e-12f)) return 0;
        x = sqrtf(x), y = sqrtf(y);
        len[k] = x + (y - x) * t;
        for (int q = 0; q < 3; q++) ra[k][q] = a[k * 4 + q] / x, rb[k][q] = b[k * 4 + q] / y;
        for (int j = 0; j < k; j++) {
            xy = fmaxf(fabsf(ra[k][0] * ra[j][0] + ra[k][1] * ra[j][1] + ra[k][2] * ra[j][2]),
                       fabsf(rb[k][0] * rb[j][0] + rb[k][1] * rb[j][1] + rb[k][2] * rb[j][2]));
            if (xy > 0.02f) return 0;       /* (sheared: no turn to take apart) */
        }
    }
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) {   /* the turn: a's axes to b's */
        d[i][k] = 0;
        for (int q = 0; q < 3; q++) d[i][k] += ra[q][i] * rb[q][k];
    }
    tr = d[0][0] + d[1][1] + d[2][2];
    if (!(tr < 2)) return 0;                /* 1 + 2 cos */
    float x[3] = { d[1][2] - d[2][1], d[2][0] - d[0][2], d[0][1] - d[1][0] }, n = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
    float det = d[0][0] * (d[1][1] * d[2][2] - d[1][2] * d[2][1]) - d[0][1] * (d[1][0] * d[2][2] - d[1][2] * d[2][0]) +
                d[0][2] * (d[1][0] * d[2][1] - d[1][1] * d[2][0]);
    if (!(n > 0.05f) || !(det > 0)) {   /* a half turn, or one of the two mirrored: no way round to choose, the nearer tick's */
        memcpy(o, t < 0.5f ? a : b, 48);
    } else {
        float g = atan2f(n, tr - 1) * t, c = cosf(g), s = sinf(g);
        for (int k = 0; k < 3; k++) x[k] /= n;
        for (int k = 0; k < 3; k++) {
            const float *v = ra[k];
            float w = (x[0] * v[0] + x[1] * v[1] + x[2] * v[2]) * (1 - c);
            float y[3] = { x[1] * v[2] - x[2] * v[1], x[2] * v[0] - x[0] * v[2], x[0] * v[1] - x[1] * v[0] };
            for (int q = 0; q < 3; q++) o[k * 4 + q] = (v[q] * c + y[q] * s + x[q] * w) * len[k];
            o[k * 4 + 3] = b[k * 4 + 3];
        }
    }
    for (int k = 12; k < 16; k++) o[k] = a[k] + (b[k] - a[k]) * t;
    return 1;
}

/* The camera and the things t of the way from the last tick to this one (1: as the game has them; more: ahead of it) */
static void place(float t)
{
    place_camera((uint8_t *)XBOX_PTR(CAM), t);
    float (*m)[16] = (float (*)[16])XBOX_PTR(MTX);
    for (uint32_t i = 0; i < s_now.n; i++) {
        const float *b = s_now.m[i], *a = s_pair[i] ? s_was.m[s_pair[i] - 1] : b;
        if (t == 1 || a == b) { memcpy(m[i], b, 64); continue; }
        if (s_inv[i]) { inverse(m[i - 1], m[i]); continue; }
        float f = t > 1 ? 1 + (t - 1) * s_far[i] : t;
        if (t < 1 && s_snap[i]) { memcpy(m[i], t < 0.5f ? a : b, 64); continue; }
        if (t < 1 && t > 0 && turned(a, b, t, m[i])) continue;
        for (int k = 0; k < 16; k++) m[i][k] = a[k] + (b[k] - a[k]) * f;
    }
    MEM32(0x977BBC) = 0;   /* the matrices Direct3D has: the same addresses again would not be sent */
    MEM32(0x977BC0) = 0;
    MEM32(0x977BD4) = 0;
    uint32_t sp = esp;
    PUSH32(esp, 0x001CA7D9u); RECOMP_ICALL_SAFE(0x00042690u, sp);
    shadow_place(t);
}

/* A matrix of the picture being drawn (one of the table: found by what it is, the game writes some straight into the
 * Direct3D device) as its normals take it: moved along straight lines its axes
 * shrink part of the way through a turn and grow past it, and the game's highlights, a high power of a normal it does
 * not bring back to length, went white on Ryu in a jump. The nearest that only turns, its axes as long as the tick's.
 * 0: the matrix itself will do. */
int ngb_native_normals(const float *m, float *o)
{
    static int off = -1;
    if (off < 0) off = getenv("NGB_NATIVE_NONORMALS") != NULL;   /* TEST */
    static uint32_t i;                /* (they come mostly in order: from the last one on) */
    const float (*all)[16] = (const float (*)[16])XBOX_PTR(MTX);
    uint32_t left = s_now.n;
    if (off || !left) return 0;
    for (i = i < left ? i : 0; left && memcmp(all[i], m, 64); left--) if (++i >= s_now.n) i = 0;
    if (!left || !s_pair[i]) return 0;
    const float *b = s_now.m[i];
    float r[3][3], len[3];
    for (int k = 0; k < 3; k++) {
        len[k] = sqrtf(b[k * 4] * b[k * 4] + b[k * 4 + 1] * b[k * 4 + 1] + b[k * 4 + 2] * b[k * 4 + 2]);
        if (!(len[k] > 1e-6f)) return 0;
        for (int q = 0; q < 3; q++) r[k][q] = m[k * 4 + q] / len[k];
    }
    for (int k = 0; k < 3; k++) {     /* (axes not square to each other in the tick's own: left alone) */
        const float *x = b + k * 4, *y = b + (k + 1) % 3 * 4;
        if (fabsf(x[0] * y[0] + x[1] * y[1] + x[2] * y[2]) > 0.02f * len[k] * len[(k + 1) % 3]) return 0;
    }
    for (int n = 0; n < 6; n++) {     /* halfway to its inverse turned over, again and again: only the turn stays */
        float c[3][3], det = 0, moved = 0;
        for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) {
            int k1 = (k + 1) % 3, k2 = (k + 2) % 3, q1 = (q + 1) % 3, q2 = (q + 2) % 3;
            c[k][q] = r[k1][q1] * r[k2][q2] - r[k1][q2] * r[k2][q1];
        }
        for (int q = 0; q < 3; q++) det += r[0][q] * c[0][q];
        if (!(fabsf(det) > 0.05f)) return 0;
        for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) {
            float to = (r[k][q] + c[k][q] / det) / 2;
            moved += fabsf(to - r[k][q]);
            r[k][q] = to;
        }
        if (moved < 1e-4f) break;
    }
    memcpy(o, m, 64);
    for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) o[k * 4 + q] = r[k][q] * len[k];
    return 1;
}

/* How far along what is at this place is, in a picture t of the way: as the nearest body */
float ngb_native_t_at(const float at[3], float t)
{
    float best = 9, far = 1;
    int snap = 0;
    for (uint32_t i = 0; i < s_now.n; i++) {
        if (s_inv[i]) continue;
        float x = s_now.m[i][12] - at[0], y = s_now.m[i][13] - at[1], z = s_now.m[i][14] - at[2], d = x * x + y * y + z * z;
        if (d < best) best = d, far = s_far[i], snap = s_snap[i];
    }
    return t > 1 ? 1 + (t - 1) * far : snap ? (t < 0.5f ? 0 : 1) : t;
}
uint32_t ngb_native_meshes(int walk, int fresh, float t);   /* src/d3d/hle.cpp */

static void test_burn(void)            /* NGB_TEST_PICTURE_BURN_US */
{
    static int us = -1, spike, every;
    static uint32_t k = 1;
    if (us < 0) {
        const char *e = getenv("NGB_TEST_PICTURE_BURN_US");
        if (!e || sscanf(e, "%d:%d:%d", &us, &spike, &every) < 1 || us < 0) us = 0;
    }
    if (!us) return;
    k = k * 1103515245u + 12345u;
    int64_t until = nv2a_present_now_us() + (every > 0 && (k >> 16) % (uint32_t)every == 0 ? spike : us);
    while (nv2a_present_now_us() < until) {}
}

/* Before the tick's own walk: the pictures between it and the last one */
static void native_between(void)
{
    static float t_test = -2;   /* NGB_NATIVE_T=<t> (a test) */
    if (t_test < -1) {
        const char *v = getenv("NGB_NATIVE_T");
        t_test = v ? (float)atof(v) : -1;
        s_log = getenv("NGB_NATIVE_LOG") != NULL;
    }
    s_last_from = 0;
    if (!ngb_native_on()) return;
    memcpy(&s_was, &s_now, sizeof s_now);
    memcpy(s_now.cam, (void *)XBOX_PTR(CAM), CAM_SIZE);
    s_now.n = MEM32(MTX_N) < MTX_MAX ? MEM32(MTX_N) : MTX_MAX;
    s_now.tick = MEM32(0xD21E44);
    shadow_keep();
    memcpy(s_now.m, (void *)XBOX_PTR(MTX), s_now.n * 64);
    int cut = s_was.tick + 1 != s_now.tick || camera_cut() || !s_now.n;
    static unsigned ticks, cuts, all, got, shown, skipped; static int64_t took, first, waited;
    static int64_t logic; int64_t at[4], tick_us = 16667, t0 = nv2a_present_now_us(), vb = __atomic_load_n(&nv2a_vblank_us, __ATOMIC_ACQUIRE);
    float t[4];
    if (t0 - vb > 100000 || t0 < vb) vb = t0;
    s_tick_vb = vb;
    int n = ngb_native_plan(!cut, t0 - vb, at, t, &tick_us);
    logic += t0 - vb;   /* (the tick's own work before its drawing, from its vblank) */
    if (!cut) got += match(), all += s_now.n; else cuts++;
    if (t_test >= 0 && n == 2 && !cut) t[0] = t_test, t[1] = 1;
    uint32_t bx = ebx, si = esi, di = edi;
    ngb_native_meshes(1, 1, cut || n < 1 ? 1 : t[0]);
    s_put_back = 0;
    if (!cut && n > 0) {
        ngb_load_span(1);   /* (the pictures before the tick's own walk are no work of the game's own) */
        int64_t idle_all = 0, end = vb + tick_us - 1500;   /* (the next tick begins on time) */
        s_more = 1;
        s_turn = s_tilt = 0;
        for (int i = 0; i < n; i++) {
            int64_t from = nv2a_present_now_us(), one = ngb_native_one();
            int64_t left = one + ngb_native_step() * (n - 1 - i);   /* this one and those after it */
            int64_t rest = left * 3 / 2;     /* (with room: how long to wait before it) */
            /* (without: the pacer planned as many as fit, and with room each frame of three at 144 lost its middle one) */
            if (i && i < n - 1 && from + left > end) {   /* no time for it: on to the tick's last */
                skipped += n - 1 - i;
                i = n - 2;
                continue;
            }
            if (i) {     /* as late as it can be, for the newest stick */
                int64_t start = at[i] - one * 3 / 2 - 2000, by = end - rest, idle;
                if (start > by) start = by;
                idle = start > from && start - from < 30000 ? start - from : 0;
                if (idle) ngb_wait_us(idle);
                idle_all += idle;
                from = nv2a_present_now_us();   /* (after the wait: getting the CPU back is no part of a picture) */
                where_begin();                  /* (from here too: all that is counted as the picture's) */
                ngb_native_extra_begin(at[i]);
                MEM32(MTX_N) = s_now.n;
                pass_begin();
            }
            else where_begin();
            if (t[i] > 1) look_live();
            if (t[i] != 1 || i) place(t[i]);
            if (i) ngb_native_meshes(1, 0, t[i]);
            s_put_back = t[i] != 1;
            shown++;
            test_burn();
            if (i == n - 1) { s_last_from = from; s_last_extra = i > 0; break; }   /* (its walk is the game's, its picture the Swap's) */
            pass_walk();
            ngb_native_show(at[i]);
            const int64_t cost = nv2a_present_now_us() - from;
            ngb_native_cost(i > 0, cost);
            where_end(i > 0, cost);
        }
        s_more = 0;
        ngb_load_span(0);
        first += at[0] - vb;
        waited += idle_all;
        took += nv2a_present_now_us() - t0 - idle_all;
    }
    walking = 1;
    ebx = bx; esi = si; edi = di;
    memcpy(s_before.cam, s_was.cam, CAM_SIZE);
    s_have_before = !cut;
    if (++ticks % 300 == 0 && s_log) {
        unsigned k = 300 - cuts;
        fprintf(stderr, "[NATIVE] 300 ticks, %u pictures, %u ticks without any between; matrices %u a tick, %.1f%% matched; %.2f ms a tick, one costs %.2f; "
                "the first shown %.1f ms after the tick's start, %.1f ms waited; %u left out for time\n", shown, cuts, all / 300, all ? got * 100.0 / all : 0, took / 300000.0,
                ngb_native_one() / 1000.0, k ? first / 1000.0 / k : 0, k ? waited / 1000.0 / k : 0, skipped);
        { void ngb_native_parts(double *v); double v[5]; ngb_native_parts(v);
          fprintf(stderr, "[NATIVE] an extra one: walked %.2f ms, drawn %.2f; the pacer: one %.2f, the tick's own %.2f, every %.0f slot(s); tick logic %.2f ms; "
                  "the game's load %.0f%% CPU, %.0f%% GPU, its detail %u\n",
                  v[0] / 1000, v[1] / 1000, v[2] / 1000, v[3] / 1000, v[4], logic / 300000.0, MEMF(0xD21698), MEMF(0xD2169C),
                  MEM32(0x8CDA5C)); logic = 0; where_log(); }
        cuts = all = got = shown = skipped = 0; took = first = waited = 0;
    }
}

/**
 * sub_001CA790
 * Original: 0x001CA790 - 0x001CA822 (146 bytes, 33 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_001CA790(void)
{
    RECOMP_ENTRY(0x001CA790u);
    int _flags = 0; /* fallback flag var */
    uint32_t _fa = 0, _fb = 0;
    int32_t _fas = 0, _fbs = 0;
    (void)_fa; (void)_fb; (void)_fas; (void)_fbs;

loc_001CA790: ;
    PUSH32(esp, esi);
    PUSH32(esp, edi);
    PUSH32(esp, 0x001CA797u); RECOMP_ABI_CALL(0x00308AA0u, sub_00308AA0); /* call 0x00308AA0 */

loc_001CA797: ;
    PUSH32(esp, 0x001CA79Cu); RECOMP_ABI_CALL(0x00307D70u, sub_00307D70); /* call 0x00307D70 */

loc_001CA79C: ;
    edi = 0; /* xor self */
    _fa = (uint32_t)(edi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    MEM32(0xC05E38) = edi;
    MEM32(0xC05E3C) = edi;
    /* nop */

loc_001CA7B0: ;
    eax = MEM32(0xD21E4C);
    eax = eax << 5;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* shift result */
    _fb = (uint32_t)(0xD21C00) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* add source, before the write */
    eax = eax + 0xD21C00;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* add result */
    MEM32(eax) = MEM32(eax) & 0xFFFFFFEFu;
    _fa = (uint32_t)(MEM32(eax)) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* and result */
    MEM32(eax + 4) = 1;
    eax = MEM32(0x9570F0);
    { uint32_t _icall_esp = g_esp;
    PUSH32(esp, eax);
    PUSH32(esp, 0x001CA7D2u); RECOMP_ICALL_SAFE(0x0032A293u, _icall_esp); /* manual call 0x0032A293 */
    }

loc_001CA7D2: ;
    s_more = 0;
    native_between();
    esi = 0; /* xor self */
    _fa = (uint32_t)(esi) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* xor result */
    PUSH32(esp, 0x001CA7D9u); RECOMP_ABI_CALL(0x00308CE0u, sub_00308CE0); /* call 0x00308CE0 */

loc_001CA7D9: ;
    if (s_last_from) { const int64_t cost = nv2a_present_now_us() - s_last_from; ngb_native_cost(s_last_extra, cost); where_end(s_last_extra, cost); s_last_from = 0; }
    if (walking) { static uint32_t n; walking = 0; uint32_t k = ngb_native_meshes(0, 0, 1); if (++n % 600 == 0 && s_log) fprintf(stderr, "[NATIVE] %u draws of meshes moved\n", k); }
    if (s_put_back) { uint32_t si = esi, di = edi, bx = ebx; s_put_back = 0; place(1); esi = si; edi = di; ebx = bx; }
    PUSH32(esp, 0x001CA7DEu); RECOMP_ABI_CALL(0x00308AA0u, sub_00308AA0); /* call 0x00308AA0 */

loc_001CA7DE: ;
    ecx = MEM32(0xBCD2F0);
    edx = MEM32(0xBCD2F8);
    MEM32(0xBCD2F4) = ecx;
    MEM32(0xBCD2FC) = edx;
    MEM32(0xBCD2F0) = edi;
    MEM32(0xBCD2F8) = edi;
    MEM32(0xC05E38) = edi;
    MEM32(0xC05E3C) = edi;
    eax = 0xD52680;

loc_001CA813: ;
    _fb = (uint32_t)(0x54) & 0xFFFFFFFFu; _fbs = (int32_t)(int32_t)(_fb); /* sub source, before the write */
    eax = eax - 0x54;
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fas = (int32_t)(int32_t)(_fa); /* sub result */
    _fa = (uint32_t)(eax) & 0xFFFFFFFFu; _fb = (uint32_t)(0xD28680) & 0xFFFFFFFFu;
    _fas = (int32_t)(int32_t)(_fa); _fbs = (int32_t)(int32_t)(_fb); /* cmp eax, 0xD28680 (32-bit) */
    MEM32(eax + 0x18) = edi;
    if (CMP_A(_fa, _fb)) goto loc_001CA813; /* ja: above (unsigned >) */

loc_001CA820: ;
    goto loc_001CA7B0;

}


/* The 2D layer's last callback: its sprites, the HUD's among them, freed (sub_002228A0) once drawn */
/**
 * sub_002213C0
 * Original: 0x002213C0 - 0x002213DB (27 bytes, 6 insns)
 * CC: cdecl, 0 params, returns int_or_void
 * Frame: fpo_leaf
 */
void sub_002213C0(void)
{
    RECOMP_ENTRY(0x002213C0u);
    uint32_t ebp = 0;
    ebp = g_ebp;  /* frameless: caller's frame */
    ebp = g_seh_ebp; /* fpo_leaf: inherit caller's frame */

loc_002213C0: ;
    PUSH32(esp, esi);
    if (s_more) goto loc_002213D5;   /* PC: another walk to come: the sprites kept for it */
    esi = 0xC0CF10;
    MEM32(0x8F7DFC) = 0;
    PUSH32(esp, 0x002213D5u); RECOMP_ABI_CALL(0x002228A0u, sub_002228A0); /* call 0x002228A0 */

loc_002213D5: ;
    POP32(esp, esi);
    g_seh_ebp = ebp; sub_003256D0(); return; /* tail jmp 0x003256D0 */

}

