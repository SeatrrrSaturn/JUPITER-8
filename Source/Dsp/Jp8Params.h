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

    // -----------------------------------------------------------------------
    // Component values read off the Roland JP-8 Service Notes (2nd ed.)
    // Module Board OPH124 schematic:
    //   sheet 15 (p.15 scan): VCO-1 (IC2 3046) / VCO-2 (IC10 3046)
    //   sheet 16 (p.16 scan): HPF (26A/TR19A), VCF (IC27A IR3109),
    //                         VCA (TL458 28A/29A, TR25A/TR26A), ENV (IR3R01)
    // The DSP uses these as physical constants for time constants, pole
    // frequencies, integrator scaling and gain ratios.
    // -----------------------------------------------------------------------
    namespace comp
    {
        constexpr float kPi = 3.14159265358979323846f;

        // --- VCO-1 / VCO-2 (3046 expo pair, timing caps & compensation) ---
        constexpr float vcoC4  = 1.0e-9f;      // C4A  .001 uF  VCO-1 integrator
        constexpr float vcoC6  = 1000.0e-12f;  // C6A  1000 pF  VCO-1 compensation
        constexpr float vcoC7  = 10.0e-12f;    // C7A  10 pF    HF trim
        constexpr float vcoC8  = 15.0e-12f;    // C8A  15 pF    HF trim
        constexpr float vcoC21 = 1.0e-9f;      // C21A .001 uF  VCO-2 integrator
        constexpr float vcoC23 = 1000.0e-12f;  // C23A 1000 pF  VCO-2 compensation
        constexpr float vcoC24 = 10.0e-12f;    // C24A 10 pF    HF trim
        constexpr float vcoC25 = 15.0e-12f;    // C25A 15 pF    HF trim
        constexpr float vcoR18 = 1.8e3f;       // R18A 1.8 k    expo servo feedback
        constexpr float vcoR9  = 470.0e3f;     // R9A  470 k    VCO-1 summing
        // integrator scaling C6A/C4A and C23A/C21A (= 1.0 from the schematic)
        constexpr float vcoCoreScale1 = vcoC6 / vcoC4;
        constexpr float vcoCoreScale2 = vcoC23 / vcoC21;
        constexpr float vcoHfTrim1 = (vcoC7 + vcoC8) / vcoC6;   // 25/1000
        constexpr float vcoHfTrim2 = (vcoC24 + vcoC25) / vcoC23;

        // --- VCF: IC27A IR3109 4-pole OTA-C ladder ---
        constexpr float vcfC47 = 2400.0e-12f;  // C47A/C48A/C50A/C49A 2400 pF x4
        constexpr float vcfR68 = 68.0e3f;      // R146A/R147A/R149A/R150A/R151A/R153A/R154A/R152A/R148A/R155A 68 k
        constexpr float vcfR560 = 560.0f;      // R139A/R140A/R142A/R143A/R152A/R155A 560 R
        constexpr float vcfC46 = 0.1e-6f;      // C46A .1 uF input coupling
        constexpr float vcfR145 = 150.0f;      // R145A 150 R input
        constexpr float vcfR144 = 33.0e3f;     // R144A 33 k
        // RC unit pole of one ladder stage: 1 / (2*pi*68k*2400pF) = 975.3 Hz
        inline constexpr float vcfUnitHz ()
        {
            return 1.0f / (2.0f * kPi * vcfR68 * vcfC47);
        }
        // 68k / 560R input divider of each OTA stage: 560 / 68560 = 0.00817
        constexpr float vcfInputDiv = vcfR560 / (vcfR68 + vcfR560);

        // --- HPF: opamp 26A + TR19A JFET, VR10 CUT OFF ---
        constexpr float hpfC42  = 22.0e-9f;    // C42A .022 uF timing capacitor
        constexpr float hpfC43  = 10.0e-12f;   // C43A 10 pF feedback compensation
        constexpr float hpfC45  = 680.0e-12f;  // C45A 680 pF
        constexpr float hpfR130 = 100.0e3f;    // R130A 100 k input
        constexpr float hpfR141 = 150.0e3f;    // R141A 150 k feedback
        constexpr float hpfR144 = 33.0e3f;     // R144A 33 k
        constexpr float hpfVR10 = 10.0e3f;     // VR10 10 kB CUT OFF

        // --- ENV: IR3R01 (IC39A ENV-1 / IC36A ENV-2) ---
        constexpr float envC58  = 3.3e-9f;     // C58A .0033 uF
        constexpr float envC59  = 68.0e-9f;    // C59A .068 uF
        constexpr float envC57  = 47.0e-12f;   // C57A 47 pF
        constexpr float envR212 = 82.0e3f;     // R212A 82 k   A timing
        constexpr float envR213 = 150.0e3f;    // R213A 150 k  D timing
        constexpr float envR214 = 150.0e3f;    // R214A 150 k  R timing
        constexpr float envR215 = 4.7e3f;      // R215A 4.7 k
        constexpr float envR216 = 1.2e3f;      // R216A 1.2 k
        constexpr float envR217 = 390.0e3f;    // R217A 390 k
        constexpr float envR218 = 1.5e6f;      // R218A 1.5 M
        constexpr float envR204 = 100.0e3f;    // R204A 100 k
        constexpr float envR210 = 10.0e3f;     // R210A 10 k
        // RC charge factor: ln(1.15 / (1.15 - 1.0)) = ln(7.6667) = 2.037
        constexpr float envCharge = 2.037f;

        // --- VCA: TL458 28A/29A, TR25A/TR26A, VR17 BAL / VR18 LEVEL ---
        constexpr float vcaR161 = 100.0e3f;    // R161A 100 k input
        constexpr float vcaR162 = 470.0f;      // R162A 470 R
        constexpr float vcaR164 = 4.7e6f;      // R164A 4.7 M balance
        constexpr float vcaR165 = 100.0e3f;    // R165A 100 k feedback
        constexpr float vcaC53  = 15.0e-12f;   // C53A 15 pF feedback compensation
        constexpr float vcaR166 = 2.2e3f;      // R166A 2.2 k output
        constexpr float vcaVR17 = 100.0e3f;    // VR17A 100 kB VCA BAL
        constexpr float vcaVR18 = 47.0e3f;     // VR18A 47 kB LEVEL (linear taper)
        constexpr float vcaRatio = vcaR165 / vcaR161;   // 100k/100k = 1.0
    }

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

        // VCO-2 (VR7 RANGE continuous: 0=16', 1/3=8', 2/3=4', 1=2'; S6 LOW FREQ, S7 SYNC, VR8 FINE, S8 WAVE FORM)
        float vco2Range = 1.0f / 3.0f;   // normalized continuous semitone range -12..+24 st
        bool  vco2LowFreq = false;
        float vco2Fine = 0.0f;       // -100..+100 cents (1 semitone)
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

    // ---- mapping helpers (normalized 0..1 -> physical, schematic RC based) ----
    // ENV: timing capacitors C58A 3.3 nF with R212A 82 k (A), R213A/R214A 150 k (D/R).
    // Attack: RC charge from 0 to comparator threshold 1.0 on a 1.15 target.
    inline float mapAttack (float x)
    {
        const float t0 = comp::envCharge * comp::envR212 * comp::envC58;  // 0.55 ms
        return t0 * std::pow (5.0f / t0, x);                              // .. 5 s
    }
    inline float mapDecay (float x)
    {
        const float t0 = comp::envCharge * comp::envR213 * comp::envC58;  // 1.01 ms
        return t0 * std::pow (10.0f / t0, x);                             // .. 10 s
    }
    inline float mapRelease (float x)
    {
        const float t0 = comp::envCharge * comp::envR214 * comp::envC58;  // 1.01 ms
        return t0 * std::pow (10.0f / t0, x);
    }
    inline float mapPorta  (float x)  { return x * x * 4.0f; }                     // 0 .. 4 s
    inline float mapLfoRate(float hz) { return hz; }

    // VCF: knob spans 48 RC units below / 21 RC units above the 68k*2400pF
    // unity pole (975.3 Hz), i.e. 20.3 Hz .. 20.48 kHz.
    inline float mapCutoffHz (float x)
    {
        const float unit = comp::vcfUnitHz ();
        const float lo = unit / 48.0f;
        const float hi = unit * 21.0f;
        return lo * std::pow (hi / lo, x);
    }

    // HPF: VR10 10 kB in series with R130A 100 k charging C42A .022 uF.
    inline float mapHpfHz (float x)
    {
        const float r = comp::hpfR130 - (comp::hpfR130 - comp::hpfVR10) * x; // 100k .. 10k
        return 1.0f / (2.0f * comp::kPi * r * comp::hpfC42);                  // 72.3 .. 723 Hz
    }

    // Factory presets -----------------------------------------------------------
    struct Patch
    {
        const char* name;
        Params p;
    };
    const Patch* factoryPatches();   // 64 entries, bank A..H x 1..8
    int numFactoryPatches();
}