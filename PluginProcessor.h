#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "PresetManager.h"
#include "dsp/CaptureEngine.h"
#include "dsp/StutterReverse.h"

class RSProcessor : public juce::AudioProcessor,
                    private juce::AudioProcessorValueTreeState::Listener,
                    private juce::AsyncUpdater
{
public:
    RSProcessor();
    ~RSProcessor() override;

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Reverse and Stutter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void finishCapture();
    void loadAudioFile (const juce::File&);
    void rerender();

    juce::AudioProcessorValueTreeState apvts;
    CaptureEngine engine;
    PresetManager presets { apvts };

    std::atomic<double> hostBpm { 120.0 };
    std::atomic<int> timeSigNum { 4 }, timeSigDen { 4 };
    double currentSampleRate = 44100.0;

private:
    RenderSettings makeSettings() const;
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override { rerender(); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RSProcessor)
};
