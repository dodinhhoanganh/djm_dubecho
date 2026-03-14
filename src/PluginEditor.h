#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "gui/DJMLookAndFeel.h"

class DubEchoEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit DubEchoEditor(DubEchoProcessor&);
    ~DubEchoEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    DubEchoProcessor& processor;
    DJMLookAndFeel djmLookAndFeel;

    // Controls
    juce::Slider cfxKnob;
    juce::Slider parameterKnob;

    juce::Label cfxLabel;
    juce::Label parameterLabel;
    juce::Label titleLabel;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cfxAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> parameterAttachment;

    // LED animation state
    float echoActivity = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DubEchoEditor)
};
