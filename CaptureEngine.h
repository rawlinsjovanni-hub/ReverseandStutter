#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

class CaptureEngine
{
public:
    void prepare (double sampleRate, double maxSeconds = 20.0);

    void startCapture();
    bool stopCapture();
    bool loadFile (const juce::File&);
    void setRendered (juce::AudioBuffer<float>&& wet);
    void play (bool useDry);
    void stop() { playing = false; }
    juce::AudioBuffer<float> copyDry() const;
    juce::AudioBuffer<float> copyWet() const;

    bool isRecording()    const { return recording.load(); }
    bool capturePending() const { return pending.load(); }
    bool isPlaying()      const { return playing.load(); }
    bool hasAudio()       const { return hasDry.load(); }
    float getPlayProgress() const { return playing.load() ? (float) readPos.load() / (float) juce::jmax (1, playLen.load()) : 0.f; }
    double getSampleRate() const { return sr; }

    int  getWetVersion() const { return wetVersion.load(); }
    int  getWetLength()  const { return wetLength.load(); }
    bool isPlayingDry()  const { return playDry.load(); }

    void process (juce::AudioBuffer<float>& io);

private:
    mutable juce::SpinLock lock;
    juce::AudioBuffer<float> capture, dry, wet;
    int writePos = 0;
    std::atomic<bool> recording { false }, pending { false }, playing { false },
                      playDry { false }, hasDry { false };
    std::atomic<int> readPos { 0 }, playLen { 1 };
    std::atomic<int> wetVersion { 0 }, wetLength { 0 };
    double sr = 44100.0, maxSeconds = 20.0;
};
