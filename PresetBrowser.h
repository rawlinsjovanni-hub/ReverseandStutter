#pragma once
#include "../PluginProcessor.h"

class PresetBrowser : public juce::Component
{
public:
    explicit PresetBrowser (PresetManager&);
    void resized() override;

private:
    void rebuildMenu();
    void step (int dir);
    void promptSave();

    PresetManager& pm;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" };
    juce::ComboBox box;
};
