#include "PresetBrowser.h"

PresetBrowser::PresetBrowser (PresetManager& m) : pm (m)
{
    for (juce::Component* c : std::initializer_list<juce::Component*> { &prevBtn, &nextBtn, &saveBtn, &box })
        addAndMakeVisible (c);

    box.setTextWhenNothingSelected ("INIT");
    box.setJustificationType (juce::Justification::centred);
    rebuildMenu();

    box.onChange = [this] { pm.apply (box.getSelectedId() - 1); };
    prevBtn.onClick = [this] { step (-1); };
    nextBtn.onClick = [this] { step (+1); };
    saveBtn.onClick = [this] { promptSave(); };
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds();
    prevBtn.setBounds (r.removeFromLeft (40));
    saveBtn.setBounds (r.removeFromRight (84));
    nextBtn.setBounds (r.removeFromRight (40));
    box.setBounds (r.reduced (6, 0));
}

void PresetBrowser::rebuildMenu()
{
    box.clear (juce::dontSendNotification);
    box.addSectionHeading ("FACTORY");
    for (int i = 0; i < pm.numFactory(); ++i)
        box.addItem (pm.get (i).name, i + 1);

    if (pm.size() > pm.numFactory())
    {
        box.addSectionHeading ("USER");
        for (int i = pm.numFactory(); i < pm.size(); ++i)
            box.addItem (pm.get (i).name, i + 1);
    }

    const int cur = pm.currentIndex();
    box.setSelectedId (cur >= 0 ? cur + 1 : 0, juce::dontSendNotification);
}

void PresetBrowser::step (int dir)
{
    const int n = pm.size();
    if (n == 0) return;
    int i = pm.currentIndex();
    i = i < 0 ? (dir > 0 ? 0 : n - 1) : (i + dir + n) % n;
    box.setSelectedId (i + 1, juce::sendNotification);
}

void PresetBrowser::promptSave()
{
    auto* aw = new juce::AlertWindow ("Save preset", "Preset name:", juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", "My Preset");
    aw->addButton ("Save",   1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<PresetBrowser> sp (this);
    aw->enterModalState (true, juce::ModalCallbackFunction::create ([sp, aw] (int result)
    {
        if (result != 1 || sp == nullptr) return;
        const auto name = aw->getTextEditorContents ("name").trim();
        if (name.isNotEmpty() && sp->pm.saveUser (name))
            sp->rebuildMenu();
    }), true);
}
