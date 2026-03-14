#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

//==============================================================================
// Pioneer DJM Dub Echo — Dual Delay Line with Crossfade
//
// Uses TWO completely independent delay lines (each with its own buffer).
// When delay time changes, the STANDBY line receives the new time,
// then we crossfade from active to standby. Each read head is always
// at a fixed offset from its write head → zero pitch shift.
//
// Based on Eventide TimeFactor Digital Delay algorithm.
//
// CFX knob:
//   |CFX| → delay time: 100ms → 150ms
//   Direction → filter: Right = BP 1000-7500Hz, Left = BP 200-3000Hz
//   Center (12h) → no new input, feedback tail continues
//
// PARAMETER knob:
//   feedback_gain = parameter × 0.99 (always active, never cut)
//==============================================================================

class DubEchoEngine
{
public:
    DubEchoEngine() = default;

    void prepare(double sampleRate, int maxBlockSize)
    {
        sr = sampleRate;

        // Buffer for max 200ms + margin
        maxDelaySamples = static_cast<int>(0.200 * sr) + 1;
        int bufferSize = maxDelaySamples + maxBlockSize + 4;

        for (int line = 0; line < 2; ++line)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                delayBuffer[line][ch].assign(static_cast<size_t>(bufferSize), 0.0);
                writePos[line][ch] = 0;
            }
            delayTime[line] = static_cast<int>(0.100 * sr);
        }

        for (int ch = 0; ch < 2; ++ch)
        {
            rHpfIc1[ch] = 0.0; rHpfIc2[ch] = 0.0;
            rLpfIc1[ch] = 0.0; rLpfIc2[ch] = 0.0;
            lHpfIc1[ch] = 0.0; lHpfIc2[ch] = 0.0;
            lLpfIc1[ch] = 0.0; lLpfIc2[ch] = 0.0;
            warmthState[ch] = 0.0;
        }

        // Right band: HPF 1000Hz + LPF 7500Hz
        computeSvf(1000.0, rHpfA1, rHpfA2, rHpfA3, rHpfK);
        computeSvf(7500.0, rLpfA1, rLpfA2, rLpfA3, rLpfK);
        // Left band: HPF 200Hz + LPF 3000Hz
        computeSvf(200.0, lHpfA1, lHpfA2, lHpfA3, lHpfK);
        computeSvf(3000.0, lLpfA1, lLpfA2, lLpfA3, lLpfK);

        // Warmth filter (~8kHz)
        warmthCoeff = 1.0 - std::exp(-2.0 * juce::MathConstants<double>::pi * 8000.0 / sr);

        // Crossfade duration: ~100ms
        crossfadeSamples = static_cast<int>(0.100 * sr);
        if (crossfadeSamples < 1) crossfadeSamples = 1;

        activeLine = 0;
        crossfadeCounter = 0;

        duckEnvelope = 0.0;
        smoothedColor = 0.0;
        smoothedFeedback = 0.475;
    }

    void setColor(float colorValue)
    {
        targetColor = static_cast<double>(colorValue);
    }

    void setFeedback(float parameterKnob)
    {
        targetFeedback = static_cast<double>(std::clamp(parameterKnob, 0.0f, 1.0f)) * 0.99;
    }

    void processBlock(float* const* channelData, int numChannels, int numSamples)
    {
        int channels = std::min(numChannels, 2);

        const double paramSmooth = 1.0 - std::exp(-1.0 / (sr * 0.015));
        const double duckAttack  = 1.0 - std::exp(-1.0 / (sr * 0.001));
        const double duckRelease = 1.0 - std::exp(-1.0 / (sr * 0.080));

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedColor += (targetColor - smoothedColor) * paramSmooth;
            smoothedFeedback += (targetFeedback - smoothedFeedback) * paramSmooth;

            double absColor = std::abs(smoothedColor);
            bool isEngaged = (absColor >= 0.03);

            // --- Delay time from |CFX|: 100ms → 150ms ---
            int targetDelay;
            if (isEngaged)
            {
                double t = (absColor - 0.03) / 0.97;
                t = std::clamp(t, 0.0, 1.0);
                targetDelay = static_cast<int>((0.100 + t * 0.050) * sr);
                targetDelay = std::clamp(targetDelay, 1, maxDelaySamples - 1);
            }
            else
            {
                targetDelay = delayTime[activeLine]; // keep current
            }

            // --- Crossfade trigger ---
            int standby = 1 - activeLine;

            if (crossfadeCounter > 0)
            {
                // Already crossfading — just update standby's delay time
                delayTime[standby] = targetDelay;
            }
            else if (targetDelay != delayTime[activeLine])
            {
                // Not crossfading and delay changed — start crossfade
                delayTime[standby] = targetDelay;
                crossfadeCounter = crossfadeSamples;
            }

            // --- Compute crossfade gains ---
            double gainActive, gainStandby;
            if (crossfadeCounter > 0)
            {
                double fadePos = 1.0 - static_cast<double>(crossfadeCounter) / crossfadeSamples;
                double angle = fadePos * juce::MathConstants<double>::halfPi;
                gainActive  = std::cos(angle);  // active fades out
                gainStandby = std::sin(angle);  // standby fades in

                crossfadeCounter--;
                if (crossfadeCounter <= 0)
                {
                    // Crossfade complete: standby becomes active
                    activeLine = standby;
                }
            }
            else
            {
                gainActive  = 1.0;
                gainStandby = 0.0;
            }

            // --- Ducking ---
            double dryLevel = 0.0;
            for (int ch = 0; ch < channels; ++ch)
                dryLevel = std::max(dryLevel,
                    std::abs(static_cast<double>(channelData[ch][i])));

            if (dryLevel > duckEnvelope)
                duckEnvelope += (dryLevel - duckEnvelope) * duckAttack;
            else
                duckEnvelope += (dryLevel - duckEnvelope) * duckRelease;
            double duckGain = 1.0 / (1.0 + 1.0 * duckEnvelope);

            for (int ch = 0; ch < channels; ++ch)
            {
                double x = static_cast<double>(channelData[ch][i]);
                int bufSize = static_cast<int>(delayBuffer[0][ch].size());

                // === 1. SEND FILTER ===
                double sendSignal;
                if (smoothedColor > 0.05)
                {
                    // Right: BandPass 1000–7500Hz
                    double v3 = x - rHpfIc2[ch];
                    double v1 = rHpfA1 * rHpfIc1[ch] + rHpfA2 * v3;
                    double v2 = rHpfIc2[ch] + rHpfA2 * rHpfIc1[ch] + rHpfA3 * v3;
                    rHpfIc1[ch] = 2.0 * v1 - rHpfIc1[ch];
                    rHpfIc2[ch] = 2.0 * v2 - rHpfIc2[ch];
                    double hpOut = x - rHpfK * v1 - v2;

                    v3 = hpOut - rLpfIc2[ch];
                    v1 = rLpfA1 * rLpfIc1[ch] + rLpfA2 * v3;
                    v2 = rLpfIc2[ch] + rLpfA2 * rLpfIc1[ch] + rLpfA3 * v3;
                    rLpfIc1[ch] = 2.0 * v1 - rLpfIc1[ch];
                    rLpfIc2[ch] = 2.0 * v2 - rLpfIc2[ch];
                    sendSignal = v2 * 0.85;
                }
                else if (smoothedColor < -0.05)
                {
                    // Left: BandPass 200–3000Hz
                    double v3 = x - lHpfIc2[ch];
                    double v1 = lHpfA1 * lHpfIc1[ch] + lHpfA2 * v3;
                    double v2 = lHpfIc2[ch] + lHpfA2 * lHpfIc1[ch] + lHpfA3 * v3;
                    lHpfIc1[ch] = 2.0 * v1 - lHpfIc1[ch];
                    lHpfIc2[ch] = 2.0 * v2 - lHpfIc2[ch];
                    double hpOut = x - lHpfK * v1 - v2;

                    v3 = hpOut - lLpfIc2[ch];
                    v1 = lLpfA1 * lLpfIc1[ch] + lLpfA2 * v3;
                    v2 = lLpfIc2[ch] + lLpfA2 * lLpfIc1[ch] + lLpfA3 * v3;
                    lLpfIc1[ch] = 2.0 * v1 - lLpfIc1[ch];
                    lLpfIc2[ch] = 2.0 * v2 - lLpfIc2[ch];
                    sendSignal = v2 * 0.85;
                }
                else
                {
                    sendSignal = 0.0;
                }

                // === 2. READ from both delay lines ===
                int readA = writePos[activeLine][ch] - delayTime[activeLine];
                if (readA < 0) readA += bufSize;
                double sampleActive = delayBuffer[activeLine][ch][static_cast<size_t>(readA)];

                double delayedSample;
                if (gainStandby > 0.0)
                {
                    int readB = writePos[standby][ch] - delayTime[standby];
                    if (readB < 0) readB += bufSize;
                    double sampleStandby = delayBuffer[standby][ch][static_cast<size_t>(readB)];
                    delayedSample = sampleActive * gainActive + sampleStandby * gainStandby;
                }
                else
                {
                    delayedSample = sampleActive;
                }

                // === 3. FEEDBACK (always active, never cut) ===
                double feedback = delayedSample * smoothedFeedback;

                // Analog warmth
                warmthState[ch] += (feedback - warmthState[ch]) * warmthCoeff;
                feedback = warmthState[ch];

                // === 4. WRITE to BOTH delay lines ===
                double writeVal = std::tanh(sendSignal + feedback);

                delayBuffer[0][ch][static_cast<size_t>(writePos[0][ch])] = writeVal;
                delayBuffer[1][ch][static_cast<size_t>(writePos[1][ch])] = writeVal;

                for (int line = 0; line < 2; ++line)
                {
                    writePos[line][ch]++;
                    if (writePos[line][ch] >= bufSize)
                        writePos[line][ch] = 0;
                }

                // === 5. OUTPUT ===
                channelData[ch][i] = static_cast<float>(x + delayedSample * duckGain);
            }
        }
    }

private:
    double sr = 44100.0;
    int maxDelaySamples = 0;

    // Two independent delay lines [line][channel]
    std::vector<double> delayBuffer[2][2];
    int writePos[2][2] = {};
    int delayTime[2] = {};

    // Crossfade state
    int activeLine = 0;       // which delay line is currently active (0 or 1)
    int crossfadeCounter = 0;
    int crossfadeSamples = 0;

    // Send filters (Cytomic TPT SVF)
    double rHpfIc1[2] = {}, rHpfIc2[2] = {};
    double rHpfA1 = 0, rHpfA2 = 0, rHpfA3 = 0, rHpfK = 0;
    double rLpfIc1[2] = {}, rLpfIc2[2] = {};
    double rLpfA1 = 0, rLpfA2 = 0, rLpfA3 = 0, rLpfK = 0;
    double lHpfIc1[2] = {}, lHpfIc2[2] = {};
    double lHpfA1 = 0, lHpfA2 = 0, lHpfA3 = 0, lHpfK = 0;
    double lLpfIc1[2] = {}, lLpfIc2[2] = {};
    double lLpfA1 = 0, lLpfA2 = 0, lLpfA3 = 0, lLpfK = 0;

    // Feedback warmth
    double warmthState[2] = {};
    double warmthCoeff = 0.0;

    // Ducking
    double duckEnvelope = 0.0;

    // Smoothed parameters
    double targetColor = 0.0;
    double targetFeedback = 0.475;
    double smoothedColor = 0.0;
    double smoothedFeedback = 0.475;

    void computeSvf(double freq, double& a1, double& a2, double& a3, double& kOut)
    {
        double g = std::tan(juce::MathConstants<double>::pi *
                            std::clamp(freq, 20.0, sr * 0.49) / sr);
        double k = 1.0 / 0.707;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        kOut = k;
    }
};
