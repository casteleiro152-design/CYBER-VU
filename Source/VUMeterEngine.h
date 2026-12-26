#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

class VUMeterEngine
{
public:
    VUMeterEngine() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();
    void resetPeakHold();

    enum MeterMode
    {
        ModeVU = 0,
        ModePeak = 1,
        ModeRMS = 2
    };

    struct Parameters
    {
        float trimLDb       = 0.0f;
        float trimRDb       = 0.0f;
        bool  stereoLink    = true;
        float calibrationDb = -18.0f; // 0 VU reference in dBFS
        int   meterMode     = ModeVU;
        bool  fastResponse  = false;  // false = SLOW (300ms VU), true = FAST (100ms)
        bool  monoMode      = false;
        bool  bypass        = false;
    };

    void updateParameters(const Parameters& params);
    void process(juce::AudioBuffer<float>& buffer);

    float getMeterDbL() const noexcept    { return meterDbL.load(); }
    float getMeterDbR() const noexcept    { return meterDbR.load(); }
    float getLedDbL() const noexcept      { return ledDbL.load(); }
    float getLedDbR() const noexcept      { return ledDbR.load(); }
    float getPeakHoldDbL() const noexcept { return peakHoldDbL.load(); }
    float getPeakHoldDbR() const noexcept { return peakHoldDbR.load(); }
    bool  hasClippedL() const noexcept    { return clippedL.load(); }
    bool  hasClippedR() const noexcept    { return clippedR.load(); }

private:
    double sampleRate = 44100.0;

    Parameters currentParams;
    juce::SmoothedValue<float> smoothedGainL;
    juce::SmoothedValue<float> smoothedGainR;

    // Ballistics state
    float envL = 0.0f;
    float envR = 0.0f;
    float rmsSqL = 0.0f;
    float rmsSqR = 0.0f;
    float ledEnvL = 0.0f;
    float ledEnvR = 0.0f;

    float vuAttackCoeff  = 0.999f;
    float vuReleaseCoeff = 0.999f;
    float peakReleaseCoeff = 0.9995f;
    float ledReleaseCoeff = 0.9992f;

    // Atomics for UI
    std::atomic<float> meterDbL    { -60.0f };
    std::atomic<float> meterDbR    { -60.0f };
    std::atomic<float> ledDbL      { -60.0f };
    std::atomic<float> ledDbR      { -60.0f };
    std::atomic<float> peakHoldDbL { -60.0f };
    std::atomic<float> peakHoldDbR { -60.0f };
    std::atomic<bool>  clippedL    { false };
    std::atomic<bool>  clippedR    { false };
};
