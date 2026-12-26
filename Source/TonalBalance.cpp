#include "TonalBalance.h"
#include <algorithm>
#include <cmath>

const char* TonalBalance::curveName (int i)
{
    static const char* names[] = { "Rosa (neutra)", "Vocal", "Urbano", "Afrobeat", "Champeta", "Club / Reggaeton" };
    return names[std::clamp (i, 0, numCurves - 1)];
}

// Puntos de partida orientativos (no son un estandar). "Rosa" = energia igual por octava.
TonalBalance::Curve TonalBalance::curve (int i)
{
    static const Curve curves[] = { { -5.9f, -3.9f, -7.2f, -8.5f }, { -7.0f, -2.5f, -7.5f, -11.0f }, { -3.0f, -4.5f, -10.0f, -13.0f },
                                    { -3.5f, -4.0f, -9.0f, -12.0f }, { -4.0f, -3.8f, -8.5f, -11.5f }, { -2.5f, -5.0f, -10.0f, -13.0f } };
    return curves[std::clamp (i, 0, numCurves - 1)];
}

void TonalBalance::update (const std::array<double, 4>& p, const Curve& ref)
{
    const double total = p[0] + p[1] + p[2] + p[3];
    active = total > 1.0e-7;
    for (size_t i = 0; i < 4; ++i)
    {
        share[i] = active ? (float) (10.0 * std::log10 (p[i] / total + 1.0e-6)) : 0.0f;
        delta[i] = active ? share[i] - ref[i] : 0.0f;
    }
}
