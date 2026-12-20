#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

struct Knob : public juce::Component
{
    Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& id,
          const juce::String& title, const juce::String& suffix, int decimals)
    {
        name.setText (title, juce::dontSendNotification);
        name.setJustificationType (juce::Justification::centred);
        name.setFont (juce::Font (juce::FontOptions (11.f).withStyle ("Bold").withKerningFactor (0.2f)));
        addAndMakeVisible (name);

        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                    juce::MathConstants<float>::pi * 2.75f, true);
        slider.setNumDecimalPlacesToDisplay (decimals);
        slider.setTextValueSuffix (suffix);
        addAndMakeVisible (slider);

        attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, slider);
        if (auto* p = apvts.getParameter (id))
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    }

    void resized() override
    {
        auto b = getLocalBounds();
        name.setBounds (b.removeFromTop (16));
        slider.setBounds (b);
    }

    juce::Label name;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

struct DragButton : public juce::TextButton
{
    using juce::TextButton::TextButton;
    std::function<juce::File()> makeFile;

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging && makeFile && e.getDistanceFromDragStart() > 6)
        {
            dragging = true;
            auto f = makeFile();
            if (f.existsAsFile())
            {
                juce::Component::SafePointer<DragButton> sp (this);
                juce::DragAndDropContainer::performExternalDragDropOfFiles (
                    { f.getFullPathName() }, false, this, [sp] { if (sp != nullptr) sp->dragging = false; });
            }
            else dragging = false;
        }
    }

    void mouseUp (const juce::MouseEvent& e) override { dragging = false; juce::TextButton::mouseUp (e); }

    bool dragging = false;
};
