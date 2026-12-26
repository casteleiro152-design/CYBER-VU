#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct CyberVUPreset
{
    juce::String name;
    float trimL;
    float trimR;
    bool  stereoLink;
    float calibration;
    int   meterMode;
    bool  fastResponse;
    bool  monoMode;
};

class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef);

    int getNumFactoryPresets() const noexcept { return static_cast<int>(factoryPresets.size()); }
    juce::StringArray getPresetNames() const;
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex; }

    void loadFactoryPreset(int index);
    void loadNextPreset();
    void loadPreviousPreset();

    bool savePresetToFile(const juce::File& file);
    bool loadPresetFromFile(const juce::File& file);

private:
    void initFactoryPresets();
    void setParamValue(const juce::String& paramID, float plainValue);

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<CyberVUPreset> factoryPresets;
    int currentPresetIndex = 0;
};
