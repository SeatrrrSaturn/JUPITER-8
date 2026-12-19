#include "Jp8Params.h"
#include <functional>
#include <vector>

namespace jp8
{
namespace
{
    Patch make (const char* name, const std::function<void (Params&)>& fn)
    {
        Params p;
        fn (p);
        return Patch { name, p };
    }

    std::vector<Patch> buildFactory()
    {
        std::vector<Patch> v;
        v.reserve (64);

        // ================= BANK A : BRASS / STRINGS / LEADS =================
        v.push_back (make ("JP BRASS", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.52f;
            p.vco2Fine = 4.f;
            p.vcfCutoff = 0.40f; p.vcfRes = 0.16f; p.vcfEnvAmt = 0.33f; p.vcfKbd = 0.45f; p.vcfSlope = SLOPE_24;
            p.env1A = 0.02f; p.env1D = 0.42f; p.env1S = 0.30f; p.env1R = 0.30f;
            p.env2A = 0.05f; p.env2D = 0.55f; p.env2S = 0.86f; p.env2R = 0.34f;
            p.vcaLevel = 0.85f; p.lfoRate = 4.2f; p.lfoDelay = 0.25f;
        }));
        v.push_back (make ("SOFT BRASS", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.46f; p.vco2Fine = -3.f;
            p.vcfCutoff = 0.33f; p.vcfRes = 0.12f; p.vcfEnvAmt = 0.27f; p.vcfKbd = 0.40f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.06f; p.env1D = 0.45f; p.env1S = 0.30f; p.env1R = 0.35f;
            p.env2A = 0.12f; p.env2D = 0.55f; p.env2S = 0.85f; p.env2R = 0.42f;
            p.vcfLfoAmt = 0.05f; p.lfoRate = 3.5f; p.lfoDelay = 0.6f;
        }));
        v.push_back (make ("SYNC LEAD", [](Params& p) {
            p.assignMode = SOLO; p.portamentoOn = true; p.portamentoTime = 0.18f;
            p.vco1Wave = W1_SAW; p.vco1Range = 2; p.vco2Wave = W2_SAW; p.vco2Range = 1;
            p.vco2Sync = true; p.vcoModEnv = 0.28f; p.vcoModDest = DEST_VCO2; p.sourceMix = 0.0f;
            p.vcfCutoff = 0.48f; p.vcfRes = 0.28f; p.vcfEnvAmt = 0.26f; p.vcfKbd = 0.5f;
            p.env1A = 0.01f; p.env1D = 0.45f; p.env1S = 0.15f; p.env1R = 0.25f;
            p.env2A = 0.02f; p.env2D = 0.55f; p.env2S = 0.82f; p.env2R = 0.30f;
            p.vcaLevel = 0.85f;
        }));
        v.push_back (make ("UNISON LEAD", [](Params& p) {
            p.assignMode = UNISON; p.portamentoOn = true; p.portamentoTime = 0.12f; p.volume = 0.62f;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.5f; p.vco2Fine = 7.f;
            p.vcfCutoff = 0.46f; p.vcfRes = 0.30f; p.vcfEnvAmt = 0.25f; p.vcfKbd = 0.4f;
            p.env1A = 0.015f; p.env1D = 0.38f; p.env1S = 0.30f; p.env1R = 0.25f;
            p.env2A = 0.02f; p.env2D = 0.45f; p.env2S = 0.85f; p.env2R = 0.25f;
            p.vcaLevel = 0.85f;
        }));
        v.push_back (make ("STRINGS", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.25f;
            p.vco2Wave = W2_SAW; p.sourceMix = 0.45f; p.vco2Fine = 2.f; p.vco2Range = 0;
            p.vcoModLfo = 0.035f; p.lfoRate = 4.8f; p.lfoDelay = 0.4f;
            p.vcfCutoff = 0.52f; p.vcfRes = 0.08f; p.vcfEnvAmt = 0.12f; p.vcfKbd = 0.35f; p.vcfLfoAmt = 0.04f;
            p.env1A = 0.22f; p.env1D = 0.45f; p.env1S = 0.5f; p.env1R = 0.45f;
            p.env2A = 0.25f; p.env2D = 0.5f; p.env2S = 0.92f; p.env2R = 0.48f;
            p.vcaLevel = 0.82f;
        }));
        v.push_back (make ("STRING PAD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.35f; p.vco1Range = 1;
            p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.42f; p.vco2Fine = -4.f;
            p.vcoModLfo = 0.03f; p.lfoRate = 3.6f; p.lfoDelay = 0.6f;
            p.vcfCutoff = 0.48f; p.vcfRes = 0.10f; p.vcfEnvAmt = 0.10f; p.vcfLfoAmt = 0.06f; p.vcfKbd = 0.25f;
            p.env1A = 0.35f; p.env1D = 0.5f; p.env1S = 0.5f; p.env1R = 0.5f;
            p.env2A = 0.38f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.55f;
            p.hpfCutoff = 0.12f;
        }));
        v.push_back (make ("BRASS STAB", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_SAW; p.vco2Range = 1; p.sourceMix = 0.5f;
            p.vco2Fine = -6.f;
            p.vcfCutoff = 0.38f; p.vcfRes = 0.22f; p.vcfEnvAmt = 0.42f; p.vcfKbd = 0.35f;
            p.env1A = 0.003f; p.env1D = 0.18f; p.env1S = 0.15f; p.env1R = 0.12f;
            p.env2A = 0.004f; p.env2D = 0.28f; p.env2S = 0.35f; p.env2R = 0.14f;
            p.vcaLevel = 0.95f;
        }));
        v.push_back (make ("FAT BASS", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_PULSE; p.vco2Range = 0;
            p.sourceMix = 0.45f; p.vco2Fine = 3.f;
            p.vcfCutoff = 0.26f; p.vcfRes = 0.22f; p.vcfEnvAmt = 0.30f; p.vcfKbd = 0.3f;
            p.env1A = 0.002f; p.env1D = 0.22f; p.env1S = 0.10f; p.env1R = 0.15f;
            p.env2A = 0.002f; p.env2D = 0.35f; p.env2S = 0.75f; p.env2R = 0.18f;
            p.vcaLevel = 1.0f;
        }));

        // ================= BANK B : PADS =================
        v.push_back (make ("WARM PAD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.40f;
            p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.45f; p.vco2Fine = -5.f;
            p.lfoRate = 2.8f; p.lfoDelay = 0.8f; p.vcoModLfo = 0.025f;
            p.vcfCutoff = 0.40f; p.vcfRes = 0.15f; p.vcfEnvAmt = 0.18f; p.vcfLfoAmt = 0.08f; p.vcfKbd = 0.3f;
            p.env1A = 0.25f; p.env1D = 0.5f; p.env1S = 0.45f; p.env1R = 0.5f;
            p.env2A = 0.32f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.55f;
        }));
        v.push_back (make ("SWEEP PAD", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.5f; p.vco2Fine = 6.f;
            p.lfoRate = 0.25f; p.lfoWave = LFO_SINE; p.vcfLfoAmt = 0.22f; p.vcoModLfo = 0.015f;
            p.vcfCutoff = 0.36f; p.vcfRes = 0.26f; p.vcfEnvAmt = 0.20f; p.vcfKbd = 0.2f;
            p.env1A = 0.4f; p.env1D = 0.55f; p.env1S = 0.5f; p.env1R = 0.55f;
            p.env2A = 0.4f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.6f;
        }));
        v.push_back (make ("SPACE PAD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.45f; p.pwmAmount = 0.45f;
            p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.5f; p.vco2Fine = 9.f;
            p.lfoRate = 0.18f; p.lfoDelay = 0.6f; p.vcoModLfo = 0.02f; p.vcfLfoAmt = 0.18f;
            p.vcfCutoff = 0.42f; p.vcfRes = 0.3f; p.vcfEnvAmt = 0.15f;
            p.env1A = 0.3f; p.env1D = 0.55f; p.env1S = 0.4f; p.env1R = 0.55f;
            p.env2A = 0.45f; p.env2D = 0.55f; p.env2S = 0.92f; p.env2R = 0.65f;
            p.hpfCutoff = 0.2f;
        }));
        v.push_back (make ("CHOIR PAD", [](Params& p) {
            p.vco1Wave = W1_TRI; p.vco2Wave = W2_SAW; p.sourceMix = 0.42f; p.vco2Fine = -6.f;
            p.lfoRate = 5.2f; p.lfoDelay = 0.7f; p.vcoModLfo = 0.03f;
            p.vcfCutoff = 0.46f; p.vcfRes = 0.18f; p.vcfEnvAmt = 0.12f; p.vcfKbd = 0.35f;
            p.env1A = 0.3f; p.env1D = 0.5f; p.env1S = 0.5f; p.env1R = 0.5f;
            p.env2A = 0.35f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.55f;
            p.hpfCutoff = 0.25f;
        }));
        v.push_back (make ("DREAM PAD", [](Params& p) {
            p.vco1Wave = W1_TRI; p.vco2Wave = W2_SINE; p.vco2Range = 2; p.sourceMix = 0.5f; p.vco2Fine = 3.f;
            p.vcoModLfo = 0.02f; p.lfoRate = 3.0f; p.lfoDelay = 0.5f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.14f; p.vcfLfoAmt = 0.1f;
            p.env1A = 0.35f; p.env1D = 0.55f; p.env1S = 0.4f; p.env1R = 0.55f;
            p.env2A = 0.42f; p.env2D = 0.55f; p.env2S = 0.9f; p.env2R = 0.6f;
        }));
        v.push_back (make ("PWM PAD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.42f;
            p.vco2Wave = W2_PULSE; p.sourceMix = 0.35f; p.vco2Fine = -3.f;
            p.lfoRate = 0.9f; p.lfoWave = LFO_SINE; p.lfoDelay = 0.3f;
            p.vcfCutoff = 0.44f; p.vcfRes = 0.16f; p.vcfEnvAmt = 0.14f; p.vcfLfoAmt = 0.07f;
            p.env1A = 0.3f; p.env1D = 0.5f; p.env1S = 0.45f; p.env1R = 0.5f;
            p.env2A = 0.36f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.55f;
        }));
        v.push_back (make ("DARK PAD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.vco1Range = 0; p.pwmSource = PWM_LFO; p.pwmAmount = 0.3f;
            p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.5f; p.vco2Fine = 4.f;
            p.lfoRate = 0.35f; p.vcfCutoff = 0.30f; p.vcfRes = 0.22f; p.vcfEnvAmt = 0.14f; p.vcfLfoAmt = 0.10f;
            p.env1A = 0.4f; p.env1D = 0.55f; p.env1S = 0.4f; p.env1R = 0.55f;
            p.env2A = 0.45f; p.env2D = 0.55f; p.env2S = 0.9f; p.env2R = 0.65f;
            p.hpfCutoff = 0.1f;
        }));
        v.push_back (make ("CINEMATIC PAD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.45f;
            p.vco2Wave = W2_SAW; p.sourceMix = 0.5f; p.vco2Fine = 7.f;
            p.lfoRate = 0.35f; p.hpfCutoff = 0.1f;
            p.vcfCutoff = 0.36f; p.vcfRes = 0.18f; p.vcfEnvAmt = 0.25f; p.vcfLfoAmt = 0.06f;
            p.vcfKbd = 0.3f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.45f; p.env1D = 0.6f; p.env1S = 0.6f; p.env1R = 0.55f;
            p.env2A = 0.7f; p.env2D = 0.6f; p.env2S = 0.92f; p.env2R = 0.6f;
            p.vcaLevel = 0.85f;
        }));

        // ================= BANK C : LEADS / SYNC / X-MOD =================
        v.push_back (make ("SYNC SWEEP", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco1Range = 1; p.vco2Wave = W2_SAW; p.vco2Range = 1;
            p.vco2Sync = true; p.sourceMix = 0.0f; p.vcoModEnv = 0.42f; p.vcoModDest = DEST_VCO2;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.25f; p.vcfEnvAmt = 0.2f;
            p.env1A = 0.01f; p.env1D = 0.5f; p.env1S = 0.1f; p.env1R = 0.3f;
            p.env2A = 0.02f; p.env2D = 0.5f; p.env2S = 0.85f; p.env2R = 0.3f; p.vcaLevel = 0.95f;
        }));
        v.push_back (make ("HARD SYNC", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco1Range = 1; p.vco2Wave = W2_SAW; p.vco2Range = 2;
            p.vco2Sync = true; p.sourceMix = 0.0f; p.vco2Fine = 12.f;
            p.vcfCutoff = 0.56f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.22f;
            p.env1A = 0.005f; p.env1D = 0.35f; p.env1S = 0.2f; p.env1R = 0.25f;
            p.env2A = 0.01f; p.env2D = 0.4f; p.env2S = 0.85f; p.env2R = 0.25f; p.vcaLevel = 0.85f;
        }));
        v.push_back (make ("XMOD LEAD", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.vco2Range = 1;
            p.crossMod = 0.36f; p.sourceMix = 0.15f; p.vcoModEnv = 0.1f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.24f; p.vcfEnvAmt = 0.2f;
            p.env1A = 0.01f; p.env1D = 0.4f; p.env1S = 0.2f; p.env1R = 0.25f;
            p.env2A = 0.015f; p.env2D = 0.45f; p.env2S = 0.85f; p.env2R = 0.28f;
        }));
        v.push_back (make ("XMOD FX", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SINE; p.vco2Range = 0; p.vco2LowFreq = true;
            p.crossMod = 0.55f; p.sourceMix = 0.1f; p.vcoModLfo = 0.06f; p.lfoRate = 3.2f;
            p.vcfCutoff = 0.52f; p.vcfRes = 0.3f; p.vcfEnvAmt = 0.16f;
            p.env1A = 0.05f; p.env1D = 0.45f; p.env1S = 0.4f; p.env1R = 0.4f;
            p.env2A = 0.08f; p.env2D = 0.5f; p.env2S = 0.88f; p.env2R = 0.4f;
        }));
        v.push_back (make ("SOLO LEAD", [](Params& p) {
            p.assignMode = SOLO; p.portamentoOn = true; p.portamentoTime = 0.25f;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.sourceMix = 0.5f; p.vco2Fine = 5.f;
            p.vcoModLfo = 0.05f; p.lfoRate = 5.6f; p.lfoDelay = 0.35f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.33f; p.vcfEnvAmt = 0.25f; p.vcfKbd = 0.5f;
            p.env1A = 0.01f; p.env1D = 0.4f; p.env1S = 0.3f; p.env1R = 0.28f;
            p.env2A = 0.02f; p.env2D = 0.45f; p.env2S = 0.85f; p.env2R = 0.3f;
        }));
        v.push_back (make ("WHISTLE LEAD", [](Params& p) {
            p.assignMode = SOLO; p.portamentoOn = true; p.portamentoTime = 0.2f;
            p.vco1Wave = W1_TRI; p.vco1Range = 2; p.vco2Wave = W2_SINE; p.vco2Range = 2;
            p.sourceMix = 0.35f; p.vcoModLfo = 0.055f; p.lfoRate = 6.2f; p.lfoDelay = 0.4f;
            p.vcfCutoff = 0.58f; p.vcfRes = 0.25f; p.vcfEnvAmt = 0.14f;
            p.env1A = 0.03f; p.env1D = 0.4f; p.env1S = 0.4f; p.env1R = 0.3f;
            p.env2A = 0.05f; p.env2D = 0.4f; p.env2S = 0.9f; p.env2R = 0.32f;
        }));
        v.push_back (make ("SAW LEAD", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.vco2Range = 2;
            p.sourceMix = 0.3f; p.vco2Fine = -4.f;
            p.vcfCutoff = 0.55f; p.vcfRes = 0.28f; p.vcfEnvAmt = 0.25f; p.vcfKbd = 0.5f;
            p.env1A = 0.008f; p.env1D = 0.4f; p.env1S = 0.25f; p.env1R = 0.25f;
            p.env2A = 0.012f; p.env2D = 0.45f; p.env2S = 0.85f; p.env2R = 0.28f;
        }));
        v.push_back (make ("METAL LEAD", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SQUARE; p.vco2Wave = W2_SAW; p.vco2Range = 2;
            p.crossMod = 0.42f; p.vco2Sync = true; p.sourceMix = 0.12f;
            p.vcfCutoff = 0.55f; p.vcfRes = 0.34f; p.vcfEnvAmt = 0.14f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.01f; p.env1D = 0.35f; p.env1S = 0.2f; p.env1R = 0.25f;
            p.env2A = 0.015f; p.env2D = 0.4f; p.env2S = 0.85f; p.env2R = 0.25f;
        }));

        // ================= BANK D : BASS / ARPEGGIO =================
        v.push_back (make ("ARP SEQUENCE", [](Params& p) {
            p.arpMode = ARP_UP; p.arpRange = 2; p.arpRate = 10.f;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.sourceMix = 0.5f; p.vco2Fine = 3.f;
            p.vcfCutoff = 0.34f; p.vcfRes = 0.3f; p.vcfEnvAmt = 0.35f; p.vcfKbd = 0.4f;
            p.env1A = 0.002f; p.env1D = 0.22f; p.env1S = 0.05f; p.env1R = 0.18f;
            p.env2A = 0.002f; p.env2D = 0.28f; p.env2S = 0.45f; p.env2R = 0.2f; p.vcaLevel = 0.95f;
        }));
        v.push_back (make ("ARP OCTAVE", [](Params& p) {
            p.arpMode = ARP_UPDOWN; p.arpRange = 3; p.arpRate = 12.f;
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.35f;
            p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.45f;
            p.vcfCutoff = 0.42f; p.vcfRes = 0.28f; p.vcfEnvAmt = 0.3f; p.vcfKbd = 0.5f;
            p.env1A = 0.002f; p.env1D = 0.18f; p.env1S = 0.08f; p.env1R = 0.15f;
            p.env2A = 0.002f; p.env2D = 0.25f; p.env2S = 0.3f; p.env2R = 0.2f;
        }));
        v.push_back (make ("ARP RANDOM", [](Params& p) {
            p.arpMode = ARP_RANDOM; p.arpRange = 2; p.arpRate = 9.f;
            p.vco1Wave = W1_SQUARE; p.vco2Wave = W2_SAW; p.sourceMix = 0.5f; p.vco2Fine = -5.f;
            p.vcfCutoff = 0.4f; p.vcfRes = 0.24f; p.vcfEnvAmt = 0.28f; p.vcfKbd = 0.4f;
            p.env1A = 0.003f; p.env1D = 0.25f; p.env1S = 0.1f; p.env1R = 0.2f;
            p.env2A = 0.003f; p.env2D = 0.3f; p.env2S = 0.4f; p.env2R = 0.25f;
        }));
        v.push_back (make ("ARP DOWN", [](Params& p) {
            p.arpMode = ARP_DOWN; p.arpRange = 2; p.arpRate = 7.f;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.sourceMix = 0.5f;
            p.vcfCutoff = 0.36f; p.vcfRes = 0.3f; p.vcfEnvAmt = 0.32f; p.vcfKbd = 0.3f;
            p.env1A = 0.003f; p.env1D = 0.3f; p.env1S = 0.08f; p.env1R = 0.2f;
            p.env2A = 0.003f; p.env2D = 0.35f; p.env2S = 0.35f; p.env2R = 0.24f;
        }));
        v.push_back (make ("FUNK BASS", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.22f;
            p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.55f; p.vco2Fine = 4.f;
            p.vcfCutoff = 0.24f; p.vcfRes = 0.4f; p.vcfEnvAmt = 0.36f; p.vcfKbd = 0.2f;
            p.env1A = 0.001f; p.env1D = 0.18f; p.env1S = 0.0f; p.env1R = 0.12f;
            p.env2A = 0.001f; p.env2D = 0.3f; p.env2S = 0.65f; p.env2R = 0.15f;
        }));
        v.push_back (make ("ACID BASS", [](Params& p) {
            p.assignMode = SOLO; p.portamentoOn = true; p.portamentoTime = 0.12f;
            p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_SAW; p.vco2Range = 0;
            p.sourceMix = 0.2f; p.vco2Fine = 2.f;
            p.vcfCutoff = 0.22f; p.vcfRes = 0.62f; p.vcfEnvAmt = 0.38f; p.vcfKbd = 0.3f; p.vcfSlope = SLOPE_24;
            p.env1A = 0.002f; p.env1D = 0.22f; p.env1S = 0.0f; p.env1R = 0.12f;
            p.env2A = 0.002f; p.env2D = 0.3f; p.env2S = 0.7f; p.env2R = 0.15f;
        }));
        v.push_back (make ("TECHNO BASS", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_PULSE; p.vco2Range = 0;
            p.sourceMix = 0.5f; p.vco2Fine = -6.f;
            p.vcfCutoff = 0.25f; p.vcfRes = 0.45f; p.vcfEnvAmt = 0.34f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.001f; p.env1D = 0.2f; p.env1S = 0.05f; p.env1R = 0.12f;
            p.env2A = 0.001f; p.env2D = 0.32f; p.env2S = 0.7f; p.env2R = 0.15f;
        }));
        v.push_back (make ("PLUCK", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.sourceMix = 0.5f; p.vco2Fine = 4.f;
            p.vcfCutoff = 0.34f; p.vcfRes = 0.32f; p.vcfEnvAmt = 0.4f; p.vcfKbd = 0.45f;
            p.env1A = 0.001f; p.env1D = 0.2f; p.env1S = 0.0f; p.env1R = 0.16f;
            p.env2A = 0.001f; p.env2D = 0.28f; p.env2S = 0.0f; p.env2R = 0.2f;
        }));

        // ================= BANK E : KEYS / POLY =================
        v.push_back (make ("E.PIANO", [](Params& p) {
            p.vco1Wave = W1_TRI; p.vco2Wave = W2_SINE; p.vco2Range = 2; p.sourceMix = 0.45f; p.vco2Fine = 3.f;
            p.vcfCutoff = 0.42f; p.vcfRes = 0.12f; p.vcfEnvAmt = 0.3f; p.vcfKbd = 0.6f;
            p.env1A = 0.001f; p.env1D = 0.35f; p.env1S = 0.0f; p.env1R = 0.25f;
            p.env2A = 0.003f; p.env2D = 0.55f; p.env2S = 0.15f; p.env2R = 0.35f;
            p.vcaLevel = 0.95f;
        }));
        v.push_back (make ("CLAVI", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.16f;
            p.vco2Wave = W2_PULSE; p.sourceMix = 0.35f; p.vco2Fine = 0.f;
            p.hpfCutoff = 0.3f; p.vcfCutoff = 0.5f; p.vcfRes = 0.32f; p.vcfEnvAmt = 0.3f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.001f; p.env1D = 0.25f; p.env1S = 0.0f; p.env1R = 0.15f;
            p.env2A = 0.001f; p.env2D = 0.3f; p.env2S = 0.1f; p.env2R = 0.18f;
        }));
        v.push_back (make ("ORGAN", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.55f;
            p.vco1Wave = W1_SQUARE; p.vco2Wave = W2_SINE; p.vco2Range = 2; p.sourceMix = 0.3f;
            p.vcfCutoff = 0.75f; p.vcfRes = 0.0f; p.vcfEnvAmt = 0.0f; p.vcfKbd = 0.5f;
            p.env1A = 0.002f; p.env1D = 0.01f; p.env1S = 1.0f; p.env1R = 0.02f;
            p.env2A = 0.002f; p.env2D = 0.01f; p.env2S = 1.0f; p.env2R = 0.03f;
            p.vcaLevel = 0.8f;
        }));
        v.push_back (make ("HARPSICHORD", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.12f;
            p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.45f;
            p.hpfCutoff = 0.2f; p.vcfCutoff = 0.55f; p.vcfRes = 0.15f; p.vcfEnvAmt = 0.2f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.001f; p.env1D = 0.5f; p.env1S = 0.0f; p.env1R = 0.2f;
            p.env2A = 0.001f; p.env2D = 0.7f; p.env2S = 0.0f; p.env2R = 0.25f;
        }));
        v.push_back (make ("BELL POLY", [](Params& p) {
            p.vco1Wave = W1_SQUARE; p.vco2Wave = W2_SINE; p.vco2Range = 2; p.sourceMix = 0.4f; p.vco2Fine = 14.f;
            p.crossMod = 0.2f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.25f; p.vcfKbd = 0.5f;
            p.env1A = 0.001f; p.env1D = 0.45f; p.env1S = 0.0f; p.env1R = 0.35f;
            p.env2A = 0.001f; p.env2D = 0.7f; p.env2S = 0.0f; p.env2R = 0.45f;
        }));
        v.push_back (make ("MALLET", [](Params& p) {
            p.vco1Wave = W1_TRI; p.vco2Wave = W2_SINE; p.vco2Range = 0; p.sourceMix = 0.45f;
            p.vcfCutoff = 0.46f; p.vcfRes = 0.1f; p.vcfEnvAmt = 0.25f; p.vcfKbd = 0.5f;
            p.env1A = 0.001f; p.env1D = 0.25f; p.env1S = 0.0f; p.env1R = 0.2f;
            p.env2A = 0.001f; p.env2D = 0.45f; p.env2S = 0.0f; p.env2R = 0.3f;
        }));
        v.push_back (make ("WOOD PIANO", [](Params& p) {
            p.vco1Wave = W1_TRI; p.vco2Wave = W2_PULSE; p.vco2Range = 2; p.sourceMix = 0.35f; p.vco2Fine = -4.f;
            p.vcfCutoff = 0.44f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.28f; p.vcfKbd = 0.55f;
            p.env1A = 0.001f; p.env1D = 0.3f; p.env1S = 0.0f; p.env1R = 0.2f;
            p.env2A = 0.002f; p.env2D = 0.55f; p.env2S = 0.0f; p.env2R = 0.3f;
        }));
        v.push_back (make ("OCTAVE KEYS", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.2f; p.vco1Range = 1;
            p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.5f; p.vco2Fine = 3.f;
            p.vcfCutoff = 0.48f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.25f; p.vcfKbd = 0.5f;
            p.env1A = 0.002f; p.env1D = 0.35f; p.env1S = 0.1f; p.env1R = 0.25f;
            p.env2A = 0.003f; p.env2D = 0.45f; p.env2S = 0.35f; p.env2R = 0.3f;
        }));

        // ================= BANK F : STRINGS / HORNS =================
        v.push_back (make ("ORCH BRASS", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_SAW; p.vco2Range = 1; p.sourceMix = 0.5f; p.vco2Fine = 6.f;
            p.vcfCutoff = 0.35f; p.vcfRes = 0.15f; p.vcfEnvAmt = 0.34f; p.vcfKbd = 0.5f; p.vcfSlope = SLOPE_24;
            p.env1A = 0.035f; p.env1D = 0.45f; p.env1S = 0.35f; p.env1R = 0.3f;
            p.env2A = 0.06f; p.env2D = 0.55f; p.env2S = 0.86f; p.env2R = 0.32f;
        }));
        v.push_back (make ("80S STRINGS", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.5f; p.vco2Fine = 11.f;
            p.lfoRate = 5.4f; p.lfoDelay = 0.5f; p.vcoModLfo = 0.03f;
            p.vcfCutoff = 0.54f; p.vcfRes = 0.1f; p.vcfEnvAmt = 0.1f; p.hpfCutoff = 0.2f;
            p.env1A = 0.18f; p.env1D = 0.45f; p.env1S = 0.5f; p.env1R = 0.45f;
            p.env2A = 0.22f; p.env2D = 0.5f; p.env2S = 0.92f; p.env2R = 0.5f;
        }));
        v.push_back (make ("ANALOG STRINGS", [](Params& p) {
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.28f;
            p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.45f; p.vco2Fine = -3.f;
            p.lfoRate = 4.4f; p.vcoModLfo = 0.03f; p.lfoDelay = 0.4f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.12f; p.vcfEnvAmt = 0.12f; p.vcfLfoAmt = 0.05f;
            p.env1A = 0.2f; p.env1D = 0.45f; p.env1S = 0.5f; p.env1R = 0.45f;
            p.env2A = 0.25f; p.env2D = 0.5f; p.env2S = 0.92f; p.env2R = 0.5f;
        }));
        v.push_back (make ("SYNTH HORNS", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.45f;
            p.sourceMix = 0.45f; p.vco2Fine = 4.f;
            p.vcfCutoff = 0.38f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.32f; p.vcfKbd = 0.45f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.04f; p.env1D = 0.42f; p.env1S = 0.3f; p.env1R = 0.3f;
            p.env2A = 0.07f; p.env2D = 0.5f; p.env2S = 0.85f; p.env2R = 0.32f;
        }));
        v.push_back (make ("TRUMPET", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.4f; p.vco2Fine = 2.f;
            p.vcoModEnv = 0.04f; p.vcoModDest = DEST_BOTH;
            p.vcfCutoff = 0.34f; p.vcfRes = 0.24f; p.vcfEnvAmt = 0.4f; p.vcfKbd = 0.4f;
            p.env1A = 0.03f; p.env1D = 0.35f; p.env1S = 0.45f; p.env1R = 0.25f;
            p.env2A = 0.05f; p.env2D = 0.4f; p.env2S = 0.88f; p.env2R = 0.28f;
        }));
        v.push_back (make ("HORN SECTION", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.5f;
            p.sourceMix = 0.45f; p.vco2Fine = -4.f;
            p.vcfCutoff = 0.34f; p.vcfRes = 0.14f; p.vcfEnvAmt = 0.28f; p.vcfKbd = 0.4f; p.hpfCutoff = 0.1f;
            p.env1A = 0.12f; p.env1D = 0.45f; p.env1S = 0.4f; p.env1R = 0.35f;
            p.env2A = 0.16f; p.env2D = 0.5f; p.env2S = 0.88f; p.env2R = 0.38f;
        }));
        v.push_back (make ("VIOLINS", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.5f; p.vco2Fine = 7.f;
            p.lfoRate = 5.8f; p.vcoModLfo = 0.04f; p.lfoDelay = 0.45f;
            p.hpfCutoff = 0.3f; p.vcfCutoff = 0.55f; p.vcfRes = 0.14f; p.vcfEnvAmt = 0.1f; p.vcfKbd = 0.4f;
            p.env1A = 0.14f; p.env1D = 0.45f; p.env1S = 0.55f; p.env1R = 0.4f;
            p.env2A = 0.18f; p.env2D = 0.5f; p.env2S = 0.92f; p.env2R = 0.45f;
        }));
        v.push_back (make ("CELLO", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.45f; p.vco2Fine = -3.f;
            p.lfoRate = 4.8f; p.vcoModLfo = 0.035f; p.lfoDelay = 0.5f;
            p.hpfCutoff = 0.18f; p.vcfCutoff = 0.4f; p.vcfRes = 0.16f; p.vcfEnvAmt = 0.16f; p.vcfKbd = 0.45f;
            p.env1A = 0.16f; p.env1D = 0.45f; p.env1S = 0.55f; p.env1R = 0.4f;
            p.env2A = 0.2f; p.env2D = 0.5f; p.env2S = 0.92f; p.env2R = 0.45f;
        }));

        // ================= BANK G : FX / PERCUSSION =================
        v.push_back (make ("NOISE SWEEP", [](Params& p) {
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_NOISE; p.sourceMix = 1.0f; p.vco2Range = 3;
            p.vcfCutoff = 0.3f; p.vcfRes = 0.3f; p.vcfEnvAmt = 0.5f; p.vcfKbd = 0.2f; p.vcfSlope = SLOPE_24;
            p.env1A = 0.1f; p.env1D = 0.55f; p.env1S = 0.3f; p.env1R = 0.4f;
            p.env2A = 0.15f; p.env2D = 0.55f; p.env2S = 0.8f; p.env2R = 0.45f;
            p.lfoRate = 0.6f; p.vcfLfoAmt = 0.12f;
        }));
        v.push_back (make ("WIND", [](Params& p) {
            p.vco2Wave = W2_NOISE; p.sourceMix = 1.0f; p.vco2Range = 3;
            p.hpfCutoff = 0.25f; p.vcfCutoff = 0.42f; p.vcfRes = 0.35f; p.vcfEnvAmt = 0.12f; p.vcfLfoAmt = 0.25f; p.vcfSlope = SLOPE_12;
            p.lfoRate = 0.4f; p.lfoDelay = 0.5f;
            p.env1A = 0.4f; p.env1D = 0.5f; p.env1S = 0.5f; p.env1R = 0.5f;
            p.env2A = 0.4f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.55f;
        }));
        v.push_back (make ("LASER", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.vco2Range = 2; p.sourceMix = 0.2f;
            p.vcoModEnv = 0.7f; p.vcoModDest = DEST_VCO2; p.env1Polarity = POL_NEG;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.4f; p.vcfEnvAmt = 0.3f;
            p.env1A = 0.001f; p.env1D = 0.22f; p.env1S = 0.0f; p.env1R = 0.16f;
            p.env2A = 0.001f; p.env2D = 0.3f; p.env2S = 0.0f; p.env2R = 0.2f;
        }));
        v.push_back (make ("SIREN", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.vco2Fine = 5.f; p.sourceMix = 0.5f;
            p.lfoRate = 0.45f; p.lfoWave = LFO_SINE; p.vcoModLfo = 0.45f; p.vcoModDest = DEST_BOTH;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.25f; p.vcfEnvAmt = 0.1f; p.vcfLfoAmt = 0.12f;
            p.env2A = 0.05f; p.env2S = 1.0f; p.env2R = 0.4f;
        }));
        v.push_back (make ("SYNTH KICK", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_TRI; p.vco1Range = 0; p.vco2Wave = W2_PULSE; p.vco2Range = 0;
            p.sourceMix = 0.15f; p.vcoModEnv = 0.55f; p.vcoModDest = DEST_VCO1; p.env1Polarity = POL_POS;
            p.vcfCutoff = 0.28f; p.vcfRes = 0.1f; p.vcfEnvAmt = 0.1f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.001f; p.env1D = 0.12f; p.env1S = 0.0f; p.env1R = 0.1f;
            p.env2A = 0.001f; p.env2D = 0.28f; p.env2S = 0.0f; p.env2R = 0.18f;
        }));
        v.push_back (make ("SYNTH SNARE", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_SAW; p.vco1Range = 1; p.vco2Wave = W2_NOISE; p.vco2Range = 3;
            p.sourceMix = 0.75f; p.vco2Sync = true;
            p.hpfCutoff = 0.45f; p.vcfCutoff = 0.5f; p.vcfRes = 0.25f; p.vcfEnvAmt = 0.25f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.001f; p.env1D = 0.15f; p.env1S = 0.0f; p.env1R = 0.12f;
            p.env2A = 0.001f; p.env2D = 0.22f; p.env2S = 0.0f; p.env2R = 0.18f;
        }));
        v.push_back (make ("SYNTH TOM", [](Params& p) {
            p.assignMode = SOLO; p.vco1Wave = W1_TRI; p.vco1Range = 0; p.vco2Wave = W2_SAW; p.vco2Range = 0;
            p.sourceMix = 0.2f; p.vcoModEnv = 0.35f; p.vcoModDest = DEST_BOTH;
            p.vcfCutoff = 0.32f; p.vcfRes = 0.15f; p.vcfEnvAmt = 0.15f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.001f; p.env1D = 0.18f; p.env1S = 0.0f; p.env1R = 0.12f;
            p.env2A = 0.001f; p.env2D = 0.3f; p.env2S = 0.0f; p.env2R = 0.2f;
        }));
        v.push_back (make ("HOOVER", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.55f; p.portamentoOn = true; p.portamentoTime = 0.32f;
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.5f;
            p.vco2Wave = W2_SAW; p.vco2Fine = -15.f; p.sourceMix = 0.5f;
            p.lfoRate = 3.5f;
            p.vcfCutoff = 0.6f; p.vcfRes = 0.15f; p.vcfEnvAmt = 0.15f; p.vcfKbd = 0.35f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.02f; p.env1D = 0.5f; p.env1S = 0.6f; p.env1R = 0.35f;
            p.env2A = 0.02f; p.env2D = 0.5f; p.env2S = 0.9f; p.env2R = 0.4f;
            p.vcaLevel = 0.85f;
        }));

        // ================= BANK H : UNISON / CLASSICS / INIT =================
        v.push_back (make ("JUMP LEAD", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.62f; p.portamentoOn = false;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.5f; p.vco2Fine = 8.f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.25f; p.vcfEnvAmt = 0.22f; p.vcfKbd = 0.4f;
            p.env1A = 0.01f; p.env1D = 0.35f; p.env1S = 0.35f; p.env1R = 0.25f;
            p.env2A = 0.015f; p.env2D = 0.4f; p.env2S = 0.88f; p.env2R = 0.28f;
            p.vcaLevel = 0.85f;
        }));
        v.push_back (make ("SUPER SAW", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.55f; p.portamentoOn = false;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.5f; p.vco2Fine = 14.f;
            p.vcfCutoff = 0.66f; p.vcfRes = 0.1f; p.vcfEnvAmt = 0.16f; p.vcfKbd = 0.35f; p.vcfSlope = SLOPE_12;
            p.lfoRate = 5.0f; p.lfoDelay = 0.6f; p.vcoModLfo = 0.02f;
            p.env1A = 0.01f; p.env1D = 0.5f; p.env1S = 0.55f; p.env1R = 0.3f;
            p.env2A = 0.01f; p.env2D = 0.5f; p.env2S = 0.92f; p.env2R = 0.35f;
            p.vcaLevel = 0.85f;
        }));
        v.push_back (make ("SUPER SAW PAD", [](Params& p) {
            p.assignMode = POLY1; p.volume = 0.68f;
            p.vco1Wave = W1_SAW; p.vco2Wave = W2_SAW; p.sourceMix = 0.5f; p.vco2Fine = 10.f;
            p.lfoRate = 0.5f; p.vcfLfoAmt = 0.05f;
            p.vcfCutoff = 0.48f; p.vcfRes = 0.15f; p.vcfEnvAmt = 0.28f; p.vcfKbd = 0.4f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.45f; p.env1D = 0.6f; p.env1S = 0.6f; p.env1R = 0.5f;
            p.env2A = 0.6f; p.env2D = 0.6f; p.env2S = 0.9f; p.env2R = 0.55f;
            p.vcaLevel = 0.82f;
        }));
        v.push_back (make ("UNISON PWM", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.6f;
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_LFO; p.pwmAmount = 0.35f;
            p.vco2Wave = W2_SAW; p.sourceMix = 0.35f; p.lfoRate = 1.2f;
            p.vcfCutoff = 0.5f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.2f;
            p.env1A = 0.02f; p.env1D = 0.4f; p.env1S = 0.35f; p.env1R = 0.3f;
            p.env2A = 0.04f; p.env2D = 0.45f; p.env2S = 0.88f; p.env2R = 0.3f;
        }));
        v.push_back (make ("BASS UNISON", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.5f;
            p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_PULSE; p.vco2Range = 0; p.sourceMix = 0.45f;
            p.vco2Fine = 2.f;
            p.vcfCutoff = 0.27f; p.vcfRes = 0.25f; p.vcfEnvAmt = 0.3f; p.vcfKbd = 0.3f;
            p.env1A = 0.002f; p.env1D = 0.22f; p.env1S = 0.1f; p.env1R = 0.15f;
            p.env2A = 0.002f; p.env2D = 0.35f; p.env2S = 0.78f; p.env2R = 0.18f;
        }));
        v.push_back (make ("REESE BASS", [](Params& p) {
            p.assignMode = SOLO; p.volume = 0.78f;
            p.vco1Wave = W1_SAW; p.vco1Range = 0; p.vco2Wave = W2_SAW; p.vco2Range = 0;
            p.sourceMix = 0.5f; p.vco2Fine = 14.f;
            p.vcfCutoff = 0.3f; p.vcfRes = 0.2f; p.vcfEnvAmt = 0.28f; p.vcfKbd = 0.25f; p.vcfSlope = SLOPE_24;
            p.env1A = 0.002f; p.env1D = 0.3f; p.env1S = 0.2f; p.env1R = 0.15f;
            p.env2A = 0.002f; p.env2D = 0.4f; p.env2S = 0.85f; p.env2R = 0.18f;
            p.vcaLevel = 0.95f;
        }));
        v.push_back (make ("SOFT UNISON", [](Params& p) {
            p.assignMode = UNISON; p.volume = 0.58f;
            p.vco1Wave = W1_PULSE; p.pwmSource = PWM_MANUAL; p.pwmAmount = 0.5f;
            p.vco2Wave = W2_SAW; p.vco2Range = 0; p.sourceMix = 0.45f; p.vco2Fine = 3.f;
            p.vcfCutoff = 0.4f; p.vcfRes = 0.16f; p.vcfEnvAmt = 0.2f; p.vcfSlope = SLOPE_12;
            p.env1A = 0.05f; p.env1D = 0.4f; p.env1S = 0.4f; p.env1R = 0.32f;
            p.env2A = 0.08f; p.env2D = 0.45f; p.env2S = 0.88f; p.env2R = 0.35f;
        }));
        v.push_back (make ("INIT PATCH", [](Params& p) {
            (void) p;
        }));

        return v;
    }
}

const Patch* factoryPatches()
{
    static const std::vector<Patch> patches = buildFactory();
    return patches.data();
}

int numFactoryPatches()
{
    static const int n = (int) buildFactory().size();
    return n;
}
}