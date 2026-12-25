// DualBank SC Send - puts this track's audio on one of four sidechain channels (SC 1..SC 4) for DualBank 2.
//
// Insert it on the track whose audio should trigger or modulate DualBank 2 (a kick, a hat loop, a bass line...).
// On DualBank 2, pick the same SC on ADSR Trig, AR Trig, FM In or AM In: those are the filter bank's rear jacks
// (trigger AR, trigger ADSR / envelope-follower input, FM in, AM in).
//
//   Gain    : level sent (the trigger threshold is fixed, so this sets the sensitivity)
//   Channel : SC 1..SC 4
//   Source  : L+R, Left, Right
//   Thru    : On = this track still sounds; Off = the track is muted (a "ghost" trigger track)

#include "mpc_plugin.h"
#include "gc_preset_report.h"   // the MPC's knobs follow a preset pick
#include "../../src/scbus.h"

#include <cmath>
#include <cstdio>
#include <string>

using namespace dualbank;

namespace {
enum P { kGain = 0, kChannel, kSource, kThru, kNumParams };
constexpr int kBuf = 1024;
}

class DualBankSC : public mpc::Plugin
{
public:
    DualBankSC() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("gain", "Gain", -24.0f, 24.0f, 0.0f, "dB", 1));   // param 0: harmless when nudged
        addParam(mpc::choiceParam("channel", "Channel", { "SC 1", "SC 2", "SC 3", "SC 4" }, 0));
        addParam(mpc::choiceParam("source", "Source", { "L+R", "Left", "Right" }, 0));
        addParam(mpc::boolParam("thru", "Thru", true));
        writer_.id = bus_.newId();
        addProgram("SC 1", { 0.0f, 0.0f, 0.0f, 1.0f });
        addProgram("SC 2", { 0.0f, 1.0f, 0.0f, 1.0f });
        addProgram("SC 3", { 0.0f, 2.0f, 0.0f, 1.0f });
        addProgram("SC 4", { 0.0f, 3.0f, 0.0f, 1.0f });
        addProgram("Ghost SC 1", { 0.0f, 0.0f, 0.0f, 0.0f });
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        (void)maxBlockSize;
        gainCoef_ = 1.0f - std::exp(-1.0f / (0.02f * (float)sampleRate));
    }
    void reset() override { gain_ = std::pow(10.0f, get(kGain) / 20.0f); thru_ = getBool(kThru) ? 1.0f : 0.0f; }

    void process(mpc::ProcessContext& ctx) override
    {
        const int total = ctx.numFrames;
        if (total <= 0 || ctx.numOutputs < 1) return;
        const float* inL = (ctx.inputs && ctx.numInputs > 0) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs && ctx.numInputs > 1 && ctx.inputs[1]) ? ctx.inputs[1] : inL;
        const float gT = std::pow(10.0f, get(kGain) / 20.0f);
        const float tT = getBool(kThru) ? 1.0f : 0.0f;
        const int src = getInt(kSource);
        const int ch = getInt(kChannel);

        for (int done = 0; done < total;)
        {
            const int n = total - done < kBuf ? total - done : kBuf;
            for (int i = 0; i < n; ++i)
            {
                const float l = inL ? inL[done + i] : 0.0f;
                const float r = inR ? inR[done + i] : l;
                gain_ += gainCoef_ * (gT - gain_);
                thru_ += gainCoef_ * (tT - thru_);
                const float m = src == 1 ? l : (src == 2 ? r : 0.5f * (l + r));
                mono_[i] = m * gain_;
                ctx.outputs[0][done + i] = l * thru_;                       // inputs read before outputs (in place)
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = r * thru_;
            }
            writer_.write(bus_.bus(), ch, mono_, n);
            done += n;
        }
    }

    bool formatValue(int index, float v, std::string& out) override
    {
        if (index == kGain) { char b[24]; std::snprintf(b, sizeof b, "%+.1f dB", v); out = b; return true; }
        return false;
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "DualBank SC Send";
        info.vendor = "GreasyCratez";
        info.uniqueId = MPC_FOURCC('D', 'B', 's', 'c');
        info.version = 1060;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.tailSamples = 1;
        return info;
    }

    ScBus bus_;
    ScWriter writer_;
    float mono_[kBuf] = {};
    float gain_ = 1.0f, thru_ = 1.0f, gainCoef_ = 0.01f;
};

GC_PLUGIN_ENTRY(DualBankSC)
