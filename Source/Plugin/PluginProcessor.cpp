#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <cstring>

using namespace juce;
using APVTS = juce::AudioProcessorValueTreeState;
using namespace jp8;

namespace
{
    AudioParameterFloat* fP (const char* id, const char* name, float lo, float hi, float def, float interval = 0.0f)
    {
        return new juce::AudioParameterFloat (id, name, juce::NormalisableRange<float> (lo, hi, interval), def);
    }
    AudioParameterChoice* cP (const char* id, const char* name, const char* const* choices, int count, int def)
    {
        juce::StringArray sa;
        for (int i = 0; i < count; ++i) sa.add (choices[i]);
        return new juce::AudioParameterChoice (id, name, sa, def);
    }
    AudioParameterBool* bP (const char* id, const char* name, bool def)
    {
        return new juce::AudioParameterBool (id, name, def);
    }
}

Jp8Processor::Jp8Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    refreshPatchTable();
    loadPatch (0);
}

void Jp8Processor::refreshPatchTable()
{
    const Patch* f = factoryPatches();
    int n = numFactoryPatches();
    for (int i = 0; i < 64; ++i)
    {
        if (i < n)
        {
            memory[(size_t) i] = f[i].p;
            patchNames[(size_t) i] = f[i].name;
        }
        else
        {
            memory[(size_t) i] = Params();
            patchNames[(size_t) i] = "INIT";
        }
    }
    userPatch.fill (false);
}

APVTS::ParameterLayout Jp8Processor::createLayout()
{
    APVTS::ParameterLayout l;
    auto add = [&l](juce::RangedAudioParameter* p) { l.add (std::unique_ptr<juce::RangedAudioParameter> (p)); };

    add (fP (ids::volume, "Volume", 0.0f, 1.0f, 0.72f));
    add (fP (ids::balance, "Balance", 0.0f, 1.0f, 0.5f));
    add (fP (ids::masterTune, "Master Tune", -50.0f, 50.0f, 0.0f));
    add (bP (ids::portamentoOn, "Portamento", false));
    add (fP (ids::portamentoTime, "Portamento Time", 0.0f, 1.0f, 0.0f));
    {
        static const char* const ch[] = { "SOLO", "UNISON", "POLY-1", "POLY-2" };
        add (cP (ids::assignMode, "Assign Mode", ch, 4, 2));
    }
    add (bP (ids::keyHold, "Hold", false));
    {
        static const char* const ch[] = { "OFF", "UP", "DOWN", "U/D", "RANDOM" };
        add (cP (ids::arpMode, "Arpeggio Mode", ch, 5, 0));
    }
    add (fP (ids::arpRange, "Arpeggio Range", 1.0f, 4.0f, 1.0f, 1.0f));
    add (fP (ids::arpRate, "Arpeggio Rate", 1.0f, 20.0f, 8.0f));

    add (fP (ids::lfoRate, "LFO Rate", 0.05f, 40.0f, 5.0f));
    add (fP (ids::lfoDelay, "LFO Delay", 0.0f, 4.0f, 0.0f));
    {
        static const char* const ch[] = { "SINE", "SAW", "SQUARE", "RANDOM" };
        add (cP (ids::lfoWave, "LFO Waveform", ch, 4, 0));
    }

    add (fP (ids::vcoModLfo, "VCO LFO Mod", 0.0f, 1.0f, 0.0f));
    add (fP (ids::vcoModEnv, "VCO ENV Mod", 0.0f, 1.0f, 0.0f));
    {
        static const char* const ch[] = { "VCO-1", "BOTH", "VCO-2" };
        add (cP (ids::vcoModDest, "VCO Mod Dest", ch, 3, 1));
    }
    add (fP (ids::pwmAmount, "Pulse Width Mod", 0.0f, 1.0f, 0.5f));
    {
        static const char* const ch[] = { "LFO", "MANUAL", "ENV-1" };
        add (cP (ids::pwmSource, "PWM Source", ch, 3, 1));
    }
    add (fP (ids::crossMod, "Cross Mod", 0.0f, 1.0f, 0.0f));

    {
        static const char* const ch[] = { "16'", "8'", "4'", "2'" };
        add (cP (ids::vco1Range, "VCO-1 Range", ch, 4, 1));
    }
    {
        static const char* const ch[] = { "TRI", "SAW", "PULSE", "SQUARE" };
        add (cP (ids::vco1Wave, "VCO-1 Waveform", ch, 4, 1));
    }
    {
        static const char* const ch[] = { "16'", "8'", "4'", "2'" };
        add (cP (ids::vco2Range, "VCO-2 Range", ch, 4, 1));
    }
    add (bP (ids::vco2LowFreq, "VCO-2 Low Freq", false));
    add (fP (ids::vco2Fine, "VCO-2 Fine Tune", -50.0f, 50.0f, 0.0f));
    add (bP (ids::vco2Sync, "VCO Sync", false));
    {
        static const char* const ch[] = { "SINE", "SAW", "PULSE", "NOISE" };
        add (cP (ids::vco2Wave, "VCO-2 Waveform", ch, 4, 1));
    }
    add (fP (ids::sourceMix, "Source Mix", 0.0f, 1.0f, 0.5f));
    add (fP (ids::hpfCutoff, "HPF Cutoff", 0.0f, 1.0f, 0.0f));

    add (fP (ids::vcfCutoff, "VCF Cutoff", 0.0f, 1.0f, 0.55f));
    add (fP (ids::vcfRes, "VCF Resonance", 0.0f, 1.0f, 0.15f));
    add (fP (ids::vcfEnvAmt, "VCF ENV Mod", 0.0f, 1.0f, 0.30f));
    {
        static const char* const ch[] = { "ENV-1", "ENV-2" };
        add (cP (ids::vcfEnvSel, "VCF ENV Select", ch, 2, 0));
    }
    add (fP (ids::vcfLfoAmt, "VCF LFO Mod", 0.0f, 1.0f, 0.0f));
    add (fP (ids::vcfKbd, "VCF Key Follow", 0.0f, 1.0f, 0.30f));
    {
        static const char* const ch[] = { "24 dB", "12 dB" };
        add (cP (ids::vcfSlope, "VCF Slope", ch, 2, 0));
    }
    add (fP (ids::vcaLevel, "VCA Level", 0.0f, 1.0f, 0.80f));
    add (fP (ids::vcaLfoAmt, "VCA LFO Mod", 0.0f, 1.0f, 0.0f));

    add (fP (ids::env1A, "ENV-1 Attack", 0.0f, 1.0f, 0.03f));
    add (fP (ids::env1D, "ENV-1 Decay", 0.0f, 1.0f, 0.35f));
    add (fP (ids::env1S, "ENV-1 Sustain", 0.0f, 1.0f, 0.70f));
    add (fP (ids::env1R, "ENV-1 Release", 0.0f, 1.0f, 0.30f));
    add (bP (ids::env1Kbd, "ENV-1 Key Follow", false));
    {
        static const char* const ch[] = { "+", "-" };
        add (cP (ids::env1Polarity, "ENV-1 Polarity", ch, 2, 0));
    }
    add (fP (ids::env2A, "ENV-2 Attack", 0.0f, 1.0f, 0.05f));
    add (fP (ids::env2D, "ENV-2 Decay", 0.0f, 1.0f, 0.40f));
    add (fP (ids::env2S, "ENV-2 Sustain", 0.0f, 1.0f, 0.80f));
    add (fP (ids::env2R, "ENV-2 Release", 0.0f, 1.0f, 0.35f));
    add (bP (ids::env2Kbd, "ENV-2 Key Follow", false));
    return l;
}

Params Jp8Processor::readParams() const
{
    Params p;
    auto F = [this](const char* id) { return apvts.getRawParameterValue (id)->load(); };
    auto B = [&F](const char* id) { return F (id) >= 0.5f; };
    auto I = [&F](const char* id) { return (int) std::lround (F (id)); };

    p.volume = F (ids::volume);
    p.balance = F (ids::balance);
    p.masterTune = F (ids::masterTune);
    p.portamentoOn = B (ids::portamentoOn);
    p.portamentoTime = F (ids::portamentoTime);
    p.assignMode = I (ids::assignMode);
    p.keyHold = B (ids::keyHold);
    p.arpMode = I (ids::arpMode);
    p.arpRange = I (ids::arpRange);
    p.arpRate = F (ids::arpRate);

    p.lfoRate = F (ids::lfoRate);
    p.lfoDelay = F (ids::lfoDelay);
    p.lfoWave = I (ids::lfoWave);

    p.vcoModLfo = F (ids::vcoModLfo);
    p.vcoModEnv = F (ids::vcoModEnv);
    p.vcoModDest = I (ids::vcoModDest);
    p.pwmAmount = F (ids::pwmAmount);
    p.pwmSource = I (ids::pwmSource);
    p.crossMod = F (ids::crossMod);

    p.vco1Range = I (ids::vco1Range);
    p.vco1Wave = I (ids::vco1Wave);
    p.vco2Range = I (ids::vco2Range);
    p.vco2LowFreq = B (ids::vco2LowFreq);
    p.vco2Fine = F (ids::vco2Fine);
    p.vco2Sync = B (ids::vco2Sync);
    p.vco2Wave = I (ids::vco2Wave);
    p.sourceMix = F (ids::sourceMix);

    p.hpfCutoff = F (ids::hpfCutoff);
    p.vcfCutoff = F (ids::vcfCutoff);
    p.vcfRes = F (ids::vcfRes);
    p.vcfEnvAmt = F (ids::vcfEnvAmt);
    p.vcfEnvSel = I (ids::vcfEnvSel);
    p.vcfLfoAmt = F (ids::vcfLfoAmt);
    p.vcfKbd = F (ids::vcfKbd);
    p.vcfSlope = I (ids::vcfSlope);
    p.vcaLevel = F (ids::vcaLevel);
    p.vcaLfoAmt = F (ids::vcaLfoAmt);

    p.env1A = F (ids::env1A); p.env1D = F (ids::env1D); p.env1S = F (ids::env1S); p.env1R = F (ids::env1R);
    p.env1Kbd = B (ids::env1Kbd);
    p.env1Polarity = I (ids::env1Polarity);
    p.env2A = F (ids::env2A); p.env2D = F (ids::env2D); p.env2S = F (ids::env2S); p.env2R = F (ids::env2R);
    p.env2Kbd = B (ids::env2Kbd);
    return p;
}

void Jp8Processor::writeParams (const Params& p)
{
    auto S = [this](const char* id, float actual)
    {
        if (auto* par = apvts.getParameter (id))
        {
            par->beginChangeGesture();
            par->setValueNotifyingHost (par->convertTo0to1 (actual));
            par->endChangeGesture();
        }
    };
    S (ids::volume, p.volume);
    S (ids::balance, p.balance);
    S (ids::masterTune, p.masterTune);
    S (ids::portamentoOn, p.portamentoOn ? 1.0f : 0.0f);
    S (ids::portamentoTime, p.portamentoTime);
    S (ids::assignMode, (float) p.assignMode);
    S (ids::keyHold, p.keyHold ? 1.0f : 0.0f);
    S (ids::arpMode, (float) p.arpMode);
    S (ids::arpRange, (float) p.arpRange);
    S (ids::arpRate, p.arpRate);

    S (ids::lfoRate, p.lfoRate);
    S (ids::lfoDelay, p.lfoDelay);
    S (ids::lfoWave, (float) p.lfoWave);

    S (ids::vcoModLfo, p.vcoModLfo);
    S (ids::vcoModEnv, p.vcoModEnv);
    S (ids::vcoModDest, (float) p.vcoModDest);
    S (ids::pwmAmount, p.pwmAmount);
    S (ids::pwmSource, (float) p.pwmSource);
    S (ids::crossMod, p.crossMod);

    S (ids::vco1Range, (float) p.vco1Range);
    S (ids::vco1Wave, (float) p.vco1Wave);
    S (ids::vco2Range, (float) p.vco2Range);
    S (ids::vco2LowFreq, p.vco2LowFreq ? 1.0f : 0.0f);
    S (ids::vco2Fine, p.vco2Fine);
    S (ids::vco2Sync, p.vco2Sync ? 1.0f : 0.0f);
    S (ids::vco2Wave, (float) p.vco2Wave);
    S (ids::sourceMix, p.sourceMix);

    S (ids::hpfCutoff, p.hpfCutoff);
    S (ids::vcfCutoff, p.vcfCutoff);
    S (ids::vcfRes, p.vcfRes);
    S (ids::vcfEnvAmt, p.vcfEnvAmt);
    S (ids::vcfEnvSel, (float) p.vcfEnvSel);
    S (ids::vcfLfoAmt, p.vcfLfoAmt);
    S (ids::vcfKbd, p.vcfKbd);
    S (ids::vcfSlope, (float) p.vcfSlope);
    S (ids::vcaLevel, p.vcaLevel);
    S (ids::vcaLfoAmt, p.vcaLfoAmt);

    S (ids::env1A, p.env1A); S (ids::env1D, p.env1D); S (ids::env1S, p.env1S); S (ids::env1R, p.env1R);
    S (ids::env1Kbd, p.env1Kbd ? 1.0f : 0.0f);
    S (ids::env1Polarity, (float) p.env1Polarity);
    S (ids::env2A, p.env2A); S (ids::env2D, p.env2D); S (ids::env2S, p.env2S); S (ids::env2R, p.env2R);
    S (ids::env2Kbd, p.env2Kbd ? 1.0f : 0.0f);
}

void Jp8Processor::loadPatch (int idx)
{
    if (idx < 0 || idx >= 64) return;
    writeParams (memory[(size_t) idx]);
    currentPatch.store (idx);
    manual.store (false);
}

void Jp8Processor::writePatch()
{
    int idx = currentPatch.load();
    if (idx < 0 || idx >= 64) return;
    memory[(size_t) idx] = readParams();
    userPatch[(size_t) idx] = true;
    manual.store (false);
}

void Jp8Processor::setManual (bool m)
{
    manual.store (m);
}

void Jp8Processor::pushParams()
{
    engine.setParams (readParams());
}

void Jp8Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate > 1000.0 ? sampleRate : 48000.0;
    engine.prepare (fs);
    monoScratch.setSize (1, std::max (64, samplesPerBlock));
    pushParams();
}

bool Jp8Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Jp8Processor::uiNoteOn (int note)
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
}

void Jp8Processor::uiNoteOff (int note)
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
}

void Jp8Processor::uiAllNotesOff()
{
    const juce::SpinLock::ScopedLockType sl (uiLock);
    uiMidi.addEvent (juce::MidiMessage::controllerEvent (1, 123, 0), 0);
}

void Jp8Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (nch == 0 || n <= 0) return;

    pushParams();

    float* L = buffer.getWritePointer (0);
    float* R = nch > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R == nullptr)
    {
        if (monoScratch.getNumSamples() < n) monoScratch.setSize (1, n, false, false, true);
        R = monoScratch.getWritePointer (0);
    }
    for (int c = 2; c < nch; ++c)
        buffer.clear (c, 0, n);

    // merge UI keyboard events
    {
        const juce::SpinLock::ScopedLockType sl (uiLock);
        for (const auto meta : uiMidi)
            midi.addEvent (meta.getMessage(), 0);
        uiMidi.clear();
    }

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (pos, n, meta.samplePosition);
        if (t > pos)
        {
            engine.process (L + pos, R + pos, t - pos);
            pos = t;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff();
        else if (m.isPitchWheel())
            engine.setPitchBend (((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f * 2.0f);
    }
    if (pos < n)
        engine.process (L + pos, R + pos, n - pos);

    if (nch == 1)
    {
        const float* r = monoScratch.getReadPointer (0);
        for (int i = 0; i < n; ++i)
            L[i] = 0.5f * (L[i] + r[i]);
    }
}

void Jp8Processor::setCurrentProgram (int index)
{
    loadPatch (index);
}

const juce::String Jp8Processor::getProgramName (int index)
{
    if (index < 0 || index >= 64) return {};
    return patchNames[(size_t) index];
}

void Jp8Processor::changeProgramName (int, const juce::String&)
{
}

void Jp8Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (! xml) return;

    xml->setAttribute ("cur", currentPatch.load());
    xml->setAttribute ("manual", manual.load() ? 1 : 0);

    juce::MemoryBlock mb;
    mb.append (memory.data(), sizeof (Params) * 64);
    mb.append (userPatch.data(), 64);
    xml->setAttribute ("mem", juce::Base64::toBase64 (mb.getData(), mb.getSize()));

    copyXmlToBinary (*xml, destData);
}

void Jp8Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (! xml || ! xml->hasTagName (apvts.state.getType()))
        return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));

    juce::MemoryOutputStream mos;
    if (juce::Base64::convertFromBase64 (mos, xml->getStringAttribute ("mem")))
    {
        const size_t need = sizeof (Params) * 64 + 64;
        if (mos.getDataSize() == need)
        {
            std::memcpy (memory.data(), mos.getData(), sizeof (Params) * 64);
            std::memcpy (userPatch.data(), (const char*) mos.getData() + sizeof (Params) * 64, 64);
        }
    }

    currentPatch.store (juce::jlimit (0, 63, xml->getIntAttribute ("cur", 0)));
    manual.store (xml->getIntAttribute ("manual", 0) != 0);
}

juce::AudioProcessorEditor* Jp8Processor::createEditor()
{
    return new Jp8Editor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Jp8Processor();
}