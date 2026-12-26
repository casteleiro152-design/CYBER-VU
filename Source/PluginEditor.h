#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "CyberVULookAndFeel.h"
#include <functional>

class AnalogVUMeterComponent : public juce::Component
{
public:
    explicit AnalogVUMeterComponent(const juce::String& channelLabel);

    void setChannelLabel(const juce::String& newLabel);
    void setValue(float dbFS, float calibrationDb, float peakHoldDb, bool clipped);
    void paint(juce::Graphics& g) override;

private:
    juce::String label;
    float currentVuDb = -20.0f;
    float displayDbFS = -60.0f;
    float peakDbFS    = -60.0f;
    bool  isClipped   = false;
};

class VerticalLEDStripComponent : public juce::Component
{
public:
    explicit VerticalLEDStripComponent(const juce::String& chName);

    void setLevel(float dbFS, float peakHoldDb, bool clipped);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;

    std::function<void()> onClipClick;

private:
    juce::String channelName;
    float levelDb    = -60.0f;
    float peakHoldDb = -60.0f;
    bool  isClipped  = false;
};

class CyberVUAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit CyberVUAudioProcessorEditor(CyberVUAudioProcessor&);
    ~CyberVUAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& s, juce::Colour accent);
    void updateLabelsAndLayout();
    void updatePeakResetVisual(bool anyClip, float maxPeakDb);

    CyberVUAudioProcessor& audioProcessor;
    CyberVULookAndFeel vuLookAndFeel;

    // Header presets
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "SAVE" };
    juce::TextButton loadPresetBtn { "LOAD" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Meters
    VerticalLEDStripComponent ledStripL { "L" };
    VerticalLEDStripComponent ledStripR { "R" };
    AnalogVUMeterComponent vuMeterL { "LEFT CHANNEL" };
    AnalogVUMeterComponent vuMeterR { "RIGHT CHANNEL" };

    // Bottom Controls
    juce::Slider trimLSlider;
    juce::Slider trimRSlider;
    juce::Slider calibrationSlider;
    juce::ComboBox meterModeBox;
    juce::ToggleButton responseToggle;
    juce::ToggleButton stereoLinkToggle;
    juce::ToggleButton monoModeToggle;
    juce::TextButton peakResetBtn { "PEAK RST" };
    juce::ToggleButton bypassToggle;

    // Live readout labels
    juce::Label trimLValLbl, trimRValLbl, calValLbl, peakReadoutLbl;

    bool lastMonoState = false;
    bool clipLatchedVisual = false;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment>   trimLAtt, trimRAtt, calAtt;
    std::unique_ptr<ComboBoxAttachment> modeAtt;
    std::unique_ptr<ButtonAttachment>   respAtt, linkAtt, monoAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CyberVUAudioProcessorEditor)
};
