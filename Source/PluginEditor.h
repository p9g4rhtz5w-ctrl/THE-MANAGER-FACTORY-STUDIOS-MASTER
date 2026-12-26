#pragma once
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"

// Toda la interfaz se dibuja en las coordenadas de la imagen oficial (1774 x 887) y se escala.
class MasterCanvas : public juce::Component, private juce::Timer
{
public:
    static constexpr int designW = 1774, designH = 887;
    explicit MasterCanvas (MasterProcessor&);
    ~MasterCanvas() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override { repaint(); }
    juce::String tr (const char* es, const char* en) const;
    void text (juce::Graphics&, const juce::String&, float x, float cy, float size, juce::Colour = theme::white,
               int weight = 1, int align = 0) const;
    void panel (juce::Graphics&, juce::Rectangle<float>, const juce::String& title) const;
    void box (juce::Graphics&, juce::Rectangle<float>, const juce::String&, bool selected = false, float size = 13.0f) const;

    void drawTopBar (juce::Graphics&);
    void drawLoudness (juce::Graphics&);
    void drawPeaks (juce::Graphics&);
    void drawStereo (juce::Graphics&);
    void drawTonal (juce::Graphics&);
    void drawWarnings (juce::Graphics&);
    void drawSpectrum (juce::Graphics&);

    void stepPreset (int delta);
    void showMenu (juce::PopupMenu&, juce::Rectangle<int> area, std::function<void (int)>);
    void chooseValue (const char* id, float from, float to, float step, juce::Rectangle<int> area, const juce::String& unit);
    void presetMenu();
    void settingsMenu();
    void historyMenu();
    void bassReport();

    MasterProcessor& proc;
    CustomLookAndFeel look;
    std::unique_ptr<juce::FileChooser> chooser;
};

class MasterEditor : public juce::AudioProcessorEditor
{
public:
    explicit MasterEditor (MasterProcessor&);
    void paint (juce::Graphics& g) override { g.fillAll (theme::background); }
    void resized() override;

private:
    MasterCanvas canvas;
};
