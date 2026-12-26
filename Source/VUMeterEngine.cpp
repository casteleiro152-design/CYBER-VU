#include "VUMeterEngine.h"
#include <cmath>
#include <algorithm>

void VUMeterEngine::prepare(const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate > 0.0 ? spec.sampleRate : 44100.0;

    smoothedGainL.reset(sampleRate, 0.015);
    smoothedGainR.reset(sampleRate, 0.015);
    smoothedGainL.setCurrentAndTargetValue(1.0f);
    smoothedGainR.setCurrentAndTargetValue(1.0f);

    peakReleaseCoeff = std::exp(-1.0f / (0.25f * static_cast<float>(sampleRate)));
    ledReleaseCoeff  = std::exp(-1.0f / (0.18f * static_cast<float>(sampleRate)));

    reset();
}

void VUMeterEngine::reset()
{
    envL = 0.0f;
    envR = 0.0f;
    rmsSqL = 0.0f;
    rmsSqR = 0.0f;
    ledEnvL = 0.0f;
    ledEnvR = 0.0f;

    meterDbL.store(-60.0f);
    meterDbR.store(-60.0f);
    ledDbL.store(-60.0f);
    ledDbR.store(-60.0f);
    resetPeakHold();
}

void VUMeterEngine::resetPeakHold()
{
    peakHoldDbL.store(-60.0f);
    peakHoldDbR.store(-60.0f);
    clippedL.store(false);
    clippedR.store(false);
}

void VUMeterEngine::updateParameters(const Parameters& params)
{
    currentParams = params;

    if (params.bypass)
    {
        smoothedGainL.setTargetValue(1.0f);
        smoothedGainR.setTargetValue(1.0f);
    }
    else
    {
        const float gL = juce::Decibels::decibelsToGain(juce::jlimit(-12.0f, 12.0f, params.trimLDb));
        const float gR = params.stereoLink
            ? gL
            : juce::Decibels::decibelsToGain(juce::jlimit(-12.0f, 12.0f, params.trimRDb));

        smoothedGainL.setTargetValue(gL);
        smoothedGainR.setTargetValue(gR);
    }

    // Standard VU ballistics: ~300ms (Slow) vs ~100ms (Fast)
    const float tauSec = params.fastResponse ? 0.045f : 0.135f;
    vuAttackCoeff  = std::exp(-1.0f / (tauSec * static_cast<float>(sampleRate)));
    vuReleaseCoeff = std::exp(-1.0f / ((tauSec * 1.15f) * static_cast<float>(sampleRate)));
}

void VUMeterEngine::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    float* chL = buffer.getWritePointer(0);
    float* chR = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    float blockPeakL = 0.0f;
    float blockPeakR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float gL = smoothedGainL.getNextValue();
        const float gR = smoothedGainR.getNextValue();

        float sL = chL[i] * gL;
        chL[i] = sL;

        float sR = sL;
        if (chR != nullptr)
        {
            sR = chR[i] * gR;
            chR[i] = sR;
        }

        // Metering signal (if Mono mode is active, sum L+R cleanly)
        float mL = sL;
        float mR = sR;
        if (currentParams.monoMode && chR != nullptr)
        {
            const float monoSum = 0.5f * (sL + sR);
            mL = monoSum;
            mR = monoSum;
        }

        const float absL = std::abs(mL);
        const float absR = std::abs(mR);

        blockPeakL = std::max(blockPeakL, absL);
        blockPeakR = std::max(blockPeakR, absR);

        // Clip detection (>= -0.1 dBFS / 0.99 linear)
        if (absL >= 0.99f) clippedL.store(true);
        if (absR >= 0.99f) clippedR.store(true);

        // LED strip fast peak follower
        ledEnvL = absL > ledEnvL ? absL : (ledEnvL * ledReleaseCoeff);
        ledEnvR = absR > ledEnvR ? absR : (ledEnvR * ledReleaseCoeff);

        // Main meter ballistics by mode
        if (currentParams.meterMode == ModePeak)
        {
            envL = absL > envL ? absL : (envL * peakReleaseCoeff);
            envR = absR > envR ? absR : (envR * peakReleaseCoeff);
        }
        else if (currentParams.meterMode == ModeRMS)
        {
            const float alpha = 1.0f - vuAttackCoeff;
            rmsSqL += alpha * (mL * mL - rmsSqL);
            rmsSqR += alpha * (mR * mR - rmsSqR);
            envL = std::sqrt(std::max(0.0f, rmsSqL));
            envR = std::sqrt(std::max(0.0f, rmsSqR));
        }
        else // ModeVU (classic rectified + smoothed)
        {
            const float cL = absL > envL ? vuAttackCoeff : vuReleaseCoeff;
            const float cR = absR > envR ? vuAttackCoeff : vuReleaseCoeff;
            envL = cL * envL + (1.0f - cL) * absL * 1.11f; // Sine calibration factor
            envR = cR * envR + (1.0f - cR) * absR * 1.11f;
        }
    }

    const float curMeterDbL = juce::Decibels::gainToDecibels(envL, -60.0f);
    const float curMeterDbR = juce::Decibels::gainToDecibels(envR, -60.0f);
    const float curLedDbL   = juce::Decibels::gainToDecibels(ledEnvL, -60.0f);
    const float curLedDbR   = juce::Decibels::gainToDecibels(ledEnvR, -60.0f);

    meterDbL.store(curMeterDbL);
    meterDbR.store(curMeterDbR);
    ledDbL.store(curLedDbL);
    ledDbR.store(curLedDbR);

    const float blockPeakDbL = juce::Decibels::gainToDecibels(blockPeakL, -60.0f);
    const float blockPeakDbR = juce::Decibels::gainToDecibels(blockPeakR, -60.0f);

    if (blockPeakDbL > peakHoldDbL.load())
        peakHoldDbL.store(blockPeakDbL);
    if (blockPeakDbR > peakHoldDbR.load())
        peakHoldDbR.store(blockPeakDbR);
}
