#include "StutterReverse.h"
#include <juce_dsp/juce_dsp.h>

namespace
{
using Buf = juce::AudioBuffer<float>;
using Coeffs = juce::dsp::IIR::Coefficients<float>;
using Duplicator = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, Coeffs>;

void iir (Buf& b, double sr, Coeffs::Ptr c)
{
    Duplicator f;
    f.state = c;
    f.prepare ({ sr, (juce::uint32) b.getNumSamples(), 2 });
    juce::dsp::AudioBlock<float> blk (b);
    f.process (juce::dsp::ProcessContextReplacing<float> (blk));
}

Buf varispeed (const Buf& in, float semis)
{
    if (std::abs (semis) < 0.01f) return in;
    const double ratio = std::pow (2.0, semis / 12.0);
    const int outLen = juce::jmax (1, (int) (in.getNumSamples() / ratio));
    Buf out (2, outLen);
    for (int c = 0; c < 2; ++c)
    {
        juce::LagrangeInterpolator li;
        li.process (ratio, in.getReadPointer (c), out.getWritePointer (c), outLen);
    }
    return out;
}

Buf buildStutter (const Buf& src, const RenderSettings& s, double sr)
{
    static const double beats[] = { 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 };
    const int total = src.getNumSamples();
    const int baseLen = juce::jmin (total, juce::jmax (64,
        (int) (beats[juce::jlimit (0, 5, s.rateIndex)] * 60.0 / s.bpm * sr)));
    const int n = juce::jmax (1, s.repeats);
    const int edge = juce::jmax (1, (int) (0.002 * sr));

    std::vector<int> cell ((size_t) n);
    int stutterLen = 0;
    for (int i = 0; i < n; ++i)
    {
        const float t = n > 1 ? (float) i / (float) (n - 1) : 0.f;
        cell[(size_t) i] = juce::jmax (32, (int) (baseLen * (1.f - 0.6f * (s.build / 100.f) * t)));
        stutterLen += cell[(size_t) i];
    }

    Buf word (src);
    if (s.reverseMode == 2) word.reverse (0, word.getNumSamples());

    Buf out (2, stutterLen + total);
    out.clear();

    int pos = 0;
    for (int i = 0; i < n; ++i)
    {
        const int len = cell[(size_t) i];
        const int on = juce::jlimit (edge * 2, len, (int) (len * (0.05f + 0.95f * s.gate / 100.f)));
        const float t = n > 1 ? (float) i / (float) (n - 1) : 1.f;
        const float gain = juce::jmap (t, 1.f - s.fadeIn / 100.f, 1.f);

        for (int c = 0; c < 2; ++c)
        {
            auto* d = out.getWritePointer (c) + pos;
            auto* sp = src.getReadPointer (c);
            for (int k = 0; k < on && k < total; ++k)
            {
                float g = gain;
                if (k < edge)       g *= (float) k / (float) edge;
                if (k >= on - edge) g *= (float) (on - k) / (float) edge;
                d[k] = sp[k] * g;
            }
        }
        pos += len;
    }

    for (int c = 0; c < 2; ++c)
        out.copyFrom (c, pos, word, c, 0, total);

    if (s.reverseMode == 1) out.reverse (0, out.getNumSamples());
    return out;
}

void applySwell (Buf& b, float swellPct)
{
    const int n = b.getNumSamples();
    const int fade = (int) (n * juce::jlimit (0.f, 1.f, swellPct / 100.f));
    if (fade < 2) return;
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        auto* d = b.getWritePointer (c);
        for (int i = 0; i < fade; ++i)
        {
            const float g = (float) i / (float) fade;
            d[i] *= g * g;
        }
    }
}

void applyPhone (Buf& b, double sr)
{
    iir (b, sr, Coeffs::makeHighPass (sr, 450.0f, 0.9f));
    iir (b, sr, Coeffs::makeLowPass  (sr, 3200.0f, 0.9f));
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        auto* d = b.getWritePointer (c);
        for (int i = 0; i < b.getNumSamples(); ++i)
            d[i] = std::tanh (2.5f * d[i]) * 0.6f;
    }
}

void applyChorus (Buf& b, double sr, float depthPct, float mixPct)
{
    if (mixPct < 1.f) return;
    juce::dsp::Chorus<float> ch;
    ch.prepare ({ sr, (juce::uint32) b.getNumSamples(), 2 });
    ch.setRate (0.9f);
    ch.setCentreDelay (8.0f);
    ch.setFeedback (0.0f);
    ch.setDepth (depthPct / 100.f);
    ch.setMix (mixPct / 100.f);
    juce::dsp::AudioBlock<float> blk (b);
    ch.process (juce::dsp::ProcessContextReplacing<float> (blk));
}

Buf applyBackverb (const Buf& in, const RenderSettings& s, double sr)
{
    const float mix = s.bvMix / 100.f;
    if (mix < 0.01f) return in;

    const int n = in.getNumSamples();
    const int tail = (int) (sr * (0.4 + 3.6 * s.bvSize / 100.0));

    Buf rev (2, n + tail);
    rev.clear();
    for (int c = 0; c < 2; ++c) rev.copyFrom (c, 0, in, c, 0, n);
    rev.reverse (0, n);

    juce::Reverb rv;
    rv.setSampleRate (sr);
    juce::Reverb::Parameters p;
    p.roomSize = 0.3f + 0.7f * s.bvSize / 100.f;
    p.damping  = 1.f - s.bvTone / 100.f;
    p.width    = s.bvWidth / 100.f;
    p.wetLevel = 0.5f;
    p.dryLevel = 0.f;
    p.freezeMode = 0.f;
    rv.setParameters (p);
    rv.processStereo (rev.getWritePointer (0), rev.getWritePointer (1), rev.getNumSamples());
    rev.reverse (0, rev.getNumSamples());

    Buf out (2, n + tail);
    out.clear();
    for (int c = 0; c < 2; ++c)
    {
        out.copyFrom (c, tail, in, c, 0, n);
        out.addFrom (c, 0, rev, c, 0, n + tail, mix * 1.5f);
    }
    return out;
}
} // namespace

juce::AudioBuffer<float> StutterReverse::render (const juce::AudioBuffer<float>& dry,
                                                 const RenderSettings& s, double sr)
{
    if (dry.getNumSamples() < 64 || dry.getNumChannels() < 2) return {};

    Buf b = varispeed (dry, s.pitchSemis);

    if (s.stutterMode)
        b = buildStutter (b, s, sr);
    else
    {
        b.reverse (0, b.getNumSamples());
        applySwell (b, s.swell);
    }

    if (s.filter < 99.5f)
        iir (b, sr, Coeffs::makeLowPass (sr, (float) juce::jmin (sr * 0.45,
                                         200.0 * std::pow (100.0, s.filter / 100.0)), 0.7f));
    if (s.phone)  applyPhone (b, sr);
    if (s.lowCut) iir (b, sr, Coeffs::makeHighPass (sr, 100.0f, 0.707f));

    applyChorus (b, sr, s.chorusDepth, s.chorusMix);
    b = applyBackverb (b, s, sr);

    const float p = s.pan / 100.f;
    const float outG = juce::Decibels::decibelsToGain (s.outputDb);
    b.applyGain (0, 0, b.getNumSamples(), juce::jmin (1.f, 2.f * (1.f - p)) * outG);
    b.applyGain (1, 0, b.getNumSamples(), juce::jmin (1.f, 2.f * p) * outG);

    const float peak = b.getMagnitude (0, b.getNumSamples());
    if (peak > 1.f) b.applyGain (0.98f / peak);
    return b;
}
