#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace theme
{
    const juce::Colour background { 0xff08090b }, panel { 0xff0b0c0e }, border { 0xff7d171d }, red { 0xfff0202a },
                       white { 0xffffffff }, grey { 0xffa7a7a7 }, teal { 0xff00c9a8 }, yellow { 0xffffc814 }, line { 0xff2a2c30 };
}

class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel();
    juce::Font font (float height, int weight = 1) const; // 0 normal, 1 seminegrita, 2 negrita
    juce::Font getPopupMenuFont() override { return font (15.0f, 0); }
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

private:
    juce::Typeface::Ptr faces[3];
};
