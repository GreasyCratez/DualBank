// Offline validation of the DualBank 2 engine and the sidechain bus. Native build, no MPC needed:
//   g++ -std=c++17 -O2 -Wall -Wextra -I../src dsp_test.cpp -o dsp_test && ./dsp_test
// Every check prints PASS/FAIL with the measured number; the exit code is the number of failures.
#include "dualbank_engine.h"
#include "scbus.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>

using namespace dualbank;

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* name, const char* fmt, double v)
{
    char buf[160];
    std::snprintf(buf, sizeof buf, fmt, v);
    std::printf("%s  %-46s %s\n", ok ? "PASS" : "FAIL", name, buf);
    (ok ? g_pass : g_fail)++;
}

constexpr float FS = 44100.0f;

// Plain filter test setup: no drive colour, no noise, VCA open, filter 2 nulled with its own correction (BP - BP).
static Params cleanParams()
{
    Params p;
    p.channels = 0; p.limiter = false; p.asym = 0.0f; p.hiss = 0.0f; p.drift = 0.0f; p.noise = 0.0f;
    p.vcaMode = 0; p.mix = 100.0f; p.engine = 0; p.input = 5.0f;
    p.reso[0] = p.reso[1] = 0.0f;
    p.lbh[1] = 0.0f; p.corr[1] = -5.0f;           // filter 2 output = 0
    p.parSer = 0.0f;
    return p;
}
static float knobForHz(float hz) { return std::log2(hz / kFloorHz) / (kFreqOctaves / 10.0f); }

using Gen = std::function<void(int frame, float& l, float& r)>;
struct Render
{
    std::vector<float> l, r;
};
static Render render(const Params& p, float seconds, Gen gen, const TransportInfo* tr = nullptr,
                     std::function<void(int, float*[4])> scGen = nullptr, std::function<void(Engine&, int)> perChunk = nullptr)
{
    Engine e;
    e.prepare(FS);
    e.setParams(p);
    const int N = (int)(seconds * FS);
    Render out; out.l.resize((size_t)N); out.r.resize((size_t)N);
    float inL[kMaxChunk], inR[kMaxChunk], scb[4][kMaxChunk];
    TransportInfo t = tr ? *tr : TransportInfo{};
    for (int pos = 0; pos < N; pos += kMaxChunk)
    {
        const int n = std::min(kMaxChunk, N - pos);
        for (int i = 0; i < n; ++i) gen(pos + i, inL[i], inR[i]);
        const float* sc[4] = { nullptr, nullptr, nullptr, nullptr };
        if (scGen)
        {
            float* w[4] = { scb[0], scb[1], scb[2], scb[3] };
            for (int c = 0; c < 4; ++c) for (int i = 0; i < n; ++i) scb[c][i] = 0.0f;
            scGen(pos, w);
            for (int c = 0; c < 4; ++c) sc[c] = scb[c];
        }
        if (perChunk) perChunk(e, pos);
        e.process(inL, inR, out.l.data() + pos, out.r.data() + pos, n, sc, t);
        if (tr) t.ppq += (double)n * t.bpm / 60.0 / FS;
    }
    return out;
}
static double rms(const std::vector<float>& x, size_t from)
{
    double s = 0; size_t n = 0;
    for (size_t i = from; i < x.size(); ++i) { s += (double)x[i] * x[i]; ++n; }
    return n ? std::sqrt(s / (double)n) : 0.0;
}
static double db(double x) { return 20.0 * std::log10(x + 1e-30); }
static double goertzel(const std::vector<float>& x, size_t from, double hz)
{
    const double w = 2.0 * M_PI * hz / FS, c = 2.0 * std::cos(w);
    double s1 = 0, s2 = 0; size_t n = 0;
    for (size_t i = from; i < x.size(); ++i) { const double s0 = x[i] + c * s1 - s2; s2 = s1; s1 = s0; ++n; }
    const double re = s1 - s2 * std::cos(w), im = s2 * std::sin(w);
    return 2.0 * std::sqrt(re * re + im * im) / (double)n;   // amplitude of that sinusoid
}
static double zeroCrossHz(const std::vector<float>& x, size_t from)
{
    int crossings = 0; size_t first = 0, last = 0;
    for (size_t i = from + 1; i < x.size(); ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f) { if (!crossings) first = i; last = i; ++crossings; }
    if (crossings < 2) return 0.0;
    return (double)(crossings - 1) * FS / (double)(last - first);
}
static double sineGainDb(const Params& p, float hz, float amp = 0.05f)
{
    Render r = render(p, 0.6f, [&](int i, float& l, float& rr) { l = rr = amp * std::sin(2.0f * kPi * hz * (float)i / FS); });
    return db(goertzel(r.l, (size_t)(0.3f * FS), hz) / amp);
}

int main()
{
    std::printf("DualBank 2 engine tests\n\n");

    // ---------- 1. filter responses (reference backend) ----------------------------------------------------------
    {
        Params p = cleanParams();
        p.freq[0] = knobForHz(1000.0f); p.lbh[0] = -5.0f;
        const double pass = sineGainDb(p, 100.0f);
        check(std::fabs(pass) < 0.5, "LP passband 100 Hz (f0 1 kHz)", "%+.2f dB", pass);
        const double s = sineGainDb(p, 8000.0f) - sineGainDb(p, 4000.0f);
        check(s < -10.5 && s > -14.5, "LP slope 4k->8k (12 dB/oct)", "%+.2f dB/oct", s);
        p.lbh[0] = 5.0f;
        const double sh = sineGainDb(p, 250.0f) - sineGainDb(p, 125.0f);
        check(sh > 10.5 && sh < 13.5, "HP slope 125->250 Hz (12 dB/oct)", "%+.2f dB/oct", sh);
        p.lbh[0] = 0.0f; p.corr[0] = -5.0f;
        const double nul = sineGainDb(p, 1000.0f);
        check(nul < -80.0, "BP - BP correction null (manual lesson 1)", "%.1f dB", nul);
        p.corr[0] = 5.0f;
        const double notch = sineGainDb(p, 1000.0f), notchPass = sineGainDb(p, 100.0f);
        check(notch < -30.0 && std::fabs(notchPass) < 1.0, "-B+L+H notch: depth at f0", "%.1f dB", notch);
        p.corr[0] = 2.5f;   // Bp + 0.5(-Bp+Lp+Hp) = 0.5(Lp+Bp+Hp): roughly flat at -6 dB
        const double half = sineGainDb(p, 1000.0f);
        const double half2 = sineGainDb(p, 150.0f), half3 = sineGainDb(p, 6000.0f);
        check(std::fabs(half + 6.02) < 0.3 && std::fabs(half2 + 6.02) < 0.3 && std::fabs(half3 + 6.02) < 0.3,
              "BP + half correction = 0.5(L+B+H), flat -6 dB", "%+.2f dB at f0", half);
    }
    // ---------- 2. serial = 24 dB/oct ------------------------------------------------------------------------------
    {
        Params p = cleanParams();
        p.freq[0] = knobForHz(800.0f); p.lbh[0] = -5.0f;
        p.lbh[1] = -5.0f; p.corr[1] = 0.0f; p.harmonics = 1; p.parSer = 10.0f;
        const double s = sineGainDb(p, 8000.0f) - sineGainDb(p, 4000.0f);
        check(s < -21.0 && s > -27.5, "serial LP1+LP2, sync 1: slope (24 dB/oct)", "%+.2f dB/oct", s);
    }
    // ---------- 3. hardware backend matches reference above the clock boundary ---------------------------------------
    {
        Params p = cleanParams();
        p.freq[0] = knobForHz(1000.0f); p.lbh[0] = -5.0f;
        Params h = p; h.engine = 1; h.clkFeed = 0.0f;
        double worst = 0;
        for (float hz : { 100.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f }) worst = std::fmax(worst, std::fabs(sineGainDb(h, hz) - sineGainDb(p, hz)));
        check(worst < 1.0, "HW vs reference, f0 1 kHz, 100 Hz-4 kHz", "max diff %.2f dB", worst);
        // switched-capacitor region: f0 = 200 Hz, fclk = 20 kHz < fs, cutoff must still be at f0
        p.freq[0] = h.freq[0] = knobForHz(200.0f);
        const double d = std::fabs(sineGainDb(h, 200.0f) - sineGainDb(p, 200.0f));
        check(d < 1.5, "HW sampled-data region: gain at f0 200 Hz", "diff %.2f dB", d);
    }
    // ---------- 4. clock feedthrough "eee" at low settings ---------------------------------------------------------
    {
        Params p = cleanParams();
        p.engine = 1; p.freq[0] = knobForHz(20.0f); p.lbh[0] = -5.0f; p.clkFeed = 10.0f;
        Gen silence = [](int, float& l, float& r) { l = r = 0.0f; };
        Render on = render(p, 0.5f, silence);
        p.clkFeed = 0.0f;
        Render off = render(p, 0.5f, silence);
        const double a = db(goertzel(on.l, 4410, 2000.0)), b = db(goertzel(off.l, 4410, 2000.0));
        check(a > -80.0 && a - b > 20.0, "clock tone at fclk = 100 x 20 Hz", "%.1f dB", a);
        p.clkRatio = 1; p.clkFeed = 10.0f;
        Render on50 = render(p, 0.5f, silence);
        const double c = db(goertzel(on50.l, 4410, 1000.0));
        check(c > -80.0, "clock tone at 50:1 ratio (1 kHz)", "%.1f dB", c);
    }
    // ---------- 5. self-oscillation and harmonics ------------------------------------------------------------------
    {
        Params p = cleanParams();
        p.hiss = 2.0f;
        p.lbh[0] = 0.0f; p.corr[0] = -5.0f;                  // null filter 1 from the main mix
        p.lbh[1] = 0.0f; p.corr[1] = 0.0f; p.reso[1] = 10.0f;
        p.freq[1] = knobForHz(500.0f);
        Gen silence = [](int, float& l, float& r) { l = r = 0.0f; };
        Render r = render(p, 2.5f, silence);
        const double lev = rms(r.l, (size_t)(1.5f * FS));
        check(lev > 0.05, "filter 2 self-oscillates at RESO 10", "rms %.3f", lev);
        double peak = 0; for (float v : r.l) peak = std::fmax(peak, std::fabs(v));
        check(peak < 3.9, "self-oscillation bounded by rails", "peak %.2f", peak);
        const double f = zeroCrossHz(r.l, (size_t)(1.5f * FS));
        check(std::fabs(f / 500.0 - 1.0) < 0.05, "self-oscillation pitch = FREQ 2 (500 Hz)", "%.1f Hz", f);
        for (float hw : { 0.0f, 1.0f })
        {
            p.engine = (int)hw;
            p.harmonics = 3;                                  // freq2 = freq1 / 2
            p.freq[0] = knobForHz(800.0f);
            Render h = render(p, 2.5f, silence);
            const double fh = zeroCrossHz(h.l, (size_t)(1.5f * FS));
            check(std::fabs(fh / 400.0 - 1.0) < 0.04, hw > 0 ? "harmonics /2 (HW): f2 = 400 Hz" : "harmonics /2: f2 = 800/2 Hz", "%.1f Hz", fh);
        }
        p.engine = 0; p.harmonics = 2;                        // 1.5: a fifth down
        Render h = render(p, 2.5f, silence);
        const double fq = zeroCrossHz(h.l, (size_t)(1.5f * FS));
        check(std::fabs(fq / (800.0 / 1.5) - 1.0) < 0.04, "harmonics 1.5: a quint down (533 Hz)", "%.1f Hz", fq);
        // F1 has less resonance than F2 at the same RESO (calibration default)
        check(resoToK(10, 4) > resoToK(10, 6), "filter 2 more resonant than filter 1", "k1-k2 %.3f", resoToK(10, 4) - resoToK(10, 6));
    }
    // ---------- 6. drive: asymmetric (even) harmonics ---------------------------------------------------------------
    {
        Params p = cleanParams();
        p.input = 8.0f; p.lbh[0] = -5.0f; p.freq[0] = 10.0f; p.asym = 6.0f;
        Gen sine = [](int i, float& l, float& r) { l = r = 0.3f * std::sin(2.0f * kPi * 200.0f * (float)i / FS); };
        Render a = render(p, 0.5f, sine);
        const double h2 = db(goertzel(a.l, 4410, 400.0) / goertzel(a.l, 4410, 200.0));
        p.asym = 0.0f;
        Render s = render(p, 0.5f, sine);
        const double h2s = db(goertzel(s.l, 4410, 400.0) / goertzel(s.l, 4410, 200.0));
        const double h3 = db(goertzel(s.l, 4410, 600.0) / goertzel(s.l, 4410, 200.0));
        check(h2 > -40.0 && h2s < -70.0, "asymmetric drive adds 2nd harmonic", "H2 %.1f dB", h2);
        check(h3 > -40.0, "drive adds 3rd harmonic at INPUT 8", "H3 %.1f dB", h3);
        p.input = 5.0f;
        Gen quiet = [](int i, float& l, float& r) { l = r = 0.01f * std::sin(2.0f * kPi * 200.0f * (float)i / FS); };
        Render q = render(p, 0.5f, quiet);
        const double h3q = db(goertzel(q.l, 4410, 600.0) / goertzel(q.l, 4410, 200.0));
        check(h3q < h3 - 30.0, "distortion depends on input level", "H3 quiet %.1f dB", h3q);
    }
    // ---------- 7. ADSR timing, transition level, missed triggers ---------------------------------------------------
    {
        Params p = cleanParams();
        const float kA = std::pow((1.0f - 0.0005f) / 40.0f, 0.4f) * 10.0f;   // attack = 1.0 s at speed 63
        p.adsrA = kA; p.adsrS = 10.0f; p.manGate = true;
        Engine e; e.prepare(FS); e.setParams(p);
        float buf[kMaxChunk] = {};
        const float* sc[4] = {};
        int frames = 0; double tReach = -1;
        while (frames < (int)(3 * FS))
        {
            e.process(buf, buf, buf, buf, kMaxChunk, sc, TransportInfo{});
            frames += kMaxChunk;
            for (int i = 0; i < kMaxChunk; ++i) buf[i] = 0.0f;
            if (tReach < 0 && e.status().adsrLevel >= SherAdsr::kTransition) tReach = frames / FS;
        }
        check(std::fabs(tReach - 1.0) < 0.03, "ADSR attack time to transition (1.0 s)", "%.3f s", tReach);
        check(e.status().adsrLevel > 0.95f, "decay rises to sustain above transition", "level %.3f", e.status().adsrLevel);
        check(std::fabs(speedMul(63) - 1.0f) < 1e-4 && speedMul(0) < 1e-3 && speedMul(127) > 50, "MIDI speed scale 0/63/127", "x%.1f at 127", speedMul(127));

        // 16ths at 120 bpm from the clock trigger, attack 150 ms: the ADSR runs in 8ths (manual lesson 6)
        Params q = cleanParams();
        q.clkTrig = 1; q.clkDiv = 4; q.clkGate = 50.0f;
        q.adsrA = std::pow((0.15f - 0.0005f) / 40.0f, 0.4f) * 10.0f; q.adsrS = 3.0f; q.adsrD = 0.0f; q.adsrR = 0.5f;
        TransportInfo tr; tr.playing = true; tr.ppqValid = true; tr.bpm = 120.0;
        Engine e2; e2.prepare(FS); e2.setParams(q);
        int attacks = 0; bool prevAtt = false; float lastLevel = 0;
        for (int f = 0; f < (int)(4 * FS); f += kMaxChunk)
        {
            e2.process(buf, buf, buf, buf, kMaxChunk, sc, tr);
            for (int i = 0; i < kMaxChunk; ++i) buf[i] = 0.0f;
            tr.ppq += kMaxChunk * tr.bpm / 60.0 / FS;
            const float lv = e2.status().adsrLevel;
            const bool att = lv > lastLevel + 1e-4f && lv < SherAdsr::kTransition;
            if (att && !prevAtt) ++attacks;
            prevAtt = att; lastLevel = lv;
        }
        check(attacks >= 14 && attacks <= 18, "long attack skips every other 16th", "%.0f attacks / 32 triggers", attacks);
    }
    // ---------- 8. envelope follower and audio trigger --------------------------------------------------------------
    {
        Params p = cleanParams();
        p.vcaMode = 1; p.arA = 0.0f; p.arR = 0.5f;           // AR gate: silence when the input is below the trigger
        Gen burst = [](int i, float& l, float& r) { const bool on = (i / 4410) % 2 == 0; l = r = on ? 0.5f * std::sin(2.0f * kPi * 300.0f * (float)i / FS) : 0.0f; };
        Render r = render(p, 1.0f, burst);
        double onE = 0, offE = 0;
        for (int i = 0; i < (int)FS; ++i) { const bool on = (i / 4410) % 2 == 0; const int ph = i % 4410; if (ph > 1500 && ph < 4000) (on ? onE : offE) += (double)r.l[(size_t)i] * r.l[(size_t)i]; }
        check(onE > 1000.0 * offE, "AR gate follows audio trigger", "on/off %.0f", onE / (offE + 1e-30));
        p.sense = 0; p.input = 5.0f;
        Gen quiet = [](int i, float& l, float& rr) { l = rr = 0.18f * std::sin(2.0f * kPi * 300.0f * (float)i / FS); };
        Render n = render(p, 0.5f, quiet);
        p.sense = 1;
        Render m = render(p, 0.5f, quiet);
        check(rms(n.l, 4410) > 0.05 && rms(m.l, 4410) < 0.01, "SensiTrig triggers on a quieter signal", "rms %.3f", rms(n.l, 4410));
    }
    // ---------- 9. sidechain: SC 1 drives the AR trigger --------------------------------------------------------------
    {
        Params p = cleanParams();
        p.vcaMode = 1; p.arTrigIn = 1; p.arA = 0.0f; p.arR = 0.3f;
        Gen tone = [](int i, float& l, float& r) { l = r = 0.2f * std::sin(2.0f * kPi * 220.0f * (float)i / FS); };
        auto kick = [](int pos, float* w[4]) { for (int i = 0; i < kMaxChunk; ++i) { const int f = pos + i; w[0][i] = (f % 22050) < 2000 ? 0.8f : 0.0f; } };
        Render r = render(p, 2.0f, tone, nullptr, kick);
        const double after = rms(std::vector<float>(r.l.begin() + 22050 + 500, r.l.begin() + 22050 + 1800), 0);
        const double gap = rms(std::vector<float>(r.l.begin() + 22050 + 16000, r.l.begin() + 22050 + 21000), 0);
        check(after > 0.05 && gap < 0.3 * after, "SC 1 kick opens and closes the VCA", "open %.3f", after);
    }
    // ---------- 10. pitch tracking --------------------------------------------------------------------------------
    {
        for (float hz : { 110.0f, 330.0f })
        {
            PitchTracker t; t.prepare(FS);
            for (int i = 0; i < (int)FS; ++i) t.tick(0.5f * std::sin(2.0f * kPi * hz * (float)i / FS));
            check(t.locked && std::fabs(t.freq / hz - 1.0f) < 0.01f, hz < 200 ? "tracking locks on 110 Hz sine" : "tracking locks on 330 Hz sine", "%.2f Hz", t.freq);
        }
        PitchTracker t; t.prepare(FS);
        for (int i = 0; i < (int)FS; ++i) { const float ph = std::fmod(146.83f * (float)i / FS, 1.0f); t.tick(0.5f * (2.0f * ph - 1.0f)); }
        check(t.locked && std::fabs(t.freq / 146.83f - 1.0f) < 0.015f, "tracking locks on 146.8 Hz saw", "%.2f Hz", t.freq);
    }
    // ---------- 11. LFO -------------------------------------------------------------------------------------------
    {
        check(std::fabs(lfoKnobToHz(5.0f) - 20.0f) < 0.01f && std::fabs(lfoKnobToHz(0.0f) - 0.02f) < 1e-4f && lfoKnobToHz(10.0f) > 2000.0f,
              "LFO: LFO range below the click, audio above", "%.0f Hz at 10", lfoKnobToHz(10.0f));
    }
    // ---------- 12a. regression: bus file left at 0 bytes (the Key 61 SIGBUS, 2026-11-19) ---------------------------
#if DUALBANK_HAS_MMAP   // the shared-file bus only exists on Linux/macOS (the MPC); tools/check_linux.sh runs these
    {
        const char* p = "/dev/shm/dualbank2-scbus-v1";
        FILE* f = std::fopen(p, "w");          // truncate to 0 bytes, exactly what the MPC had
        if (f) std::fclose(f);
        ScBus z;
        bool ok = z.bus() != nullptr;
        if (ok) { z.bus()->ch[0].ring[kScRing - 1].store(1.0f); z.bus()->ch[3].ring[kScRing - 1].store(2.0f); }   // touch the last page
        FILE* g = std::fopen(p, "rb");
        long size = -1;
        if (g) { std::fseek(g, 0, SEEK_END); size = std::ftell(g); std::fclose(g); }
        check(ok && size >= (long)sizeof(ScBusShared), "bus resizes a 0-byte file before mapping", "%.0f bytes", (double)size);
    }
#else
    std::printf("SKIP  bus resizes a 0-byte file before mapping  (no mmap on this OS)\n");
#endif
    // ---------- 12. sidechain bus ----------------------------------------------------------------------------------
    {
        ScBus a, b;           // two independent mappings, as two different .so files would have
#if DUALBANK_HAS_MMAP
        check(a.shared() && b.shared() && a.bus() != b.bus(), "bus maps a shared file (/dev/shm or /tmp)", "%.0f", a.shared() ? 1.0 : 0.0);
#else
        std::printf("SKIP  bus maps a shared file (/dev/shm or /tmp)  (no mmap on this OS)\n");
#endif
        ScWriter w; w.id = a.newId();
        ScReader r;
        const int ch = 3, n = 128;
        float src[n], dst[n];
        // drain anything a previous run left
        uint64_t start = a.bus()->ch[ch].written.load();
        (void)start;
        int matched = 0, lag = -1; float next = 1.0f; long long base = -1;
        for (int blk = 0; blk < 200; ++blk)
        {
            for (int i = 0; i < n; ++i) src[i] = (float)(blk * n + i + 1);
            w.write(a.bus(), ch, src, n);
            r.read(b.bus(), ch, dst, n);
            if (dst[0] > 0.0f)
            {
                if (base < 0) { base = (long long)dst[0]; lag = (int)((float)(blk * n + 1) - dst[0] + (float)n - 1.0f) / n; next = dst[0]; }
                bool ok = true;
                for (int i = 0; i < n; ++i) if (dst[i] != next + (float)i) ok = false;
                if (ok) ++matched;
                next = dst[n - 1] + 1.0f;
            }
        }
        check(matched >= 190, "bus delivers every frame in order", "%.0f blocks", matched);
        check(lag >= 0 && lag <= 2, "bus latency in blocks", "%.0f", lag);
        // writer stops: reader returns silence
        double sum = 0;
        for (int blk = 0; blk < 100; ++blk) { r.read(b.bus(), ch, dst, n); if (blk >= 2) for (int i = 0; i < n; ++i) sum += std::fabs(dst[i]); }
        check(sum == 0.0 && !r.active(), "bus silent when the sender stops", "%.0f", sum);
        ScWriter w2; w2.id = a.newId();
        w.write(a.bus(), 2, src, n); w2.write(a.bus(), 2, src, n); w.write(a.bus(), 2, src, n);
        check(w.collision(), "two senders on one channel are detected", "%.0f", w.collision() ? 1.0 : 0.0);
    }
    // ---------- 13. stability fuzz -------------------------------------------------------------------------------
    {
        Rng rnd; rnd.seed(12345);
        auto u = [&](float lo, float hi) { return lo + (hi - lo) * 0.5f * (rnd.next() + 1.0f); };
        auto ui = [&](int n) { return (int)std::fmin((float)(n - 1), u(0.0f, (float)n)); };
        Params p;
        bool finite = true; double peak = 0; double peakNoLim = 0;
        for (int trial = 0; trial < 2; ++trial)
        {
            Engine e; e.prepare(FS);
            float l[kMaxChunk], r[kMaxChunk], scb[kMaxChunk];
            const float* sc[4] = { scb, scb, nullptr, scb };
            TransportInfo tr; tr.playing = true; tr.ppqValid = true; tr.bpm = 140;
            for (int blk = 0; blk < 12000; ++blk)
            {
                if (blk % 50 == 0)
                {
                    p.input = u(0, 10); p.hiEq = ui(3); p.sense = ui(3); p.channels = ui(3); p.limiter = trial == 0;
                    for (int f = 0; f < 2; ++f) { p.freq[f] = u(0, 10); p.reso[f] = u(0, 10); p.lbh[f] = u(-5, 5); p.corr[f] = u(-5, 5); p.adsrDepth[f] = u(-5, 5); p.resoMax[f] = u(0, 10); p.trim[f] = u(-100, 100); }
                    p.parSer = u(0, 10); p.harmonics = ui(12); p.track = ui(3); p.transpose = ui(3);
                    p.adsrA = u(0, 10); p.adsrD = u(0, 10); p.adsrS = u(0, 10); p.adsrR = u(0, 10); p.adsrMode = ui(2); p.adsrSpeed = u(0, 127);
                    p.arA = u(0, 10); p.arR = u(0, 10); p.arSpeed = u(0, 127); p.vcaMode = ui(2);
                    p.lfoSpeed = u(0, 10); p.lfoDepth = u(-5, 5); p.lfoMode = ui(3); p.lfoSync = ui(11);
                    p.fm = u(0, 10); p.am = u(0, 10); p.fmIn = ui(7); p.amIn = ui(6); p.adsrTrigIn = ui(5); p.arTrigIn = ui(6);
                    p.clkTrig = ui(4); p.clkDiv = ui(9); p.feedback = u(0, 10); p.fbPath = ui(2); p.fbTone = u(0, 10); p.noise = u(0, 10);
                    p.engine = ui(2); p.clkRatio = ui(2); p.clkFeed = u(0, 10); p.suppress = u(0, 10); p.asym = u(0, 10); p.headroom = u(0, 10);
                    p.drift = u(0, 10); p.hiss = u(0, 10); p.volumeDb = u(-60, 6); p.mix = u(0, 100);
                    e.setParams(p);
                }
                for (int i = 0; i < kMaxChunk; ++i) { l[i] = 0.9f * rnd.next(); r[i] = (blk % 7 == 0) ? 4.0f * rnd.next() : 0.5f * rnd.next(); scb[i] = rnd.next(); }
                e.process(l, r, l, r, kMaxChunk, sc, tr);
                tr.ppq += kMaxChunk * tr.bpm / 60.0 / FS;
                for (int i = 0; i < kMaxChunk; ++i)
                {
                    if (!std::isfinite(l[i]) || !std::isfinite(r[i])) finite = false;
                    const double a = std::fmax(std::fabs(l[i]), std::fabs(r[i]));
                    if (trial == 0) peak = std::fmax(peak, a); else peakNoLim = std::fmax(peakNoLim, a);
                }
            }
        }
        check(finite, "fuzz: 35 s of random settings, all finite", "%.0f", finite ? 1.0 : 0.0);
        check(peak <= 1.0, "fuzz: limiter keeps output <= 0 dBFS", "peak %.3f", peak);
        check(peakNoLim <= 4.0, "fuzz: no-limiter output still bounded", "peak %.3f", peakNoLim);
    }
    // ---------- 14. in-place processing equals out-of-place ----------------------------------------------------------
    {
        Params p; p.fm = 4; p.lfoDepth = 2; p.reso[0] = 8; p.engine = 1;
        Engine a, b; a.prepare(FS); b.prepare(FS); a.setParams(p); b.setParams(p);
        float x[kMaxChunk], y[kMaxChunk], ol[kMaxChunk], orr[kMaxChunk], il[kMaxChunk], ir[kMaxChunk];
        const float* sc[4] = {};
        double diff = 0;
        for (int blk = 0; blk < 200; ++blk)
        {
            for (int i = 0; i < kMaxChunk; ++i) { x[i] = il[i] = 0.3f * std::sin(0.05f * (float)(blk * kMaxChunk + i)); y[i] = ir[i] = 0.3f * std::cos(0.031f * (float)(blk * kMaxChunk + i)); }
            a.process(x, y, x, y, kMaxChunk, sc, TransportInfo{});
            b.process(il, ir, ol, orr, kMaxChunk, sc, TransportInfo{});
            for (int i = 0; i < kMaxChunk; ++i) diff = std::fmax(diff, std::fabs(x[i] - ol[i]) + std::fabs(y[i] - orr[i]));
        }
        check(diff == 0.0, "in-place output identical", "diff %.2g", diff);
    }
    // ---------- 15. BENT page (0.2.0) -----------------------------------------------------------------------------------
    {
        // a bursty saw: 0.35 s notes every 0.5 s, so envelopes, Leak and Chaos have something to do
        auto burst = [](int i, float& l, float& r) {
            const float t = (float)i / FS;
            const float ph = 110.0f * t - std::floor(110.0f * t);
            const float g = std::fmod(t, 0.5f) < 0.35f ? 0.4f : 0.0f;
            l = g * (2.0f * ph - 1.0f);
            r = g * (2.0f * ph - 1.0f) * 0.8f;
        };
        Params s; s.reso[0] = 6; s.reso[1] = 5; s.lfoDepth = 1.0f; s.adsrDepth[0] = 2.0f; s.lbh[1] = 0.0f; s.fm = 2.0f;
        // (a) Bend down: every bend knob at max must change nothing, bit for bit, in both engines
        bool same = true;
        for (int eng = 0; eng < 2; ++eng)
        {
            Params a = s; a.engine = eng;
            Params b = a; b.bClkSkew = 127; b.bTouch = 127; b.bLoop = 127; b.bChaos = 127; b.bLeak = 127; b.bXfm = 127; b.bRail = 2;
            b.bend = false;
            const Render ra = render(a, 2.0f, burst), rb = render(b, 2.0f, burst);
            for (size_t i = 0; i < ra.l.size(); ++i) if (ra.l[i] != rb.l[i] || ra.r[i] != rb.r[i]) { same = false; break; }
        }
        check(same, "bent: Bend down = stock, bit for bit", "%.0f", same ? 1.0 : 0.0);
        // (b) everything at max, high resonance, both engines, both clock ratios, every rail: finite and bounded
        bool finite = true, ok = true; double peak = 0;
        for (int eng = 0; eng < 2; ++eng)
            for (int ratio = 0; ratio < 2; ++ratio)
                for (int rail = 0; rail < 3; ++rail)
                    for (int ch = 0; ch < 3; ++ch)
                    {
                        Params b = s; b.engine = eng; b.clkRatio = ratio; b.bRail = rail; b.channels = ch; b.limiter = false;
                        b.reso[0] = b.reso[1] = 10; b.resoMax[0] = b.resoMax[1] = 10; b.input = 9; b.feedback = 8;
                        b.bClkSkew = 127; b.bTouch = 127; b.bLoop = 127; b.bChaos = 127; b.bLeak = 127; b.bXfm = 127; b.bend = true;
                        Engine e; e.prepare(FS); e.setParams(b);
                        float l[kMaxChunk], r[kMaxChunk];
                        const float* sc[4] = {};
                        for (int blk = 0; blk < (int)(1.5f * FS) / kMaxChunk; ++blk)
                        {
                            const int n = 17 + (blk * 13) % (kMaxChunk - 16);   // uneven chunk sizes
                            for (int i = 0; i < n; ++i) burst(blk * kMaxChunk + i, l[i], r[i]);
                            e.process(l, r, l, r, n, sc, TransportInfo{});
                            for (int i = 0; i < n; ++i)
                            {
                                if (!std::isfinite(l[i]) || !std::isfinite(r[i])) finite = false;
                                peak = std::fmax(peak, std::fmax(std::fabs(l[i]), std::fabs(r[i])));
                            }
                        }
                        if (!e.bankOk()) ok = false;
                    }
        check(finite && peak <= 4.0, "bent: all bends at max, reso 10, finite + bounded", "peak %.3f", peak);
        check(ok, "bent: no runaway reset with every bend at max", "%.0f", ok ? 1.0 : 0.0);
        // (c) each bend, on its own at max, audibly changes the sound (against Bend up with every knob at 0)
        for (int eng = 0; eng < 2; ++eng)
        {
            Params base = s; base.engine = eng; base.bend = true;
            const Render ref = render(base, 2.0f, burst);
            const char* names[8] = { "Clk Skew", "Touch", "Loop", "Chaos", "Leak", "X-FM", "Rail 9V", "Rail Starve" };
            for (int k = 0; k < 8; ++k)
            {
                Params x = base;
                switch (k)
                {
                    case 0: x.bClkSkew = 127; break;  case 1: x.bTouch = 127; break;  case 2: x.bLoop = 127; break;
                    case 3: x.bChaos = 127; break;    case 4: x.bLeak = 127; break;   case 5: x.bXfm = 127; break;
                    case 6: x.bRail = 1; break;       default: x.bRail = 2; break;
                }
                const Render r = render(x, 2.0f, burst);
                double d = 0, a = 0;
                for (size_t i = 0; i < r.l.size(); ++i) { d += std::fabs(r.l[i] - ref.l[i]); a += std::fabs(ref.l[i]); }
                char nm[64];
                std::snprintf(nm, sizeof nm, "bent: %s changes the sound (%s)", names[k], eng ? "HW" : "Ref");
                check(d / (a + 1e-9) > 0.02, nm, "%.1f %% of the signal", 100.0 * d / (a + 1e-9));
            }
        }
        // (d) Clk Skew drops the clock: more energy above the cutoff (images / feedthrough) with a low cutoff, Hardware
        {
            Params a = cleanParams(); a.engine = 1; a.freq[0] = knobForHz(300.0f); a.clkFeed = 0.0f; a.bend = true;
            Params b = a; b.bClkSkew = 127;
            auto sine = [](int i, float& l, float& r) { l = r = 0.2f * std::sin(2.0f * kPi * 100.0f * (float)i / FS); };
            const Render ra = render(a, 0.6f, sine), rb = render(b, 0.6f, sine);
            // energy outside the 100 Hz tone = images and clock whine
            const double tone = goertzel(rb.l, (size_t)(0.3f * FS), 100.0), toneA = goertzel(ra.l, (size_t)(0.3f * FS), 100.0);
            const double resid = std::sqrt(std::fmax(0.0, rms(rb.l, (size_t)(0.3f * FS)) * rms(rb.l, (size_t)(0.3f * FS)) - 0.5 * tone * tone));
            const double residA = std::sqrt(std::fmax(0.0, rms(ra.l, (size_t)(0.3f * FS)) * rms(ra.l, (size_t)(0.3f * FS)) - 0.5 * toneA * toneA));
            check(db(resid) - db(residA) > 10.0, "bent: Clk Skew raises the clock artefacts", "%+.1f dB", db(resid) - db(residA));
        }
    }
    // ---------- 16. CPU (informative; this machine, not the MPC) ------------------------------------------------------
    {
        Params p; p.channels = 1; p.engine = 1; p.fm = 5; p.track = 1; p.lfoDepth = 2; p.reso[0] = 7; p.reso[1] = 9; p.harmonics = 3;
        Engine e; e.prepare(FS); e.setParams(p);
        float l[kMaxChunk], r[kMaxChunk];
        const float* sc[4] = {};
        const int blocks = (int)(20 * FS) / kMaxChunk;
        auto t0 = std::chrono::steady_clock::now();
        for (int blk = 0; blk < blocks; ++blk)
        {
            for (int i = 0; i < kMaxChunk; ++i) { l[i] = 0.3f * std::sin(0.02f * (float)(blk * kMaxChunk + i)); r[i] = l[i]; }
            e.process(l, r, l, r, kMaxChunk, sc, TransportInfo{});
        }
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("INFO  CPU: 20 s stereo, Hardware engine, FM+tracking: %.3f s (%.0fx real time on this machine)\n", sec, 20.0 / sec);
    }
    {
        Params p; p.channels = 1; p.engine = 1; p.fm = 5; p.track = 1; p.lfoDepth = 2; p.reso[0] = 7; p.reso[1] = 9; p.harmonics = 3;
        p.bend = true; p.bClkSkew = 80; p.bTouch = 80; p.bLoop = 80; p.bChaos = 80; p.bLeak = 80; p.bXfm = 80; p.bRail = 2;
        Engine e; e.prepare(FS); e.setParams(p);
        float l[kMaxChunk], r[kMaxChunk];
        const float* sc[4] = {};
        const int blocks = (int)(20 * FS) / kMaxChunk;
        auto t0 = std::chrono::steady_clock::now();
        for (int blk = 0; blk < blocks; ++blk)
        {
            for (int i = 0; i < kMaxChunk; ++i) { l[i] = 0.3f * std::sin(0.02f * (float)(blk * kMaxChunk + i)); r[i] = l[i]; }
            e.process(l, r, l, r, kMaxChunk, sc, TransportInfo{});
        }
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("INFO  CPU: same, every bend on: %.3f s (%.0fx real time on this machine)\n", sec, 20.0 / sec);
    }

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail;
}
