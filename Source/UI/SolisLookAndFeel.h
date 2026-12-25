#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Solis::UI
{
    namespace Palette
    {
        inline constexpr juce::uint32 chassisTop    = 0xFF2B2E33;
        inline constexpr juce::uint32 chassisBottom = 0xFF1E2024;
        inline constexpr juce::uint32 bayBg         = 0xFF24272B;
        inline constexpr juce::uint32 bayBorder     = 0xFF3A3F47;
        inline constexpr juce::uint32 bezelDark     = 0xFF131518;
        inline constexpr juce::uint32 headerBg      = 0xFF191B1F;

        inline constexpr juce::uint32 silkCream     = 0xFFE6DEC8;
        inline constexpr juce::uint32 silkMuted     = 0xFF9EA09B;
        inline constexpr juce::uint32 brassAccent   = 0xFFD4A656;
        inline constexpr juce::uint32 amberGlow     = 0xFFFFBA49;
        inline constexpr juce::uint32 vuFaceLight   = 0xFFF3E2B8;
        inline constexpr juce::uint32 vuFaceEdge    = 0xFFD1B37A;
        inline constexpr juce::uint32 vuInk         = 0xFF1F1B16;
        inline constexpr juce::uint32 overloadRed   = 0xFFC83E37;
        inline constexpr juce::uint32 activeGreen   = 0xFF4CA86B;
        inline constexpr juce::uint32 bypassRed     = 0xFFD15149;
    }

    class SolisLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        SolisLookAndFeel();

        void drawRotarySlider (juce::Graphics& g,
                               int x, int y, int width, int height,
                               float sliderPosProportional,
                               float rotaryStartAngle,
                               float rotaryEndAngle,
                               juce::Slider& slider) override;

        void drawLinearSlider (juce::Graphics& g,
                               int x, int y, int width, int height,
                               float sliderPos,
                               float minSliderPos,
                               float maxSliderPos,
                               juce::Slider::SliderStyle style,
                               juce::Slider& slider) override;

        void drawComboBox (juce::Graphics& g,
                           int width, int height,
                           bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH,
                           juce::ComboBox& box) override;

        juce::Font getComboBoxFont (juce::ComboBox& box) override;
        void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

        void drawButtonBackground (juce::Graphics& g,
                                   juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;

        void drawToggleButton (juce::Graphics& g,
                               juce::ToggleButton& button,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SolisLookAndFeel)
    };
}
