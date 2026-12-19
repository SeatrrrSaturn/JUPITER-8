#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

class Jp8Processor;

class Jp8Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Jp8Editor (Jp8Processor& processor);
    ~Jp8Editor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Jp8Editor)
};