#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>

// Loudness ITU-R BS.1770-4 / EBU R128 (mono y estereo). Sin reservas de memoria.
class LoudnessMeter
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (const float* left, const float* right, int numSamples); // right puede ser nullptr

    static constexpr float silence = -100.0f;
    std::atomic<float> momentary { silence }, shortTerm { silence }, integrated { silence };

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    };
    void finishStep();

    std::array<std::array<Biquad, 2>, 2> filters;
    std::array<double, 30> steps {};           // bloques de 100 ms (3 s)
    std::array<int, 1001> histogram {};        // -70..+30 LUFS en pasos de 0.1
    std::array<double, 1001> energy {};
    double sum = 0;
    int samplesPerStep = 4800, count = 0, pos = 0, filled = 0;
};
