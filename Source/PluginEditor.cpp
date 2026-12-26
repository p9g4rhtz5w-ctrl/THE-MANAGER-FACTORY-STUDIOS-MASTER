#include "PluginEditor.h"

using R = juce::Rectangle<float>;
using RI = juce::Rectangle<int>;

namespace hit
{
    const RI prev (663, 15, 36, 38), preset (699, 15, 292, 38), next (991, 15, 37, 38),
             minimal (1090, 15, 90, 45), standard (1195, 15, 102, 45), precision (1315, 15, 92, 45),
             es (1426, 15, 44, 38), en (1479, 15, 44, 38), gear (1533, 15, 43, 38), reset (1594, 15, 122, 38),
             target (90, 256, 67, 32), tolerance (165, 256, 68, 32), tpLimit (484, 221, 67, 32),
             bass (1236, 415, 452, 37), history (1581, 475, 135, 33), lr (29, 839, 74, 29), ms (115, 839, 75, 29);
}

static float db (float gain) { return juce::Decibels::gainToDecibels (gain, -100.0f); }
static juce::String num (float v, int decimals = 1)
{
    if (v <= -99.0f) return juce::String::fromUTF8 ("−∞");
    const auto s = juce::String (std::abs (v), decimals);
    return (v < 0 && s.getFloatValue() != 0 ? juce::String::fromUTF8 ("−") : juce::String()) + s;
}

//==============================================================================
MasterCanvas::MasterCanvas (MasterProcessor& p) : proc (p)
{
    setLookAndFeel (&look);
    setSize (designW, designH);
    startTimerHz (30);
}
MasterCanvas::~MasterCanvas() { setLookAndFeel (nullptr); }

juce::String MasterCanvas::tr (const char* es, const char* en) const
{
    return juce::String::fromUTF8 (proc.value ("language") < 0.5f ? es : en);
}

// align: 0 izquierda, 1 centro, 2 derecha
void MasterCanvas::text (juce::Graphics& g, const juce::String& s, float x, float cy, float size, juce::Colour c, int weight, int align) const
{
    g.setColour (c);
    g.setFont (look.font (size, weight));
    const float w = 700.0f, left = align == 0 ? x : align == 1 ? x - w / 2 : x - w;
    g.drawText (s, R (left, cy - size, w, size * 2),
                align == 0 ? juce::Justification::centredLeft : align == 1 ? juce::Justification::centred : juce::Justification::centredRight, false);
}

void MasterCanvas::panel (juce::Graphics& g, R r, const juce::String& title) const
{
    g.setColour (theme::panel); g.fillRoundedRectangle (r, 7.0f);
    g.setColour (theme::border); g.drawRoundedRectangle (r, 7.0f, 1.4f);
    g.setColour (theme::line); g.fillRect (r.getX() + 1, r.getY() + 46, r.getWidth() - 2, 1.0f);
    text (g, title, r.getX() + 17, r.getY() + 24, 15, theme::white, 2);
}

void MasterCanvas::box (juce::Graphics& g, R r, const juce::String& s, bool selected, float size) const
{
    if (selected) { g.setColour (theme::red.withAlpha (0.18f)); g.fillRoundedRectangle (r, 5.0f); }
    g.setColour (selected ? theme::red : juce::Colour (0xff4a4c52));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
    text (g, s, r.getCentreX(), r.getCentreY(), size, theme::white, 1, 1);
}

void MasterCanvas::paint (juce::Graphics& g)
{
    g.fillAll (theme::background);
    drawTopBar (g); drawLoudness (g); drawPeaks (g); drawStereo (g);
    drawTonal (g); drawWarnings (g); drawSpectrum (g);
}

void MasterCanvas::drawTopBar (juce::Graphics& g)
{
    g.setColour (theme::line); g.fillRect (0.0f, 65.0f, (float) designW, 1.0f);

    float x = 24;
    auto word = [&] (const char* s, juce::Colour c, float width)
    {
        g.setColour (c); g.setFont (look.font (30, 1));
        g.drawFittedText (s, RI ((int) x, 14, (int) width, 40), juce::Justification::centredLeft, 1);
        x += width + 8;
    };
    word ("THE", theme::red, 55); word ("MANAGER", theme::white, 123);
    word ("FACTORY", theme::red, 112); word ("STUDIOS", theme::white, 110);
    g.setColour (theme::red); g.fillRect (462.0f, 17.0f, 4.0f, 34.0f);
    text (g, "MASTER", 483, 34, 21, theme::white, 2);

    g.setColour (juce::Colour (0xff3a3c42));
    g.drawRoundedRectangle (R (663, 15, 365, 38), 5.0f, 1.2f);
    for (float sx : { 699.0f, 955.0f, 991.0f }) g.fillRect (sx, 15.0f, 1.0f, 38.0f);
    juce::Path arrows;
    arrows.addTriangle (674, 34, 685, 28, 685, 40);
    arrows.addTriangle (1015, 34, 1004, 28, 1004, 40);
    g.setColour (theme::white); g.fillPath (arrows);
    juce::Path chevron; chevron.startNewSubPath (968, 32); chevron.lineTo (973, 37); chevron.lineTo (978, 32);
    g.strokePath (chevron, juce::PathStrokeType (1.8f));
    const auto name = proc.apvts.state.getProperty ("presetName", juce::String::fromUTF8 ("—")).toString();
    text (g, "PRESET: " + name, 715, 34, 13);

    const int mode = (int) proc.value ("mode");
    text (g, "MINIMAL", 1134, 34, 13, theme::white, 1, 1);
    text (g, tr ("ESTÁNDAR", "STANDARD"), 1246, 34, 13, theme::white, 1, 1);
    text (g, tr ("PRECISIÓN", "PRECISION"), 1360, 34, 13, theme::white, 1, 1);
    const float centres[] = { 1134, 1246, 1360 };
    g.setColour (theme::red); g.fillRect (centres[juce::jlimit (0, 2, mode)] - 42, 54.0f, 84.0f, 4.0f);

    const bool spanish = proc.value ("language") < 0.5f;
    box (g, hit::es.toFloat(), "ES", spanish);
    box (g, hit::en.toFloat(), "EN", ! spanish);
    box (g, hit::gear.toFloat(), {});
    juce::Path gear;
    const juce::Point<float> c (1554.5f, 34.0f);
    for (int i = 0; i < 8; ++i)
    {
        juce::Path tooth; tooth.addRectangle (c.x - 2.2f, c.y - 10.0f, 4.4f, 5.0f);
        gear.addPath (tooth, juce::AffineTransform::rotation (i * juce::MathConstants<float>::pi / 4, c.x, c.y));
    }
    gear.addEllipse (c.x - 7, c.y - 7, 14, 14);
    g.setColour (theme::white); g.fillPath (gear);
    g.setColour (theme::background); g.fillEllipse (c.x - 3, c.y - 3, 6, 6);
    box (g, hit::reset.toFloat(), tr ("REINICIAR", "RESET"));
}

void MasterCanvas::drawLoudness (juce::Graphics& g)
{
    panel (g, R (17, 74, 323, 389), tr ("LOUDNESS / DINÁMICA", "LOUDNESS / DYNAMICS"));
    const float st = proc.loudness.shortTerm, in = proc.loudness.integrated, mo = proc.loudness.momentary;
    const float target = proc.value ("target"), tol = proc.value ("tolerance");

    text (g, num (st), 33, 170, 45, theme::yellow, 2);
    text (g, "LUFS S", 169, 161, 17, theme::white, 2);
    text (g, "SHORT TERM", 169, 178, 10);
    text (g, num (in), 33, 227, 23, theme::white, 2);
    text (g, "LUFS I", 116, 228, 13);
    text (g, tr ("META", "TARGET"), 34, 272, 12);
    box (g, hit::target.toFloat(), num (target));
    box (g, hit::tolerance.toFloat(), juce::String::fromUTF8 ("±") + juce::String (tol, 1));

    if (st > -99.0f)
    {
        const bool low = st < target - tol, high = st > target + tol;
        const auto status = low ? tr ("▼ BAJO", "▼ LOW") : high ? tr ("▲ ALTO", "▲ HIGH") : juce::String::fromUTF8 ("● OK");
        text (g, status, 241, 272, 12, low ? theme::yellow : high ? theme::red : theme::teal, 2);
    }

    auto xOf = [] (float lufs) { return juce::jmap (juce::jlimit (-18.0f, -2.0f, lufs), -18.0f, -2.0f, 34.0f, 322.0f); };
    g.setColour (juce::Colour (0xff6a6c72)); g.drawRect (R (34, 304, 288, 13), 1.0f);
    g.setColour (theme::red);
    g.drawRect (R (xOf (target - tol), 299, juce::jmax (4.0f, xOf (target + tol) - xOf (target - tol)), 23), 1.5f);
    g.setColour (theme::white); g.fillRect (xOf (st) - 1, 299.0f, 2.5f, 23.0f);
    const char* ticks[] = { "−18", "−14", "−10", "−6", "−2" };
    for (int i = 0; i < 5; ++i)
        text (g, juce::String::fromUTF8 (ticks[i]), i == 0 ? 34.0f : i == 4 ? 322.0f : xOf (-18.0f + 4 * i), 330, 10,
              theme::grey, 1, i == 0 ? 0 : i == 4 ? 2 : 1);

    const float tp = db (proc.peaks.recentTruePeak);
    const float psr = st > -70.0f && tp > -99.0f ? tp - st : 0.0f;
    text (g, "PSR", 34, 359, 12);
    text (g, psr > 0 ? juce::String (psr, 1) + " dB" : juce::String::fromUTF8 ("— dB"), 85, 359, 13);
    g.setColour (juce::Colour (0xff6a6c72)); g.drawRect (R (169, 353, 153, 13), 1.0f);
    g.setColour (theme::red); g.fillRect (R (170, 354, 151.0f * juce::jlimit (0.0f, 1.0f, psr / 20.0f), 11));
    text (g, tr ("MOMENTÁNEO", "MOMENTARY"), 34, 392, 12);
    text (g, num (mo) + " LUFS", 145, 392, 14);
}

void MasterCanvas::drawPeaks (juce::Graphics& g)
{
    panel (g, R (354, 74, 359, 389), tr ("PICOS", "PEAKS"));
    const float sp = db (proc.peaks.samplePeakMax), tp = db (proc.peaks.truePeakMax);
    const float limit = proc.value ("tpLimit");

    auto big = [&] (const juce::String& title, float v, const char* unit, float x, juce::Colour c)
    {
        text (g, title, x, 147, 12);
        const auto s = num (v);
        text (g, s, x, 178, 35, c, 2);
        text (g, unit, x + juce::GlyphArrangement::getStringWidth (look.font (35, 2), s) + 8, 185, 11);
    };
    big ("PEAK MAX", sp, "dBFS", 372, theme::white);
    big ("TRUE PEAK MAX", tp, "dBTP", 541, tp > limit ? theme::red : theme::white);

    text (g, tr ("LÍMITE TP", "TP LIMIT"), 372, 237, 12);
    box (g, hit::tpLimit.toFloat(), num (limit));
    text (g, "CLIPS", 600, 237, 12);
    const int clips = proc.peaks.clips;
    text (g, juce::String (clips), 695, 237, 14, clips > 0 ? theme::red : theme::white, 2, 2);

    // escala no lineal como en el diseno: -60, -24, -12, -6, 0
    const float marks[] = { -60, -24, -12, -6, 0 }, xs[] = { 399, 477, 550, 625, 696 };
    auto xOf = [&] (float v)
    {
        for (int i = 0; i < 4; ++i)
            if (v <= marks[i + 1]) return juce::jmap (juce::jmax (v, marks[i]), marks[i], marks[i + 1], xs[i], xs[i + 1]);
        return xs[4];
    };
    for (int c = 0; c < 2; ++c)
    {
        const float y = c == 0 ? 275.0f : 318.0f;
        text (g, c == 0 ? "L" : "R", 372, y + 11, 13);
        const float end = xOf (db (proc.peaks.level[(size_t) c]));
        for (float x = 399; x < 695; x += 8.7f)
        {
            const auto colour = x < 644 ? theme::teal : x < 674 ? theme::yellow : theme::red;
            const bool lit = x < end - 2 || x >= 644; // zona de aviso tenue siempre visible
            g.setColour (colour.withAlpha (x < end - 2 ? 1.0f : lit ? 0.55f : 0.22f));
            g.fillRect (x, y, 6.2f, 21.0f);
        }
        const float h = db (proc.peaks.hold[(size_t) c]);
        if (h > -60.0f) { g.setColour (theme::white); g.fillRect (xOf (h) - 1, y - 1, 2.0f, 23.0f); }
    }
    const char* labels[] = { "−60", "−24", "−12", "−6", "0" };
    for (int i = 0; i < 5; ++i)
        text (g, juce::String::fromUTF8 (labels[i]), xs[i] + (i == 0 ? 0 : i == 4 ? -1 : 0), 353, 10, theme::grey, 1, i == 0 ? 0 : i == 4 ? 2 : 1);
}

void MasterCanvas::drawStereo (juce::Graphics& g)
{
    panel (g, R (727, 74, 465, 389), tr ("CAMPO ESTÉREO", "STEREO FIELD"));
    const float width = proc.stereo.width, bal = proc.stereo.balanceDb, corr = proc.stereo.correlation;
    const float cx = 849, cy = 313, rad = 101;
    const float pi = juce::MathConstants<float>::pi;

    g.setColour (juce::Colour (0xff6a6c72));
    juce::Path arc; arc.addCentredArc (cx, cy, rad, rad + 5, 0, -pi / 2, pi / 2, true);
    g.strokePath (arc, juce::PathStrokeType (1.3f));
    g.drawLine (cx - rad - 3, cy + 3, cx + rad + 3, cy + 3, 1.2f);
    for (float a : { -pi / 4, 0.0f, pi / 4 })
        g.drawLine (cx, cy, cx + std::sin (a) * rad, cy - std::cos (a) * (rad + 5), 1.0f);
    // aguja: direccion segun balance, apertura segun anchura
    const float angle = juce::jlimit (-1.0f, 1.0f, bal / 12.0f) * pi / 2;
    if (width > 0.005f)
    {
        juce::Path fan; fan.addPieSegment (cx - rad, cy - rad, rad * 2, rad * 2, angle - width * pi / 2, angle + width * pi / 2, 0.0f);
        g.setColour (theme::red.withAlpha (0.25f)); g.fillPath (fan);
    }
    juce::Path needle;
    needle.addTriangle (-3, 0, 3, 0, 0, -84);
    g.setColour (theme::red);
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (cx, cy));

    auto meter = [&] (float y) { g.setColour (juce::Colour (0xff6a6c72)); g.drawRect (R (962, y, 212, 14), 1.0f); };
    text (g, tr ("ANCHURA", "WIDTH"), 962, 153, 11);
    text (g, juce::String (juce::roundToInt (width * 100)) + " %", 962, 175, 18, theme::white, 2);
    meter (188);
    g.setColour (theme::teal); g.fillRect (R (1069 - width * 105, 189, juce::jmax (2.0f, width * 210), 12));
    g.setColour (theme::white); g.fillRect (R (1068, 182, 2, 28));
    text (g, "BALANCE L/R", 962, 220, 11);
    text (g, num (bal) + " dB", 962, 242, 18, theme::white, 2);
    text (g, tr ("CORRELACIÓN", "CORRELATION"), 962, 272, 11);
    meter (294);
    g.setColour (corr >= 0 ? theme::teal : theme::red);
    g.fillRect (R (juce::jmin (1069.0f, 1069 + corr * 104), 295, std::abs (corr) * 104, 12));
    g.setColour (theme::white); g.fillRect (R (1068 + corr * 104, 290, 2, 21));
    text (g, juce::String::fromUTF8 ("−1"), 962, 318, 10, theme::white, 1);
    text (g, "0", 1068, 318, 10, theme::white, 1, 1);
    text (g, "+1", 1174, 318, 10, theme::white, 1, 2);

    const juce::String names[] = { tr ("GRAVES", "LOW"), tr ("MEDIOS", "MID"), tr ("M. ALTOS", "HI MID"), tr ("BRILLO", "AIR") };
    const float xs[] = { 793, 901, 1009, 1117 };
    for (size_t i = 0; i < 4; ++i)
    {
        text (g, names[i], xs[i], 340, 11, theme::white, 1, 1);
        const R r (xs[i] - 18, 355, 36, 65);
        const float c = proc.tonal.active ? proc.spectrum.bandCorrelation[i] : 0.0f;
        g.setColour (c >= 0 ? theme::teal : theme::red);
        const float h = std::abs (c) * 32.0f;
        g.fillRect (R (r.getX() + 7, c >= 0 ? r.getCentreY() - h : r.getCentreY(), 22, h));
        g.setColour (juce::Colour (0xff55575d)); g.drawRect (r, 1.0f);
        g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f);
    }
}

void MasterCanvas::drawTonal (juce::Graphics& g)
{
    panel (g, R (1205, 74, 516, 389), tr ("BALANCE TONAL", "TONAL BALANCE"));
    const juce::String names[] = { tr ("GRAVES", "LOW"), tr ("MEDIOS", "MID"), tr ("M. ALTOS", "HI MID"), tr ("BRILLO", "AIR") };
    const char* ranges[] = { "20-120 Hz", "120 Hz-2 kHz", "2-7.5 kHz", "7.5-20 kHz" };
    const float xs[] = { 1278, 1402, 1527, 1651 };
    for (size_t i = 0; i < 4; ++i)
    {
        const float x = xs[i], d = proc.tonal.delta[i];
        text (g, names[i], x, 149, 11, theme::white, 1, 1);
        const R r (x - 33, 165, 66, 161);
        g.setColour (juce::Colour (0xff1c1e22));
        for (float gx = r.getX() + 9; gx < r.getRight(); gx += 9) g.fillRect (gx, r.getY(), 1.0f, r.getHeight());
        const float h = juce::jlimit (0.0f, 80.0f, std::abs (d) * 8.0f); // +/-10 dB
        g.setColour (d < 0 ? juce::Colour (0xfffb3748) : theme::teal);
        g.fillRect (R (x - 24, d >= 0 ? 245 - h : 245, 48, h));
        g.setColour (std::abs (d) > 6.0f ? theme::red : juce::Colour (0xff55575d)); g.drawRect (r, 1.2f);
        g.setColour (juce::Colour (0xff8a8c92));
        g.fillRect (r.getX(), 185.0f, r.getWidth(), 1.5f); g.fillRect (r.getX(), 304.0f, r.getWidth(), 1.5f);
        g.fillRect (r.getX() - 10, 244.0f, r.getWidth() + 20, 1.0f);
        text (g, (d > 0.05f ? "+" : "") + num (d) + " dB", x, 346, 15, theme::white, 2, 1);
        text (g, "VS REF", x, 368, 10, theme::white, 1, 1);
        text (g, ranges[i], x, 386, 10, theme::white, 1, 1);
    }
    box (g, hit::bass.toFloat(), tr ("REVISAR GRAVES", "CHECK LOW END"));
}

void MasterCanvas::drawWarnings (juce::Graphics& g)
{
    const R r (16, 470, 1725, 42);
    g.setColour (theme::panel); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colour (0xff3a3c42)); g.drawRoundedRectangle (r, 6.0f, 1.2f);
    text (g, tr ("AVISOS", "ALERTS"), 1458, 492, 12);
    text (g, juce::String (proc.history.size()), 1543, 492, 15, proc.history.isEmpty() ? theme::white : theme::yellow, 2, 1);
    box (g, hit::history.toFloat(), tr ("HISTORIAL", "HISTORY"), false, 12);
}

void MasterCanvas::drawSpectrum (juce::Graphics& g)
{
    panel (g, R (16, 525, 1725, 352), tr ("ESPECTRO Y REFERENCIA", "SPECTRUM & REFERENCE"));
    g.setColour (theme::red); g.fillRect (1473.0f, 550.0f, 28.0f, 2.0f);
    g.setColour (theme::white); g.fillRect (1573.0f, 550.0f, 28.0f, 2.0f);
    text (g, tr ("Espectro", "Spectrum"), 1510, 551, 11);
    text (g, tr ("Referencia", "Reference"), 1610, 551, 11);

    const float x0 = 108, x1 = 1680, top = 587, bottom = 791;
    auto yOf = [=] (float v) { return juce::jmap (juce::jlimit (-55.0f, 5.0f, v), 5.0f, -55.0f, top, bottom); };
    auto xOf = [=] (double hz) { return x0 + (x1 - x0) * (float) (std::log (hz / 20.0) / std::log (1000.0)); };

    g.setColour (theme::line); g.fillRect (80.0f, 573.0f, 1.0f, 220.0f);
    for (int v = 5; v >= -55; v -= 5)
    {
        g.setColour (juce::Colour (0xff1b1d21)); g.fillRect (82.0f, yOf ((float) v), 1632.0f, 1.0f);
        text (g, (v > 0 ? "+" : "") + juce::String (v), 64, yOf ((float) v), 13, theme::white, 1, 2);
    }
    g.setColour (juce::Colour (0xff34363b));
    for (double f : { 120.0, 2000.0, 7500.0 }) g.fillRect (xOf (f), 582.0f, 1.0f, 211.0f);

    const juce::String names[] = { tr ("GRAVES", "LOW"), tr ("MEDIOS", "MID"), tr ("M. ALTOS", "HI MID"), tr ("BRILLO", "AIR") };
    const double edges[] = { 20, 120, 2000, 7500, 20000 };
    for (int i = 0; i < 4; ++i)
        text (g, names[i], (xOf (edges[i]) + xOf (edges[i + 1])) / 2, 590, 13, theme::red, 2, 1);

    const bool ms = proc.value ("view") > 0.5f;
    const float step = (x1 - x0) / SpectrumAnalyzer::numBars;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff1428), 0, top, juce::Colour (0xffb80c1c), 0, bottom, false));
    for (size_t i = 0; i < SpectrumAnalyzer::numBars; ++i)
    {
        const float y = yOf (ms ? proc.spectrum.mid[i] : proc.spectrum.lr[i]);
        g.fillRect (R (x0 + step * (float) i + 2, y, step - 6, bottom - y));
    }
    if (ms) // Side: barra interior en rojo oscuro
    {
        g.setColour (juce::Colour (0xff5c0810));
        for (size_t i = 0; i < SpectrumAnalyzer::numBars; ++i)
        {
            const float y = yOf (proc.spectrum.side[i]);
            g.fillRect (R (x0 + step * (float) i + 8, y, step - 18, bottom - y));
        }
        text (g, "MID  |  SIDE", 210, 854, 11, theme::grey);
    }
    g.setColour (juce::Colour (0x30000000));
    for (float y = top; y < bottom; y += 4) g.fillRect (x0, y, x1 - x0, 1.0f); // textura de lineas
    g.setColour (juce::Colour (0xffff5560));
    for (size_t i = 0; i < SpectrumAnalyzer::numBars; ++i)
        if (proc.spectrum.peak[i] > -55.0f) g.fillRect (x0 + step * (float) i + 2, yOf (proc.spectrum.peak[i]), step - 6, 1.5f);

    // Curva de referencia: nivel por region relativo al nivel total medido
    const bool hasRef = proc.value ("reference") > 0.5f || proc.apvts.state.hasProperty ("customCurve");
    if (hasRef && proc.tonal.active)
    {
        const auto curve = proc.referenceCurve();
        double total = 0; for (double p : proc.spectrum.bandPower) total += p;
        juce::Path path;
        for (int i = 0; i < 4; ++i)
        {
            const double bars = SpectrumAnalyzer::numBars * std::log (edges[i + 1] / edges[i]) / std::log (1000.0);
            const float level = (float) (10.0 * std::log10 (total / bars + 1.0e-12)) + curve[(size_t) i];
            const float a = xOf (edges[i]), b = xOf (edges[i + 1]);
            if (i == 0) path.startNewSubPath (a, yOf (level)); else path.lineTo (a + 12, yOf (level));
            path.lineTo (b - 12, yOf (level));
        }
        g.setColour (theme::white); g.strokePath (path, juce::PathStrokeType (1.6f));
    }

    const int freqs[] = { 20, 30, 40, 50, 60, 80, 100, 200, 300, 400, 500, 600, 800, 1000, 2000, 3000, 4000, 5000, 6000, 8000, 10000, 14000, 20000 };
    for (int f : freqs)
        text (g, f < 1000 ? juce::String (f) : juce::String (f / 1000) + "k", xOf (f), 811, 12, theme::white, 1, 1);
    text (g, "Hz", 1703, 811, 12);
    box (g, hit::lr.toFloat(), "L/R", ! ms, 12);
    box (g, hit::ms.toFloat(), "M/S", ms, 12);
}

//==============================================================================
void MasterCanvas::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (hit::prev.contains (p)) stepPreset (-1);
    else if (hit::next.contains (p)) stepPreset (1);
    else if (hit::preset.contains (p)) presetMenu();
    else if (hit::minimal.contains (p)) proc.setValue ("mode", 0);
    else if (hit::standard.contains (p)) proc.setValue ("mode", 1);
    else if (hit::precision.contains (p)) proc.setValue ("mode", 2);
    else if (hit::es.contains (p)) proc.setValue ("language", 0);
    else if (hit::en.contains (p)) proc.setValue ("language", 1);
    else if (hit::gear.contains (p)) settingsMenu();
    else if (hit::reset.contains (p)) proc.resetMeters();
    else if (hit::target.contains (p)) chooseValue ("target", -23, -6, 1, hit::target, " LUFS");
    else if (hit::tolerance.contains (p)) chooseValue ("tolerance", 0.5f, 3, 0.5f, hit::tolerance, " LU");
    else if (hit::tpLimit.contains (p)) chooseValue ("tpLimit", -3, 0, 0.1f, hit::tpLimit, " dBTP");
    else if (hit::bass.contains (p)) bassReport();
    else if (hit::history.contains (p)) historyMenu();
    else if (hit::lr.contains (p)) proc.setValue ("view", 0);
    else if (hit::ms.contains (p)) proc.setValue ("view", 1);
    repaint();
}

void MasterCanvas::stepPreset (int delta)
{
    const int n = (int) PresetManager::factory().size();
    const int current = proc.apvts.state.getProperty ("presetIndex", -1);
    PresetManager::apply (proc.apvts, current < 0 ? (delta > 0 ? 0 : n - 1) : (current + delta + n) % n);
}

void MasterCanvas::showMenu (juce::PopupMenu& menu, RI area, std::function<void (int)> action)
{
    menu.setLookAndFeel (&look);
    juce::Component::SafePointer<MasterCanvas> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (area)),
                        [safe, action] (int id) { if (safe != nullptr && id > 0) { action (id); safe->repaint(); } });
}

void MasterCanvas::chooseValue (const char* id, float from, float to, float step, RI area, const juce::String& unit)
{
    juce::PopupMenu m;
    const int count = juce::roundToInt ((to - from) / step) + 1;
    for (int i = 0; i < count; ++i)
        m.addItem (i + 1, juce::String (from + step * (float) i, 1) + unit, true, std::abs (proc.value (id) - (from + step * (float) i)) < 0.05f);
    showMenu (m, area, [this, id, from, step] (int r) { proc.setValue (id, from + step * (float) (r - 1)); });
}

void MasterCanvas::presetMenu()
{
    juce::PopupMenu m;
    const auto& f = PresetManager::factory();
    for (int i = 0; i < (int) f.size(); ++i) m.addItem (i + 1, juce::String::fromUTF8 (f[(size_t) i].name));
    m.addSeparator();
    m.addItem (100, tr ("Guardar preset...", "Save preset..."));
    m.addItem (101, tr ("Cargar preset...", "Load preset..."));
    showMenu (m, hit::preset, [this] (int r)
    {
        if (r < 100) { PresetManager::apply (proc.apvts, r - 1); return; }
        const auto folder = PresetManager::userFolder();
        folder.createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Preset", folder, "*.tmfpreset");
        const bool saving = r == 100;
        chooser->launchAsync (juce::FileBrowserComponent::canSelectFiles
                                  | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                                            : juce::FileBrowserComponent::openMode),
                              [this, saving] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file == juce::File()) return;
            if (saving) PresetManager::save (proc.apvts, file.withFileExtension ("tmfpreset"));
            else PresetManager::load (proc.apvts, file);
        });
    });
}

void MasterCanvas::settingsMenu()
{
    juce::PopupMenu m, speed, hold, ref, limit, target, presets;
    const float speeds[] = { 0.4f, 0.7f, 0.9f }, holds[] = { 1, 2, 3, 5, 10 };
    const juce::String speedNames[] = { tr ("Rápida", "Fast"), tr ("Media", "Medium"), tr ("Lenta", "Slow") };
    for (int i = 0; i < 3; ++i) speed.addItem (10 + i, speedNames[i], true, std::abs (proc.value ("speed") - speeds[i]) < 0.05f);
    for (int i = 0; i < 5; ++i) hold.addItem (20 + i, juce::String (holds[i], 0) + " s", true, std::abs (proc.value ("hold") - holds[i]) < 0.1f);
    const int current = (int) proc.value ("reference");
    ref.addItem (30, tr ("Ninguna", "None"), true, current == 0 && ! proc.apvts.state.hasProperty ("customCurve"));
    for (int i = 0; i < TonalBalance::numCurves; ++i) ref.addItem (31 + i, TonalBalance::curveName (i), true, current == i + 1);
    ref.addSeparator();
    ref.addItem (40, tr ("Capturar del audio actual", "Capture from current audio"), proc.tonal.active);
    for (int i = 0; i <= 10; ++i) limit.addItem (50 + i, juce::String (-3.0f + 0.3f * (float) i, 1) + " dBTP");
    const float targets[] = { -23, -16, -14, -11, -9, -8, -7, -6 };
    for (int i = 0; i < 8; ++i) target.addItem (70 + i, juce::String (targets[i], 0) + " LUFS");
    m.addSubMenu (tr ("Velocidad de análisis", "Analysis speed"), speed);
    m.addSubMenu (tr ("Tiempo de Peak Hold", "Peak Hold time"), hold);
    m.addSubMenu (tr ("Límite True Peak", "True Peak limit"), limit);
    m.addSubMenu (tr ("Meta de loudness", "Loudness target"), target);
    m.addSubMenu (tr ("Referencia tonal", "Tonal reference"), ref);
    m.addItem (90, tr ("Administrar presets (abrir carpeta)", "Manage presets (open folder)"));

    showMenu (m, hit::gear, [this, speeds = std::array<float, 3> { 0.4f, 0.7f, 0.9f }] (int r)
    {
        const float holdValues[] = { 1, 2, 3, 5, 10 }, targetValues[] = { -23, -16, -14, -11, -9, -8, -7, -6 };
        if (r >= 10 && r < 13) proc.setValue ("speed", speeds[(size_t) (r - 10)]);
        else if (r >= 20 && r < 25) proc.setValue ("hold", holdValues[r - 20]);
        else if (r >= 30 && r < 37) { proc.apvts.state.removeProperty ("customCurve", nullptr); proc.setValue ("reference", (float) (r - 30)); }
        else if (r == 40) proc.captureReference();
        else if (r >= 50 && r <= 60) proc.setValue ("tpLimit", -3.0f + 0.3f * (float) (r - 50));
        else if (r >= 70 && r < 78) proc.setValue ("target", targetValues[r - 70]);
        else if (r == 90) { const auto f = PresetManager::userFolder(); f.createDirectory(); f.revealToUser(); }
    });
}

void MasterCanvas::historyMenu()
{
    juce::PopupMenu m;
    const bool es = proc.value ("language") < 0.5f;
    if (proc.history.isEmpty()) m.addItem (1, tr ("Sin avisos", "No alerts"), false);
    for (int i = proc.history.size(); --i >= 0 && i >= proc.history.size() - 25;)
    {
        const auto& ev = proc.history.getReference (i);
        m.addItem (i + 2, ev.time + "  " + (es ? ev.es : ev.en), false);
    }
    showMenu (m, hit::history, [] (int) {});
}

void MasterCanvas::bassReport()
{
    const float d = proc.tonal.delta[0];
    juce::String s = ! proc.tonal.active ? tr ("Sin señal para analizar.", "No signal to analyse.")
                   : d > 3 ? tr ("Exceso de graves: ", "Too much low end: ") + "+" + juce::String (d, 1) + " dB"
                   : d < -3 ? tr ("Faltan graves: ", "Low end is short: ") + juce::String (d, 1) + " dB"
                   : tr ("Graves dentro de ±3 dB de la referencia.", "Low end within ±3 dB of reference.");
    juce::PopupMenu m;
    m.addItem (1, s, false);
    if (proc.tonal.active)
        m.addItem (2, tr ("Correlación en graves: ", "Low-end correlation: ") + juce::String (proc.spectrum.bandCorrelation[0], 2), false);
    showMenu (m, hit::bass, [] (int) {});
}

//==============================================================================
MasterEditor::MasterEditor (MasterProcessor& p) : AudioProcessorEditor (p), canvas (p)
{
    addAndMakeVisible (canvas);
    setResizable (true, true);
    setResizeLimits (887, 444, 3456, 1728);
    getConstrainer()->setFixedAspectRatio (2.0);
    const int w = p.apvts.state.getProperty ("width", 1440);
    setSize (w, w / 2);
}

void MasterEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / MasterCanvas::designW,
                                                       (float) getHeight() / MasterCanvas::designH));
    static_cast<MasterProcessor&> (processor).apvts.state.setProperty ("width", getWidth(), nullptr);
}
