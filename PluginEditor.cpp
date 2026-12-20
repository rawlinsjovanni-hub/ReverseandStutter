#include "PluginEditor.h"

RSEditor::RSEditor (RSProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    auto fillCombo = [&] (juce::ComboBox& box, const char* id)
    {
        if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (cp->choices, 1);
    };
    fillCombo (rateBox, ParamID::rate);
    fillCombo (reverseBox, ParamID::reverse);
    rateAtt    = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, ParamID::rate, rateBox);
    reverseAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, ParamID::reverse, reverseBox);
    phoneAtt   = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, ParamID::phone, phoneBtn);
    lowCutAtt  = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, ParamID::lowCut, lowCutBtn);

    for (juce::Component* c : std::initializer_list<juce::Component*> {
            &waveform, &presetBrowser, &captureBtn, &playBtn, &previewBtn, &dragBtn, &reverseTab, &stutterTab, &themeBtn,
            &bpmLabel, &sigLabel, &repeats, &build, &gate, &fadeIn, &filter, &pan, &pitch, &swell, &output,
            &chDepth, &chMix, &bvSize, &bvTone, &bvWidth, &bvMix, &rateBox, &reverseBox, &phoneBtn, &lowCutBtn })
        addAndMakeVisible (c);

    for (auto* l : { &bpmLabel, &sigLabel })
    {
        l->setJustificationType (juce::Justification::centred);
        l->setFont (juce::Font (juce::FontOptions (14.f).withStyle ("Bold")));
    }

    for (auto* b : { &reverseTab, &stutterTab, &themeBtn })
        b->getProperties().set ("flat", true);

    captureBtn.onClick = [this]
    {
        if (proc.engine.isRecording()) proc.finishCapture();
        else                           proc.engine.startCapture();
    };
    playBtn.onClick = [this]
    {
        if (proc.engine.isPlaying()) proc.engine.stop(); else proc.engine.play (false);
    };
    previewBtn.onClick = [this] { proc.engine.play (true); };
    dragBtn.makeFile   = [this] { return exportWet(); };

    modeAtt = std::make_unique<juce::ParameterAttachment> (
        *proc.apvts.getParameter (ParamID::mode), [this] (float v) { applyMode ((int) std::round (v)); });
    themeAtt = std::make_unique<juce::ParameterAttachment> (
        *proc.apvts.getParameter (ParamID::theme), [this] (float v) { applyTheme ((int) std::round (v)); });

    reverseTab.onClick = [this] { modeAtt->setValueAsCompleteGesture (0.f); };
    stutterTab.onClick = [this] { modeAtt->setValueAsCompleteGesture (1.f); };
    themeBtn.onClick   = [this] { themeAtt->setValueAsCompleteGesture (themeIndex == 0 ? 1.f : 0.f); };

    setSize (760, 860);

    modeAtt->sendInitialUpdate();
    themeAtt->sendInitialUpdate();
    startTimerHz (30);
}

RSEditor::~RSEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void RSEditor::applyMode (int m)
{
    const bool st = m == 1;
    reverseTab.setToggleState (! st, juce::dontSendNotification);
    stutterTab.setToggleState (st, juce::dontSendNotification);

    for (juce::Component* c : std::initializer_list<juce::Component*> {
            &rateBox, &reverseBox, &repeats, &build, &gate, &fadeIn })
    {
        c->setEnabled (st);
        c->setAlpha (st ? 1.f : 0.35f);
    }
    swell.setEnabled (! st);
    swell.setAlpha (! st ? 1.f : 0.35f);
}

void RSEditor::applyTheme (int index)
{
    themeIndex = index;
    const auto& t = Themes::get (index);
    laf.setTheme (t);
    waveform.setTheme (t);
    sendLookAndFeelChange();
    repaint();
}

juce::File RSEditor::exportWet()
{
    auto wet = proc.engine.copyWet();
    if (wet.getNumSamples() == 0) return {};

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ReverseStutter");
    dir.createDirectory();
    auto file = dir.getChildFile ("ReverseStutter_" + juce::Time::getCurrentTime().formatted ("%H%M%S") + ".wav");

    std::unique_ptr<juce::FileOutputStream> os (file.createOutputStream());
    if (os == nullptr) return {};

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (
        wav.createWriterFor (os.get(), proc.engine.getSampleRate(), 2, 24, {}, 0));
    if (writer == nullptr) return {};

    os.release();
    writer->writeFromAudioSampleBuffer (wet, 0, wet.getNumSamples());
    writer.reset();
    return file;
}

void RSEditor::timerCallback()
{
    auto& e = proc.engine;

    if (e.capturePending() && ! e.isRecording())
        proc.finishCapture();

    const bool hasWet = e.getWetLength() > 0;
    captureBtn.setToggleState (e.isRecording(), juce::dontSendNotification);
    captureBtn.setButtonText (e.isRecording() ? "STOP" : "CAPTURE");
    playBtn.setToggleState (e.isPlaying() && ! e.isPlayingDry(), juce::dontSendNotification);
    playBtn.setEnabled (hasWet);
    previewBtn.setEnabled (e.hasAudio());
    dragBtn.setEnabled (hasWet);

    const auto bpm = juce::String (juce::roundToInt (proc.hostBpm.load()));
    const auto sig = juce::String (proc.timeSigNum.load()) + "/" + juce::String (proc.timeSigDen.load());
    if (bpmLabel.getText() != bpm) bpmLabel.setText (bpm, juce::dontSendNotification);
    if (sigLabel.getText() != sig) sigLabel.setText (sig, juce::dontSendNotification);

    waveform.tick();
}

void RSEditor::paint (juce::Graphics& g)
{
    auto& t = laf.theme();
    g.setGradientFill (juce::ColourGradient (t.bgTop, 0.f, 0.f, t.bgBottom, 0.f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (t.text);
    g.setFont (juce::Font (juce::FontOptions (24.f).withStyle ("Bold")));
    g.drawText ("REVERSE & STUTTER", 20, 16, 240, 44, juce::Justification::centredLeft);

    auto small = juce::Font (juce::FontOptions (10.f).withStyle ("Bold").withKerningFactor (0.25f));
    g.setFont (small);
    g.setColour (t.dim);
    g.drawText ("BPM", 262, 12, 68, 14, juce::Justification::centred);
    g.drawText ("TIME SIG", 340, 12, 68, 14, juce::Justification::centred);

    g.setColour (t.field);
    g.fillRoundedRectangle (262.f, 30.f, 68.f, 30.f, 15.f);
    g.fillRoundedRectangle (340.f, 30.f, 68.f, 30.f, 15.f);

    g.setColour (t.bar);
    g.fillRoundedRectangle (424.f, 16.f, 240.f, 44.f, 22.f);
    g.fillRoundedRectangle (20.f, 290.f, 720.f, 56.f, 28.f);

    for (auto& p : panels)
    {
        auto r = p.r.toFloat();
        g.setColour (t.panel);
        g.fillRoundedRectangle (r, 22.f);
        g.setColour (t.panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 22.f, 1.f);
        g.setColour (t.dim);
        g.setFont (small.withHeight (11.f));
        g.drawText (p.title, p.r.getX() + 24, p.r.getY() + 12, 220, 16, juce::Justification::centredLeft);
    }

    g.setColour (t.dim);
    g.setFont (small);
    g.drawText ("RATE",    40, 412, 120, 14, juce::Justification::centredLeft);
    g.drawText ("REVERSE", 42, 614, 120, 14, juce::Justification::centredLeft);
}

void RSEditor::resized()
{
    presetArea = { 20, 68, 720, 32 };
    presetBrowser.setBounds (presetArea);

    bpmLabel.setBounds (262, 30, 68, 30);
    sigLabel.setBounds (340, 30, 68, 30);
    reverseTab.setBounds (428, 20, 116, 36);
    stutterTab.setBounds (548, 20, 112, 36);
    themeBtn.setBounds (674, 22, 66, 32);

    waveform.setBounds (20, 108, 720, 170);

    captureBtn.setBounds (28, 294, 250, 48);
    playBtn.setBounds (290, 294, 130, 48);
    previewBtn.setBounds (428, 294, 130, 48);
    dragBtn.setBounds (568, 294, 164, 48);

    panels.clear();

    juce::Rectangle<int> st (20, 358, 720, 156);
    panels.push_back ({ st, "STUTTER" });
    rateBox.setBounds (st.getX() + 20, 432, 130, 30);
    {
        int x = st.getX() + 170;
        for (auto* k : { &repeats, &build, &gate, &fadeIn, &filter })
        {
            k->setBounds (x, st.getY() + 30, 106, 118);
            x += 106;
        }
    }

    juce::Rectangle<int> col (20, 526, 350, 150);
    panels.push_back ({ col, "COLOR" });
    phoneBtn.setBounds (col.getX() + 22, col.getY() + 44, 130, 28);
    reverseBox.setBounds (col.getX() + 22, col.getY() + 108, 120, 30);
    pan.setBounds   (col.getX() + 150, col.getY() + 28, 96, 118);
    pitch.setBounds (col.getX() + 246, col.getY() + 28, 96, 118);

    juce::Rectangle<int> out (380, 526, 360, 150);
    panels.push_back ({ out, "OUTPUT" });
    lowCutBtn.setBounds (out.getX() + 22, out.getY() + 44, 130, 28);
    swell.setBounds  (out.getX() + 160, out.getY() + 28, 100, 118);
    output.setBounds (out.getX() + 260, out.getY() + 28, 100, 118);

    juce::Rectangle<int> ch (20, 688, 250, 150), bv (280, 688, 460, 150);
    panels.push_back ({ ch, "CHORUS" });
    panels.push_back ({ bv, "BACKVERB" });
    chDepth.setBounds (ch.getX() + 14,  ch.getY() + 30, 108, 114);
    chMix.setBounds   (ch.getX() + 124, ch.getY() + 30, 108, 114);
    {
        int x = bv.getX() + 14;
        for (auto* k : { &bvSize, &bvTone, &bvWidth, &bvMix })
        {
            k->setBounds (x, bv.getY() + 30, 108, 114);
            x += 108;
        }
    }
}
