#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/Plugin/PluginProcessor.h"
#include <iostream>

#if JUCE_WINDOWS
 #include <windows.h>
 #include <shellapi.h>
#endif

static bool savePng (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk()) return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    juce::String outDir = "D:/work/jp8/build/out";
    if (argc > 1) outDir = juce::String (argv[1]);
    juce::File dir (outDir);
    dir.createDirectory();

    Jp8Processor proc;
    proc.prepareToPlay (48000.0, 512);

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 780);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("jp8_ui.png");
        std::cout << "snapshot " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
        std::cout << "destroying editor 1" << std::endl;
    }
    std::cout << "editor 1 destroyed" << std::endl;

    // second shot: load a different patch to verify UI sync, then manual + tweaks
    proc.loadPatch (56); // H1 JUMP LEAD
    std::cout << "patch loaded" << std::endl;
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 780);
        std::cout << "editor 2 created" << std::endl;
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("jp8_ui_h1.png");
        std::cout << "snapshot2 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }
    std::cout << "editor 2 destroyed" << std::endl;

    // third shot: notes sounding -> keyboard LEDs lit by ENV-2, hue by LFO
    proc.loadPatch (0); // A1 JP BRASS
    proc.uiNoteOn (48); proc.uiNoteOn (55); proc.uiNoteOn (60);
    {
        juce::AudioBuffer<float> audio (2, 512);
        juce::MidiBuffer midi;
        for (int i = 0; i < 30; ++i) { audio.clear(); proc.processBlock (audio, midi); }
        proc.uiNoteOn (67);
        for (int i = 0; i < 4; ++i) { audio.clear(); proc.processBlock (audio, midi); }
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1960, 780);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("jp8_ui_keys.png");
        std::cout << "snapshot3 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }
    proc.uiAllNotesOff();

    return 0;
}