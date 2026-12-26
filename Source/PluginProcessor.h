#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "LoudnessMeter.h"
#include "PeakMeter.h"
#include "StereoAnalyzer.h"
#include "SpectrumAnalyzer.h"
#include "TonalBalance.h"
#include "PresetManager.h"

class MasterProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    MasterProcessor();
    ~MasterProcessor() override { stopTimer(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "THE MANAGER FACTORY STUDIOS MASTER"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setValue (const char* id, float v);
    void resetMeters();
    void updateAnalysis();               // hilo de mensajes
    TonalBalance::Curve referenceCurve() const;
    void captureReference();

    juce::AudioProcessorValueTreeState apvts;
    LoudnessMeter loudness;
    PeakMeter peaks;
    StereoAnalyzer stereo;
    SpectrumAnalyzer spectrum;
    TonalBalance tonal;

    struct Event { juce::String time, es, en; };
    juce::Array<Event> history;          // solo hilo de mensajes

private:
    void timerCallback() override { updateAnalysis(); }
    void log (bool condition, int slot, const juce::String& es, const juce::String& en);
    std::atomic<bool> resetRequested { false };
    std::array<bool, 5> activeWarnings {};
    double rate = 48000;
};
