#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

// El hilo de audio solo copia muestras (push). La FFT se hace en el hilo de mensajes (analyse).
class SpectrumAnalyzer
{
public:
    static constexpr int numBars = 47;
    using Bars = std::array<float, numBars>;

    SpectrumAnalyzer() { setOrder (13); }
    void push (const float* left, const float* right, int numSamples);
    bool analyse (double sampleRate, float smoothing, float holdSeconds); // true si hubo datos
    void setOrder (int order);
    void reset();

    static double barFrequency (int edge);

    Bars mid {}, side {}, lr {}, peak {};                 // dBFS
    std::array<double, 4> bandPower {};                   // potencia L+R por region
    std::array<float, 4> bandCorrelation {};

private:
    bool updatePeaks (double seconds, float holdSeconds);
    juce::AbstractFifo fifo { 1 << 16 };
    std::array<std::vector<float>, 2> ring { std::vector<float> (1 << 16), std::vector<float> (1 << 16) };
    std::array<std::vector<float>, 2> frame, spec;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window;
    std::array<double, numBars> holdTime {};
    int size = 0;
};
