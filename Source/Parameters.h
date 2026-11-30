#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace cray
{
namespace ids
{
    inline constexpr const char* inGain    = "inGain";
    inline constexpr const char* engine    = "engine";
    inline constexpr const char* size      = "size";
    inline constexpr const char* decay     = "decay";
    inline constexpr const char* preDelay  = "preDelay";
    inline constexpr const char* erLevel   = "erLevel";
    inline constexpr const char* erSpread  = "erSpread";
    inline constexpr const char* modRate   = "modRate";
    inline constexpr const char* modDepth  = "modDepth";
    inline constexpr const char* lowCut    = "lowCut";
    inline constexpr const char* highCut   = "highCut";
    inline constexpr const char* damping   = "damping";
    inline constexpr const char* deEss     = "deEss";
    inline constexpr const char* deEssFreq = "deEssFreq";
    inline constexpr const char* deEssThreshold = "deEssThreshold";
    inline constexpr const char* deEssRange = "deEssRange";
    inline constexpr const char* deEssAttack = "deEssAttack";
    inline constexpr const char* deEssRelease = "deEssRelease";
    inline constexpr const char* deEssMode = "deEssMode";
    inline constexpr const char* deEssType = "deEssType";
    inline constexpr const char* deEssAudition = "deEssAudition";
    inline constexpr const char* deEssStereoLink = "deEssStereoLink";
    inline constexpr const char* duck      = "duck";
    inline constexpr const char* mix       = "mix";
    inline constexpr const char* outGain   = "outGain";
    inline constexpr const char* bypass    = "bypass";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using juce::NormalisableRange;
    using juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    auto fl = [&l] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* unit)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    fl (ids::inGain,    "Input Gain",   { -24.0f, 24.0f, 0.1f },          0.0f,    "dB");
    l.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { ids::engine, 1 }, "Engine",
                                                         juce::StringArray { "HALL", "ROOM", "PLATE", "CHAMBER" }, 0));
    fl (ids::size,      "Size",         { 0.0f, 1.0f, 0.001f },           0.5f,    "");
    fl (ids::decay,     "Decay",        { 0.2f, 20.0f, 0.01f, 0.4f },     2.2f,    "s");
    fl (ids::preDelay,  "Pre-Delay",    { 0.0f, 250.0f, 0.1f, 0.5f },     18.0f,   "ms");
    fl (ids::erLevel,   "ER Level",     { 0.0f, 1.0f, 0.001f },           0.5f,    "");
    fl (ids::erSpread,  "ER Spread",    { 0.0f, 1.0f, 0.001f },           0.5f,    "");
    fl (ids::modRate,   "Mod Rate",     { 0.1f, 5.0f, 0.01f, 0.5f },      0.8f,    "Hz");
    fl (ids::modDepth,  "Mod Depth",    { 0.0f, 1.0f, 0.001f },           0.3f,    "");
    fl (ids::lowCut,    "Low Cut",      { 20.0f, 1000.0f, 1.0f, 0.35f },  120.0f,  "Hz");
    fl (ids::highCut,   "High Cut",     { 1000.0f, 20000.0f, 1.0f, 0.35f }, 11000.0f, "Hz");
    fl (ids::damping,   "HF Damping",   { 0.0f, 1.0f, 0.001f },           0.4f,    "");
    fl (ids::deEss,     "De-Ess Amount",{ 0.0f, 1.0f, 0.001f },           0.0f,    "");
    fl (ids::deEssFreq, "De-Ess Freq",  { 3000.0f, 16000.0f, 10.0f, 0.6f }, 7200.0f, "Hz");
    fl (ids::deEssThreshold, "De-Ess Threshold", { -60.0f, -6.0f, 0.1f }, -30.0f, "dB");
    fl (ids::deEssRange, "De-Ess Range", { 0.0f, 18.0f, 0.1f }, 6.0f, "dB");
    fl (ids::deEssAttack, "De-Ess Attack", { 0.1f, 20.0f, 0.1f, 0.5f }, 2.0f, "ms");
    fl (ids::deEssRelease, "De-Ess Release", { 10.0f, 500.0f, 1.0f, 0.5f }, 90.0f, "ms");
    l.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { ids::deEssMode, 1 }, "De-Ess Position",
                                                         juce::StringArray { "PRE", "POST", "DUAL" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (ParameterID { ids::deEssType, 1 }, "De-Ess Type",
                                                         juce::StringArray { "WIDE", "SPLIT" }, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (ParameterID { ids::deEssAudition, 1 }, "De-Ess Audition", false));
    l.add (std::make_unique<juce::AudioParameterBool> (ParameterID { ids::deEssStereoLink, 1 }, "De-Ess Stereo Link", true));
    fl (ids::duck,      "Vocal Duck",   { 0.0f, 1.0f, 0.001f },           0.0f,    "");
    fl (ids::mix,       "Mix",          { 0.0f, 1.0f, 0.001f },           1.0f,    "");
    fl (ids::outGain,   "Output Gain",  { -24.0f, 12.0f, 0.1f },          0.0f,    "dB");
    l.add (std::make_unique<juce::AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));
    return l;
}
} // namespace cray
