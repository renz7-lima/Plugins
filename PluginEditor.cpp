#include "PluginEditor.h"

SaturadorAudioProcessorEditor::SaturadorAudioProcessorEditor (SaturadorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto setupKnob = [this](juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
        slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff6b00));
        slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2c2c2c));
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (label);
    };

    setupKnob (driveSlider, driveLabel, "DRIVE");
    setupKnob (toneSlider, toneLabel, "TONO (Hz)");
    setupKnob (outputSlider, outputLabel, "VOLUMEN");

    driveAttachment  = std::make_unique<Attachment> (audioProcessor.apvts, "DRIVE", driveSlider);
    toneAttachment   = std::make_unique<Attachment> (audioProcessor.apvts, "TONE", toneSlider);
    outputAttachment = std::make_unique<Attachment> (audioProcessor.apvts, "OUTPUT", outputSlider);

    setSize (420, 240);
}

void SaturadorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff141414));

    g.setColour (juce::Colour (0xffff6b00));
    g.drawRect (getLocalBounds().reduced (6), 2);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawFittedText ("SATURADOR BASICO", 0, 15, getWidth(), 30, juce::Justification::centred, 1);
}

void SaturadorAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (45);

    int width = area.getWidth() / 3;

    auto driveArea = area.removeFromLeft (width);
    driveLabel.setBounds (driveArea.removeFromTop (25));
    driveSlider.setBounds (driveArea);

    auto toneArea = area.removeFromLeft (width);
    toneLabel.setBounds (toneArea.removeFromTop (25));
    toneSlider.setBounds (toneArea);

    outputLabel.setBounds (area.removeFromTop (25));
    outputSlider.setBounds (area);
}
