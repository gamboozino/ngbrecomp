// Display > Frame Rate > Variable (VFR): when each picture is shown, and how far it is from the last frame to this one.
//
// The game's frames come at 60 a second, the display takes a number that need not be a multiple of it (144, 165, or a
// limit under a variable refresh). The pictures are put on a grid of their own, one a slot, and a frame's are those
// whose slots fall in its window -- two for one frame, three for the next. A picture's part of the way is its slot's
// place in the window, so what moves evenly in the game moves evenly on the screen.
//
// Ahead: shown so alone, a frame would be there whole only a frame after it was drawn. So each picture is that much
// further on than its slot (t past 1: what moved from the last frame to this one, carried on), and the delay that much
// less. The game's camera eases in and out, so what it does next is nearly what it just did.
//
// Nothing here reads a clock or the game: the times are given. The slots follow the display's period only, never the
// time measured between presents (fed back, a late picture would make the next ones late too, at half the rate).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gpu {

class VfrPace {
public:
    static constexpr int kMost = 4;   // pictures a frame (each replay its own render targets)
    struct Shot {
        int64_t at;   // when it is shown, us
        float t;      // part of the way from the last frame to this one; 1 the frame's own picture, more: past it
    };

    void Reset() { *this = VfrPace(); }

    // How far ahead the pictures are, in frames of 60 (0 none, the last picture of a frame at most its own).
    void Ahead(double frames) { want_ahead_ = std::clamp(frames, 0.0, 1.0) * 1e6 / 60; }

    // A frame of the game's drawn at `now`: its pictures into `out` (kMost of them), how many returned.
    int Frame(int64_t now_us, double rate, Shot* out) {
        const double now = double(now_us);
        const double dt = now - last_;
        const bool first = last_ <= 0 || dt > 100000 || dt <= 0;
        last_ = now;
        if (first) {
            tick_ = now;
            slot_ = 0;
            off_ = 0;
        } else {
            // the frames' own clock: steadier than when each was done (a frame drawn late is not a later frame)
            if (std::fabs(dt - period_) < period_ * 0.3) {
                period_ += (dt - period_) * (settle_ > 0 ? 0.3 : 0.02);   // (a new rate: found quickly)
                if (settle_ > 0) settle_--;
                off_ = 0;
            } else if (++off_ >= 3) {   // another rate (a scene at 30): from here
                period_ = std::clamp(dt, 8000.0, 50000.0);
                const double ticks = std::round(period_ * 60 / 1e6) * 1e6 / 60;   // the game's own rates: 60, 30
                if (std::fabs(period_ - ticks) < ticks * 0.06) period_ = ticks;
                settle_ = 12;
                tick_ = now - period_;
                off_ = 0;
                fresh_ = true;
            }
            tick_ += period_;
            const double err = now - tick_;
            if (std::fabs(err) > period_ * 0.5) {
                tick_ = now;
            } else {
                tick_ += err * 0.05;
                late_ = std::max(err, late_ * 0.98);
            }
        }
        // The window opens once the first picture can be ready: what one costs, and how late a frame has been. It
        // moves little by little, or the motion would jump with it.
        const double want = std::clamp(before_ + (div_ ? std::max(cost_, render_) * 1.25 : 0) + std::max(late_, 0.0) + 300, 500.0, period_ * 0.5);
        lead_ = first ? want : lead_ + std::clamp(want - lead_, -50.0, 50.0);
        const double open = tick_ + lead_, close = open + period_;

        const int was = div_;
        const double ahead_was = ahead_;
        const double step = Step(rate);
        // (from none little by little, or what moves would jump; a time, so no further in a scene at 30)
        ahead_ = div_ && !first ? std::min(ahead_ + 200, want_ahead_) : 0;
        if (!div_) {   // no room for any between: the frame's own, once a frame, never fewer
            int n = 0;
            if (was && slot_ < open - 1000) out[n++] = {int64_t(open), float(ahead_was / period_)};   // (the last one between was early in its frame)
            slot_ = std::max(close, slot_ + 1);
            out[n++] = {int64_t(slot_), 1.0f};
            return n;
        }
        if (slot_ <= 0 || slot_ + step <= open - step || slot_ > close) slot_ = open;   // (a stall: a new grid)
        int n = 0;
        while (n < kMost && slot_ + step <= close) {
            slot_ += step;
            // (just before the window, which had moved on a little since the last: where it begins. Left out, the
            // picture before stayed for two slots. In the last 0.4 ms the frame's own, which is made already)
            const double t = std::max((slot_ - open) / period_, 0.0);
            out[n++] = {int64_t(slot_), ahead_ <= 0 && close - slot_ < 400 ? 1.0f : float(t + ahead_ / period_)};
        }
        return n;
    }

    // What making one picture took (us), and what came before a frame's first (the pairing): a rise counts at once, a
    // fall slowly. A frame's time at most: a stall (a menu over the game, the system) is not what a picture costs.
    void Cost(double us) { Follow(cost_, us); }
    void Before(double us) { Follow(before_, us); }
    // What drawing the frame itself took, on the thread that makes the pictures too: they get what it leaves.
    void Draw(double us) {
        Follow(draw_, us);
        if (own_ && !div_) Follow(cost_, us);
    }
    // The frame's own picture is one of those shown (src/native_fps.c: the first drawn by the game itself, the others
    // extra, and those there is no time for left out), not one besides them (a replay, all of them made after it).
    void Own(bool on) { own_ = on; }
    // What the game's tick took before its drawing, on the thread that walks the pictures.
    void Logic(double us) { Follow(logic_, us); }
    // With a render thread: what one picture took on it, beside the game's thread (Cost and Draw are that one's then).
    void Render(double us) { Follow(render_, us); }
    double render() const { return render_; }
    // the most replays a frame has at this rate
    int most() const { return most_; }

    double period() const { return period_; }
    double lead() const { return lead_; }
    double open() const { return tick_ + lead_; }   // when this frame's window opened (its first picture)
    // how long after it was drawn a frame's own place is shown
    double delay() const { return lead_ + period_ - ahead_; }
    double cost() const { return cost_; }
    double draw() const { return draw_; }
    int divide() const { return div_; }

private:
    // The grid's step: the display's period, or each second, third... slot when the pictures would not fit in a
    // frame's time (two thirds of it, less when the frame's own drawing leaves less). Down after 8 such frames, back
    // up after two seconds that would have held more.
    double Step(double rate) {
        // Never longer than a frame: then none between (0).
        const double base = 1e6 / std::max(rate, 30.0);
        // (with none between, nothing measures what one costs: tried again after 5 s, then 10, 20... a minute at most,
        // as each try can make the game late)
        if (!div_ && (!own_ || render_ > 0) && !up_ && ++idle_ >= wait_) {
            if (!own_) cost_ = std::min(cost_, period_ * 0.25);
            render_ = std::min(render_, period_ * 0.25);
            fresh_ = true;
            idle_ = 0;
            trying_ = 600;
            wait_ = std::min(wait_ * 2, 3600);
        } else if (trying_ > 0 && --trying_ == 0) {
            wait_ = 300;   // (it held)
        }
        // (by the game's own rate, 60 or 30, not the time measured: a game these pictures slowed down would seem to
        // have more time for them, and stay slow)
        const double frame = period_ > 30000 ? period_ : std::min(period_, 1e6 / 60);
        const double left = std::min(frame * 0.66, frame * 0.9 - draw_);
        const double room = std::clamp(left / std::max(cost_, 1.0), 0.0, double(kMost));
        int need = 1;
        if (own_) {
            // (the frame with the most: at 144 every other has three. Its first is the game's own, in draw_. Each of
            // the two threads has the frame's time to itself)
            const auto fits = [&](double step) {
                const double most = std::ceil(period_ / step - 0.05);
                return most <= kMost && std::max(logic_ + draw_ + (most - 1) * cost_, most * render_) <= frame * 0.9;
            };
            while (base * need <= period_ && !fits(base * need)) need++;
            // (every second at 120 is one a frame: none between, so none measured. As 0 it is tried again; it stayed)
            if (need > 1 && std::ceil(period_ / (base * need) - 0.05) <= 1) need = int(period_ / base) + 1;
        } else {
            while (period_ / (base * need) > room + 0.01 && base * need <= period_) need++;
        }
        if (base * need > period_) need = 0;
        if (fresh_) {   // another rate of the game's: at once
            div_ = need;
            down_ = up_ = 0;
            fresh_ = false;
            if (!div_) idle_ = trying_ = 0;   // (a try that did not hold: the next one later)
        }
        const auto slower = [](int a, int b) { return b && (!a || a > b); };   // (0 the slowest)
        if (slower(need, div_)) {
            up_ = 0;
            if (++down_ >= (trying_ && !need ? 3 : 8)) { div_ = need; down_ = 0; }
            if (!div_) idle_ = trying_ = 0;
        } else if (need != div_) {
            down_ = 0;
            if (++up_ >= 120) { div_ = need; up_ = 0; }
        } else {
            down_ = up_ = 0;
        }
        most_ = div_ ? std::min(int(std::ceil(period_ / (base * div_))), kMost) : 0;
        return base * div_;
    }
    void Follow(double& v, double us) {
        us = std::min(us, period_);
        // (Own: near the mean, as a slow picture now and then only has one left out after it. Taken as below, one in
        // ten at three times the rest counted as if all took half as long again, and the rate was halved for it.)
        if (own_) v += (us - v) * (us > v ? 0.1 : 0.05);
        else v += (us - v) * (us > v ? 0.25 : 0.02);
    }

    double last_ = 0;
    double tick_ = 0;             // this frame on the frames' own clock
    double period_ = 1e6 / 60;    // between two
    double slot_ = 0;             // the last picture's
    double lead_ = 0, late_ = 0;
    double ahead_ = 0, want_ahead_ = 0;   // us
    double cost_ = 1000, before_ = 0, draw_ = 0, logic_ = 0, render_ = 0;
    bool own_ = false;
    int off_ = 0, div_ = 1, down_ = 0, up_ = 0, most_ = 0;
    int settle_ = 0, idle_ = 0, wait_ = 300, trying_ = 0;
    bool fresh_ = false;
};

}  // namespace gpu
