#include "WaveformView.h"

WaveformView::WaveformView (RSProcessor& p) : proc (p), theme (&Themes::get (0))
{
    fm.registerBasicFormats();
}

void WaveformView::tick()
{
    auto& e = proc.engine;
    const int v = e.getWetVersion();
    const bool active = e.isRecording() || e.isPlaying();

    if (v != lastVersion) { lastVersion = v; rebuild(); repaint(); }
    else if (active || wasActive) repaint();
    wasActive = active;
}

void WaveformView::rebuild()
{
    peaks.clear();
    auto wet = proc.engine.copyWet();
    const int n = wet.getNumSamples();
    if (n < 2 || wet.getNumChannels() < 2) return;

    const int bins = juce::jmax (1, (getWidth() - 28) / 4);
    peaks.assign ((size_t) bins, 0.f);
    float mx = 1e-6f;
    for (int i = 0; i < bins; ++i)
    {
        const int s0 = (int) ((juce::int64) n * i / bins);
        const int s1 = juce::jmax (s0 + 1, (int) ((juce::int64) n * (i + 1) / bins));
        const float m = juce::jmax (wet.getMagnitude (0, s0, s1 - s0), wet.getMagnitude (1, s0, s1 - s0));
        peaks[(size_t) i] = m;
        mx = juce::jmax (mx, m);
    }
    for (auto& p : peaks) p /= mx;
}

void WaveformView::paint (juce::Graphics& g)
{
    auto& t = *theme;
    auto area = getLocalBounds().toFloat();
    auto& e = proc.engine;
    const bool rec = e.isRecording();
    const int len = e.getWetLength();

    g.setColour (t.bar);
    g.fillRoundedRectangle (area, 26.f);
    g.setColour (hover ? t.accent : t.accent.withAlpha (0.18f));
    g.drawRoundedRectangle (area.reduced (0.5f), 26.f, hover ? 2.5f : 1.f);

    juce::String chip;
    juce::Colour dot = t.dim;
    if (rec)           { chip = "RECORDING"; dot = juce::Colour (0xffff4d4d).withAlpha (0.5f + 0.5f * std::sin (juce::Time::getMillisecondCounter() * 0.01f)); }
    else if (len > 0)  { chip = "CAPTURED  " + juce::String (len / e.getSampleRate(), 2) + " s"; dot = t.accent; }
    else                 chip = "NO CAPTURE";

    juce::Rectangle<float> chipR (16.f, 14.f, 150.f, 24.f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRoundedRectangle (chipR, 12.f);
    g.setColour (dot);
    g.fillEllipse (chipR.getX() + 9.f, chipR.getCentreY() - 4.f, 8.f, 8.f);
    g.setColour (t.barText);
    g.setFont (juce::Font (juce::FontOptions (11.f).withStyle ("Bold").withKerningFactor (0.18f)));
    g.drawText (chip, chipR.withTrimmedLeft (24.f), juce::Justification::centredLeft);

    if (! peaks.empty() && ! rec)
    {
        const float left = 14.f, w = area.getWidth() - 28.f;
        const float step = w / (float) peaks.size();
        const float cy = area.getCentreY() + 8.f, half = area.getHeight() * 0.36f;
        g.setColour (t.accent);
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            const float hh = juce::jmax (1.5f, peaks[i] * half);
            g.fillRoundedRectangle (left + (float) i * step, cy - hh, juce::jmax (1.f, step * 0.6f), hh * 2.f, 1.f);
        }

        if (e.isPlaying() && ! e.isPlayingDry())
        {
            const float px = left + e.getPlayProgress() * w;
            g.setColour (t.text.withAlpha (0.85f));
            g.fillRect (px - 1.f, area.getY() + 44.f, 2.f, area.getHeight() - 60.f);
        }
    }
    else
    {
        g.setColour (t.dim);
        g.setFont (juce::Font (juce::FontOptions (13.f)));
        g.drawFittedText (rec ? "Play the sound now, then press STOP"
                              : "Press CAPTURE, then play the sound, or drop an audio file here",
                          getLocalBounds().reduced (30, 0), juce::Justification::centred, 2);
    }
}

bool WaveformView::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (fm.findFormatForFileExtension (juce::File (f).getFileExtension()) != nullptr)
            return true;
    return false;
}

void WaveformView::filesDropped (const juce::StringArray& files, int, int)
{
    hover = false;
    if (files.size() > 0) proc.loadAudioFile (juce::File (files[0]));
    repaint();
}
