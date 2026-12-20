#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Theme.h"

class RSLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RSLookAndFeel() { setTheme (Themes::get (0)); }

    void setTheme (const Theme& th)
    {
        t = &th;
        setColour (juce::Label::textColourId, th.text);
        setColour (juce::Slider::textBoxTextColourId, th.text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::textColourId, th.text);
        setColour (juce::PopupMenu::backgroundColourId, th.bar);
        setColour (juce::PopupMenu::textColourId, th.barText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, th.accent);
        setColour (juce::PopupMenu::highlightedTextColourId, th.onAccent);
        setColour (juce::PopupMenu::headerTextColourId, th.dim);
    }
    const Theme& theme() const { return *t; }

    juce::Font getTextButtonFont (juce::TextButton&, int) override
    { return juce::Font (juce::FontOptions (13.0f).withStyle ("Bold").withKerningFactor (0.12f)); }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    { return juce::Font (juce::FontOptions (14.0f).withStyle ("Bold")); }

    void positionComboBoxText (juce::ComboBox& cb, juce::Label& l) override
    {
        l.setBounds (14, 1, cb.getWidth() - 34, cb.getHeight() - 2);
        l.setFont (getComboBoxFont (cb));
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (t->field);
        g.fillRoundedRectangle (r, h * 0.5f);
        g.setColour (t->accent.withAlpha (0.35f));
        g.drawRoundedRectangle (r, h * 0.5f, 1.0f);
        juce::Path p;
        const float ax = (float) w - 18.f, ay = h * 0.5f;
        p.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (t->text);
        g.fillPath (p);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool hi, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.f);
        const float cr = r.getHeight() * 0.5f;
        const bool flat = (bool) b.getProperties().getWithDefault ("flat", false);

        if (b.getToggleState())
        {
            g.setColour (t->accent.withMultipliedBrightness (down ? 0.85f : 1.f));
            g.fillRoundedRectangle (r, cr);
        }
        else
        {
            if (hi || down) { g.setColour (t->accent.withAlpha (0.12f)); g.fillRoundedRectangle (r, cr); }
            if (! flat)
            {
                g.setColour (t->accent.withAlpha (b.isEnabled() ? 0.45f : 0.15f));
                g.drawRoundedRectangle (r, cr, 1.2f);
            }
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (! b.isEnabled() ? t->dim.withAlpha (0.5f)
                                     : b.getToggleState() ? t->onAccent : t->barText);
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        juce::Rectangle<float> sw (0.f, r.getCentreY() - 12.f, 46.f, 24.f);
        const bool on = b.getToggleState();

        g.setColour (t->bar);
        g.fillRoundedRectangle (sw, 12.f);
        const float kx = on ? sw.getRight() - 15.f : sw.getX() + 15.f;
        g.setColour (on ? t->accent : t->dim);
        g.fillEllipse (kx - 9.f, sw.getCentreY() - 9.f, 18.f, 18.f);

        g.setColour (t->text);
        g.setFont (juce::Font (juce::FontOptions (12.f).withStyle ("Bold").withKerningFactor (0.15f)));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (sw.getWidth() + 10.f), juce::Justification::centredLeft);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float trackR = r - 2.f, bodyR = r - 9.f;
        const float ang = a0 + pos * (a1 - a0);
        const float alpha = s.isEnabled() ? 1.f : 0.5f;

        juce::Path track, val;
        track.addCentredArc (c.x, c.y, trackR, trackR, 0.f, a0, a1, true);
        val.addCentredArc   (c.x, c.y, trackR, trackR, 0.f, a0, ang, true);
        const juce::PathStrokeType st (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour (t->dim.withAlpha (0.35f));
        g.strokePath (track, st);
        g.setColour (t->accent.withAlpha (alpha));
        g.strokePath (val, st);

        g.setGradientFill (juce::ColourGradient (t->knobBody.brighter (0.3f), c.x, c.y - bodyR,
                                                 t->knobBody, c.x, c.y + bodyR, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f);

        const auto dp = c.getPointOnCircumference (bodyR * 0.68f, ang);
        g.setColour (t->accent.withAlpha (alpha));
        g.fillEllipse (dp.x - 3.f, dp.y - 3.f, 6.f, 6.f);
    }

private:
    const Theme* t = nullptr;
};
