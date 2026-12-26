#pragma once
#include <array>

// Nivel de cada region respecto al total, comparado con una curva de referencia (dB).
struct TonalBalance
{
    using Curve = std::array<float, 4>;
    static constexpr int numCurves = 6;
    static const char* curveName (int index);
    static Curve curve (int index);

    void update (const std::array<double, 4>& bandPower, const Curve& reference);
    void reset() { share.fill (0); delta.fill (0); active = false; }

    Curve share {}, delta {};
    bool active = false;
};
