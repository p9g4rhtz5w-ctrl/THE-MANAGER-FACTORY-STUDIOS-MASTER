#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using F = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    auto id = [] (const char* s) { return juce::ParameterID { s, 1 }; };
    juce::StringArray refs { "-" };
    for (int i = 0; i < TonalBalance::numCurves; ++i) refs.add (TonalBalance::curveName (i));
    return { std::make_unique<F> (id ("target"), "Meta LUFS", juce::NormalisableRange<float> (-30.0f, -4.0f, 0.5f), -7.0f),
             std::make_unique<F> (id ("tolerance"), "Tolerancia", juce::NormalisableRange<float> (0.5f, 6.0f, 0.5f), 1.0f),
             std::make_unique<F> (id ("tpLimit"), "Limite TP", juce::NormalisableRange<float> (-9.0f, 0.0f, 0.1f), -1.0f),
             std::make_unique<F> (id ("speed"), "Suavizado", juce::NormalisableRange<float> (0.0f, 0.95f, 0.01f), 0.7f),
             std::make_unique<F> (id ("hold"), "Peak Hold (s)", juce::NormalisableRange<float> (0.5f, 10.0f, 0.5f), 2.0f),
             std::make_unique<C> (id ("mode"), "Modo", juce::StringArray { "Minimal", "Estandar", "Precision" }, 2),
             std::make_unique<C> (id ("reference"), "Referencia", refs, 0),
             std::make_unique<C> (id ("language"), "Idioma", juce::StringArray { "ES", "EN" }, 0),
             std::make_unique<C> (id ("view"), "Vista", juce::StringArray { "L/R", "M/S" }, 0) };
}

MasterProcessor::MasterProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TMFMASTER", layout())
{
    prepareToPlay (48000, 512);
    startTimerHz (30);
}

bool MasterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == l.getMainOutputChannelSet() && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void MasterProcessor::prepareToPlay (double sr, int)
{
    rate = sr > 0 ? sr : 48000;
    loudness.prepare (rate); peaks.prepare (rate); stereo.prepare (rate);
}

// El buffer NO se modifica: el audio sale identico a como entra.
void MasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (resetRequested.exchange (false)) { loudness.reset(); peaks.reset(); stereo.reset(); }
    const int n = buffer.getNumSamples();
    if (n == 0 || getTotalNumInputChannels() == 0) return;
    const float* l = buffer.getReadPointer (0);
    const float* r = getTotalNumInputChannels() > 1 ? buffer.getReadPointer (1) : nullptr;
    peaks.setHoldSeconds (value ("hold"));
    loudness.process (l, r, n);
    peaks.process (l, r, n);
    stereo.process (l, r, n);
    spectrum.push (l, r, n);
}

void MasterProcessor::setValue (const char* paramId, float v)
{
    if (auto* p = apvts.getParameter (paramId))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

void MasterProcessor::resetMeters()
{
    resetRequested = true;
    spectrum.reset(); tonal.reset(); history.clear(); activeWarnings = {};
}

TonalBalance::Curve MasterProcessor::referenceCurve() const
{
    const int index = (int) value ("reference");
    if (index == 0 && apvts.state.hasProperty ("customCurve"))
    {
        const auto t = juce::StringArray::fromTokens (apvts.state["customCurve"].toString(), " ", "");
        return { t[0].getFloatValue(), t[1].getFloatValue(), t[2].getFloatValue(), t[3].getFloatValue() };
    }
    return TonalBalance::curve (juce::jmax (0, index - 1));
}

void MasterProcessor::captureReference()
{
    if (! tonal.active) return;
    juce::String s;
    for (float v : tonal.share) s << juce::String (v, 2) << " ";
    setValue ("reference", 0.0f);
    apvts.state.setProperty ("customCurve", s.trim(), nullptr);
}

void MasterProcessor::log (bool condition, int slot, const juce::String& es, const juce::String& en)
{
    auto& active = activeWarnings[(size_t) slot];
    if (condition && ! active)
    {
        history.add ({ juce::Time::getCurrentTime().toString (false, true), es, en });
        if (history.size() > 200) history.remove (0);
    }
    active = condition;
}

void MasterProcessor::updateAnalysis()
{
    const int mode = (int) value ("mode");
    spectrum.setOrder (11 + mode); // 2048 / 4096 / 8192
    const bool fresh = spectrum.analyse (rate, value ("speed"), value ("hold"));
    tonal.update (spectrum.bandPower, referenceCurve()); // tambien si solo cambia la referencia
    if (! fresh) return;

    const float tp = juce::Decibels::gainToDecibels (peaks.truePeakMax.load(), -100.0f);
    const float st = loudness.shortTerm.load();
    log (tp > value ("tpLimit"), 0, juce::String::fromUTF8 ("True Peak sobre el límite: ") + juce::String (tp, 1) + " dBTP", "True Peak over limit: " + juce::String (tp, 1) + " dBTP");
    log (peaks.clips.load() > 0, 1, "Clipping detectado", "Clipping detected");
    log (st > value ("target") + value ("tolerance"), 2, "Loudness sobre la meta", "Loudness above target");
    log (tonal.active && stereo.correlation.load() < 0.0f, 3, juce::String::fromUTF8 ("Correlación negativa"), "Negative correlation");
    log (tonal.active && std::abs (tonal.delta[0]) > 4.0f, 4, "Graves fuera de la referencia", "Low end away from reference");
}

void MasterProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, data);
}

void MasterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* MasterProcessor::createEditor() { return new MasterEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MasterProcessor(); }
