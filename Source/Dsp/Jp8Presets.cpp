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

        // Roland Jupiter-8 original 64 factory patches (banks 1-8, 11-88)
        // Control positions transcribed from the Factory Patch Sheets
        // (cross-checked with the Vintage Factory bank data: oscillators,
        //  VCF/VCA/ENV-1/ENV-2, LFO, modulation and performance switches).
        // 11 NEG SYNC
        v.push_back (make ("NEG SYNC", [](Params& p) {
            p.assignMode = POLY1;
            p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 0.66667f; p.vco2Wave = W2_PULSE; p.vco2Sync = true;
            p.vco2Fine = -8.79999f; p.sourceMix = 0.688f;
            p.vcoModLfo = 1.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.58f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.836f; p.vcfRes = 0.608f;
            p.vcfEnvAmt = 0.676f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.032f; p.vcfKbd = 0.036f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.064f;
            p.lfoRate = 0.44638f; p.lfoDelay = 0.8335f; p.lfoWave = LFO_SINE;
            p.env1A = 0.35f; p.env1D = 0.5365f; p.env1S = 0.42f; p.env1R = 0.124f;
            p.env1Kbd = true; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.36f; p.env2S = 0.792f; p.env2R = 0.1105f; p.env2Kbd = false;
        }));

        // 12 NEG PLUCK
        v.push_back (make ("NEG PLUCK", [](Params& p) {
            p.assignMode = POLY1;
            p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 0.0f; p.vco2Wave = W2_SINE; p.vco2Sync = true;
            p.vco2Fine = 0.0f; p.sourceMix = 0.5f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.72f; p.pwmSource = PWM_LFO; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 1.0f; p.vcfRes = 0.5215f;
            p.vcfEnvAmt = 0.612f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.429f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.57628f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.463f; p.env1D = 0.59125f; p.env1S = 0.1695f; p.env1R = 0.5915f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 13 JUICY FUNK
        v.push_back (make ("JUICY FUNK", [](Params& p) {
            p.assignMode = POLY1;
            p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.33333f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 5.10001f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.76125f; p.vcfRes = 1.0f;
            p.vcfEnvAmt = 0.76375f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.144f;
            p.vcfKbd = 0.5265f; p.vcfSlope = SLOPE_24; p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f;
            p.lfoRate = 0.05f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.30375f; p.env1D = 0.43925f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 14 SYNC SWEEP
        v.push_back (make ("SYNC SWEEP", [](Params& p) {
            p.assignMode = POLY1;
            p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Sync = true;
            p.vco2Fine = 0.50015f; p.sourceMix = 0.492f;
            p.vcoModLfo = 1.0f; p.vcoModEnv = 0.42f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.66f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.504f; p.vcfRes = 0.648f;
            p.vcfEnvAmt = 0.4675f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.1505f;
            p.vcfKbd = 0.60425f; p.vcfSlope = SLOPE_24; p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f;
            p.lfoRate = 0.50559f; p.lfoDelay = 1.24633f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.51239f; p.env1S = 0.34f; p.env1R = 0.24657f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.62068f; p.env2S = 1.0f; p.env2R = 0.0832f; p.env2Kbd = false;
        }));

        // 15 CARS SYNC
        v.push_back (make ("CARS SYNC", [](Params& p) {
            p.assignMode = SOLO; p.vco1Range = 0; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Sync = true; p.vco2Fine = 0.0f; p.sourceMix = 1.0f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.46525f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.60575f; p.vcfRes = 0.00275f;
            p.vcfEnvAmt = 0.5f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 0.05f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.645f; p.env1S = 0.07325f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.2945f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 16 SYNC LEAD
        v.push_back (make ("SYNC LEAD", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.0f; p.vco2Wave = W2_SAW; p.vco2Sync = true; p.vco2Fine = 0.0f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.83525f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.852f; p.vcfRes = 0.36f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 3.38898f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.53475f; p.env1S = 0.394f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 17 HAMMER LEAD
        v.push_back (make ("HAMMER LEAD", [](Params& p) {
            p.assignMode = SOLO; p.vco1Range = 0; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE; p.vco2Sync = true; p.vco2Fine = 13.6f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.084f; p.vcfRes = 0.44f;
            p.vcfEnvAmt = 0.88f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.68f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 6.60461f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.32f; p.env1S = 0.80025f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.09525f; p.env2Kbd = false;
        }));

        // 18 DUKE LEAD
        v.push_back (make ("DUKE LEAD", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE;
            p.vco2Fine = 2.25f; p.sourceMix = 0.5f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.755f; p.pwmSource = PWM_LFO; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.316f; p.vcfRes = 0.284f;
            p.vcfEnvAmt = 0.92f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.5763f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.1875f; p.env1S = 0.61775f; p.env1R = 0.136f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.1465f; p.env2Kbd = false;
        }));

        // 21 CLAV
        v.push_back (make ("CLAV", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE;
            p.vco2Fine = -4.0f; p.sourceMix = 0.5f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.68825f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.90325f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.50446f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 2.53844f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.5097f; p.env1D = 0.43096f; p.env1S = 0.764f; p.env1R = 0.3575f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.56308f; p.env2S = 0.012f; p.env2R = 0.27491f; p.env2Kbd = false;
        }));

        // 22 HARPSICHORD
        v.push_back (make ("HARPSICHORD", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 0.0f; p.sourceMix = 0.568f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.812f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.776f; p.vcfCutoff = 0.67f; p.vcfRes = 0.192f;
            p.vcfEnvAmt = 0.5915f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.7135f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 3.41964f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.4095f; p.env1S = 0.22025f; p.env1R = 0.0705f;
            p.env1Kbd = true; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.596f; p.env2S = 0.0f; p.env2R = 0.3625f; p.env2Kbd = false;
        }));

        // 23 ECHO PIANO
        v.push_back (make ("ECHO PIANO", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW; p.vco2Range = 0.66667f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 0.5f; p.sourceMix = 0.616f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.7205f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.30575f; p.vcfRes = 0.4505f;
            p.vcfEnvAmt = 0.412f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.504f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 1.78005f; p.lfoDelay = 0.00196f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 1.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.62f; p.env2S = 0.552f; p.env2R = 0.5775f; p.env2Kbd = false;
        }));

        // 24 MELLOW RHODES
        v.push_back (make ("MELLOW RHODES", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_PULSE; p.vco2Range = 1.0f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 0.25009f; p.sourceMix = 0.38f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.21975f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.45225f; p.vcfRes = 0.5585f;
            p.vcfEnvAmt = 0.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.564f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.828f; p.lfoRate = 4.1489f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.47025f; p.env2S = 0.316f; p.env2R = 0.172f; p.env2Kbd = true;
        }));

        // 25 HONKY TONK
        v.push_back (make ("HONKY TONK", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 11.9f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.4605f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.29075f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.8785f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.408f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 9.3293f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.548f; p.env1S = 0.588f; p.env1R = 0.724f;
            p.env1Kbd = true; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.576f; p.env2S = 0.0f; p.env2R = 0.444f; p.env2Kbd = true;
        }));

        // 26 XYLO
        v.push_back (make ("XYLO", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_TRI;
            p.vco2Range = 1.0f; p.vco2Wave = W2_PULSE; p.vco2Sync = true; p.vco2Fine = 0.0f; p.sourceMix = 0.46f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.03325f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.194f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.59325f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.952f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 1.33656f; p.lfoDelay = 0.02405f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.32825f; p.env1S = 0.004f; p.env1R = 0.664f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.38f; p.env2S = 0.208f; p.env2R = 0.504f; p.env2Kbd = true;
        }));

        // 27 SITAR
        v.push_back (make ("SITAR", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_PULSE; p.vco2Range = 0.0f; p.vco2Wave = W2_SINE;
            p.vco2Fine = 4.0f; p.sourceMix = 0.0f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.748f; p.pwmSource = PWM_LFO; p.crossMod = 0.0f;
            p.hpfCutoff = 0.708f; p.vcfCutoff = 0.628f; p.vcfRes = 0.797f;
            p.vcfEnvAmt = 0.536f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.032f; p.vcfKbd = 0.028f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 2.35592f; p.lfoDelay = 0.02405f; p.lfoWave = LFO_SINE;
            p.env1A = 0.528f; p.env1D = 0.368f; p.env1S = 0.02f; p.env1R = 0.764f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.456f; p.env2S = 0.312f; p.env2R = 0.457f; p.env2Kbd = true;
        }));

        // 28 HARP
        v.push_back (make ("HARP", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_TRI;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 1.59999f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.328f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.0f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.888f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.692f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 0.05f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.472f; p.env1S = 0.5435f; p.env1R = 0.75625f;
            p.env1Kbd = true; p.env1Polarity = POL_POS;
            p.env2A = 0.16175f; p.env2D = 0.504f; p.env2S = 0.0f; p.env2R = 0.644f; p.env2Kbd = true;
        }));

        // 31 LO STRINGS
        v.push_back (make ("LO STRINGS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE;
            p.vco2Fine = 12.79999f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.496f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.47375f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.208f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.128f; p.lfoRate = 4.96096f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.488f; p.env1D = 0.668f; p.env1S = 0.6755f; p.env1R = 0.48825f;
            p.env1Kbd = true; p.env1Polarity = POL_POS;
            p.env2A = 0.544f; p.env2D = 0.648f; p.env2S = 0.58f; p.env2R = 0.44f; p.env2Kbd = true;
        }));

        // 32 MID STRINGS
        v.push_back (make ("MID STRINGS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 12.8f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.443f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.636f; p.vcfRes = 0.004f;
            p.vcfEnvAmt = 0.248f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.132f; p.lfoRate = 3.50598f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.488f; p.env1D = 0.704f; p.env1S = 0.5555f; p.env1R = 0.41225f;
            p.env1Kbd = true; p.env1Polarity = POL_POS;
            p.env2A = 0.528f; p.env2D = 0.58f; p.env2S = 0.548f; p.env2R = 0.396f; p.env2Kbd = true;
        }));

        // 33 HI STRINGS
        v.push_back (make ("HI STRINGS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.66667f; p.vco2Wave = W2_PULSE; p.vco2Fine = 8.7f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.004f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.496f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.598f; p.vcfRes = 0.004f;
            p.vcfEnvAmt = 0.34f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.132f; p.lfoRate = 4.96096f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.528f; p.env2D = 0.648f; p.env2S = 0.548f; p.env2R = 0.4045f; p.env2Kbd = true;
        }));

        // 34 MELLOW STRINGS
        v.push_back (make ("MELLOW STRINGS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 4.0f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.004f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.496f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.57075f; p.vcfRes = 0.004f;
            p.vcfEnvAmt = 0.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.46f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 4.96096f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.512f; p.env2D = 0.64f; p.env2S = 0.528f; p.env2R = 0.444f; p.env2Kbd = true;
        }));

        // 35 LO BRASS
        v.push_back (make ("LO BRASS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.0f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 4.8f; p.sourceMix = 0.472f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.43949f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.892f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.096f; p.lfoRate = 5.45801f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.308f; p.env1D = 0.544f; p.env1S = 0.312f; p.env1R = 0.232f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 0.708f; p.env2R = 0.404f; p.env2Kbd = false;
        }));

        // 36 HI BRASS
        v.push_back (make ("HI BRASS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW; p.vco2Range = 0.33333f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 8.5f; p.sourceMix = 0.388f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.34075f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.096f; p.lfoRate = 5.45801f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.38f; p.env1D = 0.592f; p.env1S = 0.464f; p.env1R = 0.556f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.464f; p.env2S = 0.74f; p.env2R = 0.456f; p.env2Kbd = false;
        }));

        // 37 S/H BRASS
        v.push_back (make ("S/H BRASS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.0f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 13.0f; p.sourceMix = 0.492f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.476f; p.vcfRes = 0.58f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.74f; p.vcfKbd = 0.112f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.088f;
            p.lfoRate = 7.98945f; p.lfoDelay = 2.80586f; p.lfoWave = LFO_RANDOM;
            p.env1A = 0.312f; p.env1D = 0.6105f; p.env1S = 0.424f; p.env1R = 0.464f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.48f; p.env2S = 0.808f; p.env2R = 0.304f; p.env2Kbd = false;
        }));

        // 38 SYNTH BRASS
        v.push_back (make ("SYNTH BRASS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.0f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 12.8f; p.sourceMix = 0.492f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.21925f; p.vcfRes = 0.2925f;
            p.vcfEnvAmt = 0.94f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.484f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.076f; p.lfoRate = 5.45801f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.232f; p.env1D = 0.448f; p.env1S = 0.464f; p.env1R = 0.12f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.284f; p.env2S = 0.58f; p.env2R = 0.156f; p.env2Kbd = false;
        }));

        // 41 CHORUS ORGAN
        v.push_back (make ("CHORUS ORGAN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE;
            p.vco2Fine = 8.0f; p.sourceMix = 0.476f;
            p.vcoModLfo = 0.052f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.208f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.429f; p.vcfRes = 0.924f;
            p.vcfEnvAmt = 0.236f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 3.82092f; p.lfoDelay = 0.94935f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 42 BELL ORGAN
        v.push_back (make ("BELL ORGAN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI;
            p.vco2Range = 0.86111f; p.vco2Wave = W2_PULSE; p.vco2Fine = 8.0f; p.sourceMix = 0.412f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.072f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.3462f; p.vcfRes = 0.12f;
            p.vcfEnvAmt = 0.708f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.444f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.588f;
            p.lfoRate = 8.19842f; p.lfoDelay = 0.37402f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.5f; p.env1S = 0.408f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 43 COMBO ORGAN
        v.push_back (make ("COMBO ORGAN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI; p.vco2Range = 0.66667f; p.vco2Wave = W2_SINE;
            p.vco2Fine = 8.0f; p.sourceMix = 0.476f;
            p.vcoModLfo = 0.048f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.008f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.9665f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.22f; p.lfoRate = 10.25876f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 44 CHIFF ORGAN
        v.push_back (make ("CHIFF ORGAN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.83333f; p.vco2Wave = W2_PULSE; p.vco2Sync = true;
            p.vco2Fine = 0.0f; p.sourceMix = 0.448f;
            p.vcoModLfo = 0.0085f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.172f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.34275f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.044f; p.vcfKbd = 0.652f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.244f; p.lfoRate = 1.2089f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.288f; p.env1S = 0.176f; p.env1R = 0.02f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.484f; p.env2D = 0.336f; p.env2S = 1.0f; p.env2R = 0.176f; p.env2Kbd = false;
        }));

        // 45 PIPE ORGAN
        v.push_back (make ("PIPE ORGAN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 1.0f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 0.0f; p.sourceMix = 0.66f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.26f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.0f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.61f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 8.39566f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.228f; p.env1D = 0.288f; p.env1S = 1.0f; p.env1R = 1.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.352f; p.env2D = 0.336f; p.env2S = 1.0f; p.env2R = 0.444f; p.env2Kbd = false;
        }));

        // 46 ORGAN BASS PEDALS
        v.push_back (make ("ORGAN BASS PEDALS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.33333f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 2.4f; p.sourceMix = 0.428f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.156f; p.vcfRes = 0.344f;
            p.vcfEnvAmt = 0.392f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 3.30854f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 1.0f; p.env1S = 1.0f; p.env1R = 0.1505f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.1505f; p.env2Kbd = false;
        }));

        // 47 DRAWBAR ORGAN
        v.push_back (make ("DRAWBAR ORGAN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.52778f; p.vco2Wave = W2_SAW; p.vco2Fine = 2.4f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.572f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.44175f; p.vcfRes = 0.764f;
            p.vcfEnvAmt = 0.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 6.77764f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 1.0f; p.env1S = 1.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.0625f; p.env2Kbd = false;
        }));

        // 48 HARMONIC PERCUSSION
        v.push_back (make ("HARMONIC PERCUSSION", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_SQUARE; p.vco2Range = 1.0f; p.vco2Wave = W2_SINE;
            p.vco2Fine = 2.4f; p.sourceMix = 1.0f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.676f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.584f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 6.77764f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.028f; p.env1D = 0.124f; p.env1S = 0.084f; p.env1R = 0.1255f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.456f; p.env2S = 0.0f; p.env2R = 0.121f; p.env2Kbd = false;
        }));

        // 51 TRAIN CHUG
        v.push_back (make ("TRAIN CHUG", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.02778f; p.vco2Wave = W2_NOISE; p.vco2LowFreq = true;
            p.vco2Fine = 0.0f; p.sourceMix = 0.684f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 1.0f;
            p.hpfCutoff = 0.076f; p.vcfCutoff = 0.02675f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.72f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 10.07198f; p.lfoDelay = 4.0f; p.lfoWave = LFO_SAW;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.156f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.8425f; p.env2Kbd = false;
        }));

        // 52 TRAIN HORN
        v.push_back (make ("TRAIN HORN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 0.22222f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 100.0f; p.sourceMix = 0.544f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.136f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.104f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.82125f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.18f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.684f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 9.89426f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.332f; p.env1D = 1.0f; p.env1S = 1.0f; p.env1R = 0.7225f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.264f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.4785f; p.env2Kbd = false;
        }));

        // 53 JUNGLE BEASTS
        v.push_back (make ("JUNGLE BEASTS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI;
            p.vco2Range = 1.0f; p.vco2Wave = W2_SINE; p.vco2LowFreq = true; p.vco2Fine = 0.0f; p.sourceMix = 0.0f;
            p.vcoModLfo = 1.0f; p.vcoModEnv = 1.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 1.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.26f; p.vcfRes = 0.992f;
            p.vcfEnvAmt = 0.74f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.684f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 39.99999f; p.lfoDelay = 0.0f; p.lfoWave = LFO_RANDOM;
            p.env1A = 0.632f; p.env1D = 0.744f; p.env1S = 0.008f; p.env1R = 0.1305f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.38f; p.env2Kbd = false;
        }));

        // 54 BIRDS
        v.push_back (make ("BIRDS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI;
            p.vco2Range = 0.02778f; p.vco2Wave = W2_SAW; p.vco2LowFreq = true; p.vco2Fine = 0.0f; p.sourceMix = 0.0f;
            p.vcoModLfo = 0.836f; p.vcoModEnv = 0.84f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 1.0f;
            p.hpfCutoff = 1.0f; p.vcfCutoff = 0.72f; p.vcfRes = 0.54f;
            p.vcfEnvAmt = 0.34f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 7.09351f; p.lfoDelay = 0.0f; p.lfoWave = LFO_RANDOM;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.008f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.508f; p.env2D = 0.008f; p.env2S = 1.0f; p.env2R = 0.384f; p.env2Kbd = false;
        }));

        // 55 SOLO VOICE
        v.push_back (make ("SOLO VOICE", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_TRI; p.vco2Range = 1.0f; p.vco2Wave = W2_SINE;
            p.vco2Fine = 13.59999f; p.sourceMix = 0.424f;
            p.vcoModLfo = 0.112f; p.vcoModEnv = 0.72f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.50875f; p.vcfRes = 0.6f;
            p.vcfEnvAmt = 0.392f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 7.63398f; p.lfoDelay = 0.32037f; p.lfoWave = LFO_SINE;
            p.env1A = 0.084f; p.env1D = 0.264f; p.env1S = 0.44075f; p.env1R = 0.6065f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.392f; p.env2D = 0.752f; p.env2S = 1.0f; p.env2R = 0.1465f; p.env2Kbd = false;
        }));

        // 56 CHOIR VOICES
        v.push_back (make ("CHOIR VOICES", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.66667f; p.vco2Wave = W2_PULSE; p.vco2Fine = 4.85001f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.04075f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.54f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.5545f; p.vcfRes = 0.64f;
            p.vcfEnvAmt = 0.1f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.46923f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.468f; p.env1D = 0.692f; p.env1S = 0.556f; p.env1R = 0.5185f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.22f; p.env2D = 0.752f; p.env2S = 1.0f; p.env2R = 0.4225f; p.env2Kbd = false;
        }));

        // 57 TOMITA CHIME
        v.push_back (make ("TOMITA CHIME", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_TRI; p.vco2Range = 0.66667f; p.vco2Wave = W2_SINE;
            p.vco2Fine = 0.0f; p.sourceMix = 0.376f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.628f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.012f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 4.73924f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.4915f; p.env1R = 0.5235f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.58f; p.env2S = 1.0f; p.env2R = 0.7825f; p.env2Kbd = false;
        }));

        // 58 GONG
        v.push_back (make ("GONG", [](Params& p) {
            p.assignMode = UNISON; p.vco1Range = 1; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.58333f; p.vco2Wave = W2_SINE; p.vco2Fine = 0.8f; p.sourceMix = 0.452f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.4f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.533f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.6f; p.vcfRes = 0.44f;
            p.vcfEnvAmt = 0.436f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 2.41863f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.52f; p.env1S = 0.432f; p.env1R = 0.6865f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.732f; p.env2Kbd = false;
        }));

        // 61 STARTING UP
        v.push_back (make ("STARTING UP", [](Params& p) {
            p.assignMode = UNISON; p.vco1Range = 0; p.vco1Wave = W1_SAW; p.vco2Range = 1.0f; p.vco2Wave = W2_SINE;
            p.vco2Fine = 41.60001f; p.sourceMix = 0.0f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.636f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.52f; p.pwmSource = PWM_LFO; p.crossMod = 0.6f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.664f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.5f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.064f; p.vcfKbd = 0.652f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.384f; p.lfoRate = 0.88203f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.89625f; p.env1D = 1.0f; p.env1S = 1.0f; p.env1R = 0.8345f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.624f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.6705f; p.env2Kbd = false;
        }));

        // 62 POLY RHYTHMS
        v.push_back (make ("POLY RHYTHMS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.61111f; p.vco2Wave = W2_PULSE; p.vco2LowFreq = true;
            p.vco2Fine = 24.8f; p.sourceMix = 0.508f;
            p.vcoModLfo = 0.524f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.68f; p.pwmSource = PWM_ENV1; p.crossMod = 1.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.444f; p.vcfRes = 0.816f;
            p.vcfEnvAmt = 0.092f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 1.0f; p.vcfKbd = 0.524f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 8.59758f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SAW;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.1505f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.7385f; p.env2Kbd = false;
        }));

        // 63 KLINGONS
        v.push_back (make ("KLINGONS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 0.0f; p.sourceMix = 0.0f;
            p.vcoModLfo = 1.0f; p.vcoModEnv = 0.6f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 1.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.644f; p.vcfRes = 0.392f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.204f;
            p.lfoRate = 2.60047f; p.lfoDelay = 2.43932f; p.lfoWave = LFO_SAW;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.192f; p.env1R = 0.4305f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.756f; p.env2Kbd = false;
        }));

        // 64 MUSIC OF THE SPHERES
        v.push_back (make ("MUSIC OF THE SPHERES", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.22222f; p.vco2Wave = W2_PULSE; p.vco2LowFreq = true;
            p.vco2Fine = 0.0f; p.sourceMix = 0.0f;
            p.vcoModLfo = 1.0f; p.vcoModEnv = 0.004f; p.vcoModDest = DEST_VCO2;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.3f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.716f; p.vcfRes = 0.392f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.204f; p.lfoRate = 4.73925f; p.lfoDelay = 0.0f; p.lfoWave = LFO_RANDOM;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.756f; p.env2Kbd = false;
        }));

        // 65 ECHO
        v.push_back (make ("ECHO", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SAW;
            p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE; p.vco2LowFreq = true; p.vco2Fine = -75.2f; p.sourceMix = 0.0f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.66f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.7955f; p.vcfRes = 0.084f;
            p.vcfEnvAmt = 0.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 0.05f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 1.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.504f; p.env2S = 0.0f; p.env2R = 0.64f; p.env2Kbd = false;
        }));

        // 66 SOLAR WINDS
        v.push_back (make ("SOLAR WINDS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.0f; p.vco2Wave = W2_NOISE; p.vco2LowFreq = true;
            p.vco2Fine = -100.0f; p.sourceMix = 1.0f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.66f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.708f; p.vcfRes = 0.684f;
            p.vcfEnvAmt = 0.78f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.616f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 0.05f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.852f; p.env1S = 0.0f; p.env1R = 0.716f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.0f; p.env2D = 0.7f; p.env2S = 0.812f; p.env2R = 0.828f; p.env2Kbd = false;
        }));

        // 67 RHYTHM & SYNC
        v.push_back (make ("RHYTHM & SYNC", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.66667f; p.vco2Wave = W2_SAW; p.vco2Sync = true; p.vco2Fine = 12.0f; p.sourceMix = 1.0f;
            p.vcoModLfo = 1.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.668f; p.vcfRes = 0.296f;
            p.vcfEnvAmt = 0.188f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f;
            p.lfoRate = 7.43928f; p.lfoDelay = 2.43933f; p.lfoWave = LFO_RANDOM;
            p.env1A = 0.4f; p.env1D = 0.852f; p.env1S = 0.0f; p.env1R = 0.716f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.428f; p.env2D = 0.7f; p.env2S = 0.796f; p.env2R = 0.828f; p.env2Kbd = false;
        }));

        // 68 HANDCLAPS
        v.push_back (make ("HANDCLAPS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI;
            p.vco2Range = 0.0f; p.vco2Wave = W2_NOISE; p.vco2LowFreq = true;
            p.vco2Fine = -100.0f; p.sourceMix = 0.0f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 1.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.712f; p.vcfRes = 0.536f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.008f; p.vcfKbd = 0.004f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 24.92767f; p.lfoDelay = 0.0f; p.lfoWave = LFO_RANDOM;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.504f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.444f; p.env2D = 0.488f; p.env2S = 1.0f; p.env2R = 0.32f; p.env2Kbd = false;
        }));

        // 71 FAT FIFTHS
        v.push_back (make ("FAT FIFTHS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.19444f; p.vco2Wave = W2_PULSE; p.vco2Fine = 6.4f; p.sourceMix = 0.528f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.552f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.0f; p.vcfCutoff = 0.3395f; p.vcfRes = 0.57675f;
            p.vcfEnvAmt = 0.92f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.008f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 1.24809f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.3875f; p.env1S = 0.3145f; p.env1R = 0.312f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.488f; p.env2S = 0.732f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 72 FUZZY FIFTHS
        v.push_back (make ("FUZZY FIFTHS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.52778f; p.vco2Wave = W2_SAW; p.vco2Fine = 6.4f; p.sourceMix = 0.568f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.42f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.568f; p.vcfRes = 0.464f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.008f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 3.3017f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.012f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.676f; p.env2S = 0.42f; p.env2R = 0.628f; p.env2Kbd = false;
        }));

        // 73 UP FOURTH
        v.push_back (make ("UP FOURTH", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.13889f; p.vco2Wave = W2_PULSE; p.vco2Fine = 0.0f; p.sourceMix = 0.5f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.604f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.38f; p.vcfRes = 0.451f;
            p.vcfEnvAmt = 0.864f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.008f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 1.89365f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.52f; p.env1S = 0.304f; p.env1R = 0.012f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.44f; p.env2S = 0.784f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 74 DOWN FOURTH
        v.push_back (make ("DOWN FOURTH", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.19444f; p.vco2Wave = W2_PULSE; p.vco2Fine = 0.0f; p.sourceMix = 0.52f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.352f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.364f; p.vcfRes = 0.512f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.008f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.544f; p.env1S = 0.332f; p.env1R = 0.012f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.44f; p.env2S = 0.784f; p.env2R = 0.0f; p.env2Kbd = false;
        }));

        // 75 HORN FIFTH
        v.push_back (make ("HORN FIFTH", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW; p.vco2Range = 0.52778f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 4.8f; p.sourceMix = 0.52f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.344f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.248f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.008f; p.vcfKbd = 0.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.184f; p.env2D = 0.376f; p.env2S = 0.784f; p.env2R = 0.112f; p.env2Kbd = false;
        }));

        // 76 HORN TRITONE
        v.push_back (make ("HORN TRITONE", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW; p.vco2Range = 0.5f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 9.6f; p.sourceMix = 0.448f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.344f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.3425f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 1.0f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.004f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.0f; p.env1S = 0.508f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.184f; p.env2D = 0.376f; p.env2S = 0.784f; p.env2R = 0.264f; p.env2Kbd = false;
        }));

        // 77 MELLOW BLIP
        v.push_back (make ("MELLOW BLIP", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW; p.vco2Range = 0.33333f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 9.05f; p.sourceMix = 0.448f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.256f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.168f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.64f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.348f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_NEG;
            p.env2A = 0.184f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.368f; p.env2Kbd = false;
        }));

        // 78 HARD BLIP
        v.push_back (make ("HARD BLIP", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SAW; p.vco2Range = 0.33333f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 4.0f; p.sourceMix = 0.448f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.216f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.3949f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.75675f; p.vcfEnvSel = ENV2; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.348f; p.env1S = 0.0f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.184f; p.env2D = 0.364f; p.env2S = 1.0f; p.env2R = 0.368f; p.env2Kbd = false;
        }));

        // 81 CLARINET
        v.push_back (make ("CLARINET", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = -0.8f; p.sourceMix = 1.0f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.332f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.632f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.276f; p.env1D = 0.408f; p.env1S = 0.56f; p.env1R = 0.252f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.184f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.368f; p.env2Kbd = false;
        }));

        // 82 FLUTE
        v.push_back (make ("FLUTE", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_TRI; p.vco2Range = 0.0f; p.vco2Wave = W2_NOISE;
            p.vco2Fine = -0.8f; p.sourceMix = 0.028f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.396f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.464f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.86282f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.276f; p.env1D = 0.408f; p.env1S = 0.56f; p.env1R = 0.252f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.184f; p.env2D = 1.0f; p.env2S = 1.0f; p.env2R = 0.368f; p.env2Kbd = false;
        }));

        // 83 WHISTLE
        v.push_back (make ("WHISTLE", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 3; p.vco1Wave = W1_TRI; p.vco2Range = 0.0f; p.vco2Wave = W2_NOISE;
            p.vco2Fine = -0.8f; p.sourceMix = 0.02275f;
            p.vcoModLfo = 0.08672f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.21563f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.748f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.02439f;
            p.vcfKbd = 0.224f; p.vcfSlope = SLOPE_24; p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.06396f;
            p.lfoRate = 7.8017f; p.lfoDelay = 1.01472f; p.lfoWave = LFO_SINE;
            p.env1A = 0.224f; p.env1D = 0.30792f; p.env1S = 1.0f; p.env1R = 0.31135f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.184f; p.env2D = 0.6868f; p.env2S = 1.0f; p.env2R = 0.37775f; p.env2Kbd = false;
        }));

        // 84 CELLO
        v.push_back (make ("CELLO", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_PULSE; p.vco2Range = 0.0f; p.vco2Wave = W2_PULSE;
            p.vco2Fine = 2.4f; p.sourceMix = 0.52f; p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.34f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.57984f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.328f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.064f; p.vcfKbd = 0.424f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.92428f; p.lfoDelay = 0.63232f; p.lfoWave = LFO_SINE;
            p.env1A = 0.41413f; p.env1D = 0.35734f; p.env1S = 0.636f; p.env1R = 0.44373f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.324f; p.env2D = 0.42684f; p.env2S = 0.7f; p.env2R = 0.33048f; p.env2Kbd = true;
        }));

        // 85 VIOLIN
        v.push_back (make ("VIOLIN", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_PULSE;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Fine = 2.4f; p.sourceMix = 0.52f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.416f; p.pwmSource = PWM_ENV1; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.6205f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.328f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.048f; p.vcfKbd = 0.46f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.458f; p.lfoDelay = 0.34275f; p.lfoWave = LFO_SINE;
            p.env1A = 0.32f; p.env1D = 0.324f; p.env1S = 0.636f; p.env1R = 0.536f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.344f; p.env2D = 0.54f; p.env2S = 0.7f; p.env2R = 0.34f; p.env2Kbd = true;
        }));

        // 86 CHIME
        v.push_back (make ("CHIME", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 2; p.vco1Wave = W1_TRI; p.vco2Range = 0.66667f; p.vco2Wave = W2_SAW;
            p.vco2Fine = 2.4f; p.sourceMix = 0.728f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.0f; p.vcoModDest = DEST_BOTH;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_MANUAL; p.crossMod = 0.40775f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.092f; p.vcfRes = 0.47475f;
            p.vcfEnvAmt = 0.94f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.458f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.0f; p.env1D = 0.492f; p.env1S = 0.648f; p.env1R = 0.804f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.0f; p.env2D = 0.54f; p.env2S = 0.68f; p.env2R = 0.632f; p.env2Kbd = true;
        }));

        // 87 UPRIGHT BASS
        v.push_back (make ("UPRIGHT BASS", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 0; p.vco1Wave = W1_TRI;
            p.vco2Range = 0.33333f; p.vco2Wave = W2_PULSE; p.vco2Sync = true;
            p.vco2Fine = 2.4f; p.sourceMix = 0.472f;
            p.vcoModLfo = 0.0f; p.vcoModEnv = 0.264f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.84f; p.pwmSource = PWM_LFO; p.crossMod = 0.0f;
            p.hpfCutoff = 0.016f; p.vcfCutoff = 0.272f; p.vcfRes = 0.0f;
            p.vcfEnvAmt = 0.42f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.0f; p.vcfKbd = 0.552f; p.vcfSlope = SLOPE_24;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.0f; p.lfoRate = 5.458f; p.lfoDelay = 0.0f; p.lfoWave = LFO_SINE;
            p.env1A = 0.096f; p.env1D = 0.492f; p.env1S = 0.492f; p.env1R = 0.0f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.1f; p.env2D = 0.464f; p.env2S = 0.328f; p.env2R = 0.24f; p.env2Kbd = true;
        }));

        // 88 HARMONICA
        v.push_back (make ("HARMONICA", [](Params& p) {
            p.assignMode = POLY1; p.vco1Range = 1; p.vco1Wave = W1_SQUARE;
            p.vco2Range = 0.66667f; p.vco2Wave = W2_SAW; p.vco2Sync = true; p.vco2Fine = 0.0f; p.sourceMix = 0.62f;
            p.vcoModLfo = 0.20875f; p.vcoModEnv = 0.2395f; p.vcoModDest = DEST_VCO1;
            p.pwmAmount = 0.0f; p.pwmSource = PWM_LFO; p.crossMod = 0.0f;
            p.hpfCutoff = 0.256f; p.vcfCutoff = 0.4285f; p.vcfRes = 0.196f;
            p.vcfEnvAmt = 0.28f; p.vcfEnvSel = ENV1; p.vcfLfoAmt = 0.24125f; p.vcfKbd = 1.0f; p.vcfSlope = SLOPE_12;
            p.vcaLevel = 0.8f; p.vcaLfoAmt = 0.228f;
            p.lfoRate = 6.92669f; p.lfoDelay = 0.41081f; p.lfoWave = LFO_SINE;
            p.env1A = 0.256f; p.env1D = 0.58f; p.env1S = 0.508f; p.env1R = 0.412f;
            p.env1Kbd = false; p.env1Polarity = POL_POS;
            p.env2A = 0.41325f; p.env2D = 0.348f; p.env2S = 0.624f; p.env2R = 0.268f; p.env2Kbd = true;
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
