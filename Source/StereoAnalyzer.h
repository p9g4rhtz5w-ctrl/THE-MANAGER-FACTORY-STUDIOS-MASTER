#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

// Correlacion, balance L/R y anchura (energia Side / (Mid + Side)).
class StereoAnalyzer
{
public:
    void prepare (double sampleRate) { fs = sampleRate; reset(); }
    void reset();
    void process (const float* left, const float* right, int numSamples);

    std::atomic<float> correlation { 0 }, balanceDb { 0 }, width { 0 };

private:
    double fs = 48000, ll = 0, rr = 0, lr = 0, mm = 0, ss = 0;
};
