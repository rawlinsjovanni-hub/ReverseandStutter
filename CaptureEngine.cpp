#include "CaptureEngine.h"

namespace
{
    void trimLeadingSilence (juce::AudioBuffer<float>& b, double sr)
    {
        const int n = b.getNumSamples();
        int first = 0;
        while (first < n && juce::jmax (std::abs (b.getSample (0, first)),
                                        std::abs (b.getSample (1, first))) < 0.003f)
            ++first;

        first = juce::jmax (0, first - (int) (0.005 * sr));
        if (first <= 0 || first >= n) return;

        const int len = n - first;
        for (int c = 0; c < b.getNumChannels(); ++c)
            std::memmove (b.getWritePointer (c), b.getReadPointer (c) + first, (size_t) len * sizeof (float));
        b.setSize (b.getNumChannels(), len, true);
    }
}

void CaptureEngine::prepare (double sampleRate, double maxSec)
{
    const juce::SpinLock::ScopedLockType l (lock);
    if (sampleRate != sr)
    {
        dry.setSize (0, 0);
        wet.setSize (0, 0);
        hasDry = false;
        wetLength = 0;
        ++wetVersion;
    }
    sr = sampleRate;
    maxSeconds = maxSec;
    capture.setSize (2, (int) (sr * maxSeconds));
    writePos = 0;
    recording = false;
    playing = false;
}

void CaptureEngine::startCapture()
{
    const juce::SpinLock::ScopedLockType l (lock);
    playing = false;
    writePos = 0;
    pending = true;
    recording = true;
}

bool CaptureEngine::stopCapture()
{
    recording = false;
    const juce::SpinLock::ScopedLockType l (lock);
    pending = false;
    if (writePos < (int) (0.05 * sr)) return false;

    dry.setSize (2, writePos);
    for (int c = 0; c < 2; ++c)
        dry.copyFrom (c, 0, capture, c, 0, writePos);
    trimLeadingSilence (dry, sr);
    hasDry = true;
    return true;
}

bool CaptureEngine::loadFile (const juce::File& f)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0) return false;

    const int len = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * maxSeconds));
    juce::AudioBuffer<float> in (2, len);
    r->read (&in, 0, len, 0, true, true);
    if (r->numChannels < 2)
        in.copyFrom (1, 0, in, 0, 0, len);

    if (std::abs (r->sampleRate - sr) > 0.5)
    {
        const double ratio = r->sampleRate / sr;
        const int outLen = juce::jmax (1, (int) (len / ratio));
        juce::AudioBuffer<float> out (2, outLen);
        for (int c = 0; c < 2; ++c)
        {
            juce::LagrangeInterpolator li;
            li.process (ratio, in.getReadPointer (c), out.getWritePointer (c), outLen);
        }
        in = std::move (out);
    }

    trimLeadingSilence (in, sr);
    const juce::SpinLock::ScopedLockType l (lock);
    dry = std::move (in);
    hasDry = true;
    playing = false;
    return true;
}

void CaptureEngine::setRendered (juce::AudioBuffer<float>&& w)
{
    const juce::SpinLock::ScopedLockType l (lock);
    wet = std::move (w);
    wetLength = wet.getNumSamples();
    ++wetVersion;
    playing = false;
}

void CaptureEngine::play (bool useDry)
{
    const juce::SpinLock::ScopedLockType l (lock);
    auto& b = useDry ? dry : wet;
    if (b.getNumSamples() == 0) return;
    playDry = useDry;
    playLen = b.getNumSamples();
    readPos = 0;
    playing = true;
}

juce::AudioBuffer<float> CaptureEngine::copyDry() const
{
    const juce::SpinLock::ScopedLockType l (lock);
    return dry;
}

juce::AudioBuffer<float> CaptureEngine::copyWet() const
{
    const juce::SpinLock::ScopedLockType l (lock);
    return wet;
}

void CaptureEngine::process (juce::AudioBuffer<float>& io)
{
    const juce::SpinLock::ScopedTryLockType l (lock);
    if (! l.isLocked()) return;

    const int n = io.getNumSamples();
    const int chs = io.getNumChannels();

    if (recording.load())
    {
        const int num = juce::jmin (n, capture.getNumSamples() - writePos);
        if (num > 0)
        {
            for (int c = 0; c < 2; ++c)
                capture.copyFrom (c, writePos, io, juce::jmin (c, chs - 1), 0, num);
            writePos += num;
        }
        if (num < n) recording = false;
    }

    if (playing.load())
    {
        auto& src = playDry.load() ? dry : wet;
        const int len = src.getNumSamples();
        int pos = readPos.load();
        const int num = juce::jmin (n, len - pos);
        if (len > 0 && num > 0)
        {
            for (int c = 0; c < chs; ++c)
                io.addFrom (c, 0, src, juce::jmin (c, 1), pos, num);
            pos += num;
            readPos = pos;
        }
        if (len <= 0 || pos >= len) playing = false;
    }
}
