// The pacing of Display > Frame Rate > Variable (VFR) (src/d3d/gpu/vfr_pace.h), without the game:
//   c++ -std=c++20 -O1 -Isrc/d3d/gpu tests/vfr_pace_test.cpp -o /tmp/vfr_pace_test && /tmp/vfr_pace_test
#include "vfr_pace.h"

#include <cstdio>
#include <random>

static int failed;
#define CHECK(c, ...) do { if (!(c)) { failed++; std::printf("FAILED line %d: %s  ", __LINE__, #c); std::printf(__VA_ARGS__); std::puts(""); } } while (0)

struct Result { double fps, worst_step, gap_max, late_pct; int most; bool ordered; };

// `frames` of the game's, each done up to `jitter` us late; the content's position on the screen (frame + t) must
// advance evenly from slot to slot. The first two seconds are left to settle.
static Result Run(double rate, double frame_us, double jitter, double cost, double ahead, int frames = 1800) {
    gpu::VfrPace p;
    p.Ahead(ahead);
    std::mt19937 rng(7);
    std::uniform_real_distribution<double> u(0, jitter);
    gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
    Result r{0, 0, 0, 0, 0, true};
    double last_at = 0, last_pos = 0, t0 = 0, t1 = 0;
    int shown = 0, late = 0;
    for (int f = 1; f <= frames; f++) {
        const double now = 1e6 + f * frame_us + u(rng);
        const int n = p.Frame(int64_t(now), rate, s);
        double ready = now;
        for (int i = 0; i < n; i++) {
            if (s[i].t != 1) { ready += cost; p.Cost(cost); }
            const double pos = f - 1 + s[i].t;
            if (double(s[i].at) <= last_at || pos < last_pos) r.ordered = false;
            if (f > 120) {
                if (!t0) t0 = double(s[i].at);
                t1 = double(s[i].at);
                const double gap = double(s[i].at) - last_at;
                const double step = (pos - last_pos) * frame_us;
                r.worst_step = std::max(r.worst_step, std::fabs(step - gap));
                r.gap_max = std::max(r.gap_max, gap);
                shown++;
                if (ready > double(s[i].at)) late++;
            }
            last_at = double(s[i].at);
            last_pos = pos;
        }
        r.most = std::max(r.most, n);
    }
    r.fps = (shown - 1) * 1e6 / (t1 - t0);
    r.late_pct = 100.0 * late / shown;
    return r;
}

int main() {
    const double k60 = 1e6 / 60, k30 = 1e6 / 30;
    struct { double rate, frame, jitter, cost, fps; } cases[] = {
        {144, k60, 1500, 1200, 144}, {165, k60, 1500, 1200, 165}, {165, 1e6 / 59.94, 1500, 1200, 165},
        {117, k60, 1500, 1200, 117}, {200, k60, 1500, 1200, 200}, {120, k60, 1500, 1200, 120}, {180, k60, 1500, 1200, 180}, {240, k60, 1500, 1200, 240}, {75, k60, 1500, 1200, 75},
        {165, k60, 1500, 5000, 82.5},                // too slow for each slot: each second one
        {165, k30, 1500, 1200, 82.5},                // a scene at 30: four a frame at most
        // no room for any between: the game's own 60, never fewer
        {75, k60, 500, 9000, 60}, {100, k60, 500, 7000, 60}, {144, k60, 500, 11000, 60}, {165, k60, 500, 9000, 60},
    };
    for (double ahead : {0.0, 0.75}) for (auto& c : cases) {
        Result r = Run(c.rate, c.frame, c.jitter, c.cost, ahead);
        std::printf("%5.1f Hz, game %5.2f, cost %4.0f us: %6.1f shown, uneven by %4.0f us at most, longest gap %5.2f ms, %.2f%% late, %d a frame\n",
                    c.rate, 1e6 / c.frame, c.cost, r.fps, r.worst_step, r.gap_max / 1000, r.late_pct, r.most);
        // (at 60, some more: pictures between are tried again every few seconds)
        CHECK(r.fps > c.fps * 0.99 && r.fps < c.fps * (c.fps == 60 ? 1.1 : 1.01), "%.1f for %.1f", r.fps, c.fps);
        CHECK(r.ordered, "a picture before the last");
        // (ahead, a small step as pictures between are given up: the frame's own is not ahead)
        CHECK(r.worst_step < (ahead > 0 && c.fps == 60 ? 3000 : 800), "%.0f us", r.worst_step);
        CHECK(r.gap_max < (c.fps == 60 ? 1.1e6 : 1.02e6) / c.fps, "%.0f us", r.gap_max);
        // (at 60, too slow for pictures between: those tried again now and then can be late)
        CHECK(r.late_pct < (c.fps == 60 ? 2.5 : 1), "%.2f%%", r.late_pct);
    }
    {   // ahead: that much less delay, and the same time, not the same part, in a scene at 30
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        for (double frame : {k60, k30}) {
            gpu::VfrPace p;
            p.Ahead(0.75);
            double now = 1e6, worst = 0;
            for (int i = 0; i < 600; i++) {
                const int n = p.Frame(int64_t(now += frame), 165, s);
                for (int k = 0; k < n; k++)
                    if (i > 200) worst = std::max(worst, std::fabs((double(s[k].at) - now) - (s[k].t - 1) * frame - p.delay()));
                for (int k = 0; k < n; k++) p.Cost(600);
            }
            CHECK(worst < 100, "%.0f us", worst);
            CHECK(std::fabs(p.delay() - (frame - 12500 + p.lead())) < 100, "%.0f us", p.delay());
            if (frame == k60) CHECK(p.delay() < 8333, "%.0f us: more than Full Rate's", p.delay());
        }
    }
    {   // a stall (a load), then play again: pictures at once, none from before it
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        for (int i = 0; i < 200; i++) p.Frame(now += 16667, 165, s);
        now += 700000;
        int n = p.Frame(now, 165, s);
        CHECK(n >= 2 && s[0].at > now && s[0].at < now + 20000, "%d, %lld", n, (long long)(s[0].at - now));
    }
    {   // one stall counted as a picture's cost (a menu over the game): the rate stays
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int shown = 0;
        for (int i = 0; i < 600; i++) {
            const int n = p.Frame(now += 16667, 165, s);
            for (int k = 0; k < n; k++) p.Cost(1200);
            if (i == 300) p.Cost(10e6);
            if (i > 300) shown += n;
        }
        CHECK(std::abs(shown - 822) <= 3, "%d pictures in 299 frames", shown);
    }
    {   // too slow for a time, then not: back at the display's rate
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int n = 0, least = 9, last = 0;
        for (int i = 0; i < 4800; i++) {
            n = p.Frame(now += 16667, 165, s);
            for (int k = 0; k < n; k++)
                if (s[k].t != 1) p.Cost(i < 600 ? 9000 : 1200);
            least = std::min(least, n);
            if (i >= 4700) last += n;
        }
        CHECK(least >= 1, "a frame without a picture");
        CHECK(last >= 274, "%d in the last 100 frames", last);
    }
    {   // always too slow: the tries get rarer (5, 10, 20, 40, 60 s...), no frame without a picture
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int made = 0, least = 9;
        for (int i = 0; i < 60 * 240; i++) {
            const int n = p.Frame(now += 16667, 165, s);
            for (int k = 0; k < n; k++)
                if (s[k].t != 1) { p.Cost(9000); if (i > 120) made++; }
            least = std::min(least, n);
        }
        CHECK(least >= 1 && made < 80, "%d pictures made in 4 minutes, least %d", made, least);
    }
    // drawing and pictures on one thread: the game is never held below its 60 for long, and the tries get rarer
    struct { double rate, draw, cost; } loads[] = {{165, 8000, 8000}, {75, 8000, 8000}, {144, 7000, 9100}, {144, 7000, 11000},
                                                   {165, 14000, 2000}};
    for (auto& c : loads) {
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        double now = 1e6, due = now;
        int slow = 0;
        for (int i = 0; i < 60 * 300; i++) {
            p.Draw(c.draw);
            const int n = p.Frame(int64_t(now), c.rate, s);
            double busy = c.draw;
            for (int k = 0; k < n; k++)
                if (s[k].t != 1) { busy += c.cost; p.Cost(c.cost); }
            due = std::max(due + k60, now + busy);
            if (due - now > k60 * 1.05 && i > 120) slow++;
            now = due;
        }
        std::printf("%5.1f Hz, draw %5.0f, a picture %5.0f: %d slow frames in 5 minutes\n", c.rate, c.draw, c.cost, slow);
        CHECK(slow < 60, "%d", slow);
    }
    {   // one slow picture now and then, the rest with room: not given up for it
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int none = 0;
        for (int i = 0; i < 60 * 300; i++) {
            const int n = p.Frame(now += 16667, 100, s);
            bool any = false;
            for (int k = 0; k < n; k++)
                if (s[k].t != 1) { p.Cost(i < 60 ? 12000 : i % 300 == 0 && !any ? 16000 : 3500); any = true; }
            if (i > 600 && !p.divide()) none++;
        }
        CHECK(none < 900, "%d frames of 17400 with none between", none);
    }
    {   // three slow frames in a row: even again within half a second
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        double last_at = 0, last_pos = 0, worst = 0;
        for (int i = 1; i < 600; i++) {
            const int n = p.Frame(now += i >= 300 && i < 303 ? 23000 : 16667, 165, s);
            for (int k = 0; k < n; k++) {
                if (s[k].t != 1) p.Cost(1200);
                const double pos = i - 1 + s[k].t;
                if (i > 335) worst = std::max(worst, std::fabs((pos - last_pos) * 16667 - (double(s[k].at) - last_at)));
                last_at = double(s[k].at);
                last_pos = pos;
            }
        }
        CHECK(worst < 800, "%.0f us", worst);
    }
    {   // 60, a scene at 30, 60 again: back at the display's rate within a few frames, no frame without a picture
        gpu::VfrPace p;
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int empty = 0, after = 0;
        for (int i = 0; i < 900; i++) {
            const int n = p.Frame(now += i >= 300 && i < 600 ? 33333 : 16667, 165, s);
            for (int k = 0; k < n; k++) p.Cost(1200);
            if (!n) empty++;
            if (i >= 610 && i < 710) after += n;
        }
        CHECK(after >= 272, "%d in 100 frames after", after);
        CHECK(empty <= 3, "%d frames without a picture", empty);
    }
    // the frame's own picture one of those shown (Own): the rate a one-thread PC holds, and one slow picture in ten
    // does not halve it (#369)
    struct { double rate, logic, draw, cost, spike; int every; } own[] = {
        {144, 1000, 3000, 3000, 9000, 1}, {165, 1000, 3000, 3000, 9000, 1}, {120, 1000, 6000, 6000, 6000, 1},
        {144, 1000, 4500, 4500, 4500, 1}, {144, 1000, 6000, 6000, 6000, 2}, {165, 1000, 6000, 6000, 6000, 2},
        {120, 2000, 8000, 8000, 8000, 0}, {144, 4000, 4500, 4500, 4500, 2},
    };
    for (auto& c : own) {
        gpu::VfrPace p;
        p.Own(true);
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        std::mt19937 rng(7);
        int64_t now = 1000000;
        int as = 0;
        for (int i = 0; i < 6000; i++) {
            p.Logic(c.logic);
            const int n = p.Frame(now += 16667, c.rate, s);
            p.Draw(c.draw);
            for (int k = 1; k < n; k++) p.Cost(rng() % 10 ? c.cost : c.spike);
            as += p.divide() == c.every;
        }
        CHECK(as > 5400, "%.0f Hz, pictures of %.0f us: every %d slots in %d of 6000", c.rate, c.cost, c.every, as);
    }
    // a render thread: each thread has the frame to itself, and an old slow picture does not keep the rate at 60
    struct { double rate, logic, walk, render; int every; } two[] = {
        {144, 3000, 1500, 4500, 1}, {144, 3000, 1500, 6000, 2}, {120, 3000, 1500, 7000, 1}, {144, 5000, 4000, 1000, 2},
    };
    for (auto& c : two) {
        gpu::VfrPace p;
        p.Own(true);
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int as = 0;
        for (int i = 0; i < 6000; i++) {
            p.Logic(c.logic);
            const int n = p.Frame(now += 16667, c.rate, s);
            p.Draw(c.walk);
            for (int k = 1; k < n; k++) p.Cost(c.walk), p.Render(i < 600 ? 16000 : c.render);
            if (i >= 5000) as += p.divide() == c.every;
        }
        CHECK(as > 900, "%.0f Hz, %.0f us on the render thread: every %d slots in %d of 1000", c.rate, c.render, c.every, as);
    }
    // 120 FPS near the budget with brief slow patches: Draw cools cost_ while div_ is 0, so it recovers in ~2 s
    // instead of stalling in 5s/10s/20s backoff (#369 regression)
    {
        gpu::VfrPace p;
        p.Own(true);
        gpu::VfrPace::Shot s[gpu::VfrPace::kMost];
        int64_t now = 1000000;
        int held = 0;
        bool dropped = false;
        int worst_recovery = 0, since_burst = -1;
        for (int i = 0; i < 3600; i++) {
            const bool burst = (i % 600) >= 100 && (i % 600) < 130;
            const double pic = burst ? 9500.0 : 6800.0;
            p.Logic(1000.0);
            const int n = p.Frame(now += 16667, 120, s);
            p.Draw(pic);
            for (int k = 1; k < n; k++) p.Cost(pic);
            if (p.divide() == 0) dropped = true;
            if (i >= 200) held += p.divide() == 1;
            if ((i % 600) == 130) since_burst = 0;
            if (since_burst >= 0) {
                if (p.divide() == 1) {
                    if (since_burst > worst_recovery) worst_recovery = since_burst;
                    since_burst = -1;
                } else {
                    since_burst++;
                }
            }
        }
        CHECK(dropped, "120 Hz with slow bursts: never dropped to 60");
        CHECK(held > 2200, "120 Hz with slow bursts: held 120 in %d of 3400 frames", held);
        CHECK(since_burst < 0 && worst_recovery <= 200, "120 Hz recovery after slow burst: worst %d frames (still down=%d)",
              worst_recovery, since_burst);
    }
    std::puts(failed ? "FAILED" : "ok");
    return failed != 0;
}
