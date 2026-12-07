// DualBank 2 - a dual LTC1060 filter / drive / modulation processor for MPC standalone, modelled on the behaviour of
// the Filterbank 2 described in its owner's manual. All DSP lives in src/dualbank_engine.h (shared with the offline
// tests); this file is the MPC glue: parameters (frozen order), value text, presets, the sidechain bus and chunking.
//
// Pages (tools/make_skin.py, no ui.json). Each knob row is one Q-Link bank of four (RowTopDown); switches are keys:
//   FILTERS : Freq 1 | Reso 1 | L-B-H 1 | Corr 1  // Freq 2 | Reso 2 | L-B-H 2 | Corr 2
//             // Input | Par<>Ser | Harmonics | FM  // Volume | Byp<>Eff | AM | Feedback
//             keys: Effect, Limiter, Hi EQ, Sense, Track, Transpose, Channels
//   ENV LFO : ADSR A D S R // ADSR>F1 | ADSR>F2 | ADSR Speed | AR Speed // AR Attack | AR Release | Clk Div | Gate
//             // LFO Speed | LFO Depth | LFO Sync | LFO Mode
//             keys: ADSR Mode, VCA, Clk Trig, Man Gate, Blk ADSR, Blk AR
//   PATCH   : ADSR Trig | AR Trig | FM In | AM In  // Feedback | FB Tone | Noise | FB Path
//   BENT    : Clk Skew | Touch | Loop | Chaos // Leak | X-FM | Rail | Bend   (0.2.0; F4)
//   CALIB   : Engine | Clk Ratio | Clk Feed | Suppress // F1 Trim | F2 Trim | Reso1 Max | Reso2 Max
//             // Asymmetry | Headroom | Drift | Hiss   (F4 again)
//   (the full page and Q-Link tables are in README.md and docs/MANUAL.md)
//
// Sidechain: put "DualBank SC Send" on the track that should drive the envelopes/FM/AM, pick SC 1-4 there, and pick the
// same SC on this plugin's ADSR Trig / AR Trig / FM In / AM In (the Filterbank's rear jacks). See scbus.h.

#include "mpc_plugin.h"
#include "dualbank_engine.h"
#include "scbus.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace dualbank;

namespace {

// Parameter indices. FROZEN: saved projects refer to parameters by id and the skin by index. Append only.
enum P
{
    kVolume = 0, kInput, kHiEq, kSense, kMix, kEffect, kChannels, kLimiter,
    kFreq1, kReso1, kLbh1, kCorr1, kFreq2, kReso2, kLbh2, kCorr2,
    kParSer, kHarmonics, kTrack, kTranspose,
    kAdsrA, kAdsrD, kAdsrS, kAdsrR, kAdsrMode, kAdsrDepth1, kAdsrDepth2, kAdsrSpeed,
    kArA, kArR, kArSpeed, kVca,
    kLfoSpeed, kLfoDepth, kLfoMode, kLfoSync,
    kFm, kAm, kFmIn, kAmIn, kAdsrTrig, kArTrig, kBlockAdsr, kBlockAr,
    kClkTrig, kClkDiv, kClkGate, kManGate,
    kFeedback, kFbPath, kFbTone, kNoise,
    kEngine, kClkRatio, kClkFeed, kSuppress, kTrim1, kTrim2, kResoMax1, kResoMax2,
    kAsym, kHeadroom, kDrift, kHiss,
    // BENT page (0.2.0, appended): circuit bends, plugin-only, every one inert while Bend is down
    kBClkSkew, kBTouch, kBLoop, kBChaos, kBLeak, kBXfm, kBRail, kBend,
    kNumParams
};

constexpr int kMaxHostBlock = 1024;

std::string fmt(const char* f, double v) { char b[32]; std::snprintf(b, sizeof b, f, v); return b; }
std::string hzText(float hz) { return hz >= 1000.0f ? fmt("%.2f kHz", hz / 1000.0f) : (hz >= 100.0f ? fmt("%.0f Hz", hz) : (hz >= 10.0f ? fmt("%.1f Hz", hz) : fmt("%.2f Hz", hz))); }
std::string secText(float s) { return s >= 1.0f ? fmt("%.2f s", s) : (s >= 0.01f ? fmt("%.0f ms", s * 1000.0f) : fmt("%.1f ms", s * 1000.0f)); }

} // namespace

class DualBank2 : public mpc::Plugin
{
public:
    DualBank2() : mpc::Plugin(makeInfo())
    {
        const std::vector<std::string> sc4 = { "SC 1", "SC 2", "SC 3", "SC 4" };
        auto with = [&](std::vector<std::string> head, std::vector<std::string> tail) {
            std::vector<std::string> v = head; v.insert(v.end(), sc4.begin(), sc4.end()); v.insert(v.end(), tail.begin(), tail.end()); return v; };

        // INPUT / OUTPUT
        addParam(mpc::floatParam("volume", "Volume", -60.0f, 6.0f, 0.0f, "dB", 1));        // param 0: harmless when nudged
        addParam(mpc::floatParam("input", "Input", 0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::choiceParam("hi_eq", "Hi EQ", { "Boost", "Flat", "Cut" }, 1));
        addParam(mpc::choiceParam("sense", "Sense", { "SensiTrg", "Normal", "Limit" }, 1));
        addParam(mpc::floatParam("byp_eff", "Byp<>Eff", 0.0f, 100.0f, 100.0f, "%", 0));
        addParam(mpc::boolParam("effect", "Effect", true));
        addParam(mpc::choiceParam("channels", "Channels", { "Mono", "Stereo", "Split" }, 1));
        addParam(mpc::boolParam("limiter", "Limiter", true));
        // FILTERS
        addParam(mpc::floatParam("freq1", "Freq 1", 0.0f, 10.0f, 6.0f, "", 2));
        addParam(mpc::floatParam("reso1", "Reso 1", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::floatParam("lbh1", "L-B-H 1", -5.0f, 5.0f, -5.0f, "", 1));
        addParam(mpc::floatParam("corr1", "Corr 1", -5.0f, 5.0f, 0.0f, "", 1));
        addParam(mpc::floatParam("freq2", "Freq 2", 0.0f, 10.0f, 5.0f, "", 2));
        addParam(mpc::floatParam("reso2", "Reso 2", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::floatParam("lbh2", "L-B-H 2", -5.0f, 5.0f, -5.0f, "", 1));
        addParam(mpc::floatParam("corr2", "Corr 2", -5.0f, 5.0f, 0.0f, "", 1));
        // ROUTING / HARMONICS
        addParam(mpc::floatParam("par_ser", "Par<>Ser", 0.0f, 10.0f, 0.0f, "", 1));
        addParam(mpc::choiceParam("harmonics", "Harmonics", { "Free", "1", "1.5", "2", "3", "4", "5", "6", "7", "8", "9", "16" }, 0));
        addParam(mpc::choiceParam("track", "Track", { "Off", "Track", "Trk Low" }, 0));
        addParam(mpc::choiceParam("transpose", "Transpose", { "Off", "+Quint", "+Octave" }, 0));
        // ADSR
        addParam(mpc::floatParam("adsr_a", "Attack", 0.0f, 10.0f, 1.0f, "", 1));
        addParam(mpc::floatParam("adsr_d", "Decay", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::floatParam("adsr_s", "Sustain", 0.0f, 10.0f, 6.0f, "", 1));
        addParam(mpc::floatParam("adsr_r", "Release", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::choiceParam("adsr_mode", "ADSR Mode", { "ADSR", "Follow" }, 0));
        addParam(mpc::floatParam("adsr_f1", "ADSR>F1", -5.0f, 5.0f, 0.0f, "", 1));
        addParam(mpc::floatParam("adsr_f2", "ADSR>F2", -5.0f, 5.0f, 0.0f, "", 1));
        addParam(mpc::floatParam("adsr_speed", "ADSR Speed", 0.0f, 127.0f, 63.0f, "", 0));
        // AR / VCA
        addParam(mpc::floatParam("ar_a", "AR Attack", 0.0f, 10.0f, 0.0f, "", 1));
        addParam(mpc::floatParam("ar_r", "AR Release", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::floatParam("ar_speed", "AR Speed", 0.0f, 127.0f, 63.0f, "", 0));
        addParam(mpc::choiceParam("vca", "VCA", { "Open", "AR Gate" }, 0));
        // LFO
        addParam(mpc::floatParam("lfo_speed", "LFO Speed", 0.0f, 10.0f, 3.0f, "", 2));
        addParam(mpc::floatParam("lfo_depth", "LFO Depth", -5.0f, 5.0f, 0.0f, "", 1));
        addParam(mpc::choiceParam("lfo_mode", "LFO Mode", { "Normal", "Saw", "AR Trig" }, 0));
        addParam(mpc::choiceParam("lfo_sync", "LFO Sync", { "Free", "4 Bar", "2 Bar", "1 Bar", "1/2", "1/4", "1/8", "1/16", "1/4T", "1/8T", "1/16T" }, 0));
        // MODULATION (the rear jacks become source selectors)
        addParam(mpc::floatParam("fm", "FM", 0.0f, 10.0f, 0.0f, "", 1));
        addParam(mpc::floatParam("am", "AM", 0.0f, 10.0f, 0.0f, "", 1));
        addParam(mpc::choiceParam("fm_in", "FM In", with({ "Input" }, { "ADSR", "Main Out" }), 0));
        addParam(mpc::choiceParam("am_in", "AM In", with({ "Filter 2" }, { "ADSR" }), 0));
        addParam(mpc::choiceParam("adsr_trig", "ADSR Trig", with({ "Input" }, {}), 0));
        addParam(mpc::choiceParam("ar_trig", "AR Trig", with({ "Input" }, { "ADSR" }), 0));
        addParam(mpc::boolParam("block_adsr", "Blk ADSR", false));
        addParam(mpc::boolParam("block_ar", "Blk AR", false));
        addParam(mpc::choiceParam("clk_trig", "Clk Trig", { "Off", "ADSR", "AR", "Both" }, 0));
        addParam(mpc::choiceParam("clk_div", "Clk Div", { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T", "1/16T" }, 4));
        addParam(mpc::floatParam("clk_gate", "Gate", 1.0f, 99.0f, 50.0f, "%", 0));
        addParam(mpc::boolParam("man_gate", "Man Gate", false));
        // FEEDBACK / NOISE (later hardware revisions; provisional model)
        addParam(mpc::floatParam("feedback", "Feedback", 0.0f, 10.0f, 0.0f, "", 1));
        addParam(mpc::choiceParam("fb_path", "FB Path", { "Input", "FM" }, 0));
        addParam(mpc::floatParam("fb_tone", "FB Tone", 0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam("noise", "Noise", 0.0f, 10.0f, 0.0f, "", 1));
        // CALIBRATION
        addParam(mpc::choiceParam("engine", "Engine", { "Reference", "Hardware" }, 1));
        addParam(mpc::choiceParam("clk_ratio", "Clk Ratio", { "100:1", "50:1" }, 0));
        addParam(mpc::floatParam("clk_feed", "Clk Feed", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::floatParam("suppress", "Suppress", 0.0f, 10.0f, 4.0f, "", 1));
        addParam(mpc::floatParam("trim1", "F1 Trim", -100.0f, 100.0f, 0.0f, "c", 0));
        addParam(mpc::floatParam("trim2", "F2 Trim", -100.0f, 100.0f, 0.0f, "c", 0));
        addParam(mpc::floatParam("reso1_max", "Reso1 Max", 0.0f, 10.0f, 4.0f, "", 1));
        addParam(mpc::floatParam("reso2_max", "Reso2 Max", 0.0f, 10.0f, 6.0f, "", 1));
        addParam(mpc::floatParam("asym", "Asymmetry", 0.0f, 10.0f, 3.0f, "", 1));
        addParam(mpc::floatParam("headroom", "Headroom", 0.0f, 10.0f, 5.0f, "", 1));
        addParam(mpc::floatParam("drift", "Drift", 0.0f, 10.0f, 2.0f, "", 1));
        addParam(mpc::floatParam("hiss", "Hiss", 0.0f, 10.0f, 2.0f, "", 1));
        // BENT (0.2.0): circuit bends, appended. Saved states from 0.1.x lack these ids and keep the defaults (stock).
        addParam(mpc::floatParam("b_clkskew", "Clk Skew", 0.0f, 127.0f, 0.0f, "", 0));   // clock detuned from the cutoff
        addParam(mpc::floatParam("b_touch", "Touch", 0.0f, 127.0f, 0.0f, "", 0));        // body contacts: wobble + hum
        addParam(mpc::floatParam("b_loop", "Loop", 0.0f, 127.0f, 0.0f, "", 0));          // output -> input patch
        addParam(mpc::floatParam("b_chaos", "Chaos", 0.0f, 127.0f, 0.0f, "", 0));        // envelope <-> LFO cross-coupling
        addParam(mpc::floatParam("b_leak", "Leak", 0.0f, 127.0f, 0.0f, "", 0));          // leaky caps: cutoff droop
        addParam(mpc::floatParam("b_xfm", "X-FM", 0.0f, 127.0f, 0.0f, "", 0));           // filter 1 <-> filter 2 audio FM
        addParam(mpc::choiceParam("b_rail", "Rail", { "15V", "9V", "Starve" }, 0));     // starved op-amp supply (15V = the stock +-15 V rails; ASCII for the MPC font)
        addParam(mpc::boolParam("b_bend", "Bend", false));                                // master: down = stock

        addPrograms();
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        (void)maxBlockSize;
        engine_.prepare((float)sampleRate);
        fs_ = (float)sampleRate;
    }

    void reset() override
    {
        engine_.reset();
        for (ScReader& r : readers_) r = ScReader{};
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int total = ctx.numFrames;
        if (total <= 0 || ctx.numOutputs < 1) return;
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        const float* inL = (ctx.inputs && ctx.numInputs > 0 && ctx.inputs[0]) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs && ctx.numInputs > 1 && ctx.inputs[1]) ? ctx.inputs[1] : inL;

        readParams(params_);
        engine_.setParams(params_);

        // Which sidechain channels does any rear "jack" use?
        bool need[kScChannels] = {};
        auto mark = [&](int sel, int maxSel) { if (sel >= 1 && sel <= 4 && sel <= maxSel) need[sel - 1] = true; };
        mark(params_.fmIn, 4); mark(params_.amIn, 4); mark(params_.adsrTrigIn, 4); mark(params_.arTrigIn, 4);

        TransportInfo tr;
        tr.playing = ctx.transport.valid && ctx.transport.playing;
        tr.ppqValid = ctx.transport.valid && ctx.transport.ppqValid;
        tr.ppq = ctx.transport.ppqPos;
        tr.bpm = (ctx.transport.valid && ctx.transport.tempoValid) ? ctx.transport.bpm : 120.0;

        for (int done = 0; done < total;)
        {
            const int blk = std::min(kMaxHostBlock, total - done);
            // Read the sidechain once per host block (the sender writes whole blocks; see ScReader).
            for (int c = 0; c < kScChannels; ++c)
                if (need[c]) readers_[c].read(bus_.bus(), c, sc_[c], blk);
            for (int pos = 0; pos < blk; pos += kMaxChunk)
            {
                const int n = std::min(kMaxChunk, blk - pos);
                const int at = done + pos;
                const float* sc[4];
                for (int c = 0; c < kScChannels; ++c) sc[c] = need[c] ? sc_[c] + pos : nullptr;
                if (inL)
                    engine_.process(inL + at, inR + at, outL + at, outR ? outR + at : nullptr, n, sc, tr);
                else
                {
                    float zero[kMaxChunk] = {};
                    engine_.process(zero, zero, outL + at, outR ? outR + at : nullptr, n, sc, tr);
                }
                tr.ppq += (double)n * tr.bpm / 60.0 / (double)fs_;
            }
            done += blk;
        }
    }

    bool formatValue(int index, float v, std::string& out) override
    {
        switch (index)
        {
            case kVolume: out = v <= -59.9f ? "-inf dB" : fmt("%+.1f dB", v); return true;
            case kInput: { const float g = inputKnobToGain(v); out = g <= 1e-4f ? "-inf dB" : fmt("%+.1f dB", 20.0f * std::log10(g)); return true; }
            case kFreq1: case kFreq2: out = hzText(freqKnobToHz(v)); return true;
            case kLbh1: case kLbh2:
            {
                if (v <= -4.95f) out = "LP"; else if (v >= 4.95f) out = "HP"; else if (std::fabs(v) < 0.05f) out = "BP";
                else if (v < 0.0f) out = fmt("L%.0f ", -v * 20.0f) + fmt("B%.0f", 100.0f + v * 20.0f);
                else out = fmt("B%.0f ", 100.0f - v * 20.0f) + fmt("H%.0f", v * 20.0f);
                return true;
            }
            case kCorr1: case kCorr2:
                if (std::fabs(v) < 0.05f) out = "0"; else if (v < 0.0f) out = fmt("-B %.0f%%", -v * 20.0f); else out = fmt("-B+LH %.0f%%", v * 20.0f);
                return true;
            case kAdsrA: case kAdsrD: case kAdsrR:
                if (getInt(kAdsrMode) == 1)
                {
                    if (index == kAdsrD) { out = "--"; return true; }
                    const float k = std::fmax(0.0f, v) / 10.0f;
                    out = secText(index == kAdsrA ? 0.0005f + 2.0f * std::pow(k, 2.5f) : 0.005f + 4.0f * std::pow(k, 2.5f));
                    return true;
                }
                out = secText(std::fmax(0.0002f, adsrTimeSec(v) * speedMul(get(kAdsrSpeed)))); return true;
            case kAdsrS:
                if (getInt(kAdsrMode) == 1) { out = fmt("Sens %.1f", v); return true; }
                return false;
            case kArA: case kArR: out = secText(std::fmax(0.0002f, arTimeSec(v) * speedMul(get(kArSpeed)))); return true;
            case kAdsrSpeed: case kArSpeed:
            {
                const float m = speedMul(v);
                out = m < 0.01f ? "Fast" : fmt("x%.2f", m);
                return true;
            }
            case kLfoSpeed: out = hzText(lfoKnobToHz(v)); return true;
            case kLfoDepth: if (std::fabs(v) < 0.05f) out = "0"; else out = fmt(v < 0 ? "%.1f F1inv" : "+%.1f", v); return true;
            case kTrim1: case kTrim2: out = fmt("%+.0f c", v); return true;
            case kBClkSkew:
            {   // the detuned clock ratio (what the LTC1060 clock now runs at, relative to the cutoff)
                if (v < 0.5f) { out = "Off"; return true; }
                const float r = (getInt(kClkRatio) == 1 ? 50.0f : 100.0f) * fastExp2(-4.0f * std::fmin(v, 127.0f) / 127.0f);
                out = fmt(r >= 10.0f ? "%.0f:1" : "%.1f:1", r);
                return true;
            }
            case kBTouch: case kBLoop: case kBChaos: case kBLeak: case kBXfm:
                out = v < 0.5f ? "Off" : fmt("%.0f %%", v * 100.0f / 127.0f); return true;
            default: return false;
        }
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "DualBank 2";
        info.vendor = "GreasyCratez";                 // must match plugin.json "manufacturer"
        info.uniqueId = MPC_FOURCC('D', 'B', 'k', '2');
        info.version = 3001;                      // 0.3.1: knobs in the hardware's shape and colours
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.tailSamples = 0;                     // unknown: self-oscillation can ring forever
        return info;
    }

    void readParams(Params& p) const
    {
        p.volumeDb = get(kVolume); p.input = get(kInput); p.hiEq = getInt(kHiEq); p.sense = getInt(kSense);
        p.mix = get(kMix); p.effect = getBool(kEffect); p.channels = getInt(kChannels); p.limiter = getBool(kLimiter);
        p.freq[0] = get(kFreq1); p.reso[0] = get(kReso1); p.lbh[0] = get(kLbh1); p.corr[0] = get(kCorr1);
        p.freq[1] = get(kFreq2); p.reso[1] = get(kReso2); p.lbh[1] = get(kLbh2); p.corr[1] = get(kCorr2);
        p.parSer = get(kParSer); p.harmonics = getInt(kHarmonics); p.track = getInt(kTrack); p.transpose = getInt(kTranspose);
        p.adsrA = get(kAdsrA); p.adsrD = get(kAdsrD); p.adsrS = get(kAdsrS); p.adsrR = get(kAdsrR);
        p.adsrMode = getInt(kAdsrMode); p.adsrDepth[0] = get(kAdsrDepth1); p.adsrDepth[1] = get(kAdsrDepth2); p.adsrSpeed = get(kAdsrSpeed);
        p.arA = get(kArA); p.arR = get(kArR); p.arSpeed = get(kArSpeed); p.vcaMode = getInt(kVca);
        p.lfoSpeed = get(kLfoSpeed); p.lfoDepth = get(kLfoDepth); p.lfoMode = getInt(kLfoMode); p.lfoSync = getInt(kLfoSync);
        p.fm = get(kFm); p.am = get(kAm); p.fmIn = getInt(kFmIn); p.amIn = getInt(kAmIn);
        p.adsrTrigIn = getInt(kAdsrTrig); p.arTrigIn = getInt(kArTrig); p.blockAdsr = getBool(kBlockAdsr); p.blockAr = getBool(kBlockAr);
        p.clkTrig = getInt(kClkTrig); p.clkDiv = getInt(kClkDiv); p.clkGate = get(kClkGate); p.manGate = getBool(kManGate);
        p.feedback = get(kFeedback); p.fbPath = getInt(kFbPath); p.fbTone = get(kFbTone); p.noise = get(kNoise);
        p.engine = getInt(kEngine); p.clkRatio = getInt(kClkRatio); p.clkFeed = get(kClkFeed); p.suppress = get(kSuppress);
        p.trim[0] = get(kTrim1); p.trim[1] = get(kTrim2); p.resoMax[0] = get(kResoMax1); p.resoMax[1] = get(kResoMax2);
        p.asym = get(kAsym); p.headroom = get(kHeadroom); p.drift = get(kDrift); p.hiss = get(kHiss);
        p.bClkSkew = get(kBClkSkew); p.bTouch = get(kBTouch); p.bLoop = get(kBLoop); p.bChaos = get(kBChaos);
        p.bLeak = get(kBLeak); p.bXfm = get(kBXfm); p.bRail = getInt(kBRail); p.bend = getBool(kBend);
    }

    // Factory programs: each starts from the defaults and changes only what the sound needs. They demonstrate the
    // manual's lessons (sync, serial 24 dB, notch/phasing, follower, AM, tracking, triggers, clock character).
    void addPrograms()
    {
        std::vector<float> def((size_t)numParams());
        for (int i = 0; i < numParams(); ++i) def[(size_t)i] = param(i).def;
        auto prog = [&](const char* name, std::initializer_list<std::pair<int, float>> changes) {
            std::vector<float> v = def;
            for (const auto& c : changes) v[(size_t)c.first] = c.second;
            addProgram(name, v);
        };
        prog("Init", {});
        prog("Sync Sweep", { { kHarmonics, 3 }, { kParSer, 10 }, { kReso1, 7 }, { kReso2, 8 }, { kFreq1, 6.5f },
                             { kLfoSpeed, 1.5f }, { kLfoDepth, 2.5f }, { kInput, 6 }, { kVolume, -9.5f } });
        prog("Notch Phaser", { { kLbh1, -5 }, { kLbh2, 5 }, { kFreq1, 6.2f }, { kFreq2, 6.6f }, { kReso1, 4 }, { kReso2, 4 },
                               { kLfoSpeed, 1.2f }, { kLfoDepth, 1.5f } });
        prog("24dB Acid Gate", { { kHarmonics, 1 }, { kParSer, 10 }, { kReso1, 8 }, { kReso2, 7.5f }, { kFreq1, 5.6f },
                                 { kAdsrA, 0.3f }, { kAdsrD, 2.5f }, { kAdsrS, 2 }, { kAdsrR, 2 }, { kAdsrDepth1, 3.5f },
                                 { kVca, 1 }, { kArA, 0 }, { kArR, 2.5f }, { kInput, 7 }, { kVolume, -13 } });
        prog("Funk Follower", { { kAdsrMode, 1 }, { kAdsrA, 0.5f }, { kAdsrR, 3 }, { kAdsrS, 9 }, { kAdsrDepth1, 5 },
                                { kLbh1, 0 }, { kReso1, 7 }, { kFreq1, 6.0f }, { kLbh2, 0 }, { kCorr2, 0 }, { kVolume, 3 } });
        prog("Audio LFO Growl", { { kLfoSpeed, 7.2f }, { kLfoDepth, -2.2f }, { kReso1, 6 }, { kReso2, 6 }, { kFreq1, 6.4f },
                                  { kFreq2, 7 }, { kLbh2, 0 }, { kInput, 6.5f }, { kVolume, -9 } });
        prog("AM Aggressor", { { kAm, 7 }, { kReso2, 9 }, { kLbh2, 0 }, { kFreq2, 7.2f }, { kInput, 7 }, { kVolume, -15 } });
        prog("Tracking Bass", { { kTrack, 2 }, { kFm, 5 }, { kHarmonics, 3 }, { kFreq1, 0 }, { kReso1, 8 }, { kReso2, 9 },
                                { kLbh1, 0 }, { kLbh2, 0 }, { kInput, 6 }, { kVolume, -12 } });
        prog("Kick Pump SC1", { { kVca, 1 }, { kArTrig, 1 }, { kArA, 3.2f }, { kArR, 0 }, { kBlockAr, 0 } });
        prog("Self-Osc Perc", { { kReso1, 10 }, { kReso2, 10 }, { kNoise, 1.5f }, { kInput, 0 }, { kClkTrig, 3 }, { kClkDiv, 4 },
                                { kClkGate, 20 }, { kVca, 1 }, { kArA, 0 }, { kArR, 1.8f }, { kAdsrA, 0 }, { kAdsrD, 1.5f },
                                { kAdsrS, 0 }, { kAdsrR, 1 }, { kAdsrDepth1, 2.5f }, { kHarmonics, 2 }, { kVolume, -10 } });
        prog("Clock Dirt", { { kEngine, 1 }, { kFreq1, 4.2f }, { kFreq2, 4.6f }, { kClkFeed, 8 }, { kSuppress, 1 }, { kLbh1, 5 },
                             { kReso1, 5 }, { kInput, 7 }, { kVolume, -7 } });
        prog("Feedback Scream", { { kFeedback, 6 }, { kFbPath, 0 }, { kFbTone, 4 }, { kReso1, 7 }, { kReso2, 7 }, { kHarmonics, 4 },
                                  { kLbh1, 0 }, { kVolume, -15.5f } });
        // BENT (0.2.0): appended after the stock programs, so existing program numbers do not move
        prog("Bent: Clock Rot", { { kBend, 1 }, { kBClkSkew, 95 }, { kEngine, 1 }, { kFreq1, 5.4f }, { kFreq2, 5.8f },
                                  { kReso1, 6 }, { kReso2, 5 }, { kClkFeed, 5 }, { kInput, 6 }, { kVolume, -9.5f } });
        prog("Bent: Body Hum", { { kBend, 1 }, { kBTouch, 90 }, { kBLeak, 50 }, { kReso1, 7 }, { kLbh1, 0 }, { kFreq1, 6.3f },
                                 { kLbh2, 0 }, { kCorr2, -5 } });
        prog("Bent: MS-20 Scream", { { kBend, 1 }, { kBLoop, 100 }, { kBRail, 1 }, { kReso1, 6 }, { kReso2, 7 }, { kFreq1, 6.6f },
                                     { kFreq2, 7.2f }, { kLbh2, 0 }, { kVolume, -12.5f } });
        prog("Bent: Chaos Engine", { { kBend, 1 }, { kBChaos, 110 }, { kBXfm, 40 }, { kLfoSpeed, 3.5f }, { kLfoDepth, 1.5f },
                                     { kAdsrDepth1, 2.5f }, { kAdsrDepth2, -2 }, { kReso1, 7 }, { kReso2, 7 }, { kLbh2, 0 }, { kVolume, -4.5f } });
        prog("Bent: Cross Wires", { { kBend, 1 }, { kBXfm, 85 }, { kBClkSkew, 40 }, { kReso1, 8 }, { kReso2, 8 }, { kFreq1, 6.8f },
                                    { kFreq2, 7.6f }, { kLbh1, 0 }, { kVolume, -6 } });
        prog("Bent: Dying Rails", { { kBend, 1 }, { kBRail, 2 }, { kBLeak, 70 }, { kBTouch, 30 }, { kInput, 7 }, { kReso1, 6 },
                                    { kFreq1, 6.2f }, { kVolume, -4 } });
    }

    Engine engine_;
    Params params_;
    ScBus bus_;
    ScReader readers_[kScChannels];
    float sc_[kScChannels][kMaxHostBlock] = {};
    float fs_ = 44100.0f;
};

MPC_PLUGIN_ENTRY(DualBank2)
