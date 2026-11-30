#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "Hardware.h"

class VocalSpaceEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalSpaceEditor (VocalSpaceProcessor&);
    ~VocalSpaceEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    void timerCallback() override;

    VocalSpaceProcessor& proc;
    hw::RackLookAndFeel lnf;          // se declara primero: se destruye el ultimo
    juce::Component content;          // frontal en coordenadas base (ui::kW x ui::kH), escalado por transformacion
    hw::Chassis chassis;
    hw::VuMeter vuIn { "IN" }, vuOut { "OUT" };
    hw::LcdDisplay lcd;
    hw::GrMeter grMeter;
    hw::LedLamp sigLed { hw::col::ledGreen, "SIGNAL" };
    hw::LedLamp tailLed { hw::col::amber, "TAIL" };
    hw::LedLamp bypassLed { hw::col::amber };
    hw::RackSwitch bypassSwitch { "ACTIVE", "BYPASS" };
    std::unique_ptr<hw::EngineSelector> engineSelector;
    std::vector<std::unique_ptr<hw::KnobCell>> knobs;
    std::unique_ptr<hw::KnobCell> mixFader;
    juce::ComboBox presetSelector;
    hw::RackPushButton deEssExpandButton { "DE-ESS ADV" };
    hw::KnobCell* deEssAmountControl = nullptr;
    hw::KnobCell* deEssFreqControl = nullptr;
    hw::KnobCell* duckControl = nullptr;
    bool deEssExpanded = false;
    std::vector<hw::KnobCell*> deEssAdvancedKnobs;
    juce::ComboBox deEssModeSelector, deEssTypeSelector;
    juce::ToggleButton deEssAuditionButton { "AUDITION" }, deEssStereoLinkButton { "ST LINK" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> deEssModeAttach, deEssTypeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> deEssAuditionAttach, deEssStereoLinkAttach;

    void applyVocalPreset (int presetId);
    void setDeEssExpanded (bool expanded);
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalSpaceEditor)
};
