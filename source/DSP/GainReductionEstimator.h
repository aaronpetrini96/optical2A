//
// Created by Aaron Petrini on 01/12/2026.
//

#pragma once
#include <algorithm>
#include <cmath>

class GainReductionEstimator
{
public:
    void prepare(const double sampleRate)
    {
        envelopeCoefficient = 1.f - std::exp(-1.f / (envelopeTime * static_cast<float>(sampleRate)));
        reset();
    }

    void reset()
    {
        inputEnvelope = 0.f;
        modelEnvelope = 0.f;
        resetPeak();
    }

    void resetPeak()
    {
        peakPowerRatio = 1.f;
    }

    void processSample (const float input, const float modelOutput)
    {
        inputEnvelope += envelopeCoefficient * (input * input - inputEnvelope);
        modelEnvelope += envelopeCoefficient * (modelOutput * modelOutput - modelEnvelope);

        if (inputEnvelope > gatePower && modelEnvelope > 0.f)
            peakPowerRatio = std::max(peakPowerRatio, inputEnvelope / modelEnvelope);
    }

    float getGainReductionDb() const
    {
        return 10.f * std::log10(peakPowerRatio);
    }

private:
    const float envelopeTime {0.02f};
    const float gatePower {1.0e-8f};
    float envelopeCoefficient{0.f};
    float inputEnvelope {0.f};
    float modelEnvelope {0.f};
    float peakPowerRatio {1.f};
};