// Checks on the engine, and a short demo. Build: g++ -O2 -std=c++17 test_engine.cpp
#include "../engine/ms30_engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
using namespace ms30;

static int fails = 0;
static void check(bool ok, const std::string& what) { printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str()); fails += !ok; }

static void plain(Engine& e) {
    for (auto& p : e.patch) p = -1;
    const float v[NUM_KNOBS] = {1.f/3,0,2.f/3, 0,.5f,1.f/3, 1,0,.5f,0,0,0, 0,0,0,0, .5f,.7f, 0,0,.3f, 0,.1f,.6f,1,.35f, .35f,0,.6f,.5f,.15f, 0,0,.72f,0,1};
    for (int i = 0; i < NUM_KNOBS; ++i) e.knob[i] = v[i];
    e.extra = Extras{};
    e.extra.drift = 0;
}
static std::vector<float> run(Engine& e, double sec, double sr) {
    std::vector<float> o(size_t(sec * sr));
    for (size_t i = 0; i < o.size(); i += 64) e.process(o.data() + i, nullptr, int(std::min<size_t>(64, o.size() - i)));
    return o;
}
static double rms(const std::vector<float>& a, size_t from = 0) { double s = 0; for (size_t i = from; i < a.size(); ++i) s += double(a[i]) * a[i]; return std::sqrt(s / (a.size() - from)); }
static double power(const std::vector<float>& a, size_t from, size_t n, double f, double sr) {
    double re = 0, im = 0;
    for (size_t i = 0; i < n; ++i) { const double w = .5 - .5 * std::cos(6.283185307 * i / n); re += a[from+i] * w * std::cos(6.283185307 * f * i / sr); im += a[from+i] * w * std::sin(6.283185307 * f * i / sr); }
    return (re*re + im*im) / (double(n) * n);
}
static double pitch(const std::vector<float>& a, size_t from, double sr) {
    double first = -1, last = 0; int n = 0; bool armed = false;
    for (size_t i = from + 1; i < a.size(); ++i) {
        if (a[i] < -.05) armed = true;
        if (armed && a[i-1] < 0 && a[i] >= 0) { const double t = i - 1 + -a[i-1] / (a[i] - a[i-1]); if (first < 0) first = t; else ++n; last = t; armed = false; }
    }
    return n ? n * sr / (last - first) : 0;
}

static void wav(const char* path, const std::vector<float>& a, int sr) {
    FILE* f = fopen(path, "wb");
    auto u32 = [f](uint32_t v) { fwrite(&v, 4, 1, f); }; auto u16 = [f](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); u32(36 + uint32_t(a.size()) * 2); fwrite("WAVEfmt ", 1, 8, f);
    u32(16); u16(1); u16(1); u32(sr); u32(sr * 2); u16(2); u16(16); fwrite("data", 1, 4, f); u32(uint32_t(a.size()) * 2);
    for (float v : a) u16(uint16_t(int16_t(std::lround(std::clamp(v, -1.f, 1.f) * 32000))));
    fclose(f);
}

int main(int argc, char** argv) {
    static Engine e;
    for (double sr : {44100.0, 48000.0, 96000.0}) {
        e.prepare(sr); plain(e);
        e.noteOn(57, 1);                     // A3 on the keys, 8 foot setting, is 220 Hz
        auto o = run(e, 1.5, sr);
        const double f = pitch(o, size_t(sr * .5), sr);
        check(std::fabs(f - 220) < 0.5, "pitch at " + std::to_string(int(sr)) + " Hz: " + std::to_string(f));
        check(rms(o, size_t(sr * .5)) > .05, "makes sound");
        e.noteOff(57); o = run(e, 1.5, sr);
        check(rms(o, size_t(sr)) < 1e-3, "goes quiet after the key is let go");
    }
    const double sr = 48000;
    e.prepare(sr); plain(e); e.noteOn(57, 1); e.pitchBend(1);
    { auto o = run(e, 1.0, sr); const double f = pitch(o, size_t(sr * .5), sr); check(std::fabs(f - 220 * std::pow(2, 2 / 12.0)) < 0.8, "bend up two semitones: " + std::to_string(f)); e.pitchBend(0); }
    // note priority
    for (int pr = 0; pr < 3; ++pr) {
        e.prepare(sr); plain(e); e.extra.priority = pr;
        e.noteOn(57, 1); e.noteOn(64, 1); e.noteOn(52, 1);
        auto o = run(e, 1.0, sr); const double f = pitch(o, size_t(sr * .5), sr);
        const int want = pr == 0 ? 52 : pr == 1 ? 52 : 64;
        check(std::fabs(f / (220 * std::pow(2, (want - 57) / 12.0)) - 1) < .01, "note priority " + std::to_string(pr) + ": " + std::to_string(f));
    }
    // velocity
    { double a[2]; int k = 0; for (float vel : {0.2f, 1.f}) { e.prepare(sr); plain(e); e.extra.velocity = 1; e.noteOn(57, vel); a[k++] = rms(run(e, .5, sr), 4800); } check(a[1] > a[0] * 2, "harder playing is louder"); }
    // filter singing on its own, and staying bounded with everything turned up
    { e.prepare(sr); plain(e); e.knob[M1] = 0; e.knob[LPQ] = 1; e.knob[LP] = .45f; e.noteOn(48, 1); auto o = run(e, 2, sr);
      check(rms(o, size_t(sr)) > .05, "low pass whistles at full peak, " + std::to_string(pitch(o, size_t(sr), sr)) + " Hz"); }
    { uint32_t r = 7; bool ok = true; e.prepare(sr); plain(e);
      for (int t = 0; t < 400; ++t) {
          for (int i = 0; i < NUM_KNOBS; ++i) { r = r * 1664525u + 1013904223u; e.knob[i] = (r >> 24) / 255.f; }
          for (int i = 0; i < NUM_IN; ++i) { r = r * 1664525u + 1013904223u; e.patch[i] = int(r >> 24) % (NUM_OUT + 8) - 4; }
          r = r * 1664525u + 1013904223u; e.extra.drive = (r >> 24) / 255.f; e.extra.sync = r & 1; e.extra.sub = (r >> 16 & 255) / 255.f;
          r = r * 1664525u + 1013904223u; const int n = 24 + (r >> 24) % 72;
          e.noteOn(n, .8f); for (float v : run(e, .05, sr)) ok &= std::isfinite(v) && std::fabs(v) < 3; if (r & 2) e.noteOff(n);
      }
      check(ok, "400 random patches stay finite and in range"); }
    // aliasing on a high note: strongest tone that is not a harmonic, compared with the fundamental
    for (int w : {0, 1}) {
        e.prepare(sr); plain(e); e.knob[W1] = w / 3.f; e.knob[VOL] = .4f; e.noteOn(105, 1);
        auto o = run(e, 1.5, sr); const double f0 = 3520, fund = power(o, 24000, 32768, f0, sr); double worst = 0, at = 0;
        for (double f = 100; f < 16000; f += 7) { const double m = std::fmod(f, f0); if (std::min(m, f0 - m) < 60) continue; const double p = power(o, 24000, 32768, f, sr); if (p > worst) { worst = p; at = f; } }
        const double db = 10 * std::log10(worst / fund);
        check(db < -50, std::string(w ? "saw" : "triangle") + " at 3.5 kHz, worst stray tone " + std::to_string(db) + " dB at " + std::to_string(at));
    }
    { e.prepare(sr); plain(e); e.noteOn(57, 1); auto t0 = std::chrono::steady_clock::now(); run(e, 10, sr);
      const double used = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); printf("      one core: %.1f%% of real time\n", used * 10); }

    // ---- demo: five sounds played from the engine ----
    if (argc > 1) {
        std::vector<float> demo;
        auto set = [&](std::initializer_list<std::pair<int, float>> l) { for (auto& p : l) e.knob[p.first] = p.second; };
        auto phrase = [&](std::function<void()> setup, std::vector<std::pair<int, double>> notes, double tail, bool slur) {
            e.prepare(sr); plain(e); setup();
            for (size_t i = 0; i < notes.size(); ++i) {
                const int n = notes[i].first; const double len = notes[i].second;
                e.noteOn(n, i % 2 ? .75f : .95f);
                auto a = run(e, len * (slur ? 1.0 : .7), sr); demo.insert(demo.end(), a.begin(), a.end());
                e.noteOff(n);
                if (!slur) { a = run(e, len * .3, sr); demo.insert(demo.end(), a.begin(), a.end()); }
            }
            auto a = run(e, tail, sr); demo.insert(demo.end(), a.begin(), a.end());
            a = run(e, .35, sr); for (size_t i = 0; i < a.size(); ++i) a[i] *= 0; demo.insert(demo.end(), a.begin(), a.end());
        };
        // 1 scream lead
        phrase([&]{ set({{W1,1.f/3},{M2,.8f},{W2,0},{PT2,.504f},{O2,1.f/3},{GLIDE,.25f},{LP,.42f},{LPQ,.82f},{LPE,.75f},{E2A,.05f},{E2D,.62f},{E2S,.35f},{HP,.2f},{HPQ,.45f}}); e.extra.drive = .25f; e.extra.drift = .3f; },
               {{45,.45},{45,.22},{57,.22},{48,.45},{52,.45},{50,.3},{43,.3},{45,1.1}}, .7, false);
        // 2 rubber bass
        phrase([&]{ set({{W1,2.f/3},{PW,.2f},{O1,1.f/3},{M2,.7f},{O2,0},{LP,.2f},{LPQ,.62f},{LPE,.82f},{E2A,0},{E2D,.52f},{E2S,.12f},{E2R,.3f}}); e.extra.sub = .4f; },
               {{36,.25},{36,.25},{48,.25},{36,.25},{39,.25},{36,.25},{43,.25},{46,.25},{36,.25},{36,.25},{48,.25},{36,.25},{41,.25},{43,.25},{39,.25},{34,.25}}, .4, false);
        // 3 oscillator sync sweep
        phrase([&]{ set({{M1,0},{M2,1},{W2,0},{O1,1.f/3},{O2,2.f/3},{PT2,.9f},{LP,.85f},{LPQ,.2f},{E2S,1},{FME,0}}); e.extra.sync = true; e.extra.drive = .2f; e.patch[I_FM] = -1;
                    e.knob[GLIDE] = .2f; }, {{40,.8},{43,.8},{45,1.4}}, .4, true);
        // 4 flute with vibrato
        phrase([&]{ set({{W1,0},{M2,0},{FML,.17f},{RATE,.72f},{E1D,.7f},{E1A,.75f},{E2A,.45f},{E2R,.45f},{LP,.6f},{HP,.25f}}); e.patch[I_VCAIN] = O_TRI; e.patch[I_MOD] = O_VCAOUT; },
               {{64,1.6},{67,.5},{69,1.8}}, .8, false);
        // 5 whistling filter as a kick
        phrase([&]{ set({{W1,0},{O1,0},{M1,.3f},{M2,0},{LP,.1f},{LPQ,.97f},{LPE,.72f},{E2A,0},{E2D,.5f},{E2S,0},{E2R,.5f},{VOL,.95f}}); },
               {{36,.5},{36,.5},{36,.5},{36,.5},{36,.5},{36,.25},{36,.25},{36,.5}}, .5, false);
        float pk = 0; for (float v : demo) pk = std::max(pk, std::fabs(v));
        for (float& v : demo) v *= .89f / pk;
        wav(argv[1], demo, int(sr));
        printf("demo %.1f s, peak before levelling %.2f\n", demo.size() / sr, pk);
    }
    printf("%d failed\n", fails);
    return fails ? 1 : 0;
}
