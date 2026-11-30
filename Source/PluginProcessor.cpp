#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalSpaceProcessor::VocalSpaceProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CRAY_LDR_VOCAL_SPACE", cray::createLayout())
{
}

void VocalSpaceProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    core.prepare (sampleRate);
    dry.setSize (2, juce::jmax (1, samplesPerBlock));
    prevIn = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (cray::ids::inGain)->load());
    prevOut = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (cray::ids::outGain)->load());
    prevByp = apvts.getRawParameterValue (cray::ids::bypass)->load() > 0.5f ? 1.0f : 0.0f;
    msIn = msOut = pkIn = pkOut = grS = wetS = 0.0f;
}

bool VocalSpaceProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainInputChannelSet() == juce::AudioChannelSet::mono();
}

void VocalSpaceProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    if (getTotalNumInputChannels() < 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);   // entrada mono -> ambos canales

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    cray::Params p;
    p.engine     = (int) std::lround (get (cray::ids::engine));
    p.size       = get (cray::ids::size);
    p.decaySec   = get (cray::ids::decay);
    p.preDelayMs = get (cray::ids::preDelay);
    p.erLevel    = get (cray::ids::erLevel);
    p.erSpread   = get (cray::ids::erSpread);
    p.modRate    = get (cray::ids::modRate);
    p.modDepth   = get (cray::ids::modDepth);
    p.lowCut     = get (cray::ids::lowCut);
    p.highCut    = get (cray::ids::highCut);
    p.damping    = get (cray::ids::damping);
    p.deEss      = get (cray::ids::deEss);
    p.deEssFreq  = get (cray::ids::deEssFreq);
    p.deEssThreshold = get (cray::ids::deEssThreshold);
    p.deEssRange = get (cray::ids::deEssRange);
    p.deEssAttack = get (cray::ids::deEssAttack);
    p.deEssRelease = get (cray::ids::deEssRelease);
    p.deEssMode = (int) std::lround (get (cray::ids::deEssMode));
    p.deEssType = (int) std::lround (get (cray::ids::deEssType));
    p.deEssAudition = get (cray::ids::deEssAudition) > 0.5f;
    p.deEssStereoLink = get (cray::ids::deEssStereoLink) > 0.5f;
    p.duck       = get (cray::ids::duck);
    p.mix        = get (cray::ids::mix);

    const float inG  = juce::Decibels::decibelsToGain (get (cray::ids::inGain));
    const float outG = juce::Decibels::decibelsToGain (get (cray::ids::outGain));
    const float byp  = get (cray::ids::bypass) > 0.5f ? 1.0f : 0.0f;

    // copia de la senal original para el bypass
    dry.setSize (2, n, false, false, true);
    dry.copyFrom (0, 0, buffer, 0, 0, n);
    dry.copyFrom (1, 0, buffer, 1, 0, n);

    buffer.applyGainRamp (0, n, prevIn, inG);
    prevIn = inG;

    const float inPk  = juce::jmax (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n));
    const float inRms = juce::jmax (buffer.getRMSLevel (0, 0, n), buffer.getRMSLevel (1, 0, n));

    core.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, p);

    buffer.applyGainRamp (0, n, prevOut, outG);
    prevOut = outG;

    if (prevByp > 0.0f || byp > 0.0f)
    {
        buffer.applyGainRamp (0, n, 1.0f - prevByp, 1.0f - byp);
        for (int ch = 0; ch < 2; ++ch)
            buffer.addFromWithRamp (ch, 0, dry.getReadPointer (ch), n, prevByp, byp);
    }
    prevByp = byp;

    const float outPk  = juce::jmax (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n));
    const float outRms = juce::jmax (buffer.getRMSLevel (0, 0, n), buffer.getRMSLevel (1, 0, n));

    // medidores (balistica)
    const float sr = (float) juce::jmax (8000.0, getSampleRate());
    const float pkDecay = std::exp (-(float) n / (0.35f * sr));
    const float grDecay = std::exp (-(float) n / (0.20f * sr));
    const float rc = 1.0f - std::exp (-(float) n / (0.30f * sr));

    msIn  += rc * (inRms * inRms - msIn);
    msOut += rc * (outRms * outRms - msOut);
    pkIn  = juce::jmax (inPk, pkIn * pkDecay);
    pkOut = juce::jmax (outPk, pkOut * pkDecay);
    grS   = juce::jmax (core.getGrDb(), grS * grDecay);
    wetS  = juce::jmax (core.getWetLevel(), wetS * pkDecay);

    meters.inRms.store (std::sqrt (msIn));
    meters.outRms.store (std::sqrt (msOut));
    meters.inPeak.store (pkIn);
    meters.outPeak.store (pkOut);
    meters.grDb.store (grS);
    meters.wet.store (wetS);
}

juce::AudioProcessorEditor* VocalSpaceProcessor::createEditor()
{
    return new VocalSpaceEditor (*this);
}

void VocalSpaceProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VocalSpaceProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalSpaceProcessor();
}
