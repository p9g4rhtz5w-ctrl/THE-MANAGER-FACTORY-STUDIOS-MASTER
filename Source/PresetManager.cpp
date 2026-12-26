#include "PresetManager.h"

const std::vector<PresetManager::Preset>& PresetManager::factory()
{
    static const std::vector<Preset> presets {
        //  nombre               modo  meta   tol   TP     vel   hold ref
        { "DEFAULT",             2,  -7.0f, 1.0f, -1.0f, 0.70f, 2.0f, 0 },
        { "MINIMAL",             0, -14.0f, 1.0f, -1.0f, 0.80f, 1.0f, 0 },
        { "ESTÁNDAR",            1, -14.0f, 1.0f, -1.0f, 0.70f, 2.0f, 0 },
        { "PRECISIÓN",           2, -14.0f, 0.5f, -1.0f, 0.70f, 3.0f, 0 },
        { "VOCAL MASTER",        2, -11.0f, 1.0f, -1.0f, 0.75f, 2.0f, 1 },
        { "URBAN MASTER",        2,  -8.0f, 1.0f, -1.0f, 0.65f, 2.0f, 2 },
        { "AFROBEAT MASTER",     2,  -9.0f, 1.0f, -1.0f, 0.70f, 2.0f, 3 },
        { "CHAMPETA MASTER",     2,  -9.0f, 1.0f, -1.0f, 0.70f, 2.0f, 4 },
        { "REGGAETON MASTER",    2,  -8.0f, 1.0f, -1.0f, 0.65f, 2.0f, 5 },
        { "CLUB MASTER",         2,  -7.0f, 1.0f, -0.5f, 0.60f, 2.0f, 5 } };
    return presets;
}

void PresetManager::apply (juce::AudioProcessorValueTreeState& state, int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factory().size())) return;
    const auto p = factory()[(size_t) index];
    auto set = [&state] (const char* id, float v)
    {
        if (auto* param = state.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (v));
            param->endChangeGesture();
        }
    };
    set ("mode", (float) p.mode); set ("target", p.target); set ("tolerance", p.tolerance); set ("tpLimit", p.tpLimit);
    set ("speed", p.speed); set ("hold", p.hold); set ("reference", (float) p.reference + 1.0f);
    state.state.setProperty ("presetName", juce::String::fromUTF8 (p.name), nullptr);
    state.state.setProperty ("presetIndex", index, nullptr);
    state.state.removeProperty ("customCurve", nullptr);
}

juce::File PresetManager::userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("The Manager Factory Studios/Master/Presets");
}

bool PresetManager::save (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    state.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    state.state.setProperty ("presetIndex", -1, nullptr);
    const auto xml = state.copyState().createXml();
    return xml != nullptr && xml->writeTo (file);
}

bool PresetManager::load (juce::AudioProcessorValueTreeState& state, const juce::File& file)
{
    const auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return false;
    state.replaceState (juce::ValueTree::fromXml (*xml));
    return true;
}
