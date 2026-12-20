#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"

class PresetManager
{
public:
    using Values = std::vector<std::pair<juce::String, float>>;
    struct Preset { juce::String name; bool factory = false; Values values; };

    explicit PresetManager (juce::AudioProcessorValueTreeState& a) : apvts (a)
    {
        buildFactory();
        refresh();
    }

    int numFactory() const { return (int) factory.size(); }
    int size() const       { return (int) (factory.size() + user.size()); }
    const Preset& get (int i) const
    {
        return i < numFactory() ? factory[(size_t) i] : user[(size_t) (i - numFactory())];
    }

    int currentIndex() const
    {
        const auto n = apvts.state.getProperty ("preset").toString();
        if (n.isEmpty()) return -1;
        for (int i = size() - 1; i >= 0; --i)
            if (get (i).name == n) return i;
        return -1;
    }

    static juce::File folder()
    {
        auto root = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        root = root.getChildFile ("Application Support");
       #endif
        return root.getChildFile ("RaW Audios").getChildFile ("Reverse and Stutter").getChildFile ("Presets");
    }

    void refresh()
    {
        user.clear();
        for (auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.xml"))
            if (auto xml = juce::XmlDocument::parse (f))
                if (xml->hasTagName ("PRESET"))
                {
                    Preset p;
                    p.name = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
                    for (auto* e : xml->getChildIterator())
                        p.values.push_back ({ e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("v") });
                    user.push_back (std::move (p));
                }
        std::sort (user.begin(), user.end(), [] (const Preset& a, const Preset& b)
                   { return a.name.compareNatural (b.name) < 0; });
    }

    void apply (int i)
    {
        if (i < 0 || i >= size()) return;
        const auto p = get (i);

        for (auto* prm : apvts.processor.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
                if (rp->paramID != ParamID::theme)
                    rp->setValueNotifyingHost (rp->getDefaultValue());

        for (auto& kv : p.values)
            if (kv.first != ParamID::theme)
                if (auto* rp = apvts.getParameter (kv.first))
                    rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));

        apvts.state.setProperty ("preset", p.name, nullptr);
    }

    bool saveUser (const juce::String& name)
    {
        auto dir = folder();
        if (! dir.createDirectory()) return false;

        juce::XmlElement xml ("PRESET");
        xml.setAttribute ("name", name);
        for (auto* prm : apvts.processor.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
                if (rp->paramID != ParamID::theme)
                {
                    auto* e = xml.createNewChildElement ("P");
                    e->setAttribute ("id", rp->paramID);
                    e->setAttribute ("v", (double) apvts.getRawParameterValue (rp->paramID)->load());
                }

        if (! xml.writeTo (dir.getChildFile (juce::File::createLegalFileName (name) + ".xml")))
            return false;

        refresh();
        apvts.state.setProperty ("preset", name, nullptr);
        return true;
    }

private:
    void buildFactory()
    {
        namespace P = ParamID;
        auto add = [this] (const char* n, Values v) { factory.push_back ({ n, true, std::move (v) }); };

        add ("Stutter Classic",  { {P::mode,1}, {P::rate,1}, {P::repeats,6}, {P::build,0}, {P::gate,79}, {P::fadeIn,78}, {P::filter,73} });
        add ("Machine Gun",      { {P::mode,1}, {P::rate,3}, {P::repeats,12}, {P::build,40}, {P::gate,60}, {P::fadeIn,40}, {P::filter,100} });
        add ("Ramp Up",          { {P::mode,1}, {P::rate,2}, {P::repeats,8}, {P::build,70}, {P::gate,85}, {P::fadeIn,90}, {P::filter,90} });
        add ("Triplet Roll",     { {P::mode,1}, {P::rate,4}, {P::repeats,6}, {P::build,20}, {P::gate,70}, {P::fadeIn,60}, {P::filter,85} });
        add ("Phone Stutter",    { {P::mode,1}, {P::rate,2}, {P::repeats,8}, {P::gate,70}, {P::filter,60}, {P::phone,1} });
        add ("Chorus Vox",       { {P::mode,1}, {P::rate,1}, {P::repeats,6}, {P::chorusDepth,60}, {P::chorusMix,45} });
        add ("Reverse Swell",    { {P::mode,0}, {P::swell,60}, {P::filter,85} });
        add ("Backverb Dream",   { {P::mode,0}, {P::swell,40}, {P::bvSize,70}, {P::bvTone,60}, {P::bvWidth,80}, {P::bvMix,55} });
        add ("Reverse Tail Hit", { {P::mode,1}, {P::reverse,2}, {P::rate,2}, {P::repeats,6}, {P::bvSize,45}, {P::bvMix,30} });
    }

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Preset> factory, user;
};
