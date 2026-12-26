#include "PluginProcessor.h"
#include "PluginEditor.h"

CyberVUAudioProcessor::CyberVUAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
#else
    :
#endif
      apvts(*this, nullptr, "CyberVUState", createParameterLayout()),
      presetManager(apvts)
{
    trimLParam        = apvts.getRawParameterValue("trimL");
    trimRParam        = apvts.getRawParameterValue("trimR");
    stereoLinkParam   = apvts.getRawParameterValue("stereoLink");
    calibrationParam  = apvts.getRawParameterValue("calibration");
    meterModeParam    = apvts.getRawParameterValue("meterMode");
    fastResponseParam = apvts.getRawParameterValue("fastResponse");
    monoModeParam     = apvts.getRawParameterValue("monoMode");
    bypassParam       = apvts.getRawParameterValue("bypass");
}

juce::AudioProcessorValueTreeState::ParameterLayout CyberVUAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("trimL", 1), "Trim L",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("trimR", 1), "Trim R",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("stereoLink", 1), "Stereo Link", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("calibration", 1), "Calibration",
        juce::NormalisableRange<float>(-20.0f, -12.0f, 1.0f), -18.0f,
        juce::AudioParameterFloatAttributes().withLabel("dBFS")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("meterMode", 1), "Meter Mode",
        juce::StringArray { "VU", "PEAK", "RMS" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("fastResponse", 1), "Fast Response", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("monoMode", 1), "Mono Mode", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("bypass", 1), "Bypass", false));

    return { params.begin(), params.end() };
}

void CyberVUAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    engine.prepare(spec);
}

void CyberVUAudioProcessor::releaseResources()
{
    engine.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CyberVUAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void CyberVUAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    VUMeterEngine::Parameters p;
    p.trimLDb       = trimLParam->load();
    p.trimRDb       = trimRParam->load();
    p.stereoLink    = stereoLinkParam->load() > 0.5f;
    p.calibrationDb = calibrationParam->load();
    p.meterMode     = static_cast<int>(std::round(meterModeParam->load()));
    p.fastResponse  = fastResponseParam->load() > 0.5f;
    p.monoMode      = monoModeParam->load() > 0.5f;
    p.bypass        = bypassParam->load() > 0.5f;

    engine.updateParameters(p);
    engine.process(buffer);
}

int CyberVUAudioProcessor::getNumPrograms() { return presetManager.getNumFactoryPresets(); }
int CyberVUAudioProcessor::getCurrentProgram() { return presetManager.getCurrentPresetIndex(); }
void CyberVUAudioProcessor::setCurrentProgram(int index) { presetManager.loadFactoryPreset(index); }

const juce::String CyberVUAudioProcessor::getProgramName(int index)
{
    auto names = presetManager.getPresetNames();
    return (index >= 0 && index < names.size()) ? names[index] : juce::String{};
}

void CyberVUAudioProcessor::changeProgramName(int, const juce::String&) {}

void CyberVUAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void CyberVUAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* CyberVUAudioProcessor::createEditor()
{
    return new CyberVUAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CyberVUAudioProcessor();
}
