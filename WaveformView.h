#pragma once
#include "../PluginProcessor.h"
#include "Theme.h"

class WaveformView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit WaveformView (RSProcessor& p);

    void setTheme (const Theme& t) { theme = &t; repaint(); }
    void tick();

    void paint (juce::Graphics&) override;
    void resized() override { lastVersion = -1; }

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { hover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { hover = false; repaint(); }

private:
    void rebuild();

    RSProcessor& proc;
    const Theme* theme;
    juce::AudioFormatManager fm;
    std::vector<float> peaks;
    int lastVersion = -2;
    bool hover = false, wasActive = false;
};
