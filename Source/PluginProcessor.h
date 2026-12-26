#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "VUMeterEngine.h"
#include "PresetManager.h"

class CyberVUAudioProcessor : public juce::AudioProcessor
{
public:
    CyberVUAudioProcessor();
    ~CyberVUAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    PresetManager& getPresetManager() noexcept { return presetManager; }
    VUMeterEngine& getEngine() noexcept { return engine; }
    const VUMeterEngine& getEngine() const noexcept { return engine; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    VUMeterEngine engine;

    std::atomic<float>* trimLParam        = nullptr;
    std::atomic<float>* trimRParam        = nullptr;
    std::atomic<float>* stereoLinkParam   = nullptr;
    std::atomic<float>* calibrationParam  = nullptr;
    std::atomic<float>* meterModeParam    = nullptr;
    std::atomic<float>* fastResponseParam = nullptr;
    std::atomic<float>* monoModeParam     = nullptr;
    std::atomic<float>* bypassParam       = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CyberVUAudioProcessor)
};
