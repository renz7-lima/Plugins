#include "UI/VUMeterComponent.h"

#include "UI/SolisLookAndFeel.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Solis::UI
{
    namespace
    {
        constexpr float kMinScaleDb  = -26.0f;
        constexpr float kMaxScaleDb  = 3.0f;
        constexpr float kMaxArcDeg   = 46.0f;
        constexpr float kDegToRad    = std::numbers::pi_v<float> / 180.0f;
    }

    VUMeterComponent::VUMeterComponent (juce::String meterTitle)
        : title (std::move (meterTitle))
    {
    }

    float VUMeterComponent::dbToNormalized (float db) noexcept
    {
        const float safeDb = std::isfinite (db) ? std::clamp (db, kMinScaleDb, kMaxScaleDb) : kMinScaleDb;
        const float lin    = std::pow (10.0f, safeDb / 20.0f);
        const float linMin = std::pow (10.0f, kMinScaleDb / 20.0f);
        const float linMax = std::pow (10.0f, kMaxScaleDb / 20.0f);
        return std::clamp ((lin - linMin) / (linMax - linMin), 0.0f, 1.0f);
    }

    float VUMeterComponent::normalizedToAngleRad (float norm) noexcept
    {
        const float deg = -kMaxArcDeg + std::clamp (norm, 0.0f, 1.0f) * (2.0f * kMaxArcDeg);
        return deg * kDegToRad;
    }

    void VUMeterComponent::setLevels (float vuLeftDb, float vuRightDb, float peakDb) noexcept
    {
        const float safeL = std::isfinite (vuLeftDb)  ? std::clamp (vuLeftDb,  -60.0f, 6.0f) : -60.0f;
        const float safeR = std::isfinite (vuRightDb) ? std::clamp (vuRightDb, -60.0f, 6.0f) : -60.0f;
        const float safeP = std::isfinite (peakDb)    ? std::clamp (peakDb,   -120.0f, 12.0f) : -120.0f;

        // Light visual damping on top of DSP VU ballistics
        constexpr float kSmooth = 0.45f;
        const float nextL = displayLeftDb  + kSmooth * (safeL - displayLeftDb);
        const float nextR = displayRightDb + kSmooth * (safeR - displayRightDb);
        const float nextLed = (safeP >= -0.5f) ? 1.0f : (peakLedAlpha * 0.84f);

        const bool changed = std::abs (nextL - displayLeftDb) > 0.02f
                          || std::abs (nextR - displayRightDb) > 0.02f
                          || std::abs (nextLed - peakLedAlpha) > 0.02f
                          || std::abs (safeP - displayPeakDb) > 0.1f;

        displayLeftDb  = nextL;
        displayRightDb = nextR;
        displayPeakDb  = safeP;
        peakLedAlpha   = (nextLed < 0.02f) ? 0.0f : nextLed;

        if (changed)
            repaint();
    }

    void VUMeterComponent::drawNeedle (juce::Graphics& g,
                                       float pivotX, float pivotY,
                                       float radius,
                                       float normValue,
                                       juce::Colour colour,
                                       float thickness) const
    {
        const float ang = normalizedToAngleRad (normValue);
        const float nx = std::sin (ang);
        const float ny = -std::cos (ang);

        // Subtle needle shadow
        g.setColour (juce::Colours::black.withAlpha (0.20f));
        g.drawLine (pivotX + 1.5f, pivotY + 1.5f,
                    pivotX + nx * radius + 1.5f, pivotY + ny * radius + 1.5f,
                    thickness + 0.4f);

        g.setColour (colour);
        g.drawLine (pivotX, pivotY, pivotX + nx * radius, pivotY + ny * radius, thickness);
    }

    void VUMeterComponent::paint (juce::Graphics& g)
    {
        const auto outer = getLocalBounds().toFloat();

        // Outer metallic bezel
        g.setColour (juce::Colour (Palette::bezelDark));
        g.fillRoundedRectangle (outer, 6.0f);
        g.setColour (juce::Colour (Palette::bayBorder));
        g.drawRoundedRectangle (outer.reduced (0.5f), 6.0f, 1.0f);

        // Illuminated cream meter face
        const auto face = outer.reduced (8.0f);
        juce::ColourGradient faceGrad (juce::Colour (Palette::vuFaceLight), face.getCentreX(), face.getY() + 12.0f,
                                       juce::Colour (Palette::vuFaceEdge),  face.getCentreX(), face.getBottom(), true);
        g.setGradientFill (faceGrad);
        g.fillRoundedRectangle (face, 4.0f);

        g.saveState();
        g.reduceClipRegion (face.toNearestInt());

        const float pivotX = face.getCentreX();
        const float pivotY = face.getBottom() + face.getHeight() * 0.42f;
        const float scaleR = face.getHeight() * 1.18f;

        const float startAng = normalizedToAngleRad (dbToNormalized (-20.0f));
        const float zeroAng  = normalizedToAngleRad (dbToNormalized (0.0f));
        const float endAng   = normalizedToAngleRad (dbToNormalized (3.0f));

        // Main scale arc
        juce::Path blackArc;
        blackArc.addCentredArc (pivotX, pivotY, scaleR, scaleR, 0.0f, startAng, zeroAng, true);
        g.setColour (juce::Colour (Palette::vuInk));
        g.strokePath (blackArc, juce::PathStrokeType (1.8f));

        // Red overload arc (0 to +3 dB)
        juce::Path redArc;
        redArc.addCentredArc (pivotX, pivotY, scaleR, scaleR, 0.0f, zeroAng, endAng, true);
        g.setColour (juce::Colour (Palette::overloadRed));
        g.strokePath (redArc, juce::PathStrokeType (4.2f));

        // Scale ticks and labels
        constexpr int kMarks[] = { -20, -10, -7, -5, -3, -1, 0, 1, 2, 3 };
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));

        for (const int db : kMarks)
        {
            const float ang = normalizedToAngleRad (dbToNormalized (static_cast<float> (db)));
            const float sx = std::sin (ang);
            const float sy = -std::cos (ang);
            const bool isRed = (db >= 0);

            g.setColour (juce::Colour (isRed ? Palette::overloadRed : Palette::vuInk));
            g.drawLine (pivotX + sx * (scaleR - 7.0f), pivotY + sy * (scaleR - 7.0f),
                        pivotX + sx * (scaleR + 2.0f), pivotY + sy * (scaleR + 2.0f),
                        isRed ? 1.8f : 1.3f);

            const float lx = pivotX + sx * (scaleR - 18.0f);
            const float ly = pivotY + sy * (scaleR - 18.0f);
            const juce::String txt = (db > 0) ? ("+" + juce::String (db)) : juce::String (db);
            g.drawText (txt,
                        static_cast<int> (lx - 13.0f), static_cast<int> (ly - 6.0f), 26, 12,
                        juce::Justification::centred, false);
        }

        // Meter title and live peak readout
        g.setColour (juce::Colour (Palette::vuInk).withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (title,
                    static_cast<int> (face.getX() + 10.0f), static_cast<int> (face.getY() + 6.0f),
                    120, 16, juce::Justification::centredLeft, false);

        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText ("VU",
                    static_cast<int> (face.getCentreX() - 20.0f), static_cast<int> (face.getBottom() - 24.0f),
                    40, 14, juce::Justification::centred, false);

        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
        const juce::String pkText = (displayPeakDb <= -90.0f)
            ? "PK ---"
            : ("PK " + juce::String (displayPeakDb, 1) + " dB");
        g.setColour (juce::Colour (displayPeakDb >= -0.5f ? Palette::overloadRed : Palette::vuInk).withAlpha (0.8f));
        g.drawText (pkText,
                    static_cast<int> (face.getRight() - 94.0f), static_cast<int> (face.getBottom() - 22.0f),
                    72, 14, juce::Justification::centredRight, false);

        // Peak LED indicator
        const float ledCx = face.getRight() - 15.0f;
        const float ledCy = face.getBottom() - 15.0f;
        g.setColour (juce::Colour (0xFF3E2623));
        g.fillEllipse (ledCx - 4.0f, ledCy - 4.0f, 8.0f, 8.0f);
        if (peakLedAlpha > 0.01f)
        {
            g.setColour (juce::Colour (Palette::overloadRed).withAlpha (peakLedAlpha));
            g.fillEllipse (ledCx - 4.0f, ledCy - 4.0f, 8.0f, 8.0f);
            g.setColour (juce::Colour (Palette::overloadRed).withAlpha (peakLedAlpha * 0.35f));
            g.fillEllipse (ledCx - 7.5f, ledCy - 7.5f, 15.0f, 15.0f);
        }

        // Dual L/R needles (muted amber-brass for Right, dark ink for Left)
        drawNeedle (g, pivotX, pivotY, scaleR + 4.0f, dbToNormalized (displayRightDb),
                    juce::Colour (0xFF8C5B20).withAlpha (0.72f), 1.4f);
        drawNeedle (g, pivotX, pivotY, scaleR + 4.0f, dbToNormalized (displayLeftDb),
                    juce::Colour (Palette::vuInk), 1.8f);

        // Inner glass reflection
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.16f), face.getX(), face.getY(),
                                    juce::Colours::transparentWhite, face.getX(), face.getY() + face.getHeight() * 0.45f, false);
        g.setGradientFill (gloss);
        g.fillRect (face.withHeight (face.getHeight() * 0.45f));

        // Pivot cap shade
        g.setColour (juce::Colour (Palette::bezelDark));
        g.fillRoundedRectangle (face.getCentreX() - 28.0f, face.getBottom() - 8.0f, 56.0f, 14.0f, 6.0f);

        g.restoreState();

        g.setColour (juce::Colour (Palette::vuInk).withAlpha (0.45f));
        g.drawRoundedRectangle (face, 4.0f, 1.0f);
    }
}
