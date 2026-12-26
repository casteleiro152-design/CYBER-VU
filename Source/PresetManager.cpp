#include "PresetManager.h"

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts(apvtsRef)
{
    initFactoryPresets();
}

void PresetManager::initFactoryPresets()
{
    // name, trimL, trimR, stereoLink, calibration, meterMode(0=VU,1=Peak,2=RMS), fastResponse, monoMode
    factoryPresets = {
        { "Default Stereo (-18 dBFS)",  0.0f, 0.0f, true,  -18.0f, 0, false, false },
        { "Mono Track (-18 dBFS)",      0.0f, 0.0f, true,  -18.0f, 0, false, true  },
        { "Mastering (-14 dBFS)",       0.0f, 0.0f, true,  -14.0f, 0, false, false },
        { "Broadcast (-20 dBFS)",       0.0f, 0.0f, true,  -20.0f, 0, false, false },
        { "Fast Peak Check",            0.0f, 0.0f, true,  -18.0f, 1, true,  false },
        { "RMS Loudness (-16 dBFS)",    0.0f, 0.0f, true,  -16.0f, 2, false, false },
        { "Drum Bus Fast VU",           0.0f, 0.0f, true,  -18.0f, 0, true,  false },
        { "Vocal Mono Gain Stage",      0.0f, 0.0f, true,  -18.0f, 0, false, true  },
        { "Hot Mix Bus (-12 dBFS)",     0.0f, 0.0f, true,  -12.0f, 0, false, false },
        { "Dual Mono Unlinked",         0.0f, 0.0f, false, -18.0f, 0, false, false }
    };
}

juce::StringArray PresetManager::getPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : factoryPresets)
        names.add(p.name);
    return names;
}

void PresetManager::setParamValue(const juce::String& paramID, float plainValue)
{
    if (auto* param = apvts.getParameter(paramID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
        param->endChangeGesture();
    }
}

void PresetManager::loadFactoryPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(factoryPresets.size()))
        return;

    currentPresetIndex = index;
    const auto& p = factoryPresets[static_cast<size_t>(index)];

    setParamValue("trimL",        p.trimL);
    setParamValue("trimR",        p.trimR);
    setParamValue("stereoLink",   p.stereoLink ? 1.0f : 0.0f);
    setParamValue("calibration",  p.calibration);
    setParamValue("meterMode",    static_cast<float>(p.meterMode));
    setParamValue("fastResponse", p.fastResponse ? 1.0f : 0.0f);
    setParamValue("monoMode",     p.monoMode ? 1.0f : 0.0f);
}

void PresetManager::loadNextPreset()
{
    if (factoryPresets.empty()) return;
    loadFactoryPreset((currentPresetIndex + 1) % static_cast<int>(factoryPresets.size()));
}

void PresetManager::loadPreviousPreset()
{
    if (factoryPresets.empty()) return;
    loadFactoryPreset((currentPresetIndex - 1 + static_cast<int>(factoryPresets.size())) % static_cast<int>(factoryPresets.size()));
}

bool PresetManager::savePresetToFile(const juce::File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    return xml != nullptr && xml->writeTo(file);
}

bool PresetManager::loadPresetFromFile(const juce::File& file)
{
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(file));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        return true;
    }
    return false;
}
