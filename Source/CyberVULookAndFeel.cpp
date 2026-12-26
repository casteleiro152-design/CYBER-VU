#include "CyberVULookAndFeel.h"

CyberVULookAndFeel::CyberVULookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff101428));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xff9ce6ff));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff2c5d8f));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff12152b));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe8f4ff));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff6b21a8));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void CyberVULookAndFeel::drawRotarySlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos,
                                          float rotaryStartAngle,
                                          float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    const float radius  = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx      = bounds.getCentreX();
    const float cy      = bounds.getCentreY();
    const float angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent   = slider.findColour(juce::Slider::rotarySliderFillColourId);

    // Subtle metallic tick marks around knob
    for (int i = 0; i <= 10; ++i)
    {
        const float t = static_cast<float>(i) / 10.0f;
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float r1 = radius + 1.0f;
        const float r2 = radius + 4.0f;
        g.setColour(juce::Colour(0xff7285b7).withAlpha(0.55f));
        g.drawLine(cx + std::sin(a) * r1, cy - std::cos(a) * r1,
                   cx + std::sin(a) * r2, cy - std::cos(a) * r2, 1.2f);
    }

    // Outer metallic ring
    const float knobR = radius * 0.85f;
    juce::ColourGradient outerGrad(juce::Colour(0xff49567a), cx - knobR * 0.5f, cy - knobR * 0.5f,
                                   juce::Colour(0xff0c1020), cx + knobR * 0.6f, cy + knobR * 0.6f, true);
    g.setGradientFill(outerGrad);
    g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

    // Subtle accent rim
    g.setColour(accent.withAlpha(0.55f));
    g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.4f);

    // Inner brushed metal cap
    const float capR = knobR * 0.74f;
    juce::ColourGradient capGrad(juce::Colour(0xff2c3654), cx, cy - capR,
                                 juce::Colour(0xff13172b), cx, cy + capR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Pointer indicator
    juce::Path pointer;
    pointer.addRoundedRectangle(-1.4f, -knobR + 3.0f, 2.8f, knobR * 0.65f, 1.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(accent);
    g.fillPath(pointer);
}

void CyberVULookAndFeel::drawToggleButton(juce::Graphics& g,
                                          juce::ToggleButton& button,
                                          bool isHovered, bool)
{
    auto b = button.getLocalBounds().toFloat().reduced(3.0f);
    const float d = juce::jmin(b.getWidth(), b.getHeight());
    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const float r  = d * 0.5f;

    const bool isOn = button.getToggleState();
    const auto activeCol = button.findColour(juce::ToggleButton::tickColourId);

    // Metallic bezel
    g.setColour(juce::Colour(0xff1e243d));
    g.fillEllipse(cx - r, cy - r, d, d);
    g.setColour(isHovered ? juce::Colour(0xff9ce6ff) : juce::Colour(0xff4a5780));
    g.drawEllipse(cx - r, cy - r, d, d, 1.5f);

    // Illuminated LED center
    const float ledR = r * 0.64f;
    if (isOn)
    {
        g.setColour(activeCol.withAlpha(0.35f));
        g.fillEllipse(cx - ledR * 1.35f, cy - ledR * 1.35f, ledR * 2.7f, ledR * 2.7f);
        juce::ColourGradient ledGrad(juce::Colours::white, cx - ledR * 0.25f, cy - ledR * 0.25f,
                                     activeCol, cx + ledR * 0.5f, cy + ledR * 0.5f, true);
        g.setGradientFill(ledGrad);
    }
    else
    {
        g.setColour(juce::Colour(0xff14182b));
    }
    g.fillEllipse(cx - ledR, cy - ledR, ledR * 2.0f, ledR * 2.0f);
}

void CyberVULookAndFeel::drawComboBox(juce::Graphics& g,
                                      int width, int height,
                                      bool, int, int, int, int,
                                      juce::ComboBox& box)
{
    auto b = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(1.0f);
    g.setColour(juce::Colour(0xff101428));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(box.hasKeyboardFocus(true) ? juce::Colour(0xff00d4ff) : juce::Colour(0xff335c85));
    g.drawRoundedRectangle(b, 4.0f, 1.3f);

    const float ax = static_cast<float>(width) - 16.0f;
    const float ay = static_cast<float>(height) * 0.5f - 2.0f;
    juce::Path p;
    p.addTriangle(ax, ay, ax + 7.0f, ay, ax + 3.5f, ay + 4.5f);
    g.setColour(juce::Colour(0xff9ce6ff));
    g.fillPath(p);
}

void CyberVULookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& bgCol,
                                              bool isHovered,
                                              bool isDown)
{
    auto b = button.getLocalBounds().toFloat().reduced(1.0f);
    auto col = bgCol.isOpaque() ? bgCol : juce::Colour(0xff191e38);
    if (isDown) col = col.brighter(0.25f);
    else if (isHovered) col = col.brighter(0.12f);

    g.setColour(col);
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(isHovered ? juce::Colour(0xff00d4ff) : juce::Colour(0xff4a5780));
    g.drawRoundedRectangle(b, 4.0f, 1.3f);
}
