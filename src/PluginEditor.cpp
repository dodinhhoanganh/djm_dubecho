#include "PluginEditor.h"

//==============================================================================
DubEchoEditor::DubEchoEditor(DubEchoProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&djmLookAndFeel);
    setSize(320, 480);

    // --- Title ---
    titleLabel.setText("DUB ECHO", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe84020));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    // --- CFX Knob (bipolar) ---
    cfxKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    cfxKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    cfxKnob.setDoubleClickReturnValue(true, 0.0);
    cfxKnob.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible(cfxKnob);

    cfxLabel.setText("COLOR", juce::dontSendNotification);
    cfxLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(cfxLabel);

    cfxAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), "cfx", cfxKnob);

    // --- PARAMETER Knob ---
    parameterKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    parameterKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    parameterKnob.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                       juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible(parameterKnob);

    parameterLabel.setText("PARAMETER", juce::dontSendNotification);
    parameterLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(parameterLabel);

    parameterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), "parameter", parameterKnob);

    // Timer for LED animation
    startTimerHz(30);
}

DubEchoEditor::~DubEchoEditor()
{
    setLookAndFeel(nullptr);
}

void DubEchoEditor::paint(juce::Graphics& g)
{
    // Background gradient — dark charcoal like DJM panel
    juce::ColourGradient bg(juce::Colour(0xff1e1e24), 0.0f, 0.0f,
                            juce::Colour(0xff141418), 0.0f, (float)getHeight(), false);
    g.setGradientFill(bg);
    g.fillAll();

    auto bounds = getLocalBounds();

    // Top decorative line (Pioneer red accent)
    g.setColour(juce::Colour(0xffe84020));
    g.fillRect(bounds.getX() + 20, 55, bounds.getWidth() - 40, 2);

    // Subtle panel borders
    g.setColour(juce::Colour(0xff2a2a30));
    g.drawRoundedRectangle(bounds.toFloat().reduced(8.0f), 6.0f, 1.0f);

    // Section separators
    g.setColour(juce::Colour(0xff2a2a30));
    g.drawHorizontalLine(245, 30.0f, (float)bounds.getWidth() - 30.0f);

    // CFX direction labels
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.setColour(juce::Colour(0xff00b4d8)); // cyan for LPF side
    g.drawText("LPF", 25, 190, 40, 16, juce::Justification::centred);
    g.setColour(juce::Colour(0xffe84020)); // orange for HPF side
    g.drawText("HPF", bounds.getWidth() - 65, 190, 40, 16, juce::Justification::centred);

    // Echo activity LED
    float cfxValue = std::abs(cfxKnob.getValue());
    float feedbackValue = (float)parameterKnob.getValue();

    // Smooth the LED brightness
    float targetBrightness = cfxValue * (feedbackValue / 0.95f);
    echoActivity += (targetBrightness - echoActivity) * 0.15f;

    auto ledX = bounds.getCentreX() - 4.0f;
    auto ledY = 65.0f;

    // LED glow
    if (echoActivity > 0.01f)
    {
        float glowRadius = 12.0f + echoActivity * 8.0f;
        juce::ColourGradient glow(juce::Colour(0xffe84020).withAlpha(echoActivity * 0.4f),
                                  ledX + 4.0f, ledY + 4.0f,
                                  juce::Colours::transparentBlack,
                                  ledX + 4.0f - glowRadius, ledY + 4.0f - glowRadius, true);
        g.setGradientFill(glow);
        g.fillEllipse(ledX + 4.0f - glowRadius, ledY + 4.0f - glowRadius,
                      glowRadius * 2.0f, glowRadius * 2.0f);
    }

    // LED body
    auto ledColor = juce::Colour(0xff3a1510).interpolatedWith(juce::Colour(0xffff4020), echoActivity);
    g.setColour(ledColor);
    g.fillEllipse(ledX, ledY, 8.0f, 8.0f);
    g.setColour(juce::Colour(0xff555560));
    g.drawEllipse(ledX, ledY, 8.0f, 8.0f, 0.5f);

    // Footer text
    g.setFont(juce::Font(juce::FontOptions(9.0f)));
    g.setColour(juce::Colour(0xff555560));
    g.drawText("SOUND COLOR FX", bounds.removeFromBottom(25),
               juce::Justification::centred);
}

void DubEchoEditor::resized()
{
    auto bounds = getLocalBounds();

    // Title
    titleLabel.setBounds(bounds.removeFromTop(50));

    bounds.removeFromTop(30); // space for LED + accent line

    // CFX knob area
    auto cfxArea = bounds.removeFromTop(170);
    cfxKnob.setBounds(cfxArea.reduced(50, 10).withTrimmedBottom(25));
    cfxLabel.setBounds(cfxArea.removeFromBottom(25));

    bounds.removeFromTop(15); // separator space

    // PARAMETER knob area
    auto paramArea = bounds.removeFromTop(170);
    parameterKnob.setBounds(paramArea.reduced(50, 10).withTrimmedBottom(25));
    parameterLabel.setBounds(paramArea.removeFromBottom(25));
}

void DubEchoEditor::timerCallback()
{
    repaint();
}
