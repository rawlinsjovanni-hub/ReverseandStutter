#pragma once
#include "PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include "ui/Controls.h"
#include "ui/WaveformView.h"
#include "ui/PresetBrowser.h"

class RSEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RSEditor (RSProcessor&);
    ~RSEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyMode (int mode);
    void applyTheme (int index);
    juce::File exportWet();

    using APVTS = juce::AudioProcessorValueTreeState;

    RSProcessor& proc;
    RSLookAndFeel laf;
    int themeIndex = 0;

    WaveformView waveform { proc };
    PresetBrowser presetBrowser { proc.presets };

    juce::TextButton captureBtn { "CAPTURE" }, playBtn { "PLAY" }, previewBtn { "PREVIEW" };
    DragButton dragBtn { "DRAG TO DAW" };
    juce::TextButton reverseTab { "REVERSE" }, stutterTab { "STUTTERS" }, themeBtn { "THEME" };
    juce::Label bpmLabel, sigLabel;

    Knob repeats  { proc.apvts, ParamID::repeats,  "REPEATS", "",    0 };
    Knob build    { proc.apvts, ParamID::build,    "BUILD",   " %",  0 };
    Knob gate     { proc.apvts, ParamID::gate,     "GATE",    " %",  0 };
    Knob fadeIn   { proc.apvts, ParamID::fadeIn,   "FADE IN", " %",  0 };
    Knob filter   { proc.apvts, ParamID::filter,   "FILTER",  " %",  0 };
    Knob pan      { proc.apvts, ParamID::pan,      "PAN",     " %",  0 };
    Knob pitch    { proc.apvts, ParamID::pitch,    "PITCH",   " st", 1 };
    Knob swell    { proc.apvts, ParamID::swell,    "SWELL",   " %",  0 };
    Knob output   { proc.apvts, ParamID::output,   "OUTPUT",  " dB", 1 };
    Knob chDepth  { proc.apvts, ParamID::chorusDepth, "DEPTH", " %", 0 };
    Knob chMix    { proc.apvts, ParamID::chorusMix,   "MIX",   " %", 0 };
    Knob bvSize   { proc.apvts, ParamID::bvSize,   "SIZE",  " %", 0 };
    Knob bvTone   { proc.apvts, ParamID::bvTone,   "TONE",  " %", 0 };
    Knob bvWidth  { proc.apvts, ParamID::bvWidth,  "WIDTH", " %", 0 };
    Knob bvMix    { proc.apvts, ParamID::bvMix,    "MIX",   " %", 0 };

    juce::ComboBox rateBox, reverseBox;
    juce::ToggleButton phoneBtn { "PHONE" }, lowCutBtn { "LOW CUT" };

    std::unique_ptr<APVTS::ComboBoxAttachment> rateAtt, reverseAtt;
    std::unique_ptr<APVTS::ButtonAttachment> phoneAtt, lowCutAtt;
    std::unique_ptr<juce::ParameterAttachment> modeAtt, themeAtt;

    struct Panel { juce::Rectangle<int> r; juce::String title; };
    std::vector<Panel> panels;
    juce::Rectangle<int> presetArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RSEditor)
};
