#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// AnalogVUMeterComponent
//==============================================================================
AnalogVUMeterComponent::AnalogVUMeterComponent(const juce::String& channelLabel)
    : label(channelLabel)
{
}

void AnalogVUMeterComponent::setChannelLabel(const juce::String& newLabel)
{
    if (label != newLabel)
    {
        label = newLabel;
        repaint();
    }
}

void AnalogVUMeterComponent::setValue(float dbFS, float calibrationDb, float peakHoldDb, bool clipped)
{
    displayDbFS = dbFS;
    peakDbFS    = peakHoldDb;
    isClipped   = clipped;

    // Convert dBFS to VU scale (-20 to +3 VU where 0 VU = calibrationDb)
    const float targetVu = juce::jlimit(-20.0f, 3.0f, dbFS - calibrationDb);
    currentVuDb = currentVuDb * 0.55f + targetVu * 0.45f;
    repaint();
}

void AnalogVUMeterComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);

    // Outer dark metallic housing with bevel
    juce::ColourGradient housingGrad(juce::Colour(0xff2a304c), bounds.getX(), bounds.getY(),
                                     juce::Colour(0xff141729), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(housingGrad);
    g.fillRoundedRectangle(bounds, 10.0f);

    g.setColour(juce::Colour(0xff4b5680));
    g.drawRoundedRectangle(bounds, 10.0f, 1.6f);

    // Corner screws
    auto drawScrew = [&](float sx, float sy)
    {
        g.setColour(juce::Colour(0xff0c0f1c));
        g.fillEllipse(sx - 5.0f, sy - 5.0f, 10.0f, 10.0f);
        g.setColour(juce::Colour(0xff525f8a));
        g.drawEllipse(sx - 5.0f, sy - 5.0f, 10.0f, 10.0f, 1.0f);
        g.drawLine(sx - 3.0f, sy - 3.0f, sx + 3.0f, sy + 3.0f, 1.2f);
    };
    drawScrew(bounds.getX() + 14.0f, bounds.getY() + 14.0f);
    drawScrew(bounds.getRight() - 14.0f, bounds.getY() + 14.0f);
    drawScrew(bounds.getX() + 14.0f, bounds.getBottom() - 14.0f);
    drawScrew(bounds.getRight() - 14.0f, bounds.getBottom() - 14.0f);

    // Recessed VU glass window
    auto win = bounds.reduced(22.0f, 20.0f).withTrimmedBottom(30.0f);
    juce::ColourGradient glassGrad(juce::Colour(0xffc9e4f5), win.getCentreX(), win.getY(),
                                   juce::Colour(0xfff5e0b8), win.getCentreX(), win.getBottom(), false);
    g.setGradientFill(glassGrad);
    g.fillRoundedRectangle(win, 6.0f);

    // Warm bottom backlight glow
    juce::ColourGradient glow(juce::Colour(0xffffd280).withAlpha(0.55f), win.getCentreX(), win.getBottom(),
                              juce::Colours::transparentBlack, win.getCentreX(), win.getY() + win.getHeight() * 0.35f, true);
    g.setGradientFill(glow);
    g.fillRoundedRectangle(win, 6.0f);

    // Inner glass shadow border
    g.setColour(juce::Colour(0xff0d1122));
    g.drawRoundedRectangle(win, 6.0f, 3.0f);

    // Scale geometry
    const float pivotX = win.getCentreX();
    const float pivotY = win.getBottom() + win.getHeight() * 0.24f;
    const float arcR   = win.getHeight() * 0.88f;

    const float startAngle = -0.78f; // -20 VU
    const float endAngle   =  0.78f; // +3 VU

    auto vuToAngle = [&](float vu)
    {
        // Classic non-linear VU scale mapping
        const float norm = juce::jlimit(0.0f, 1.0f, (vu + 20.0f) / 23.0f);
        const float shaped = std::pow(norm, 1.25f);
        return startAngle + shaped * (endAngle - startAngle);
    };

    const float zeroAngle = vuToAngle(0.0f);

    // Black arc (-20 to 0)
    juce::Path blackArc;
    blackArc.addCentredArc(pivotX, pivotY, arcR, arcR, 0.0f, startAngle, zeroAngle, true);
    g.setColour(juce::Colour(0xff1b2238));
    g.strokePath(blackArc, juce::PathStrokeType(2.2f));

    // Red arc (0 to +3)
    juce::Path redArc;
    redArc.addCentredArc(pivotX, pivotY, arcR, arcR, 0.0f, zeroAngle, endAngle, true);
    g.setColour(juce::Colour(0xffd62828));
    g.strokePath(redArc, juce::PathStrokeType(4.0f));

    // Scale ticks and numbers
    const float marks[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f };
    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));

    for (float m : marks)
    {
        const float a = vuToAngle(m);
        const bool isRed = (m > 0.0f);
        g.setColour(isRed ? juce::Colour(0xffc81d25) : juce::Colour(0xff1a2238));

        const float rIn  = arcR - 2.0f;
        const float rOut = arcR + 9.0f;
        g.drawLine(pivotX + std::sin(a) * rIn,  pivotY - std::cos(a) * rIn,
                   pivotX + std::sin(a) * rOut, pivotY - std::cos(a) * rOut, 1.8f);

        const float rTxt = arcR + 22.0f;
        const float tx = pivotX + std::sin(a) * rTxt;
        const float ty = pivotY - std::cos(a) * rTxt;
        const juce::String txt = (m > 0.0f) ? ("+" + juce::String(static_cast<int>(m))) : juce::String(static_cast<int>(m));
        g.drawText(txt, static_cast<int>(tx - 16), static_cast<int>(ty - 8), 32, 16, juce::Justification::centred);
    }

    // Channel label and "VU"
    g.setColour(juce::Colour(0xff1b2238));
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.drawText(label, win.withY(win.getCentreY() - 8.0f).withHeight(18.0f), juce::Justification::centred);

    g.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    g.drawText("VU", win.withY(win.getCentreY() + 10.0f).withHeight(28.0f), juce::Justification::centred);

    // Moving Needle (clipped to window)
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(win.toNearestInt());

        const float needleAngle = vuToAngle(currentVuDb);
        const float tipX = pivotX + std::sin(needleAngle) * (arcR + 12.0f);
        const float tipY = pivotY - std::cos(needleAngle) * (arcR + 12.0f);

        // Needle drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.drawLine(pivotX + 3.0f, pivotY, tipX + 3.0f, tipY + 2.0f, 3.0f);

        // Bright orange-red needle
        g.setColour(juce::Colour(0xffe84828));
        g.drawLine(pivotX, pivotY, tipX, tipY, 2.4f);
    }

    // Digital readout badge below window
    auto badge = juce::Rectangle<float>(bounds.getCentreX() - 48.0f, win.getBottom() + 8.0f, 96.0f, 22.0f);
    g.setColour(juce::Colour(0xff0b0f1e));
    g.fillRoundedRectangle(badge, 4.0f);
    g.setColour(isClipped ? juce::Colour(0xffff2a55) : juce::Colour(0xff2c5d8f));
    g.drawRoundedRectangle(badge, 4.0f, 1.3f);

    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.setColour(isClipped ? juce::Colour(0xffff4d6d) : juce::Colour(0xff80e5ff));
    const juce::String dbStr = (displayDbFS <= -59.5f) ? "-inf dB" : (juce::String(displayDbFS, 1) + " dB");
    g.drawText(dbStr, badge, juce::Justification::centred);
}

//==============================================================================
// VerticalLEDStripComponent
//==============================================================================
VerticalLEDStripComponent::VerticalLEDStripComponent(const juce::String& chName)
    : channelName(chName)
{
}

void VerticalLEDStripComponent::setLevel(float dbFS, float newPeakHoldDb, bool clipped)
{
    levelDb    = dbFS;
    peakHoldDb = newPeakHoldDb;
    isClipped  = clipped;
    repaint();
}

void VerticalLEDStripComponent::mouseDown(const juce::MouseEvent&)
{
    if (onClipClick)
        onClipClick();
}

void VerticalLEDStripComponent::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(2.0f);

    // Strip housing
    g.setColour(juce::Colour(0xff101428));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(juce::Colour(0xff2f3a60));
    g.drawRoundedRectangle(b, 4.0f, 1.2f);

    // CLIP indicator at top
    auto clipRect = juce::Rectangle<float>(b.getCentreX() - 10.0f, b.getY() + 18.0f, 20.0f, 12.0f);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.setColour(isClipped ? juce::Colour(0xffff4d6d) : juce::Colour(0xff7e8cb8));
    g.drawText("CLIP", b.withHeight(16.0f).translated(0.0f, 2.0f), juce::Justification::centred);

    if (isClipped)
    {
        g.setColour(juce::Colour(0xffff1e42).withAlpha(0.45f));
        g.fillRoundedRectangle(clipRect.expanded(2.0f), 3.0f);
        g.setColour(juce::Colour(0xffff1e42));
    }
    else
    {
        g.setColour(juce::Colour(0xff3a1420));
    }
    g.fillRoundedRectangle(clipRect, 2.0f);

    // LED segments (-50 to 0 dBFS)
    const int numSegs = 28;
    const float topY = clipRect.getBottom() + 6.0f;
    const float botY = b.getBottom() - 22.0f;
    const float gap  = 2.0f;
    const float segH = (botY - topY - gap * (numSegs - 1)) / static_cast<float>(numSegs);
    const float ledW = 16.0f;
    const float ledX = b.getCentreX() - ledW * 0.5f;

    auto dbToSeg = [&](float db)
    {
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 50.0f) / 50.0f);
        return static_cast<int>(std::round(norm * static_cast<float>(numSegs)));
    };

    const int litCount    = dbToSeg(levelDb);
    const int peakHoldSeg = dbToSeg(peakHoldDb) - 1;

    for (int i = 0; i < numSegs; ++i)
    {
        const float y = botY - static_cast<float>(i + 1) * segH - static_cast<float>(i) * gap;
        const bool lit = (i < litCount) || (i == peakHoldSeg && peakHoldDb > -49.0f);

        juce::Colour c;
        if (i >= numSegs - 3)
            c = juce::Colour(0xffff2a55); // Red/Clip zone
        else if (i >= numSegs - 11)
            c = juce::Colour(0xffa855f7); // Purple zone
        else if (i >= numSegs - 20)
            c = juce::Colour(0xff00d4ff); // Electric Cyan
        else
            c = juce::Colour(0xff2563eb); // Primary Blue

        if (lit)
        {
            g.setColour(c.withAlpha(0.35f));
            g.fillRect(ledX - 1.5f, y - 0.5f, ledW + 3.0f, segH + 1.0f);
            g.setColour(c);
            g.fillRect(ledX, y, ledW, segH);
        }
        else
        {
            g.setColour(c.withAlpha(0.12f));
            g.fillRect(ledX, y, ledW, segH);
        }
    }

    // Channel letter at bottom
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    g.setColour(juce::Colour(0xff9ce6ff));
    g.drawText(channelName, b.withY(botY + 3.0f).withHeight(18.0f), juce::Justification::centred);
}

//==============================================================================
// CyberVUAudioProcessorEditor
//==============================================================================
CyberVUAudioProcessorEditor::CyberVUAudioProcessorEditor(CyberVUAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&vuLookAndFeel);
    setSize(960, 540);

    // Header preset controls
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(presetBox);
    addAndMakeVisible(nextPresetBtn);
    addAndMakeVisible(savePresetBtn);
    addAndMakeVisible(loadPresetBtn);

    auto names = audioProcessor.getPresetManager().getPresetNames();
    for (int i = 0; i < names.size(); ++i)
        presetBox.addItem(names[i], i + 1);
    presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);

    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) audioProcessor.getPresetManager().loadFactoryPreset(idx);
    };
    prevPresetBtn.onClick = [this]()
    {
        audioProcessor.getPresetManager().loadPreviousPreset();
        presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
    };
    nextPresetBtn.onClick = [this]()
    {
        audioProcessor.getPresetManager().loadNextPreset();
        presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
    };

    savePresetBtn.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Guardar Preset de Cyber VU",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.xml");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f != juce::File{})
                    audioProcessor.getPresetManager().savePresetToFile(f.withFileExtension(".xml"));
            });
    };

    loadPresetBtn.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Cargar Preset de Cyber VU",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.xml");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f.existsAsFile())
                    audioProcessor.getPresetManager().loadPresetFromFile(f);
            });
    };

    // Meters
    addAndMakeVisible(ledStripL);
    addAndMakeVisible(ledStripR);
    addAndMakeVisible(vuMeterL);
    addAndMakeVisible(vuMeterR);

    auto resetAction = [this]() { audioProcessor.getEngine().resetPeakHold(); };
    ledStripL.onClipClick = resetAction;
    ledStripR.onClipClick = resetAction;
    peakResetBtn.onClick  = resetAction;

    // Knobs & Controls
    const auto blueAccent   = juce::Colour(0xff00d4ff);
    const auto purpleAccent = juce::Colour(0xffc084fc);

    setupKnob(trimLSlider, blueAccent);
    setupKnob(trimRSlider, blueAccent);
    setupKnob(calibrationSlider, purpleAccent);

    meterModeBox.addItem("VU", 1);
    meterModeBox.addItem("PEAK", 2);
    meterModeBox.addItem("RMS", 3);
    addAndMakeVisible(meterModeBox);

    responseToggle.setColour(juce::ToggleButton::tickColourId, blueAccent);
    stereoLinkToggle.setColour(juce::ToggleButton::tickColourId, blueAccent);
    monoModeToggle.setColour(juce::ToggleButton::tickColourId, purpleAccent);
    bypassToggle.setColour(juce::ToggleButton::tickColourId, purpleAccent);

    addAndMakeVisible(responseToggle);
    addAndMakeVisible(stereoLinkToggle);
    addAndMakeVisible(monoModeToggle);
    addAndMakeVisible(peakResetBtn);
    addAndMakeVisible(bypassToggle);

    auto setupLbl = [this](juce::Label& l)
    {
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, juce::Colour(0xff9ce6ff));
        l.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
        addAndMakeVisible(l);
    };
    setupLbl(trimLValLbl);
    setupLbl(trimRValLbl);
    setupLbl(calValLbl);
    setupLbl(peakReadoutLbl);

    auto& apvts = audioProcessor.getAPVTS();
    trimLAtt  = std::make_unique<SliderAttachment>(apvts, "trimL", trimLSlider);
    trimRAtt  = std::make_unique<SliderAttachment>(apvts, "trimR", trimRSlider);
    calAtt    = std::make_unique<SliderAttachment>(apvts, "calibration", calibrationSlider);
    modeAtt   = std::make_unique<ComboBoxAttachment>(apvts, "meterMode", meterModeBox);
    respAtt   = std::make_unique<ButtonAttachment>(apvts, "fastResponse", responseToggle);
    linkAtt   = std::make_unique<ButtonAttachment>(apvts, "stereoLink", stereoLinkToggle);
    monoAtt   = std::make_unique<ButtonAttachment>(apvts, "monoMode", monoModeToggle);
    bypassAtt = std::make_unique<ButtonAttachment>(apvts, "bypass", bypassToggle);

    updateLabelsAndLayout();
    startTimerHz(30);
}

CyberVUAudioProcessorEditor::~CyberVUAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void CyberVUAudioProcessorEditor::setupKnob(juce::Slider& s, juce::Colour accent)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setColour(juce::Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible(s);
}

void CyberVUAudioProcessorEditor::updatePeakResetVisual(bool anyClip, float maxPeakDb)
{
    clipLatchedVisual = anyClip;
    peakResetBtn.setColour(juce::TextButton::buttonColourId,
                           anyClip ? juce::Colour(0xffc81d25) : juce::Colour(0xff191e38));
    peakResetBtn.setColour(juce::TextButton::textColourOffId,
                           anyClip ? juce::Colours::white : juce::Colour(0xff9ce6ff));

    const juce::String pkTxt = (maxPeakDb <= -59.5f) ? "PK: -inf" : ("PK: " + juce::String(maxPeakDb, 1));
    peakReadoutLbl.setText(pkTxt, juce::dontSendNotification);
    peakReadoutLbl.setColour(juce::Label::textColourId,
                             anyClip ? juce::Colour(0xffff4d6d) : juce::Colour(0xff9ce6ff));
}

void CyberVUAudioProcessorEditor::updateLabelsAndLayout()
{
    const float tL = static_cast<float>(trimLSlider.getValue());
    const float tR = stereoLinkToggle.getToggleState() ? tL : static_cast<float>(trimRSlider.getValue());
    trimLValLbl.setText((tL >= 0.0f ? "+" : "") + juce::String(tL, 1) + " dB", juce::dontSendNotification);
    trimRValLbl.setText((tR >= 0.0f ? "+" : "") + juce::String(tR, 1) + " dB", juce::dontSendNotification);
    calValLbl.setText(juce::String(static_cast<int>(calibrationSlider.getValue())) + " dBFS", juce::dontSendNotification);

    const bool isMono = monoModeToggle.getToggleState();
    if (isMono != lastMonoState)
    {
        lastMonoState = isMono;
        vuMeterR.setVisible(!isMono);
        vuMeterL.setChannelLabel(isMono ? "MONO CHANNEL" : "LEFT CHANNEL");
        resized();
    }
}

void CyberVUAudioProcessorEditor::timerCallback()
{
    const auto& eng = audioProcessor.getEngine();
    const float cal = static_cast<float>(calibrationSlider.getValue());

    const float dbL   = eng.getMeterDbL();
    const float dbR   = eng.getMeterDbR();
    const float ledL  = eng.getLedDbL();
    const float ledR  = eng.getLedDbR();
    const float pkL   = eng.getPeakHoldDbL();
    const float pkR   = eng.getPeakHoldDbR();
    const bool  clipL = eng.hasClippedL();
    const bool  clipR = eng.hasClippedR();

    vuMeterL.setValue(dbL, cal, pkL, clipL);
    vuMeterR.setValue(dbR, cal, pkR, clipR);

    ledStripL.setLevel(ledL, pkL, clipL);
    ledStripR.setLevel(ledR, pkR, clipR);

    updatePeakResetVisual(clipL || clipR, std::max(pkL, pkR));
    updateLabelsAndLayout();
}

void CyberVUAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    // Deep purple & primary blue brushed hardware chassis
    juce::ColourGradient bg(juce::Colour(0xff131936), 0.0f, 0.0f,
                            juce::Colour(0xff1b1338), 0.0f, b.getBottom(), false);
    g.setGradientFill(bg);
    g.fillAll();

    // Header bar
    auto header = b.withHeight(64.0f);
    juce::ColourGradient headGrad(juce::Colour(0xff1d274d), 0.0f, 0.0f,
                                  juce::Colour(0xff10142a), 0.0f, header.getBottom(), false);
    g.setGradientFill(headGrad);
    g.fillRect(header);
    g.setColour(juce::Colour(0xff384b82));
    g.drawLine(0.0f, header.getBottom(), b.getRight(), header.getBottom(), 1.5f);

    // Logo "CYBER VU"
    g.setFont(juce::Font(juce::FontOptions(28.0f, juce::Font::bold)));
    juce::ColourGradient logoGrad(juce::Colour(0xff00e5ff), 24.0f, 16.0f,
                                  juce::Colour(0xffc084fc), 185.0f, 44.0f, false);
    g.setGradientFill(logoGrad);
    g.drawText("CYBER VU", 24, 14, 180, 36, juce::Justification::centredLeft);

    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.setColour(juce::Colour(0xffb8c7e8));
    g.drawText("STEREO / MONO ANALOG VU METER", 200, 22, 240, 22, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff9ce6ff));
    g.drawText("PRESET", 482, 22, 60, 22, juce::Justification::centredRight);

    // Bottom control panel
    auto ctrlPanel = juce::Rectangle<float>(88.0f, 398.0f, 784.0f, 128.0f);
    g.setColour(juce::Colour(0xff10142b));
    g.fillRoundedRectangle(ctrlPanel, 8.0f);
    g.setColour(juce::Colour(0xff394675));
    g.drawRoundedRectangle(ctrlPanel, 8.0f, 1.4f);

    // Control labels
    auto drawTitle = [&](const juce::String& t, int cx, int y)
    {
        g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        g.setColour(juce::Colour(0xffd0dcf5));
        g.drawText(t, cx - 45, y, 90, 16, juce::Justification::centred);
    };

    drawTitle("TRIM L",      145, 502);
    drawTitle("CALIBRATION", 245, 502);
    drawTitle("METER MODE",  355, 502);
    drawTitle("FAST RESP",   455, 502);
    drawTitle("STEREO LINK", 540, 502);
    drawTitle("MONO",        615, 502);
    drawTitle("CLIP / PEAK", 700, 502);
    drawTitle("TRIM R",      785, 502);
    drawTitle("BYPASS",      845, 502);
}

void CyberVUAudioProcessorEditor::resized()
{
    // Header preset bar
    prevPresetBtn.setBounds(550, 17, 28, 30);
    presetBox.setBounds(582, 17, 210, 30);
    nextPresetBtn.setBounds(796, 17, 28, 30);
    savePresetBtn.setBounds(832, 17, 50, 30);
    loadPresetBtn.setBounds(886, 17, 50, 30);

    // Side LED strips
    ledStripL.setBounds(14, 76, 62, 450);
    ledStripR.setBounds(884, 76, 62, 450);

    // Center Analog VU Meters (Stereo vs Mono layout)
    if (monoModeToggle.getToggleState())
    {
        vuMeterL.setBounds(235, 78, 490, 308);
    }
    else
    {
        vuMeterL.setBounds(88, 78, 386, 308);
        vuMeterR.setBounds(486, 78, 386, 308);
    }

    // Bottom Control Strip
    trimLValLbl.setBounds(105, 408, 80, 16);
    trimLSlider.setBounds(110, 426, 70, 70);

    calValLbl.setBounds(205, 408, 80, 16);
    calibrationSlider.setBounds(210, 426, 70, 70);

    meterModeBox.setBounds(310, 446, 90, 30);

    responseToggle.setBounds(439, 444, 34, 34);
    stereoLinkToggle.setBounds(523, 444, 34, 34);
    monoModeToggle.setBounds(598, 444, 34, 34);

    peakReadoutLbl.setBounds(655, 412, 90, 16);
    peakResetBtn.setBounds(662, 442, 76, 34);

    trimRValLbl.setBounds(745, 408, 80, 16);
    trimRSlider.setBounds(750, 426, 70, 70);

    bypassToggle.setBounds(828, 444, 34, 34);
}
