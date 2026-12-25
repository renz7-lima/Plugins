#include "UI/SolisLookAndFeel.h"

#include <algorithm>
#include <cmath>

namespace Solis::UI
{
    SolisLookAndFeel::SolisLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (Palette::chassisBottom));
        setColour (juce::Label::textColourId,                 juce::Colour (Palette::silkCream));
        setColour (juce::Label::outlineColourId,              juce::Colours::transparentBlack);

        setColour (juce::Slider::textBoxTextColourId,         juce::Colour (Palette::silkCream));
        setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colour (Palette::bezelDark));
        setColour (juce::Slider::textBoxOutlineColourId,      juce::Colour (Palette::bayBorder));
        setColour (juce::Slider::textBoxHighlightColourId,    juce::Colour (Palette::brassAccent).withAlpha (0.35f));

        setColour (juce::ComboBox::backgroundColourId,        juce::Colour (Palette::bezelDark));
        setColour (juce::ComboBox::textColourId,              juce::Colour (Palette::silkCream));
        setColour (juce::ComboBox::outlineColourId,           juce::Colour (Palette::bayBorder));
        setColour (juce::ComboBox::arrowColourId,             juce::Colour (Palette::brassAccent));

        setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (Palette::headerBg));
        setColour (juce::PopupMenu::textColourId,                  juce::Colour (Palette::silkCream));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (Palette::brassAccent));
        setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (Palette::bezelDark));
    }

    void SolisLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPos,
                                             float rotaryStartAngle,
                                             float rotaryEndAngle,
                                             juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const float radius = std::max (8.0f, std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f);
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const bool enabled = slider.isEnabled();

        // Outer dial ticks
        const float tickOuter = radius;
        const float tickInner = radius - 4.5f;
        constexpr int kNumTicks = 11;
        for (int i = 0; i < kNumTicks; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (kNumTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float sx = std::sin (a);
            const float sy = -std::cos (a);
            const bool isMajor = (i == 0 || i == 5 || i == kNumTicks - 1);
            g.setColour (juce::Colour (isMajor ? Palette::silkCream : Palette::silkMuted)
                             .withAlpha (enabled ? (isMajor ? 0.9f : 0.45f) : 0.25f));
            g.drawLine (cx + sx * tickInner, cy + sy * tickInner,
                        cx + sx * tickOuter, cy + sy * tickOuter,
                        isMajor ? 1.6f : 1.0f);
        }

        // Value arc
        const float arcRadius = radius - 7.5f;
        juce::Path bgArc;
        bgArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (Palette::bezelDark));
        g.strokePath (bgArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (Palette::brassAccent).withAlpha (enabled ? 0.95f : 0.35f));
        g.strokePath (valArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Bakelite knob body
        const float knobR = std::max (6.0f, radius - 12.0f);
        const auto knobBounds = juce::Rectangle<float> (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (knobBounds.translated (0.0f, 2.5f));

        juce::ColourGradient bodyGrad (juce::Colour (0xFF3C4047), cx, cy - knobR,
                                       juce::Colour (0xFF14161A), cx, cy + knobR, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (knobBounds);

        // Brushed aluminium cap
        const float capR = knobR * 0.72f;
        const auto capBounds = juce::Rectangle<float> (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        juce::ColourGradient capGrad (juce::Colour (0xFF5A5E66), cx - capR * 0.3f, cy - capR * 0.4f,
                                      juce::Colour (0xFF282B30), cx + capR * 0.4f, cy + capR * 0.5f, true);
        g.setGradientFill (capGrad);
        g.fillEllipse (capBounds);

        g.setColour (juce::Colour (Palette::bezelDark));
        g.drawEllipse (knobBounds, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawEllipse (capBounds, 0.9f);

        // Brass pointer line
        const float px = std::sin (angle);
        const float py = -std::cos (angle);
        g.setColour (juce::Colour (Palette::silkCream).withAlpha (enabled ? 1.0f : 0.4f));
        g.drawLine (cx + px * (capR * 0.28f), cy + py * (capR * 0.28f),
                    cx + px * (knobR * 0.90f), cy + py * (knobR * 0.90f),
                    2.2f);
    }

    void SolisLookAndFeel::drawLinearSlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPos,
                                             float minSliderPos,
                                             float maxSliderPos,
                                             juce::Slider::SliderStyle style,
                                             juce::Slider& slider)
    {
        juce::ignoreUnused (minSliderPos, maxSliderPos, style);

        const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float xStart = static_cast<float> (x) + 4.0f;
        const float xEnd   = static_cast<float> (x + width) - 4.0f;
        const float trackH = 4.0f;

        g.setColour (juce::Colour (Palette::bezelDark));
        g.fillRoundedRectangle (xStart, cy - trackH * 0.5f, xEnd - xStart, trackH, 2.0f);

        const float clampedPos = std::clamp (sliderPos, xStart, xEnd);
        g.setColour (juce::Colour (Palette::brassAccent).withAlpha (slider.isEnabled() ? 0.9f : 0.35f));
        g.fillRoundedRectangle (xStart, cy - trackH * 0.5f, clampedPos - xStart, trackH, 2.0f);

        constexpr float thumbR = 6.0f;
        g.setColour (juce::Colour (Palette::silkCream).withAlpha (slider.isEnabled() ? 1.0f : 0.4f));
        g.fillEllipse (clampedPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
        g.setColour (juce::Colour (Palette::bezelDark));
        g.drawEllipse (clampedPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f, 1.0f);
    }

    void SolisLookAndFeel::drawComboBox (juce::Graphics& g,
                                         int width, int height,
                                         bool isButtonDown,
                                         int buttonX, int buttonY, int buttonW, int buttonH,
                                         juce::ComboBox& box)
    {
        juce::ignoreUnused (buttonX, buttonY, buttonW, buttonH);

        const auto bounds = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (0.5f);
        const bool enabled = box.isEnabled();

        g.setColour (juce::Colour (isButtonDown ? 0xFF1B1E23 : Palette::bezelDark));
        g.fillRoundedRectangle (bounds, 3.5f);

        g.setColour (juce::Colour (box.hasKeyboardFocus (true) ? Palette::brassAccent : Palette::bayBorder)
                         .withAlpha (enabled ? 1.0f : 0.45f));
        g.drawRoundedRectangle (bounds, 3.5f, 1.0f);

        const float arrowX = static_cast<float> (width) - 13.0f;
        const float arrowY = static_cast<float> (height) * 0.5f;
        juce::Path arrow;
        arrow.addTriangle (arrowX - 3.5f, arrowY - 1.8f,
                           arrowX + 3.5f, arrowY - 1.8f,
                           arrowX,        arrowY + 2.6f);

        g.setColour (juce::Colour (Palette::brassAccent).withAlpha (enabled ? 0.95f : 0.35f));
        g.fillPath (arrow);
    }

    juce::Font SolisLookAndFeel::getComboBoxFont (juce::ComboBox&)
    {
        return juce::Font (juce::FontOptions (11.5f, juce::Font::plain));
    }

    void SolisLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (8, 1, std::max (0, box.getWidth() - 26), std::max (0, box.getHeight() - 2));
        label.setFont (getComboBoxFont (box));
        label.setJustificationType (juce::Justification::centredLeft);
    }

    void SolisLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                 juce::Button& button,
                                                 const juce::Colour& backgroundColour,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool toggled = button.getToggleState();

        auto base = toggled ? backgroundColour : juce::Colour (Palette::bezelDark);
        if (shouldDrawButtonAsDown)
            base = base.darker (0.2f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter (0.10f);

        g.setColour (base.withAlpha (button.isEnabled() ? 1.0f : 0.4f));
        g.fillRoundedRectangle (bounds, 3.5f);

        const auto borderColour = toggled
            ? base.brighter (0.3f)
            : juce::Colour (shouldDrawButtonAsHighlighted ? Palette::brassAccent : Palette::bayBorder);

        g.setColour (borderColour.withAlpha (button.isEnabled() ? 1.0f : 0.4f));
        g.drawRoundedRectangle (bounds, 3.5f, 1.0f);
    }

    juce::Font SolisLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
    {
        return juce::Font (juce::FontOptions (std::clamp (static_cast<float> (buttonHeight) * 0.42f, 9.5f, 12.0f),
                                              juce::Font::bold));
    }

    void SolisLookAndFeel::drawToggleButton (juce::Graphics& g,
                                             juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool shouldDrawButtonAsDown)
    {
        juce::ignoreUnused (shouldDrawButtonAsDown);

        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = button.getToggleState();
        const bool enabled = button.isEnabled();

        g.setColour (juce::Colour (on ? 0xFF332B1E : Palette::bezelDark)
                         .withAlpha (enabled ? 1.0f : 0.4f));
        g.fillRoundedRectangle (bounds, 3.5f);

        g.setColour (juce::Colour (on ? Palette::brassAccent
                                      : (shouldDrawButtonAsHighlighted ? Palette::silkMuted : Palette::bayBorder))
                         .withAlpha (enabled ? 1.0f : 0.4f));
        g.drawRoundedRectangle (bounds, 3.5f, 1.0f);

        // Status LED
        const float ledR = 3.2f;
        const float ledX = bounds.getX() + 10.0f;
        const float ledY = bounds.getCentreY();
        g.setColour (juce::Colour (on ? Palette::amberGlow : 0xFF3A3F45)
                         .withAlpha (enabled ? 1.0f : 0.35f));
        g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        if (on && enabled)
        {
            g.setColour (juce::Colour (Palette::amberGlow).withAlpha (0.28f));
            g.fillEllipse (ledX - 6.0f, ledY - 6.0f, 12.0f, 12.0f);
        }

        const auto textBounds = bounds.withTrimmedLeft (18.0f).withTrimmedRight (4.0f);
        g.setColour (juce::Colour (on ? Palette::silkCream : Palette::silkMuted)
                         .withAlpha (enabled ? 1.0f : 0.4f));
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawFittedText (button.getButtonText(), textBounds.toNearestInt(), juce::Justification::centred, 1);
    }
}
