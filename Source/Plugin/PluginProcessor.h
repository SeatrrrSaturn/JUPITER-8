#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Dsp/Jp8Engine.h"

class Jp8Processor : public juce::AudioProcessor
{
public:
    Jp8Processor();
    ~Jp8Processor() override = default;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "JUPITER-8"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 64; }
    int getCurrentProgram() override { return currentPatch.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- UI / preset API ----
    jp8::Params readParams() const;
    void writeParams (const jp8::Params& p);
    void loadPatch (int idx);
    void writePatch();
    void setManual (bool m);
    bool isManual() const { return manual.load(); }
    int  getCurrentPatchIndex() const { return currentPatch.load(); }
    const juce::String& getPatchName (int idx) const { return patchNames[(size_t) idx]; }
    bool isPatchUser (int idx) const { return userPatch[(size_t) idx]; }
    jp8::Engine& getEngine() { return engine; }
    float uiVoiceLed (int i) const { return engine.voiceLed (i); }
    float uiKeyEnv (int note) const { return engine.keyEnvValue (note); }
    float uiLfo() const { return engine.lfoMeterValue(); }

    void uiNoteOn (int note);
    void uiNoteOff (int note);
    void uiAllNotesOff();

    jp8::Engine engine;
    juce::AudioProcessorValueTreeState apvts;
    double fs = 48000.0;

private:
    void pushParams();
    void refreshPatchTable();

    std::array<jp8::Params, 64> memory;
    std::array<bool, 64> userPatch {};
    std::array<juce::String, 64> patchNames;

    std::atomic<int>  currentPatch { 0 };
    std::atomic<bool> manual { false };

    juce::SpinLock uiLock;
    juce::MidiBuffer uiMidi;
    juce::AudioBuffer<float> monoScratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Jp8Processor)
};