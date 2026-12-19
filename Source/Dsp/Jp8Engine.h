#pragma once
#include "Jp8Params.h"
#include <cstdint>
#include <atomic>
#include <vector>

namespace jp8
{
    struct Env
    {
        float level = 0.0f;
        float sustain = 0.8f;
        float ca = 0.999f, cd = 0.999f, cr = 0.999f; // per-sample one-pole coefficients
        int   stage = 0;                              // 0 idle, 1 attack, 2 decay, 3 sustain, 4 release

        bool  active() const { return stage != 0 || level > 1e-5f; }
        void  trigger() { stage = 1; }
        void  release() { if (stage != 0) stage = 4; }
        void  reset() { level = 0.0f; stage = 0; }
        inline float step()
        {
            switch (stage)
            {
                case 1: // attack: RC charge toward an overshoot target, stop at 1.0
                    level += (1.15f - level) * (1.0f - ca);
                    if (level >= 1.0f) { level = 1.0f; stage = 2; }
                    break;
                case 2: // decay toward sustain
                    level += (sustain - level) * (1.0f - cd);
                    if (std::fabs (level - sustain) < 5.0e-4f)
                    {
                        level = sustain;
                        stage = (sustain > 1.0e-4f) ? 3 : 0;
                    }
                    break;
                case 3:
                    level = sustain;
                    break;
                case 4: // release
                    level -= level * (1.0f - cr);
                    if (level < 1.0e-4f) { level = 0.0f; stage = 0; }
                    break;
                default: break;
            }
            return level;
        }
    };

    struct Voice
    {
        int   note = -1;
        bool  gate = false;
        bool  used = false;
        uint32_t age = 0;
        float targetNote = 60.0f;
        float curNote = 60.0f;

        double ph1 = 0.0, ph2 = 0.0;        // VCO core phases
        float  lastVco2 = 0.0f;             // previous VCO-2 output (cross-mod source)
        float  flt[4] = { 0, 0, 0, 0 };     // IR3109 ladder integrator caps
        float  hpfState = 0.0f;

        Env env1, env2;

        // per-board analog spreads (deterministic, seeded per voice)
        float detune1 = 0.0f, detune2 = 0.0f;   // cents
        float vcfOffset = 0.0f;                 // octaves
        float vcaGain = 1.0f;
        float driftRate1 = 0.11f, driftRate2 = 0.17f, driftPhase1 = 0.0f, driftPhase2 = 0.0f;
        uint32_t rng = 0x12345678u;

        inline float nextRand() // -1..1
        {
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            return (float) (int32_t) rng * (1.0f / 2147483648.0f);
        }

        void trigger (int midiNote, bool legato);
        void release();
        void kill();
        void updateEnvRates (const Params& p, double sr);
        float renderSub (const Params& p, float lfoV, float pitchBend, float sr);
    };

    class Engine
    {
    public:
        static constexpr int kNumVoices = 8;

        Engine();

        void prepare (double hostSampleRate);
        void reset();
        void setParams (const Params& p);
        const Params& params() const { return tgt; }

        void noteOn (int note);
        void noteOff (int note);
        void allNotesOff();
        void setPitchBend (float semitones) { pitchBend = semitones; }

        void process (float* outL, float* outR, int numSamples);

        float voiceLed (int i) const { return leds[i].load (std::memory_order_relaxed); }
        float lfoOutValue() const { return lfoOut; }
        // UI meter snapshots written once per process() block (lock-free).
        float keyEnvValue (int note) const
        {
            return (note >= 0 && note < 128) ? keyEnv[note].load (std::memory_order_relaxed) : 0.0f;
        }
        float lfoMeterValue() const { return lfoMeter.load (std::memory_order_relaxed); }

    private:
        void smoothParams (float k);
        void updateLfo (float dt);
        void updateVoiceRates();
        void releaseAllVoices (bool hard = false);
        void clearActiveSet();
        void rebuildFromActive();
        void voiceNoteOn (int note, bool retrigger = true);
        void voiceNoteOff (int note);
        int  allocateVoice (int note);
        void arpTick();
        void setArpMode (int newMode);
        void setAssignMode (int newMode);
        void setHold (bool newHold);

        double hostSr = 48000.0, sr = 96000.0;
        Params tgt, cur;
        Voice voices[kNumVoices];
        std::atomic<float> leds[kNumVoices];
        std::atomic<float> keyEnv[128];      // per-MIDI-note ENV-2 level for keyboard LEDs
        std::atomic<float> lfoMeter { 0.0f };// -1..1 LFO for keyboard hue

        // modulation
        float lfoPhase = 0.0f, lfoOut = 0.0f, lfoRaw = 0.0f, lfoDelayT = 0.0f;
        float lfoRandCur = 0.0f, lfoRandTarget = 0.0f;
        uint32_t lfoRng = 0x9e3779b9u;
        float pitchBend = 0.0f;
        float decPrev = 0.0f;

        // key state
        bool keyDown[128] = {};
        bool active[128] = {};
        std::vector<int> monoStack;
        int rr = 0;
        uint32_t ageCounter = 0;

        // arpeggiator
        int    arpCurrent = -1;
        double arpClock = 0.0;
        double arpGateLeft = 0.0;
        int    arpIndex = 0, arpDir = 1;
        std::vector<int> arpSeq;
        uint32_t arpRng = 0x51ed270bu;

        // change detection
        int  lastArpMode = ARP_OFF;
        int  lastAssign = POLY1;
        bool lastHold = false;
        int  lastArpRange = 1;
    };
}