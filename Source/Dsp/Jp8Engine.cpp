#include "Jp8Engine.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace jp8
{
namespace
{
    inline float clampf (float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

    inline float fastTanh (float x)
    {
        if (x > 3.0f) return 1.0f;
        if (x < -3.0f) return -1.0f;
        float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    inline float polyBlep (float t, float dt)
    {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    constexpr float kTwoPi = 6.28318530718f;
    inline void sm (float& a, float b, float k) { a += (b - a) * k; }
}

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------
void Voice::trigger (int midiNote, bool legato)
{
    note = midiNote;
    targetNote = (float) midiNote;
    gate = true;
    if (! used)
    {
        used = true;
        curNote = targetNote;
    }
    if (! legato)
    {
        env1.trigger();
        env2.trigger();
    }
}

void Voice::release()
{
    gate = false;
    env1.release();
    env2.release();
}

void Voice::kill()
{
    gate = false;
    note = -1;
    env1.reset();
    env2.reset();
    used = false;
    std::memset (flt, 0, sizeof (flt));
    hpfState = 0.0f;
    lastVco2 = 0.0f;
}

void Voice::updateEnvRates (const Params& p, double sr)
{
    float kf1 = p.env1Kbd ? std::pow (0.6f, (targetNote - 60.0f) / 12.0f) : 1.0f;
    float kf2 = p.env2Kbd ? std::pow (0.6f, (targetNote - 60.0f) / 12.0f) : 1.0f;
    kf1 = clampf (kf1, 0.15f, 4.0f);
    kf2 = clampf (kf2, 0.15f, 4.0f);

    float a1 = mapAttack (p.env1A) * kf1;
    float d1 = mapDecay (p.env1D) * kf1;
    float r1 = mapRelease (p.env1R) * kf1;
    float a2 = mapAttack (p.env2A) * kf2;
    float d2 = mapDecay (p.env2D) * kf2;
    float r2 = mapRelease (p.env2R) * kf2;

    env1.sustain = p.env1S;
    env2.sustain = p.env2S;
    env1.ca = std::exp (-2.2 / (a1 * sr));
    env1.cd = std::exp (-2.2 / (d1 * sr));
    env1.cr = std::exp (-2.2 / (r1 * sr));
    env2.ca = std::exp (-2.2 / (a2 * sr));
    env2.cd = std::exp (-2.2 / (d2 * sr));
    env2.cr = std::exp (-2.2 / (r2 * sr));
}

float Voice::renderSub (const Params& p, float lfoV, float pitchBendSemi, float sr)
{
    if (! gate && ! env1.active() && ! env2.active())
        return 0.0f;

    // portamento (constant time, linear in semitones)
    float porta = mapPorta (p.portamentoTime);
    if (p.portamentoOn && porta > 0.002f)
    {
        float step = (float) (1.0 / (porta * (double) sr));
        float d = targetNote - curNote;
        if (std::fabs (d) <= step) curNote = targetNote;
        else curNote += (d > 0.0f ? step : -step);
    }
    else
    {
        curNote = targetNote;
    }

    env1.step();
    env2.step();
    float e1 = env1.level;
    float e2 = env2.level;
    float e1s = (p.env1Polarity == POL_NEG) ? -e1 : e1;

    // slow analog drift of the VCO expo converters / timing caps
    driftPhase1 += driftRate1 / sr;
    if (driftPhase1 >= 1.0f) driftPhase1 -= 1.0f;
    driftPhase2 += driftRate2 / sr;
    if (driftPhase2 >= 1.0f) driftPhase2 -= 1.0f;
    float drift1 = std::sin (kTwoPi * driftPhase1) * 1.4f;
    float drift2 = std::sin (kTwoPi * driftPhase2) * 1.4f;

    // FREQ MOD -> VCO-1 / BOTH / VCO-2
    float lfoPitch = p.vcoModLfo * 12.0f * lfoV;      // +-1 oct at max
    float envPitch = p.vcoModEnv * 24.0f * e1s;       // +-2 oct at max
    float mod = lfoPitch + envPitch;
    float pm1 = (p.vcoModDest != DEST_VCO2) ? mod : 0.0f;
    float pm2 = (p.vcoModDest != DEST_VCO1) ? mod : 0.0f;

    float base = curNote + pitchBendSemi + p.masterTune * 0.01f;
    float semi1 = base + kRangeSemi[p.vco1Range] + pm1 + (detune1 + drift1) * 0.01f;
    float vco2CoarseSemi = p.vco2Range * 36.0f - 12.0f; // 16'=-12 .. 2'=+24 semitones
    float semi2 = base + vco2CoarseSemi + (p.vco2LowFreq ? -36.0f : 0.0f)
                + p.vco2Fine * 0.01f + pm2 + (detune2 + drift2) * 0.01f;

    // CROSS MOD: VCO-2 waveform frequency-modulates VCO-1 (through the expo converter)
    if (p.crossMod > 0.001f)
        semi1 += p.crossMod * p.crossMod * 24.0f * lastVco2;

    float f1 = 8.1757989f * std::exp (semi1 * (0.69314718f / 12.0f)); // 2^(semi/12)
    float f2 = 8.1757989f * std::exp (semi2 * (0.69314718f / 12.0f));
    // 3046 saw-core integrators: C6A/C4A = 1000p/1n and C23A/C21A = 1000p/1n.
    // The 10p (C7A/C24A) + 15p (C8A/C25A) trims feed a small HF tracking term.
    float dt1 = f1 / sr * comp::vcoCoreScale1;
    float dt2 = f2 / sr * comp::vcoCoreScale2;
    dt1 *= 1.0f + comp::vcoHfTrim1 * dt1;
    dt2 *= 1.0f + comp::vcoHfTrim2 * dt2;
    dt1 = clampf (dt1, 0.0f, 0.45f);
    dt2 = clampf (dt2, 0.0f, 0.45f);

    // ---- VCO-2 (master; advances first for SYNC) ----
    ph2 += dt2;
    bool wrap2 = false;
    if (ph2 >= 1.0) { ph2 -= 1.0; wrap2 = true; }
    float p2f = (float) ph2;
    float vco2;
    switch (p.vco2Wave)
    {
        case W2_SINE:
            vco2 = std::sin (kTwoPi * p2f);
            break;
        case W2_SAW:
            vco2 = 2.0f * p2f - 1.0f - polyBlep (p2f, dt2);
            break;
        case W2_PULSE:
        {
            float q = p2f - 0.5f;
            if (q < 0.0f) q += 1.0f;
            vco2 = ((p2f < 0.5f ? 1.0f : -1.0f) + polyBlep (p2f, dt2) - polyBlep (q, dt2)) * 0.85f;
            break;
        }
        default: // NOISE
            vco2 = nextRand() * 0.75f;
            break;
    }

    // ---- VCO-1 (SYNC: forced back to start of cycle on VCO-2 period) ----
    ph1 += dt1;
    if (ph1 >= 1.0) ph1 -= 1.0;
    if (p.vco2Sync && wrap2) ph1 = 0.0;
    float p1f = (float) ph1;

    float pw;
    if (p.pwmSource == PWM_MANUAL) pw = 0.04f + 0.92f * p.pwmAmount;
    else if (p.pwmSource == PWM_LFO) pw = 0.5f + 0.46f * p.pwmAmount * lfoV;
    else pw = 0.5f + 0.46f * p.pwmAmount * (2.0f * e1 - 1.0f);
    pw = clampf (pw, 0.03f, 0.97f);

    float vco1;
    switch (p.vco1Wave)
    {
        case W1_TRI:
            vco1 = 1.0f - 4.0f * std::fabs (p1f - 0.5f);
            break;
        case W1_SAW:
            vco1 = 2.0f * p1f - 1.0f - polyBlep (p1f, dt1);
            break;
        case W1_PULSE:
        {
            float q = p1f - pw;
            if (q < 0.0f) q += 1.0f;
            vco1 = ((p1f < pw ? 1.0f : -1.0f) + polyBlep (p1f, dt1) - polyBlep (q, dt1)) * 0.85f;
            break;
        }
        default: // SQUARE
        {
            float q = p1f - 0.5f;
            if (q < 0.0f) q += 1.0f;
            vco1 = ((p1f < 0.5f ? 1.0f : -1.0f) + polyBlep (p1f, dt1) - polyBlep (q, dt1)) * 0.85f;
            break;
        }
    }
    lastVco2 = vco2;

    // SOURCE MIX: VCO-1 <-> VCO-2 balance pot
    float mix = vco1 + (vco2 - vco1) * p.sourceMix;

    // ---- VCF: IR3109 4 x OTA-C ladder, selectable 24 dB / 12 dB ----
    float eSel = (p.vcfEnvSel == ENV1) ? e1s : e2;
    float oct = p.vcfCutoff * 10.0f
              + p.vcfEnvAmt * 7.0f * eSel
              + p.vcfLfoAmt * 3.0f * lfoV
              + p.vcfKbd * 1.2f * ((curNote - 60.0f) / 12.0f)
              + vcfOffset;
    oct = clampf (oct, -1.0f, 11.5f);
    // Cutoff is anchored to the schematic RC pole: C47A..C49A = 2400 pF and
    // R146A..R155A = 68 k give f_unit = 1/(2*pi*68k*2400p) = 975.3 Hz.
    // The CV-to-OTA bias current multiplier is fc / f_unit.
    float fc = mapCutoffHz (oct * 0.1f);
    float fcMax = 0.26f * sr;
    fc = clampf (fc, 12.0f, fcMax);
    const float ladderRc = comp::vcfR68 * comp::vcfC47;     // 163.2 us
    const float biasRatio = fc / comp::vcfUnitHz ();        // OTA gm / Iabc ratio
    float g = 1.0f - std::exp (-biasRatio / (ladderRc * sr));
    // (equivalent to 1 - exp(-2*pi*fc/sr); kept in RC form so the 68k/2400p
    //  values from the IR3109 sheet drive the coefficient directly)

    // IR3109 4 x OTA-C ladder. Resonance feedback always returns from the 4th
    // stage; the SLOPE switch taps the output at stage 4 (24 dB) or stage 2 (12 dB).
    float y;
    {
        float k = p.vcfRes * 4.85f;
        float u = fastTanh (mix - k * flt[3]);       // differential input pair clips
        for (int i = 0; i < 4; ++i)
        {
            float in = (i == 0) ? u : flt[i - 1];
            flt[i] += g * (fastTanh (in) - fastTanh (flt[i]));
        }
        y = (p.vcfSlope == SLOPE_24) ? flt[3] : flt[1];
        y *= 1.0f + 0.30f * k;                       // resonance bass compensation
    }

    // ---- HPF: non-resonant 1-pole (TPT), VR10 / C42A timing ----
    if (p.hpfCutoff > 0.002f)
    {
        // mapHpfHz: C42A = .022 uF with R130A 100 k -> VR10 10 k (72 Hz .. 723 Hz)
        float fh = mapHpfHz (p.hpfCutoff);
        float gh = std::tan (3.14159265f * std::min (fh, 0.45f * sr) / sr);
        float G = gh / (1.0f + gh);
        float v = (y - hpfState) * G;
        float lp = v + hpfState;
        hpfState = lp + v;
        y = y - lp;
    }

    // ---- VCA: differential pair, ENV-2 amplitude + LFO modulation ----
    // TL458 28A/29A around TR25A/TR26A: R165A 100k feedback / R161A 100k input
    // = 1.0 ; VR18A 47kB LEVEL is a linear-taper pot, so level maps linearly.
    float amp = p.vcaLevel * e2 * comp::vcaRatio;
    float am = 1.0f + p.vcaLfoAmt * lfoV;
    if (am < 0.0f) am = 0.0f;
    amp *= am;
    float sig = y * amp * vcaGain * 0.72f;
    sig = fastTanh (sig * 1.1f) / 1.1f;
    return sig;
}

// ---------------------------------------------------------------------------
// Engine
// ---------------------------------------------------------------------------
Engine::Engine()
{
    for (auto& l : leds) l.store (0.0f);
    for (auto& e : keyEnv) e.store (0.0f);
    lfoMeter.store (0.0f);
    reset();
}

void Engine::prepare (double hostSampleRate)
{
    hostSr = hostSampleRate > 1000.0 ? hostSampleRate : 48000.0;
    sr = hostSr * 2.0;
    reset();
}

void Engine::reset()
{
    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        v.kill();
        v.ph1 = 0.0; v.ph2 = 0.0;

        // deterministic "board" calibration: every voice card is slightly different
        uint32_t s = 0x13579bdfu + (uint32_t) i * 0x9e3779b9u;
        auto rnd = [&s]() -> float
        {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            return (float) (int32_t) s * (1.0f / 2147483648.0f);
        };
        v.detune1 = rnd() * 1.6f;
        v.detune2 = rnd() * 1.6f;
        v.vcfOffset = rnd() * 0.04f;
        v.vcaGain = 1.0f + rnd() * 0.05f;
        v.driftRate1 = 0.06f + std::fabs (rnd()) * 0.14f;
        v.driftRate2 = 0.06f + std::fabs (rnd()) * 0.14f;
        v.driftPhase1 = rnd() * 0.5f + 0.5f;
        v.driftPhase2 = rnd() * 0.5f + 0.5f;
        v.ph1 = 0.5 + rnd() * 0.5;
        v.ph2 = 0.5 + rnd() * 0.5;
        v.rng = (s ^ 0x5bd1e995u) | 1u;
        leds[i].store (0.0f);
    }

    std::memset (keyDown, 0, sizeof (keyDown));
    std::memset (active, 0, sizeof (active));
    monoStack.clear();
    for (auto& e : keyEnv) e.store (0.0f);
    lfoMeter.store (0.0f);

    lfoPhase = 0.0f; lfoOut = 0.0f; lfoRaw = 0.0f; lfoDelayT = 0.0f;
    lfoRandCur = 0.0f; lfoRandTarget = 0.0f;
    pitchBend = 0.0f;
    decPrev = 0.0f;
    rr = 0; ageCounter = 0;

    arpCurrent = -1; arpClock = 0.0; arpGateLeft = 0.0;
    arpIndex = -1; arpDir = 1; arpSeq.clear();

    cur = tgt;
    updateVoiceRates();
}

void Engine::setParams (const Params& p)
{
    bool arpChanged = (p.arpMode != tgt.arpMode);
    bool assignChanged = (p.assignMode != tgt.assignMode);
    bool holdChanged = (p.keyHold != tgt.keyHold);
    bool rangeChanged = (p.arpRange != tgt.arpRange);

    tgt = p;
    // discrete states take effect immediately
    cur.assignMode = p.assignMode;
    cur.keyHold = p.keyHold;
    cur.arpMode = p.arpMode;
    cur.arpRange = p.arpRange;
    cur.lfoWave = p.lfoWave;
    cur.vcoModDest = p.vcoModDest;
    cur.pwmSource = p.pwmSource;
    cur.vco1Range = p.vco1Range;
    cur.vco1Wave = p.vco1Wave;
    cur.vco2Range = p.vco2Range;
    cur.vco2LowFreq = p.vco2LowFreq;
    cur.vco2Sync = p.vco2Sync;
    cur.vco2Wave = p.vco2Wave;
    cur.vcfEnvSel = p.vcfEnvSel;
    cur.vcfSlope = p.vcfSlope;
    cur.env1Kbd = p.env1Kbd;
    cur.env1Polarity = p.env1Polarity;
    cur.env2Kbd = p.env2Kbd;
    cur.portamentoOn = p.portamentoOn;
    cur.assignMode = p.assignMode;

    if (arpChanged)
    {
        if (p.arpMode == ARP_OFF)
        {
            if (arpCurrent >= 0) { voiceNoteOff (arpCurrent); arpCurrent = -1; }
            releaseAllVoices (false);
        }
        else
        {
            releaseAllVoices (false);
            monoStack.clear();
            arpCurrent = -1;
            arpIndex = -1;
            arpDir = 1;
            arpSeq.clear();
            arpClock = 1.0;        // first step fires immediately
            arpGateLeft = 0.0;
        }
    }

    if (assignChanged)
    {
        releaseAllVoices (false);
        monoStack.clear();
        rr = 0;
    }

    if (rangeChanged)
    {
        arpIndex = -1;
        arpDir = 1;
    }

    bool rebuild = (arpChanged || assignChanged) && (p.arpMode == ARP_OFF);
    if (rebuild)
        rebuildFromActive();

    if (holdChanged && !p.keyHold)
    {
        for (int n = 0; n < 128; ++n)
        {
            if (active[n] && !keyDown[n])
            {
                active[n] = false;
                if (p.arpMode == ARP_OFF)
                {
                    voiceNoteOff (n);
                }
                else if (arpCurrent == n)
                {
                    voiceNoteOff (n);
                    arpCurrent = -1;
                }
            }
        }
    }
}

void Engine::smoothParams (float k)
{
    sm (cur.volume, tgt.volume, k);
    sm (cur.balance, tgt.balance, k);
    sm (cur.masterTune, tgt.masterTune, k);
    sm (cur.portamentoTime, tgt.portamentoTime, k);
    sm (cur.arpRate, tgt.arpRate, k);
    sm (cur.lfoRate, tgt.lfoRate, k);
    sm (cur.lfoDelay, tgt.lfoDelay, k);
    sm (cur.vcoModLfo, tgt.vcoModLfo, k);
    sm (cur.vcoModEnv, tgt.vcoModEnv, k);
    sm (cur.pwmAmount, tgt.pwmAmount, k);
    sm (cur.crossMod, tgt.crossMod, k);
    sm (cur.vco2Fine, tgt.vco2Fine, k);
    sm (cur.sourceMix, tgt.sourceMix, k);
    sm (cur.hpfCutoff, tgt.hpfCutoff, k);
    sm (cur.vcfCutoff, tgt.vcfCutoff, k);
    sm (cur.vcfRes, tgt.vcfRes, k);
    sm (cur.vcfEnvAmt, tgt.vcfEnvAmt, k);
    sm (cur.vcfLfoAmt, tgt.vcfLfoAmt, k);
    sm (cur.vcfKbd, tgt.vcfKbd, k);
    sm (cur.vcaLevel, tgt.vcaLevel, k);
    sm (cur.vcaLfoAmt, tgt.vcaLfoAmt, k);
    sm (cur.env1A, tgt.env1A, k); sm (cur.env1D, tgt.env1D, k);
    sm (cur.env1S, tgt.env1S, k); sm (cur.env1R, tgt.env1R, k);
    sm (cur.env2A, tgt.env2A, k); sm (cur.env2D, tgt.env2D, k);
    sm (cur.env2S, tgt.env2S, k); sm (cur.env2R, tgt.env2R, k);
}

void Engine::updateVoiceRates()
{
    for (int i = 0; i < kNumVoices; ++i)
        voices[i].updateEnvRates (cur, sr);
}

void Engine::updateLfo (float dt)
{
    lfoPhase += cur.lfoRate * dt;
    if (lfoPhase >= 1.0f)
    {
        lfoPhase -= std::floor (lfoPhase);
        lfoRng ^= lfoRng << 13; lfoRng ^= lfoRng >> 17; lfoRng ^= lfoRng << 5;
        lfoRandTarget = (float) (int32_t) lfoRng * (1.0f / 2147483648.0f);
    }
    float w;
    switch (cur.lfoWave)
    {
        case LFO_SINE:   w = std::sin (kTwoPi * lfoPhase); break;
        case LFO_SAW:    w = 2.0f * lfoPhase - 1.0f; break;
        case LFO_SQUARE: w = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
        default:
            lfoRandCur += (lfoRandTarget - lfoRandCur) * 0.006f;
            w = lfoRandCur;
            break;
    }
    lfoRaw = w;

    float amp = 1.0f;
    if (cur.lfoDelay > 0.002f)
    {
        if (lfoDelayT < cur.lfoDelay)
        {
            lfoDelayT += dt;
            float t = clampf (lfoDelayT / cur.lfoDelay, 0.0f, 1.0f);
            amp = t * t * (3.0f - 2.0f * t);
        }
    }
    lfoOut = lfoRaw * amp;
}

void Engine::releaseAllVoices (bool hard)
{
    for (int i = 0; i < kNumVoices; ++i)
    {
        if (hard) voices[i].kill();
        else if (voices[i].gate) voices[i].release();
    }
    monoStack.clear();
}

void Engine::clearActiveSet()
{
    for (int n = 0; n < 128; ++n) active[n] = false;
    releaseAllVoices (false);
    arpCurrent = -1;
    arpSeq.clear();
    arpIndex = -1;
    arpDir = 1;
    arpClock = 0.0;
    arpGateLeft = 0.0;
}

void Engine::rebuildFromActive()
{
    for (int n = 0; n < 128; ++n)
        if (active[n])
            voiceNoteOn (n);
}

int Engine::allocateVoice (int note)
{
    if (cur.assignMode == POLY1)
    {
        int idx = rr % kNumVoices;
        rr = (rr + 1) % kNumVoices;
        return idx;
    }

    // POLY-2: idle first, then released (oldest), then oldest overall
    for (int i = 0; i < kNumVoices; ++i)
        if (! voices[i].gate && ! voices[i].env1.active() && ! voices[i].env2.active())
            return i;

    int best = -1;
    uint32_t bestAge = 0xffffffffu;
    for (int i = 0; i < kNumVoices; ++i)
    {
        if (! voices[i].gate && voices[i].age < bestAge) { bestAge = voices[i].age; best = i; }
    }
    if (best >= 0) return best;

    bestAge = 0xffffffffu;
    for (int i = 0; i < kNumVoices; ++i)
    {
        if (voices[i].age < bestAge) { bestAge = voices[i].age; best = i; }
    }
    return best < 0 ? 0 : best;
}

void Engine::voiceNoteOn (int note, bool retrigger)
{
    if (cur.assignMode == SOLO || cur.assignMode == UNISON)
    {
        bool present = false;
        for (int n : monoStack) if (n == note) { present = true; break; }
        if (! present) monoStack.push_back (note);

        int count = (cur.assignMode == UNISON) ? kNumVoices : 1;
        for (int i = 0; i < count; ++i)
        {
            Voice& v = voices[i];
            v.age = ++ageCounter;
            v.trigger (note, false);
        }
        return;
    }

    int idx = allocateVoice (note);
    Voice& v = voices[idx];
    v.age = ++ageCounter;
    v.trigger (note, false);
}

void Engine::voiceNoteOff (int note)
{
    if (cur.assignMode == SOLO || cur.assignMode == UNISON)
    {
        for (size_t i = 0; i < monoStack.size(); )
        {
            if (monoStack[i] == note) monoStack.erase (monoStack.begin() + (long) i);
            else ++i;
        }
        int count = (cur.assignMode == UNISON) ? kNumVoices : 1;
        for (int i = 0; i < count; ++i)
        {
            Voice& v = voices[i];
            if (v.gate && v.note == note)
            {
                if (! monoStack.empty())
                {
                    // legato fall-back to the previously held key: pitch only
                    v.note = monoStack.back();
                    v.targetNote = (float) monoStack.back();
                }
                else
                {
                    v.release();
                }
            }
        }
        return;
    }

    for (int i = 0; i < kNumVoices; ++i)
    {
        Voice& v = voices[i];
        if (v.gate && v.note == note)
        {
            v.gate = false;
            v.env1.release();
            v.env2.release();
        }
    }
}

void Engine::noteOn (int note)
{
    if (note < 0 || note > 127) return;

    bool anyDown = false;
    for (int i = 0; i < 128; ++i) if (keyDown[i]) { anyDown = true; break; }

    if (! anyDown)
    {
        lfoDelayT = 0.0f;                 // LFO delay restarts on a new key trigger
        if (cur.keyHold)
            clearActiveSet();             // new chord replaces latched chord
    }

    keyDown[note] = true;
    active[note] = true;

    if (cur.arpMode != ARP_OFF)
    {
        if (! anyDown && arpCurrent < 0)
            arpClock = 1.0;               // fire first arp step immediately
        return;
    }

    voiceNoteOn (note);
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127) return;
    keyDown[note] = false;

    if (cur.keyHold) return;

    active[note] = false;

    if (cur.arpMode != ARP_OFF)
    {
        if (arpCurrent == note)
        {
            voiceNoteOff (note);
            arpCurrent = -1;
        }
        return;
    }

    voiceNoteOff (note);
}

void Engine::allNotesOff()
{
    std::memset (keyDown, 0, sizeof (keyDown));
    std::memset (active, 0, sizeof (active));
    releaseAllVoices (false);
    arpCurrent = -1;
    arpSeq.clear();
    arpIndex = -1;
    arpDir = 1;
    arpClock = 0.0;
    arpGateLeft = 0.0;
}

void Engine::arpTick()
{
    arpSeq.clear();
    for (int oct = 0; oct < cur.arpRange; ++oct)
    {
        for (int n = 0; n < 128; ++n)
        {
            if (active[n] && n + 12 * oct <= 127)
                arpSeq.push_back (n + 12 * oct);
        }
    }

    if (arpCurrent >= 0)
    {
        voiceNoteOff (arpCurrent);
        arpCurrent = -1;
    }

    int N = (int) arpSeq.size();
    if (N == 0)
    {
        arpIndex = -1;
        arpDir = 1;
        return;
    }

    int idx = 0;
    switch (cur.arpMode)
    {
        case ARP_UP:
            if (arpIndex < 0) arpIndex = 0;
            idx = arpIndex % N;
            arpIndex = (idx + 1) % N;
            break;
        case ARP_DOWN:
            if (arpIndex < 0) { idx = N - 1; }
            else { idx = arpIndex % N; }
            arpIndex = (idx - 1 + N) % N;
            break;
        case ARP_UPDOWN:
            if (N == 1) { idx = 0; arpIndex = 0; }
            else
            {
                if (arpIndex < 0) { arpIndex = 0; arpDir = 1; }
                arpIndex = std::min (arpIndex, N - 1);
                idx = arpIndex;
                arpIndex += arpDir;
                if (arpIndex >= N) { arpIndex = N - 2; arpDir = -1; }
                else if (arpIndex < 0) { arpIndex = 1; arpDir = 1; }
            }
            break;
        default: // RANDOM
            arpRng ^= arpRng << 13; arpRng ^= arpRng >> 17; arpRng ^= arpRng << 5;
            idx = (int) (arpRng % (uint32_t) N);
            arpIndex = idx;
            break;
    }

    int note = arpSeq[(size_t) idx];
    voiceNoteOn (note);
    arpCurrent = note;
    arpGateLeft = std::max (24.0, hostSr * 0.55 / std::max (0.5f, cur.arpRate));
}

void Engine::process (float* outL, float* outR, int numSamples)
{
    if (numSamples <= 0) return;

    updateVoiceRates();

    const float k = 1.0f - std::exp (-1.0f / (0.010f * (float) hostSr));
    const double invHost = 1.0 / hostSr;
    const float dt = (float) (1.0 / sr);

    for (int i = 0; i < numSamples; ++i)
    {
        smoothParams (k);

        // ---- arpeggiator clock ----
        if (cur.arpMode != ARP_OFF)
        {
            if (arpCurrent >= 0)
            {
                arpGateLeft -= 1.0;
                if (arpGateLeft <= 0.0)
                {
                    voiceNoteOff (arpCurrent);
                    arpCurrent = -1;
                }
            }
            arpClock += (double) cur.arpRate * invHost;
            if (arpClock >= 1.0)
            {
                arpClock -= 1.0;
                if (arpClock >= 1.0) arpClock = 0.0;
                arpTick();
            }
        }

        // ---- 2x oversampled voice engine ----
        float sum = 0.0f;
        for (int s = 0; s < 2; ++s)
        {
            updateLfo (dt);
            float vs = 0.0f;
            for (int v = 0; v < kNumVoices; ++v)
                vs += voices[v].renderSub (cur, lfoOut, pitchBend, (float) sr);
            sum = 0.5f * (vs + decPrev);
            decPrev = vs;
        }

        // ---- master section ----
        float x = sum * cur.volume * 1.45f;
        float bal = clampf (cur.balance, 0.0f, 1.0f);
        float gl = bal <= 0.5f ? 1.0f : (1.0f - bal) * 2.0f;
        float gr = bal >= 0.5f ? 1.0f : bal * 2.0f;
        outL[i] = std::tanh (x * gl);
        outR[i] = std::tanh (x * gr);
    }

    for (int v = 0; v < kNumVoices; ++v)
    {
        const Voice& vo = voices[v];
        float lv = (vo.gate || vo.env2.active()) ? clampf (vo.env2.level, 0.0f, 1.0f) : 0.0f;
        leds[v].store (lv, std::memory_order_relaxed);
    }

    // keyboard LED meter: ENV-2 level per sounding note (max over unison voices)
    float ke[128] = {};
    for (int v = 0; v < kNumVoices; ++v)
    {
        const Voice& vo = voices[v];
        if (vo.note < 0 || vo.note >= 128) continue;
        if (! vo.gate && ! vo.env2.active()) continue;
        float lv = clampf (vo.env2.level, 0.0f, 1.0f);
        if (lv > ke[vo.note]) ke[vo.note] = lv;
    }
    for (int n = 0; n < 128; ++n)
        keyEnv[n].store (ke[n], std::memory_order_relaxed);
    lfoMeter.store (clampf (lfoOut, -1.0f, 1.0f), std::memory_order_relaxed);
}
}