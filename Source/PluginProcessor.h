#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "Parameters.h"
#include "ReverbCore.h"

class VocalSpaceProcessor : public juce::AudioProcessor
{
public:
    VocalSpaceProcessor();
    ~VocalSpaceProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CRAY LDR VOCAL SPACE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    struct Meters
    {
        std::atomic<float> inRms { 0.0f }, outRms { 0.0f }, inPeak { 0.0f }, outPeak { 0.0f }, grDb { 0.0f }, wet { 0.0f };
    } meters;

private:
    cray::VocalSpaceCore core;
    juce::AudioBuffer<float> dry;
    float prevIn = 1.0f, prevOut = 1.0f, prevByp = 0.0f;
    float msIn = 0.0f, msOut = 0.0f, pkIn = 0.0f, pkOut = 0.0f, grS = 0.0f, wetS = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalSpaceProcessor)
};
