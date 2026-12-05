// End-to-end sidechain test with the two REAL plugin libraries, loaded side by side like the MPC does:
// "DualBank SC Send" on a kick track (SC 2) and "DualBank 2" on a tone track with AR Trig = SC 2 and VCA = AR Gate.
// Passes if DualBank 2's output opens on every kick and closes between kicks, with at most 2 blocks of bus latency,
// in both track processing orders (sender first / receiver first).
//   g++ -std=c++17 -O2 -I<sdk>/framework sc_e2e.cpp -ldl -o sc_e2e && ./sc_e2e <dualbank-2.so> <dualbank-sc-send.so>
#include "mpc_vst2_abi.h"
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static VstIntPtr host(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float)
{
    if (op == 1) return 2400;   // audioMasterVersion
    return 0;
}
static AEffect* load(const char* path)
{
    void* h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!h) { std::printf("dlopen %s: %s\n", path, dlerror()); return nullptr; }
    typedef AEffect* (*Main)(audioMasterCallback);
    Main m = (Main)dlsym(h, "VSTPluginMain");
    if (!m) return nullptr;
    AEffect* e = m(host);
    e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
    e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 44100.0f);
    e->dispatcher(e, effSetBlockSize, 0, 128, nullptr, 0);
    e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
    e->dispatcher(e, effStartProcess, 0, 0, nullptr, 0);
    return e;
}
static int findParam(AEffect* e, const char* name)
{
    char buf[256];
    for (int i = 0; i < e->numParams; ++i)
    {
        std::memset(buf, 0, sizeof buf);
        e->dispatcher(e, effGetParamName, i, 0, buf, 0);
        if (std::strcmp(buf, name) == 0) return i;
    }
    std::printf("no parameter %s\n", name);
    return -1;
}
static void setChoice(AEffect* e, const char* name, int idx, int count) { e->setParameter(e, findParam(e, name), (float)idx / (float)(count - 1)); }

int main(int argc, char** argv)
{
    if (argc < 3) { std::printf("usage: sc_e2e <dualbank-2.so> <dualbank-sc-send.so>\n"); return 2; }
    int fails = 0;
    for (int order = 0; order < 2; ++order)
    {
        AEffect* fb = load(argv[1]);
        AEffect* sc = load(argv[2]);
        if (!fb || !sc) return 2;
        setChoice(sc, "Channel", 1, 4);                        // SC 2
        setChoice(fb, "AR Trig", 2, 6);                        // Input, SC1, SC2, SC3, SC4, ADSR -> SC 2
        setChoice(fb, "VCA", 1, 2);                            // AR Gate
        fb->setParameter(fb, findParam(fb, "AR Attack"), 0.0f);
        fb->setParameter(fb, findParam(fb, "AR Release"), 0.05f);
        fb->setParameter(fb, findParam(fb, "Freq 1"), 1.0f);   // filter wide open
        const int B = 128, blocks = 1400;                      // ~4 s
        std::vector<float> outL((size_t)(B * blocks));
        float kl[B], kr[B], tl[B], tr[B];
        float* kin[2] = { kl, kr }; float* tin[2] = { tl, tr };
        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < B; ++i)
            {
                const int f = b * B + i;
                const float k = (f % 22050) < 1500 ? 0.9f * std::sin(2.0f * 3.14159f * 60.0f * (float)f / 44100.0f) : 0.0f;
                kl[i] = kr[i] = k;
                tl[i] = tr[i] = 0.2f * std::sin(2.0f * 3.14159f * 220.0f * (float)f / 44100.0f);
            }
            if (order == 0) { sc->processReplacing(sc, kin, kin, B); fb->processReplacing(fb, tin, tin, B); }
            else { fb->processReplacing(fb, tin, tin, B); sc->processReplacing(sc, kin, kin, B); }
            std::memcpy(&outL[(size_t)(b * B)], tl, sizeof tl);
        }
        // measure: first output sample above 0.02 after each kick onset (from the 2nd kick on), and level between kicks
        int worstLag = 0; double gapPeak = 0, onPeak = 0;
        for (int k = 1; k < 7; ++k)
        {
            const int on = k * 22050;
            int lag = -1;
            for (int i = 0; i < 2048 && lag < 0; ++i) if (std::fabs(outL[(size_t)(on + i)]) > 0.02f) lag = i;
            if (lag < 0) lag = 99999;
            if (lag > worstLag) worstLag = lag;
            for (int i = 1600; i < 4000; ++i) onPeak = std::fmax(onPeak, std::fabs(outL[(size_t)(on + i)]));
            for (int i = 12000; i < 20000; ++i) gapPeak = std::fmax(gapPeak, std::fabs(outL[(size_t)(on + i)]));
        }
        const bool ok = worstLag <= 2 * B + 64 && onPeak > 0.1 && gapPeak < 0.01;
        std::printf("%s  %s first: VCA opens %d samples after the kick (<= %d), open peak %.3f, gap peak %.4f\n",
                    ok ? "PASS" : "FAIL", order == 0 ? "sender" : "receiver", worstLag, 2 * B + 64, onPeak, gapPeak);
        if (!ok) ++fails;
        fb->dispatcher(fb, effClose, 0, 0, nullptr, 0);
        sc->dispatcher(sc, effClose, 0, 0, nullptr, 0);
    }
    return fails;
}
