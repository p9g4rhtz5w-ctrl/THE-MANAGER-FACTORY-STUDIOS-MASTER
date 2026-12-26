#include "LoudnessMeter.h"

static double toLufs (double meanSquare) { return meanSquare > 1.0e-10 ? -0.691 + 10.0 * std::log10 (meanSquare) : -100.0; }

void LoudnessMeter::prepare (double fs)
{
    // Filtro K: estante agudo + paso alto, recalculados para cualquier frecuencia de muestreo
    Biquad shelf, hp;
    {
        const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416), a0 = 1.0 + K / Q + K * K;
        shelf.b0 = (Vh + Vb * K / Q + K * K) / a0; shelf.b1 = 2.0 * (K * K - Vh) / a0;
        shelf.b2 = (Vh - Vb * K / Q + K * K) / a0; shelf.a1 = 2.0 * (K * K - 1.0) / a0;
        shelf.a2 = (1.0 - K / Q + K * K) / a0;
    }
    {
        const double f0 = 38.13547087602444, Q = 0.5003270373238773;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs), a0 = 1.0 + K / Q + K * K;
        hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0;
        hp.a1 = 2.0 * (K * K - 1.0) / a0; hp.a2 = (1.0 - K / Q + K * K) / a0;
    }
    for (auto& ch : filters) ch = { shelf, hp };
    samplesPerStep = juce::roundToInt (fs * 0.1);
    reset();
}

void LoudnessMeter::reset()
{
    for (auto& ch : filters) for (auto& f : ch) f.z1 = f.z2 = 0;
    steps.fill (0); histogram.fill (0); energy.fill (0);
    sum = 0; count = pos = filled = 0;
    momentary = silence; shortTerm = silence; integrated = silence;
}

void LoudnessMeter::process (const float* l, const float* r, int n)
{
    for (int i = 0; i < n; ++i)
    {
        const double a = filters[0][1].tick (filters[0][0].tick (l[i]));
        sum += a * a;
        if (r != nullptr) { const double b = filters[1][1].tick (filters[1][0].tick (r[i])); sum += b * b; }
        if (++count >= samplesPerStep) finishStep();
    }
}

void LoudnessMeter::finishStep()
{
    steps[(size_t) pos] = sum / samplesPerStep;
    pos = (pos + 1) % (int) steps.size();
    filled = juce::jmin (filled + 1, (int) steps.size());
    sum = 0; count = 0;

    auto mean = [this] (int n)
    {
        double s = 0;
        for (int k = 1; k <= n; ++k) s += steps[(size_t) ((pos - k + 30) % 30)];
        return s / n;
    };

    if (filled >= 4)
    {
        const double e = mean (4), lufs = toLufs (e);
        momentary = (float) lufs;
        if (lufs >= -70.0) // puerta absoluta; bloques de 400 ms con 75 % de solape
        {
            const auto bin = (size_t) juce::jlimit (0, 1000, (int) ((lufs + 70.0) * 10.0));
            ++histogram[bin]; energy[bin] += e;
        }
        double total = 0; int blocks = 0;
        for (size_t b = 0; b < histogram.size(); ++b) { total += energy[b]; blocks += histogram[b]; }
        if (blocks > 0)
        {
            const double gate = toLufs (total / blocks) - 10.0; // puerta relativa
            double gated = 0; int m = 0;
            for (size_t b = (size_t) juce::jlimit (0, 1000, (int) ((gate + 70.0) * 10.0)); b < histogram.size(); ++b) { gated += energy[b]; m += histogram[b]; }
            if (m > 0) integrated = (float) toLufs (gated / m);
        }
    }
    shortTerm = (float) toLufs (mean (juce::jmin (filled, 30)));
}
