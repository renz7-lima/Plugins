#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Solis::UI
{
    class VUMeterComponent final : public juce::Component
    {
    public:
        explicit VUMeterComponent (juce::String meterTitle);

        void setLevels (float vuLeftDb, float vuRightDb, float peakDb) noexcept;
        void paint (juce::Graphics& g) override;

    private:
        static float dbToNormalized (float db) noexcept;
        static float normalizedToAngleRad (float norm) noexcept;
        void drawNeedle (juce::Graphics& g,
                         float pivotX, float pivotY,
                         float radius,
                         float normValue,
                         juce::Colour colour,
                         float thickness) const;

        juce::String title;
        float displayLeftDb  = -26.0f;
        float displayRightDb = -26.0f;
        float displayPeakDb  = -60.0f;
        float peakLedAlpha   = 0.0f;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VUMeterComponent)
    };
}
