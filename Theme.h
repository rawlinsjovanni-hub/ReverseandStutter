#pragma once
#include <juce_graphics/juce_graphics.h>

struct Theme
{
    juce::Colour bgTop, bgBottom, panel, panelEdge, accent, onAccent, text, dim,
                 knobBody, bar, barText, field;
};

namespace Themes
{
    inline const Theme& get (int i)
    {
        static const Theme blue {
            juce::Colour (0xff0b1736), juce::Colour (0xff03050d), juce::Colour (0x3016307a),
            juce::Colour (0x553aa0ff), juce::Colour (0xff35b4ff), juce::Colour (0xff04101f),
            juce::Colour (0xffe3efff), juce::Colour (0xff7f98c4), juce::Colour (0xff0a1226),
            juce::Colour (0xff050a16), juce::Colour (0xffa9c8f5), juce::Colour (0xff0c1a38) };

        static const Theme yellow {
            juce::Colour (0xffffef8a), juce::Colour (0xfff5c200), juce::Colour (0x55ffffff),
            juce::Colour (0x99ffffff), juce::Colour (0xffffe000), juce::Colour (0xff111111),
            juce::Colour (0xff1b1b1b), juce::Colour (0xff6e5f10), juce::Colour (0xff141414),
            juce::Colour (0xff111111), juce::Colour (0xffcdb400), juce::Colour (0xe6fff8d0) };

        return i == 1 ? yellow : blue;
    }
}
