#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>

// Sample peak, true peak (sobremuestreo 4x), retencion y contador de clips.
class PeakMeter
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (const float* left, const float* right, int numSamples);
    void setHoldSeconds (float s) { holdSeconds = s; }

    std::atomic<float> samplePeakMax { 0 }, truePeakMax { 0 }, recentTruePeak { 0 };
    std::array<std::atomic<float>, 2> level { { {0}, {0} } }, hold { { {0}, {0} } };
    std::atomic<int> clips { 0 };

private:
    static constexpr int taps = 16;
    std::array<std::array<float, taps>, 4> phases {};
    std::array<std::array<float, taps>, 2> history {};
    std::array<bool, 2> clipping {};
    std::array<float, 30> recent {};
    std::array<int, 2> holdCount {};
    double fs = 48000;
    float holdSeconds = 2.0f, blockMax = 0;
    int write = 0, recentPos = 0, recentCount = 0;
};
