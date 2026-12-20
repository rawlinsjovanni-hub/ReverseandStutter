#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

struct RenderSettings
{
    bool  stutterMode = true;
    int   rateIndex = 1, repeats = 6;
    float build = 0, gate = 79, fadeIn = 78, filter = 73;
    float pan = 50, pitchSemis = 0;
    bool  phone = false;
    int   reverseMode = 0;
    float swell = 50;
    bool  lowCut = true;
    float outputDb = 0;
    float chorusDepth = 0, chorusMix = 0;
    float bvSize = 50, bvTone = 50, bvWidth = 56, bvMix = 0;
    double bpm = 120.0;
};

namespace StutterReverse
{
    juce::AudioBuffer<float> render (const juce::AudioBuffer<float>& dry,
                                     const RenderSettings&, double sampleRate);
}
