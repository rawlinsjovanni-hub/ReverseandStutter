#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamID
{
    inline constexpr auto mode      = "mode";
    inline constexpr auto theme     = "theme";
    inline constexpr auto rate      = "rate";
    inline constexpr auto repeats   = "repeats";
    inline constexpr auto build     = "build";
    inline constexpr auto gate      = "gate";
    inline constexpr auto fadeIn    = "fadeIn";
    inline constexpr auto filter    = "filter";
    inline constexpr auto pan       = "pan";
    inline constexpr auto pitch     = "pitch";
    inline constexpr auto phone     = "phone";
    inline constexpr auto reverse   = "reverse";
    inline constexpr auto swell     = "swell";
    inline constexpr auto lowCut    = "lowCut";
    inline constexpr auto output    = "output";
    inline constexpr auto chorusDepth = "chorusDepth";
    inline constexpr auto chorusMix   = "chorusMix";
    inline constexpr auto bvSize      = "bvSize";
    inline constexpr auto bvTone      = "bvTone";
    inline constexpr auto bvWidth     = "bvWidth";
    inline constexpr auto bvMix       = "bvMix";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using F = AudioParameterFloat;
    using C = AudioParameterChoice;
    using B = AudioParameterBool;
    using I = AudioParameterInt;
    auto id = [](const char* s) { return ParameterID { s, 1 }; };
    auto pct = NormalisableRange<float> (0.f, 100.f, 0.1f);

    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<C> (id (ParamID::mode),  "Mode",  StringArray { "Reverse", "Stutters" }, 1));
    l.add (std::make_unique<C> (id (ParamID::theme), "Theme", StringArray { "Blue", "Yellow" }, 0));

    l.add (std::make_unique<C> (id (ParamID::rate), "Rate",
           StringArray { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }, 1));
    l.add (std::make_unique<I> (id (ParamID::repeats), "Repeats", 1, 16, 6));
    l.add (std::make_unique<F> (id (ParamID::build),  "Build",   pct, 0.f));
    l.add (std::make_unique<F> (id (ParamID::gate),   "Gate",    pct, 79.f));
    l.add (std::make_unique<F> (id (ParamID::fadeIn), "Fade In", pct, 78.f));
    l.add (std::make_unique<F> (id (ParamID::filter), "Filter",  pct, 73.f));

    l.add (std::make_unique<F> (id (ParamID::pan),   "Pan",   pct, 50.f));
    l.add (std::make_unique<F> (id (ParamID::pitch), "Pitch", NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f));
    l.add (std::make_unique<B> (id (ParamID::phone), "Phone", false));
    l.add (std::make_unique<C> (id (ParamID::reverse), "Reverse", StringArray { "Off", "Full", "Tail" }, 0));
    l.add (std::make_unique<F> (id (ParamID::swell), "Swell", pct, 50.f));
    l.add (std::make_unique<B> (id (ParamID::lowCut), "Low Cut", true));
    l.add (std::make_unique<F> (id (ParamID::output), "Output", NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));

    l.add (std::make_unique<F> (id (ParamID::chorusDepth), "Chorus Depth", pct, 0.f));
    l.add (std::make_unique<F> (id (ParamID::chorusMix),   "Chorus Mix",   pct, 0.f));
    l.add (std::make_unique<F> (id (ParamID::bvSize),  "Backverb Size",  pct, 50.f));
    l.add (std::make_unique<F> (id (ParamID::bvTone),  "Backverb Tone",  pct, 50.f));
    l.add (std::make_unique<F> (id (ParamID::bvWidth), "Backverb Width", pct, 56.f));
    l.add (std::make_unique<F> (id (ParamID::bvMix),   "Backverb Mix",   pct, 0.f));

    return l;
}
