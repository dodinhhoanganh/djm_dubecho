#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
DubEchoProcessor::DubEchoProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout DubEchoProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // CFX — Bipolar Color knob
    // -1.0 (full CCW, Low-pass) → 0.0 (center, bypass) → +1.0 (full CW, High-pass)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"cfx", 1},
        "CFX",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f),
        0.0f));

    // PARAMETER — Controls number of echo repeats
    // 0.0 = 1 echo only (no feedback)
    // 0.5 = moderate repeats (center position)
    // 1.0 = maximum repeats (feedback × 0.95 internally)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"parameter", 1},
        "PARAMETER",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    return {params.begin(), params.end()};
}

void DubEchoProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dubEchoEngine.prepare(sampleRate, samplesPerBlock);
    updateParameters();
}

void DubEchoProcessor::updateParameters()
{
    dubEchoEngine.setColor(*apvts.getRawParameterValue("cfx"));
    dubEchoEngine.setFeedback(*apvts.getRawParameterValue("parameter"));
}

void DubEchoProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear any extra output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    updateParameters();

    // Process through the Dub Echo engine
    float* channelData[2] = {nullptr, nullptr};
    int numChannels = std::min(buffer.getNumChannels(), 2);
    for (int ch = 0; ch < numChannels; ++ch)
        channelData[ch] = buffer.getWritePointer(ch);

    dubEchoEngine.processBlock(channelData, numChannels, buffer.getNumSamples());
}

juce::AudioProcessorEditor* DubEchoProcessor::createEditor()
{
    return new DubEchoEditor(*this);
}

void DubEchoProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DubEchoProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DubEchoProcessor();
}
