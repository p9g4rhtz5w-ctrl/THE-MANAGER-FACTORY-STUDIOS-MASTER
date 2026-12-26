#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Presets de fabrica y de usuario. Solo cambian parametros, nunca la apariencia.
struct PresetManager
{
    struct Preset { const char* name; int mode; float target, tolerance, tpLimit, speed, hold; int reference; };
    static const std::vector<Preset>& factory();
    static void apply (juce::AudioProcessorValueTreeState&, int index);
    static bool save (juce::AudioProcessorValueTreeState&, const juce::File&);
    static bool load (juce::AudioProcessorValueTreeState&, const juce::File&);
    static juce::File userFolder();
};
