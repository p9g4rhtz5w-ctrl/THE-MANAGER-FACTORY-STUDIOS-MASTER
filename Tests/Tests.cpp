#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static int failures = 0;
static void check (const char* name, float got, float expected, float tol)
{
    const bool ok = std::abs (got - expected) <= tol;
    failures += ok ? 0 : 1;
    std::printf ("%s %-28s %8.2f (esperado %.2f +/- %.2f)\n", ok ? "OK   " : "FALLO", name, got, expected, tol);
}

static void feed (MasterProcessor& p, double seconds, std::function<void (float&, float&, int)> gen, bool* unchanged = nullptr)
{
    juce::AudioBuffer<float> b (2, 512), copy; juce::MidiBuffer midi; int n = 0;
    for (int blocks = (int) (seconds * 48000 / 512); --blocks >= 0;)
    {
        for (int i = 0; i < 512; ++i) gen (b.getWritePointer (0)[i], b.getWritePointer (1)[i], n++);
        copy.makeCopyOf (b);
        p.processBlock (b, midi);
        if (unchanged != nullptr)
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i) *unchanged = *unchanged && b.getSample (c, i) == copy.getSample (c, i);
        p.updateAnalysis();
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    MasterProcessor p;
    p.prepareToPlay (48000, 512);
    const double tau = juce::MathConstants<double>::twoPi;
    const float amp = juce::Decibels::decibelsToGain (-23.0f);
    bool unchanged = true;
    feed (p, 5, [&] (float& l, float& r, int n) { l = r = amp * (float) std::sin (tau * 1000 * n / 48000.0); }, &unchanged);
    check ("LUFS I (1 kHz -23 dBFS)", p.loudness.integrated, -23.0f, 0.1f);
    check ("LUFS S", p.loudness.shortTerm, -23.0f, 0.1f);
    check ("LUFS M", p.loudness.momentary, -23.0f, 0.1f);
    check ("Sample peak dBFS", juce::Decibels::gainToDecibels (p.peaks.samplePeakMax.load()), -23.0f, 0.1f);
    check ("Correlacion mono", p.stereo.correlation, 1.0f, 0.01f);
    check ("Anchura mono %", p.stereo.width * 100, 0.0f, 0.1f);
    check ("Audio intacto", unchanged ? 1.0f : 0.0f, 1.0f, 0.0f);

    p.resetMeters();
    feed (p, 1, [&] (float& l, float& r, int n) { l = r = 0.5f * (float) std::sin (tau * 12000 * n / 48000.0 + tau / 8); });
    check ("True peak fs/4 dBTP", juce::Decibels::gainToDecibels (p.peaks.truePeakMax.load()), -6.02f, 0.3f);

    p.resetMeters();
    feed (p, 1, [&] (float& l, float& r, int n) { l = 0.2f * (float) std::sin (tau * 500 * n / 48000.0); r = -l; });
    check ("Correlacion antifase", p.stereo.correlation, -1.0f, 0.01f);
    check ("Anchura antifase %", p.stereo.width * 100, 100.0f, 0.1f);

    juce::MemoryBlock state; p.setValue ("target", -11.0f); p.getStateInformation (state);
    p.setValue ("target", -20.0f); p.setStateInformation (state.getData(), (int) state.getSize());
    check ("Restaurar estado", p.value ("target"), -11.0f, 0.01f);

    // captura de la interfaz con una senal de prueba tipo musica
    p.setValue ("target", -7.0f); p.resetMeters();
    juce::Random rnd (7); float pink = 0, side = 0;
    feed (p, 6, [&] (float& l, float& r, int n)
    {
        pink = 0.97f * pink + 0.03f * (rnd.nextFloat() * 2 - 1);
        side = rnd.nextFloat() * 2 - 1;
        const float m = pink * 0.9f + 0.18f * (float) std::sin (tau * 55 * n / 48000.0) + 0.02f * (rnd.nextFloat() - 0.5f);
        l = m + 0.012f * side; r = m - 0.012f * side;
    });
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    editor->setSize (1774, 887);
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captura.png");
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat().writeImageToStream (image, stream);
    p.setValue ("view", 1); p.setValue ("language", 1); PresetManager::apply (p.apvts, 7); p.updateAnalysis();
    const auto second = editor->createComponentSnapshot (editor->getLocalBounds());
    auto out2 = out.getSiblingFile ("captura_ms_en.png"); out2.deleteFile();
    juce::FileOutputStream stream2 (out2);
    juce::PNGImageFormat().writeImageToStream (second, stream2);
    std::printf ("%d fallos\n", failures);
    return failures;
}
