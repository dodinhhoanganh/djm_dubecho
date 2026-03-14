#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Pioneer DJM-inspired Look and Feel
// Dark charcoal panels, metallic knob rendering, LED indicators
//==============================================================================
class DJMLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DJMLookAndFeel()
    {
        // Dark color scheme
        setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff1a1a1e));
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe84020));
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3a3a40));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffc0c0c0));
        setColour(juce::Label::textColourId, juce::Colour(0xffe0e0e0));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        auto radius = (float)juce::jmin(width / 2, height / 2) - 6.0f;
        auto centreX = (float)x + (float)width * 0.5f;
        auto centreY = (float)y + (float)height * 0.5f;
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);

        // Outer ring — dark metallic
        {
            auto outerRadius = radius + 3.0f;
            juce::ColourGradient outerGrad(juce::Colour(0xff4a4a50), centreX, centreY - outerRadius,
                                           juce::Colour(0xff2a2a30), centreX, centreY + outerRadius, false);
            g.setGradientFill(outerGrad);
            g.fillEllipse(centreX - outerRadius, centreY - outerRadius,
                          outerRadius * 2.0f, outerRadius * 2.0f);
        }

        // Track arc
        {
            juce::Path trackArc;
            auto trackRadius = radius - 1.0f;
            trackArc.addCentredArc(centreX, centreY, trackRadius, trackRadius,
                                   0.0f, rotaryStartAngle, rotaryEndAngle, true);
            g.setColour(juce::Colour(0xff2a2a30));
            g.strokePath(trackArc, juce::PathStrokeType(3.0f));
        }

        // Filled arc (value indicator)
        {
            juce::Path filledArc;
            auto arcRadius = radius - 1.0f;

            if (isBipolar)
            {
                // Bipolar: draw from center to current position
                float centerAngle = rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle);
                float startA = (angle < centerAngle) ? angle : centerAngle;
                float endA = (angle < centerAngle) ? centerAngle : angle;

                filledArc.addCentredArc(centreX, centreY, arcRadius, arcRadius,
                                        0.0f, startA, endA, true);

                // Color: blue/cyan for CCW (LPF), orange/red for CW (HPF)
                auto fillColor = (angle < centerAngle)
                                     ? juce::Colour(0xff00b4d8) // cyan
                                     : juce::Colour(0xffe84020); // red-orange
                g.setColour(fillColor);
            }
            else
            {
                filledArc.addCentredArc(centreX, centreY, arcRadius, arcRadius,
                                        0.0f, rotaryStartAngle, angle, true);
                g.setColour(juce::Colour(0xffe84020)); // Pioneer red-orange
            }

            g.strokePath(filledArc, juce::PathStrokeType(3.0f));
        }

        // Knob body — metallic gradient
        {
            auto knobRadius = radius * 0.65f;
            juce::ColourGradient knobGrad(juce::Colour(0xff808088), centreX - knobRadius * 0.3f,
                                          centreY - knobRadius * 0.3f,
                                          juce::Colour(0xff3a3a40), centreX + knobRadius * 0.3f,
                                          centreY + knobRadius * 0.3f, true);
            g.setGradientFill(knobGrad);
            g.fillEllipse(centreX - knobRadius, centreY - knobRadius,
                          knobRadius * 2.0f, knobRadius * 2.0f);

            // Subtle edge ring
            g.setColour(juce::Colour(0xff555560));
            g.drawEllipse(centreX - knobRadius, centreY - knobRadius,
                          knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);
        }

        // Pointer line
        {
            juce::Path pointer;
            auto pointerLength = radius * 0.55f;
            auto pointerThickness = 2.5f;
            pointer.addRoundedRectangle(-pointerThickness * 0.5f, -pointerLength,
                                        pointerThickness, pointerLength * 0.6f, 1.0f);
            pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
            g.setColour(juce::Colour(0xfff0f0f0));
            g.fillPath(pointer);
        }

        // Center dot for bipolar knob
        if (isBipolar)
        {
            float centerAngle = rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle);
            float dotX = centreX + (radius + 8.0f) * std::cos(centerAngle - juce::MathConstants<float>::halfPi);
            float dotY = centreY + (radius + 8.0f) * std::sin(centerAngle - juce::MathConstants<float>::halfPi);
            g.setColour(juce::Colour(0xff888890));
            g.fillEllipse(dotX - 2.0f, dotY - 2.0f, 4.0f, 4.0f);
        }
    }

    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        g.setColour(label.findColour(juce::Label::textColourId));
        auto font = juce::Font(juce::FontOptions(13.0f, juce::Font::bold));
        g.setFont(font);
        g.drawFittedText(label.getText(), label.getLocalBounds(),
                         juce::Justification::centred, 1);
    }
};
