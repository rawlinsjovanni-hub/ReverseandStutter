#include "PluginProcessor.h"
#include "PluginEditor.h"

RSProcessor::RSProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != ParamID::theme)
                apvts.addParameterListener (rp->paramID, this);
}

RSProcessor::~RSProcessor()
{
    cancelPendingUpdate();
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != ParamID::theme)
                apvts.removeParameterListener (rp->paramID, this);
}

void RSProcessor::prepareToPlay (double sr, int)
{
    currentSampleRate = sr;
    engine.prepare (sr);
}

bool RSProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void RSProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
            if (auto ts = pos->getTimeSignature())
            {
                timeSigNum = ts->numerator;
                timeSigDen = ts->denominator;
            }
        }

    engine.process (buffer);
}

RenderSettings RSProcessor::makeSettings() const
{
    auto f = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    RenderSettings s;
    s.stutterMode = (int) f (ParamID::mode) == 1;
    s.rateIndex   = (int) f (ParamID::rate);
    s.repeats     = (int) f (ParamID::repeats);
    s.build       = f (ParamID::build);
    s.gate        = f (ParamID::gate);
    s.fadeIn      = f (ParamID::fadeIn);
    s.filter      = f (ParamID::filter);
    s.pan         = f (ParamID::pan);
    s.pitchSemis  = f (ParamID::pitch);
    s.phone       = f (ParamID::phone) > 0.5f;
    s.reverseMode = (int) f (ParamID::reverse);
    s.swell       = f (ParamID::swell);
    s.lowCut      = f (ParamID::lowCut) > 0.5f;
    s.outputDb    = f (ParamID::output);
    s.chorusDepth = f (ParamID::chorusDepth);
    s.chorusMix   = f (ParamID::chorusMix);
    s.bvSize      = f (ParamID::bvSize);
    s.bvTone      = f (ParamID::bvTone);
    s.bvWidth     = f (ParamID::bvWidth);
    s.bvMix       = f (ParamID::bvMix);
    s.bpm         = juce::jmax (20.0, hostBpm.load());
    return s;
}

void RSProcessor::rerender()
{
    if (! engine.hasAudio()) return;
    engine.setRendered (StutterReverse::render (engine.copyDry(), makeSettings(), currentSampleRate));
}

void RSProcessor::finishCapture()
{
    if (engine.stopCapture()) rerender();
}

void RSProcessor::loadAudioFile (const juce::File& f)
{
    if (engine.loadFile (f)) rerender();
}

void RSProcessor::parameterChanged (const juce::String&, float)
{
    if (engine.hasAudio()) triggerAsyncUpdate();
}

juce::AudioProcessorEditor* RSProcessor::createEditor() { return new RSEditor (*this); }

void RSProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RSProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RSProcessor(); }
