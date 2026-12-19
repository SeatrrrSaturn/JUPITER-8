#pragma once
#include <cmath>
// Jupiter-8 (JP-8) parameter model - derived from the Roland JP-8 Service Notes (2nd ed.)
// Module Board OPH124 circuit diagram (pp.12) and Panel Boards C/D/E (pp.17).

namespace jp8
{
    enum AssignMode { SOLO = 0, UNISON = 1, POLY1 = 2, POLY2 = 3 };
    enum ArpMode    { ARP_OFF = 0, ARP_UP = 1, ARP_DOWN = 2, ARP_UPDOWN = 3, ARP_RANDOM = 4 };
    enum LfoWave    { LFO_SINE = 0, LFO_SAW = 1, LFO_SQUARE = 2, LFO_RANDOM = 3 };
    enum ModDest    { DEST_VCO1 = 0, DEST_BOTH = 1, DEST_VCO2 = 2 };
    enum PwmSource  { PWM_LFO = 0, PWM_MANUAL = 1, PWM_ENV1 = 2 };
    enum Vco1Wave   { W1_TRI = 0, W1_SAW = 1, W1_PULSE = 2, W1_SQUARE = 3 };
    enum Vco2Wave   { W2_SINE = 0, W2_SAW = 1, W2_PULSE = 2, W2_NOISE = 3 };
    enum EnvSelect  { ENV1 = 0, ENV2 = 1 };
    enum SlopeSel   { SLOPE_24 = 0, SLOPE_12 = 1 };
    enum Polarity   { POL_POS = 0, POL_NEG = 1 };

    // VCO range offsets in semitones: 16', 8', 4', 2'
    static const float kRangeSemi[4] = { -12.0f, 0.0f, 12.0f, 24.0f };

    struct Params
    {
        // system
        float volume = 0.72f;        // 0..1
        float balance = 0.5f;        // 0..1 (L .. R)
        float masterTune = 0.0f;     // -50..+50 cents
        bool  portamentoOn = false;
        float portamentoTime = 0.0f; // 0..1 -> 0..4 s
        int   assignMode = POLY1;
        bool  keyHold = false;
        int   arpMode = ARP_OFF;
        int   arpRange = 1;          // 1..4 octaves
        float arpRate = 8.0f;        // 1..20 Hz

        // LFO (Panel C: VR1 RATE, VR2 DELAY, S1 WAVE FORM)
        float lfoRate = 5.0f;        // 0.05..40 Hz
        float lfoDelay = 0.0f;       // 0..4 s
        int   lfoWave = LFO_SINE;

        // VCO modulator (VR3 LFO, VR4 ENV, S2 dest; VR5 PWM, S3 PWM source; VR6 CROSS MOD)
        float vcoModLfo = 0.0f;
        float vcoModEnv = 0.0f;
        int   vcoModDest = DEST_BOTH;
        float pwmAmount = 0.5f;
        int   pwmSource = PWM_MANUAL;
        float crossMod = 0.0f;

        // VCO-1 (S4 RANGE, S5 WAVE FORM)
        int   vco1Range = 1;
        int   vco1Wave = W1_SAW;

        // VCO-2 (VR7 RANGE, S6 LOW FREQ, S7 SYNC, VR8 FINE, S8 WAVE FORM)
        int   vco2Range = 1;
        bool  vco2LowFreq = false;
        float vco2Fine = 0.0f;       // -50..+50 cents
        bool  vco2Sync = false;
        int   vco2Wave = W2_SAW;

        float sourceMix = 0.5f;      // 0 = VCO-1 only, 0.5 = both, 1 = VCO-2 only

        // HPF (VR10 CUT OFF)
        float hpfCutoff = 0.0f;

        // VCF (VR11 CUTOFF, VR12 RES, VR13 ENV, VR14 LFO, VR15 KYBD, S3 SLOPE, SW ENV-1/2)
        float vcfCutoff = 0.55f;
        float vcfRes = 0.15f;
        float vcfEnvAmt = 0.30f;
        int   vcfEnvSel = ENV1;
        float vcfLfoAmt = 0.0f;
        float vcfKbd = 0.30f;
        int   vcfSlope = SLOPE_24;

        // VCA (LEVEL, LFO MOD)
        float vcaLevel = 0.80f;
        float vcaLfoAmt = 0.0f;

        // ENV-1 (A D S R, KYBD FOLLOW, POLARITY)
        float env1A = 0.03f, env1D = 0.35f, env1S = 0.70f, env1R = 0.30f;
        bool  env1Kbd = false;
        int   env1Polarity = POL_POS;

        // ENV-2 (A D S R, KYBD FOLLOW)
        float env2A = 0.05f, env2D = 0.40f, env2S = 0.80f, env2R = 0.35f;
        bool  env2Kbd = false;
    };

    // parameter id strings shared between processor, UI and preset serializer
    namespace ids
    {
        static constexpr const char* volume = "volume";
        static constexpr const char* balance = "balance";
        static constexpr const char* masterTune = "masterTune";
        static constexpr const char* portamentoOn = "portamentoOn";
        static constexpr const char* portamentoTime = "portamentoTime";
        static constexpr const char* assignMode = "assignMode";
        static constexpr const char* keyHold = "keyHold";
        static constexpr const char* arpMode = "arpMode";
        static constexpr const char* arpRange = "arpRange";
        static constexpr const char* arpRate = "arpRate";
        static constexpr const char* lfoRate = "lfoRate";
        static constexpr const char* lfoDelay = "lfoDelay";
        static constexpr const char* lfoWave = "lfoWave";
        static constexpr const char* vcoModLfo = "vcoModLfo";
        static constexpr const char* vcoModEnv = "vcoModEnv";
        static constexpr const char* vcoModDest = "vcoModDest";
        static constexpr const char* pwmAmount = "pwmAmount";
        static constexpr const char* pwmSource = "pwmSource";
        static constexpr const char* crossMod = "crossMod";
        static constexpr const char* vco1Range = "vco1Range";
        static constexpr const char* vco1Wave = "vco1Wave";
        static constexpr const char* vco2Range = "vco2Range";
        static constexpr const char* vco2LowFreq = "vco2LowFreq";
        static constexpr const char* vco2Fine = "vco2Fine";
        static constexpr const char* vco2Sync = "vco2Sync";
        static constexpr const char* vco2Wave = "vco2Wave";
        static constexpr const char* sourceMix = "sourceMix";
        static constexpr const char* hpfCutoff = "hpfCutoff";
        static constexpr const char* vcfCutoff = "vcfCutoff";
        static constexpr const char* vcfRes = "vcfRes";
        static constexpr const char* vcfEnvAmt = "vcfEnvAmt";
        static constexpr const char* vcfEnvSel = "vcfEnvSel";
        static constexpr const char* vcfLfoAmt = "vcfLfoAmt";
        static constexpr const char* vcfKbd = "vcfKbd";
        static constexpr const char* vcfSlope = "vcfSlope";
        static constexpr const char* vcaLevel = "vcaLevel";
        static constexpr const char* vcaLfoAmt = "vcaLfoAmt";
        static constexpr const char* env1A = "env1A";
        static constexpr const char* env1D = "env1D";
        static constexpr const char* env1S = "env1S";
        static constexpr const char* env1R = "env1R";
        static constexpr const char* env1Kbd = "env1Kbd";
        static constexpr const char* env1Polarity = "env1Polarity";
        static constexpr const char* env2A = "env2A";
        static constexpr const char* env2D = "env2D";
        static constexpr const char* env2S = "env2S";
        static constexpr const char* env2R = "env2R";
        static constexpr const char* env2Kbd = "env2Kbd";
    }

    // ---- mapping helpers (normalized 0..1 -> physical) ----
    inline float mapAttack (float x)  { return 0.001f * std::pow (5000.0f, x); }   // 1 ms .. 5 s
    inline float mapDecay  (float x)  { return 0.001f * std::pow (10000.0f, x); }  // 1 ms .. 10 s
    inline float mapRelease(float x)  { return 0.001f * std::pow (10000.0f, x); }
    inline float mapPorta  (float x)  { return x * x * 4.0f; }                     // 0 .. 4 s
    inline float mapLfoRate(float hz) { return hz; }
    inline float mapCutoffHz (float x) { return 20.0f * std::pow (1000.0f, x); }   // 20 Hz .. 20 kHz
    inline float mapHpfHz (float x)   { return 10.0f * std::pow (200.0f, x); }     // 10 Hz .. 2 kHz

    // Factory presets -----------------------------------------------------------
    struct Patch
    {
        const char* name;
        Params p;
    };
    const Patch* factoryPatches();   // 64 entries, bank A..H x 1..8
    int numFactoryPatches();
}