// SPDX-License-Identifier: AGPL-3.0-or-later
// MS-30 Synth sound engine. Plain C++17 with no dependencies, so the same file can go into
// the plugin and into firmware.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ms30 {

enum Knob { W1, PW, O1, W2, PT2, O2, M1, M2, TUNE, GLIDE, FML, FME, HPL, HPE, LPL, LPE, SHAPE, RATE,
            E1D, E1A, E1R, E2H, E2A, E2D, E2S, E2R, XLEV, XLO, XHI, XADJ, XTHR, HPQ, LPQ, VOL, HP, LP, NUM_KNOBS };
enum In  { I_MOD, I_FM, I_HI, I_LO, I_GAIN, I_EXT, I_CV12, I_CV2, I_TRIG, I_TRIG1, I_SHIN, I_CLOCK, I_VCAIN, I_VCACV, I_XIN, NUM_IN };
enum Out { O_OUT, O_NOTE, O_GATE, O_PHONES, O_TRI, O_SQUARE, O_ENV1, O_INV1, O_INV2, O_PINK, O_WHITE, O_SHOUT, O_VCAOUT, O_TOUCH, O_TAP, O_AMP, O_BAND, O_PITCH, O_FOLLOW, O_PULSE, NUM_OUT };

// Settings that are not knobs on the hardware panel
struct Extras {
    bool sync = false;        // oscillator 1 restarts oscillator 2
    float sub = 0;            // square one octave below oscillator 1
    float drive = 0;          // gain into the filters
    float drift = 0.25f;      // slow random detune
    float velocity = 0.5f;    // how much playing strength changes level and brightness
    float bendRange = 2;      // semitones
    int priority = 0;         // 0 last note, 1 lowest, 2 highest
    bool legato = false;      // true: overlapping notes do not restart the envelopes
    float lfoSyncHz = 0;      // above 0: the LFO runs at this rate, locked to the host tempo
};

// Halfband low pass used to step the oversampled signal down
template <int N> struct Halfband {
    double h[N] {}, z[2 * N] {};
    int pos = 0;
    Halfband() {
        const double pi = 3.14159265358979323846, beta = 8.0;
        auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        const int m = (N - 1) / 2;
        double sum = 0;
        for (int i = 0; i < N; ++i) {
            const int n = i - m;
            const double sinc = n == 0 ? 0.5 : std::sin(pi * n * 0.5) / (pi * n), r = double(n) / m;
            h[i] = sinc * i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / i0(beta);
            sum += h[i];
        }
        for (double& v : h) v /= sum;
    }
    void push(double x) { z[pos] = z[pos + N] = x; pos = (pos + 1) % N; }
    double read() const { double y = 0; const double* p = z + pos; for (int i = 0; i < N; ++i) y += h[i] * p[i]; return y; }
    void reset() { std::memset(z, 0, sizeof z); pos = 0; }
};

// Sallen-Key filter in the style of the Korg 35: two one-pole stages with positive feedback
// through a clipper that is a little lopsided. k = 2 is where it starts to sing on its own.
struct K35 {
    double s1 = 0, s2 = 0, bp = 0;
    static double clip(double u, double& slope) {
        const double a = u >= 0 ? 1.2 : 0.95, t = std::tanh(u / a);
        slope = 1 - t * t;
        return a * t;
    }
    double run(double x, double g, double k, bool high) {
        const double G = 1 / (1 + g), A = G * (G * (g * x + s1) - s2), B = G * G * g;
        double y = bp, slope = 1;
        for (int i = 0; i < 3; ++i) { const double f = clip(k * y, slope); y -= (y - A - B * f) / (1 - B * k * slope); }
        const double fb = clip(k * y, slope), v1 = G * (g * (x + fb) + s1), v2 = G * (g * v1 + s2);
        s1 = 2 * v1 - s1;
        s2 = 2 * v2 - s2;
        bp = v1 - v2;
        return high ? x - v2 - 2 * bp + fb : v2;
    }
    void reset() { s1 = s2 = bp = 0; }
};

class Engine {
public:
    static constexpr int OS = 4;

    std::atomic<float> knob[NUM_KNOBS];
    std::atomic<int> patch[NUM_IN];   // which output feeds each input, -1 for none
    std::atomic<float> leds[4];       // LFO, input peak, pulse, gate
    Extras extra;

    Engine() {
        for (auto& k : knob) k = 0;
        for (auto& p : patch) p = -1;
        for (auto& l : leds) l = 0;
        prepare(48000);
    }

    void prepare(double sampleRate) {
        sr = sampleRate;
        fs = sr * OS;
        jump = true;
        hp.reset(); lpf.reset(); d1.reset(); d2.reset();
        std::memset(O, 0, sizeof O);
        lfo = ph1 = ph2 = phSub = 0;
        env1 = env1t = env2 = hold = 0;
        env1on = false; env2stage = 1; g1 = g2 = false;
        dc = b1 = b2 = follow = pv = 0; zc = false; period = 0;
        allNotesOff();
    }

    // Delay added by the step-down filters, in samples at the host rate
    static int latencySamples() { return int(std::lround((23 - 1) / 2.0 / 4 + (95 - 1) / 2.0 / 2)); }

    void noteOn(int note, float vel) {
        removeNote(note);
        const bool wasHeld = count > 0 || sustainedNote >= 0;
        if (count < 128) held[count++] = note;
        sustainedNote = -1;
        velocity = vel;
        const int before = current;
        current = pick();
        if (!extra.legato && (wasHeld ? current != before : g2)) retrigger = OS * 8;
    }
    void noteOff(int note) {
        if (!removeNote(note)) return;
        if (count > 0) current = pick();
        else if (pedal) sustainedNote = current;
    }
    void sustain(bool down) { pedal = down; if (!down) sustainedNote = -1; }
    void pitchBend(float minusOneToOne) { bend = minusOneToOne; }
    void modWheel(float v) { wheel = v; }
    void touchStrip(float volts, bool touched) { touch = volts; tap = touched; }
    void allNotesOff() { count = 0; sustainedNote = -1; pedal = false; retrigger = 0; }

    // out: mono. ext: outside sound for the signal processor, may be null
    void process(float* out, const float* ext, int n) {
        for (int i = 0; i < NUM_IN; ++i) { const int s = patch[i].load(std::memory_order_relaxed); pc[i] = s >= 0 && s < NUM_OUT ? s : -1; }
        for (int i = 0; i < n; ++i) {
            if ((tick++ & 15) == 0) control();
            seed = seed * 1664525u + 1013904223u;
            const double wn = seed / 2147483648.0 - 1;
            pink[0] = .99765 * pink[0] + wn * .099046;
            pink[1] = .963 * pink[1] + wn * .2965164;
            pink[2] = .57 * pink[2] + wn * 1.0526913;
            const double pk = (pink[0] + pink[1] + pink[2] + wn * .1848) * .22;
            const double xin = ext ? ext[i] : 0.0;
            for (int j = 0; j < OS; ++j) {
                d1.push(core(wn, pk, xin));
                if (j & 1) d2.push(d1.read());
            }
            out[i] = float(d2.read());
        }
        leds[0] = O[O_SQUARE] > 1 ? 1.f : 0.f;
        leds[1] = peak > .3 ? 1.f : 0.f;
        leds[2] = O[O_PULSE] < 1 ? 1.f : 0.f;
        leds[3] = g2 ? 1.f : 0.f;
    }

private:
    double sr = 48000, fs = 192000;
    double p[NUM_KNOBS] {};
    double O[NUM_OUT] {};
    bool jump = true;
    int pc[NUM_IN] {};
    unsigned tick = 0;
    uint32_t seed = 12345;
    double pink[3] {};
    K35 hp, lpf;
    Halfband<23> d1;
    Halfband<95> d2;

    int held[128] {}, count = 0, current = 48, sustainedNote = -1, retrigger = 0;
    bool pedal = false;
    float velocity = 0.8f, bend = 0, wheel = 0, touch = 0;
    bool tap = false;

    double cv = 1, ph1 = 0, ph2 = 0, phSub = 0, lfo = 0;
    double env1 = 0, env1t = 0, env2 = 0, hold = 0;
    bool env1on = false, g1 = false, g2 = false, ck = false, zc = false;
    int env2stage = 1;
    double sh = 0, dc = 0, b1 = 0, b2 = 0, follow = 0, pv = 0, peak = 0;
    long period = 0;
    double drift1 = 0, drift2 = 0, driftTo1 = 0, driftTo2 = 0;

    // values worked out from the knobs every 16 samples
    struct {
        int w1, w2; double pw, r1, r2, tune, gk, fmL, fmE, m1, m2, hz, lz, hL, hE, lL, lE, hk, lk, lr, shape, width,
        delay1, a1, k1, holdTime, a2, k2, sus, k3, xg, kl, kh, adj, th, vol, velGain, velBright, drive, sub, bend, efUp, efDown;
    } c {};

    bool removeNote(int note) {
        for (int i = 0; i < count; ++i)
            if (held[i] == note) { std::memmove(held + i, held + i + 1, sizeof(int) * size_t(count - i - 1)); --count; return true; }
        return false;
    }
    int pick() const {
        int best = held[count - 1];
        if (extra.priority == 1) for (int i = 0; i < count; ++i) best = std::min(best, held[i]);
        if (extra.priority == 2) for (int i = 0; i < count; ++i) best = std::max(best, held[i]);
        return best;
    }

    void control() {
        const double ks = jump ? 1.0 : 1 - std::exp(-16 / (sr * .012));
        for (int i = 0; i < NUM_KNOBS; ++i) p[i] += (double(knob[i].load(std::memory_order_relaxed)) - p[i]) * ks;
        jump = false;
        const double T = 1 / fs;
        auto sq = [](double x) { return x * x; };
        auto tm = [](double x) { return .001 * std::pow(10000.0, x); };
        auto st = [this](int i) { return int(std::lround(knob[i].load(std::memory_order_relaxed) * 3)); };
        if ((tick & 4095) == 1) {
            seed = seed * 1664525u + 1013904223u; driftTo1 = seed / 2147483648.0 - 1;
            seed = seed * 1664525u + 1013904223u; driftTo2 = seed / 2147483648.0 - 1;
        }
        drift1 += (driftTo1 - drift1) * .004;
        drift2 += (driftTo2 - drift2) * .004;
        const double cents = extra.drift * 6.0;
        c.w1 = st(W1); c.w2 = st(W2);
        c.pw = .5 - .488 * p[PW];
        c.r1 = 65.406 * std::pow(2.0, st(O1) - 2 + drift1 * cents / 1200);
        c.r2 = 65.406 * std::pow(2.0, st(O2) - 1 + (p[PT2] * 2 - 1) + drift2 * cents / 1200);
        c.tune = std::pow(2.0, (p[TUNE] * 4 - 2) / 12);
        c.gk = p[GLIDE] < .01 ? 1.0 : 1 - std::exp(-T / (.6 * sq(p[GLIDE])));
        c.fmL = sq(p[FML]) * .6; c.fmE = sq(p[FME]) * .6;
        c.m1 = p[M1] * .5; c.m2 = p[M2] * .5;
        c.hz = 30 * std::pow(2.0, p[HP] * 8.6);
        c.lz = 40 * std::pow(2.0, p[LP] * 8.7);
        c.hL = sq(p[HPL]) * 1.2; c.hE = sq(p[HPE]) * 1.2; c.lL = sq(p[LPL]) * 1.2; c.lE = sq(p[LPE]) * 1.2;
        c.hk = p[HPQ] * 2.35; c.lk = p[LPQ] * 2.35;
        c.lr = extra.lfoSyncHz > 0 ? extra.lfoSyncHz : .08 * std::pow(2.0, p[RATE] * 8.2);
        c.shape = .01 + .98 * p[SHAPE]; c.width = .03 + .94 * p[SHAPE];
        c.delay1 = p[E1D] < .02 ? 0 : tm(p[E1D]) * .6;
        c.a1 = T / tm(p[E1A]);
        c.k1 = 1 - std::exp(-3 * T / tm(p[E1R]));
        c.holdTime = p[E2H] < .02 ? 0 : tm(p[E2H]);
        c.a2 = T / tm(p[E2A]);
        c.k2 = 1 - std::exp(-3 * T / tm(p[E2D]));
        c.sus = p[E2S];
        c.k3 = 1 - std::exp(-3 * T / tm(p[E2R]));
        c.xg = 60 * std::pow(p[XLEV], 3.0);
        const double tau = 2 * 3.14159265358979323846;
        c.kl = 1 - std::exp(-tau * T * (50 * std::pow(2.0, p[XLO] * 6)));
        c.kh = 1 - std::exp(-tau * T * (100 * std::pow(2.0, p[XHI] * 6)));
        c.adj = std::pow(2.0, p[XADJ] * 2 - 1);
        c.th = .05 + 4.5 * p[XTHR];
        c.vol = 1.2 * sq(p[VOL]);
        c.velGain = 1 - extra.velocity * (1 - velocity);
        c.velBright = extra.velocity * (velocity - 0.8) * 1.5;
        c.drive = 1 + 5 * sq(extra.drive);
        c.sub = extra.sub * .5;
        c.bend = std::pow(2.0, bend * extra.bendRange / 12);
        c.efUp = 1 - std::exp(-T / .005);
        c.efDown = 1 - std::exp(-T / .05);
    }

    // Corrections that round off the steps and corners, which keeps the high notes clean
    static double blep(double t, double d) {
        if (t < d) { t /= d; return t + t - t * t - 1; }
        if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; }
        return 0;
    }
    static double blamp(double t, double d) {
        if (t < d) { t = t / d - 1; return -t * t * t / 3; }
        if (t > 1 - d) { t = (t - 1) / d + 1; return t * t * t / 3; }
        return 0;
    }
    static double pulse(double ph, double d, double w) {
        double v = ph < w ? 1 : -1, q = ph - w;
        if (q < 0) q += 1;
        return v + blep(ph, d) - blep(q, d);
    }
    static double triangle(double ph, double d) {
        double q = ph + .5;
        if (q >= 1) q -= 1;
        return 4 * std::fabs(ph - .5) - 1 - 4 * d * blamp(ph, d) + 4 * d * blamp(q, d);
    }

    double core(double wn, double pk, double xin) {
        const double T = 1 / fs;
        auto q = [this](int i, double d) { return pc[i] < 0 ? d : O[pc[i]]; };
        auto patched = [this](int i) { return pc[i] >= 0; };

        // modulation generator
        lfo += c.lr * T;
        if (lfo >= 1) lfo -= 1;
        const double tri = lfo < c.shape ? lfo / c.shape * 10 - 5 : 5 - (lfo - c.shape) / (1 - c.shape) * 10;
        const double rec = lfo < c.width ? 5 : 0;

        // keyboard: pitch is 1 at C2 and doubles each octave; gate is true while a key is down
        const bool down = count > 0 || sustainedNote >= 0;
        const double note = std::pow(2.0, (current - 36) / 12.0);
        cv += (note - cv) * c.gk;
        bool key = down;
        if (retrigger > 0) { --retrigger; key = false; }
        const double cvA = std::max(.02, q(I_CV12, cv * c.bend)), cvB = std::max(.02, q(I_CV2, cvA));

        // oscillators
        const double mod = q(I_MOD, tri);
        const double fmv = mod * c.fmL + q(I_FM, env1 * 5) * c.fmE + wheel * std::sin(lfo * 6.283185307179586) * .06;
        const double fm = std::pow(2.0, std::clamp(fmv, -8.0, 8.0)) * c.tune, mx = fs * .2;
        const double f1 = std::min(mx, cvA * c.r1 * fm) * T, f2 = std::min(mx, cvB * c.r2 * fm) * T;
        ph1 += f1;
        const bool wrapped = ph1 >= 1;
        if (wrapped) ph1 -= 1;
        ph2 += f2;
        ph2 -= std::floor(ph2);
        if (wrapped && extra.sync) ph2 = ph1 * (f2 / f1);
        ph2 -= std::floor(ph2);
        phSub += f1 * .5;
        phSub -= std::floor(phSub);

        double s1, s2;
        switch (c.w1) {
            case 0: s1 = triangle(ph1, f1); break;
            case 1: s1 = 1 - 2 * ph1 + blep(ph1, f1); break;
            case 2: s1 = pulse(ph1, f1, std::max(c.pw, .004)) - (2 * c.pw - 1); break;
            default: s1 = wn; break;
        }
        switch (c.w2) {
            case 0: s2 = 1 - 2 * ph2 + blep(ph2, f2); break;
            case 1: s2 = pulse(ph2, f2, .5); break;
            case 2: s2 = pulse(ph2, f2, .12) + .76; break;
            default: s2 = pulse(ph1, f1, .5) * pulse(ph2, f2, .5); break;
        }
        const double sub = c.sub > 0 ? pulse(phSub, f1 * .5, .5) * c.sub : 0;

        // envelopes
        const bool t2 = patched(I_TRIG) ? O[pc[I_TRIG]] < 1.5 : key;
        const bool t1 = patched(I_TRIG1) ? O[pc[I_TRIG1]] < 1.5 : t2;
        if (t1 && !g1) { env1t = 0; env1on = true; }
        g1 = t1;
        if (t1) { if (env1on) { env1t += T; if (env1t >= c.delay1) env1 = std::min(1.0, env1 + c.a1); } }
        else { env1on = false; env1 -= env1 * c.k1; }
        if (t2) { if (!g2) env2stage = 1; hold = c.holdTime; } else if (hold > 0) hold -= T;
        const bool on = t2 || hold > 0;
        g2 = t2;
        if (on) {
            if (env2stage == 1) { env2 += c.a2; if (env2 >= 1) { env2 = 1; env2stage = 2; } }
            else env2 += (c.sus - env2) * c.k2;
        } else { env2 -= env2 * c.k3; env2stage = 1; }
        const double E2 = env2 * 5;

        // filters and amplifier
        double a = (s1 * c.m1 + s2 * c.m2 + sub + wn * .0008 + (patched(I_EXT) ? q(I_EXT, 0) / 5 : 0)) * c.drive;
        const double top = std::min(21000.0, fs * .45);
        const double hzH = std::min(top, c.hz * std::pow(2.0, std::clamp(mod * c.hL + q(I_HI, E2) * c.hE, -6.0, 8.0)));
        const double hzL = std::min(top, c.lz * std::pow(2.0, std::clamp(mod * c.lL + q(I_LO, E2) * c.lE + c.velBright, -9.0, 8.0)));
        const double pi = 3.14159265358979323846;
        a = hp.run(a, std::tan(pi * hzH / fs), c.hk, true);
        a = lpf.run(a, std::tan(pi * hzL / fs), c.lk, false);
        const double am = std::clamp(env2 + (patched(I_GAIN) ? q(I_GAIN, 0) / 5 : 0), 0.0, 1.0);
        a *= am * c.velGain * .7;
        dc += (a - dc) * 15 * T;
        a = std::tanh((a - dc) * 1.4);
        const double y = a * c.vol;

        // sample and hold, and the second amplifier
        const bool clk = patched(I_CLOCK) && q(I_CLOCK, 0) < 1.5;
        if (clk && !ck) sh = q(I_SHIN, 0);
        ck = clk;
        const double va = q(I_VCAIN, 0) * std::clamp(q(I_VCACV, env1 * 5) / 5, 0.0, 1.0);

        // external signal processor
        const double xs = patched(I_XIN) ? q(I_XIN, 0) / 5 : xin;
        const double amp = std::clamp(xs * c.xg, -1.0, 1.0);
        b1 += (amp - b1) * c.kl;
        b2 += (amp - b1 - b2) * c.kh;
        const double bd = b2;
        ++period;
        if (!zc && bd > .02) {
            zc = true;
            const double f = fs / double(period);
            if (f > 25 && f < 4000) pv += (f / 65.406 * c.adj - pv) * .35;
            period = 0;
        } else if (bd < -.02) zc = false;
        const double r = std::fabs(amp);
        follow += (r - follow) * (r > follow ? c.efUp : c.efDown);
        const double fo = follow * 7;

        // patch outputs, read by the inputs on the next step
        O[O_OUT] = O[O_PHONES] = a * 5;
        O[O_NOTE] = cv; O[O_GATE] = down ? 0 : 5; O[O_TRI] = tri; O[O_SQUARE] = rec;
        O[O_ENV1] = env1 * 5; O[O_INV1] = 5 - env1 * 5; O[O_INV2] = -E2;
        O[O_PINK] = pk * 5; O[O_WHITE] = wn * 5; O[O_SHOUT] = sh; O[O_VCAOUT] = va;
        O[O_TOUCH] = touch; O[O_TAP] = tap ? 0 : 5; O[O_AMP] = amp * 5; O[O_BAND] = bd * 5;
        O[O_PITCH] = std::min(10.0, pv); O[O_FOLLOW] = std::min(5.0, fo); O[O_PULSE] = fo > c.th ? 0 : 5;
        peak = std::max(r > .98 ? 1.0 : 0.0, peak * .99998);
        return y;
    }
};

} // namespace ms30
