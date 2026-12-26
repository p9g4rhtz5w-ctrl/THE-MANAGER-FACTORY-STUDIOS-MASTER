#include "StereoAnalyzer.h"

void StereoAnalyzer::reset() { ll = rr = lr = mm = ss = 0; correlation = 0; balanceDb = 0; width = 0; }

void StereoAnalyzer::process (const float* l, const float* r, int n)
{
    if (r == nullptr) r = l;
    const double k = 1.0 - std::exp (-1.0 / (0.3 * fs));
    for (int i = 0; i < n; ++i)
    {
        const double a = l[i], b = r[i], m = 0.5 * (a + b), s = 0.5 * (a - b);
        ll += k * (a * a - ll); rr += k * (b * b - rr); lr += k * (a * b - lr);
        mm += k * (m * m - mm); ss += k * (s * s - ss);
    }
    const bool audible = ll + rr > 1.0e-9;
    correlation = audible && ll * rr > 1.0e-18 ? (float) juce::jlimit (-1.0, 1.0, lr / std::sqrt (ll * rr)) : 0.0f;
    balanceDb = audible ? (float) juce::jlimit (-24.0, 24.0, 10.0 * std::log10 ((rr + 1.0e-12) / (ll + 1.0e-12))) : 0.0f;
    width = audible ? (float) (ss / (mm + ss + 1.0e-20)) : 0.0f;
}
