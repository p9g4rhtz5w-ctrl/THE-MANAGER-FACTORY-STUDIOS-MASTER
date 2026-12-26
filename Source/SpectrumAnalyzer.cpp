#include "SpectrumAnalyzer.h"
#include <complex>

void SpectrumAnalyzer::setOrder (int order)
{
    if (size == (1 << order)) return;
    size = 1 << order;
    fft = std::make_unique<juce::dsp::FFT> (order);
    window.assign ((size_t) size, 0.0f);
    for (int i = 0; i < size; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (float) size);
    for (auto& f : frame) f.assign ((size_t) size, 0.0f);
    for (auto& s : spec) s.assign ((size_t) size * 2, 0.0f);
    reset();
}

void SpectrumAnalyzer::reset()
{
    lr.fill (-120); mid.fill (-120); side.fill (-120); peak.fill (-120);
    holdTime.fill (0); bandPower.fill (0); bandCorrelation.fill (0);
    for (auto& f : frame) std::fill (f.begin(), f.end(), 0.0f);
}

void SpectrumAnalyzer::push (const float* l, const float* r, int n)
{
    if (r == nullptr) r = l;
    const auto scope = fifo.write (juce::jmin (n, fifo.getFreeSpace())); // si no cabe, se descarta
    auto copy = [&] (int start, int count, int offset)
    {
        if (count <= 0) return;
        juce::FloatVectorOperations::copy (ring[0].data() + start, l + offset, count);
        juce::FloatVectorOperations::copy (ring[1].data() + start, r + offset, count);
    };
    copy (scope.startIndex1, scope.blockSize1, 0);
    copy (scope.startIndex2, scope.blockSize2, scope.blockSize1);
}

double SpectrumAnalyzer::barFrequency (int edge) { return 20.0 * std::pow (1000.0, edge / (double) numBars); }

bool SpectrumAnalyzer::analyse (double fs, float smoothing, float holdSeconds)
{
    const int ready = fifo.getNumReady();
    if (ready == 0) return false;
    const double dt = ready / fs;
    {
        const auto scope = fifo.read (ready);
        auto append = [&] (int start, int count)
        {
            for (size_t c = 0; c < 2 && count > 0; ++c)
            {
                const int n = juce::jmin (count, size);
                std::move (frame[c].begin() + n, frame[c].end(), frame[c].begin());
                std::copy_n (ring[c].begin() + start + count - n, n, frame[c].end() - n);
            }
        };
        append (scope.startIndex1, scope.blockSize1);
        append (scope.startIndex2, scope.blockSize2);
    }

    for (size_t c = 0; c < 2; ++c)
    {
        std::fill (spec[c].begin(), spec[c].end(), 0.0f);
        for (int i = 0; i < size; ++i) spec[c][(size_t) i] = frame[c][(size_t) i] * window[(size_t) i];
        fft->performRealOnlyForwardTransform (spec[c].data(), true);
    }

    const double binHz = fs / size;
    const float norm = 4.0f / (float) size; // seno a 0 dBFS = 0 dB (ventana Hann)
    auto value = [&] (size_t c, int k) { return std::complex<float> (spec[c][(size_t) (2 * k)], spec[c][(size_t) (2 * k + 1)]) * norm; };
    auto toDb = [] (float power) { return 10.0f * std::log10 (power + 1.0e-12f); };

    for (int b = 0; b < numBars; ++b)
    {
        int k0 = (int) std::ceil (barFrequency (b) / binHz), k1 = (int) std::ceil (barFrequency (b + 1) / binHz) - 1;
        if (k1 < k0) k0 = k1 = juce::roundToInt (std::sqrt (barFrequency (b) * barFrequency (b + 1)) / binHz);
        k0 = juce::jlimit (1, size / 2 - 1, k0); k1 = juce::jlimit (k0, size / 2 - 1, k1);
        float pLR = 0, pM = 0, pS = 0;
        for (int k = k0; k <= k1; ++k)
        {
            const auto a = value (0, k), c = value (1, k);
            pLR = juce::jmax (pLR, 0.5f * (std::norm (a) + std::norm (c)));
            pM = juce::jmax (pM, std::norm ((a + c) * 0.5f));
            pS = juce::jmax (pS, std::norm ((a - c) * 0.5f));
        }
        auto smooth = [&] (float& v, float target) { v = target > v ? target : v * smoothing + target * (1.0f - smoothing); };
        const auto i = (size_t) b;
        smooth (lr[i], toDb (pLR)); smooth (mid[i], toDb (pM)); smooth (side[i], toDb (pS));
    }

    const double limits[] = { 20, 120, 2000, 7500, 20000 };
    for (size_t r = 0; r < 4; ++r)
    {
        double pa = 0, pc = 0, cross = 0;
        for (int k = juce::jmax (1, (int) std::ceil (limits[r] / binHz)); k < size / 2 && k * binHz < limits[r + 1]; ++k)
        {
            const auto a = value (0, k), c = value (1, k);
            pa += std::norm (a); pc += std::norm (c); cross += (a * std::conj (c)).real();
        }
        bandPower[r] = bandPower[r] * smoothing + (pa + pc) * (1.0 - smoothing);
        bandCorrelation[r] = pa * pc > 1.0e-16 ? (float) (cross / std::sqrt (pa * pc)) : 0.0f;
    }
    return updatePeaks (dt, holdSeconds);
}

bool SpectrumAnalyzer::updatePeaks (double dt, float holdSeconds)
{
    for (size_t i = 0; i < numBars; ++i)
    {
        holdTime[i] += dt;
        if (lr[i] >= peak[i]) { peak[i] = lr[i]; holdTime[i] = 0; }
        else if (holdTime[i] > holdSeconds) peak[i] -= (float) (12.0 * dt);
    }
    return true;
}
