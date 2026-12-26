#include "PeakMeter.h"

void PeakMeter::prepare (double sampleRate)
{
    fs = sampleRate;
    for (int p = 0; p < 4; ++p)
    {
        double sum = 0;
        for (int t = 0; t < taps; ++t)
        {
            const double x = t - (taps / 2 - 1) - p / 4.0;
            const double px = juce::MathConstants<double>::pi * x;
            const double sinc = std::abs (x) < 1.0e-9 ? 1.0 : std::sin (px) / px;
            const double win = 0.5 + 0.5 * std::cos (px / (taps / 2));
            phases[(size_t) p][(size_t) t] = (float) (sinc * win);
            sum += sinc * win;
        }
        for (auto& c : phases[(size_t) p]) c = (float) (c / sum);
    }
    reset();
}

void PeakMeter::reset()
{
    for (auto& h : history) h.fill (0);
    recent.fill (0); clipping = {}; holdCount = {};
    write = recentPos = recentCount = 0; blockMax = 0;
    samplePeakMax = 0; truePeakMax = 0; recentTruePeak = 0; clips = 0;
    for (int c = 0; c < 2; ++c) { level[(size_t) c] = 0; hold[(size_t) c] = 0; }
}

void PeakMeter::process (const float* l, const float* r, int n)
{
    const float* in[2] = { l, r != nullptr ? r : l };
    const float decay = std::pow (10.0f, (float) (-24.0 * n / fs) / 20.0f); // caida 24 dB/s
    float sp = 0, tp = 0, chPeak[2] = { 0, 0 };

    for (int i = 0; i < n; ++i)
    {
        for (size_t c = 0; c < 2; ++c)
        {
            const float x = in[c][i], a = std::abs (x);
            history[c][(size_t) write] = x;
            chPeak[c] = juce::jmax (chPeak[c], a);
            const bool over = a >= 0.9999f;
            if (over && ! clipping[c]) ++clips;
            clipping[c] = over;

            float peak = a;
            for (const auto& ph : phases)
            {
                float acc = 0;
                for (int t = 0; t < taps; ++t) acc += ph[(size_t) t] * history[c][(size_t) ((write - t + taps) % taps)];
                peak = juce::jmax (peak, std::abs (acc));
            }
            tp = juce::jmax (tp, peak);
        }
        write = (write + 1) % taps;

        // maximo de true peak en los ultimos 3 s (para PSR)
        blockMax = juce::jmax (blockMax, tp);
        if (++recentCount >= (int) (fs * 0.1))
        {
            recent[(size_t) recentPos] = blockMax;
            recentPos = (recentPos + 1) % (int) recent.size();
            recentCount = 0; blockMax = 0;
            float m = 0; for (float v : recent) m = juce::jmax (m, v);
            recentTruePeak = m;
        }
    }
    sp = juce::jmax (chPeak[0], chPeak[1]);
    samplePeakMax = juce::jmax (samplePeakMax.load(), sp);
    truePeakMax = juce::jmax (truePeakMax.load(), tp);

    for (size_t c = 0; c < 2; ++c)
    {
        level[c] = juce::jmax (chPeak[c], level[c].load() * decay);
        holdCount[c] += n;
        if (chPeak[c] >= hold[c].load() || holdCount[c] > (int) (holdSeconds * fs)) { hold[c] = chPeak[c]; holdCount[c] = 0; }
    }
}
