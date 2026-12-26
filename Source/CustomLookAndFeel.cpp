#include "CustomLookAndFeel.h"
#include <BinaryData.h>

CustomLookAndFeel::CustomLookAndFeel()
{
    faces[0] = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_otf, BinaryData::InterRegular_otfSize);
    faces[1] = juce::Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_otf, BinaryData::InterSemiBold_otfSize);
    faces[2] = juce::Typeface::createSystemTypefaceFor (BinaryData::InterBold_otf, BinaryData::InterBold_otfSize);
    setColour (juce::PopupMenu::backgroundColourId, theme::panel);
    setColour (juce::PopupMenu::textColourId, theme::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, theme::border);
    setColour (juce::AlertWindow::backgroundColourId, theme::panel);
}

juce::Font CustomLookAndFeel::font (float height, int weight) const
{
    return juce::Font (juce::FontOptions (faces[juce::jlimit (0, 2, weight)]).withHeight (height));
}

juce::Typeface::Ptr CustomLookAndFeel::getTypefaceForFont (const juce::Font&) { return faces[0]; }
