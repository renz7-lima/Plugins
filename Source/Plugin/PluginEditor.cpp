#include "Plugin/PluginEditor.h"

SolisAudioProcessorEditor::SolisAudioProcessorEditor (SolisAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor)
{
    setSize (960, 560);
}

void SolisAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.fillAll (juce::Colour (0xff141414));

    const auto card = bounds.reduced (24.0f);
    g.setColour (juce::Colour (0xff1c1c1c));
    g.fillRoundedRectangle (card, 12.0f);

    g.setColour (juce::Colour (0xff2c2c2c));
    g.drawRoundedRectangle (card, 12.0f, 1.0f);

    auto area = card.reduced (32.0f);

    // Header placeholder con paleta Kronoson Solis
    g.setColour (juce::Colour (0xff9a9a9a));
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText ("KRONOSON",
                area.removeFromTop (24.0f),
                juce::Justification::centred,
                false);

    g.setColour (juce::Colour (0xfff2f2f2));
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 44.0f, juce::Font::plain)));
    g.drawText ("Solis",
                area.removeFromTop (56.0f),
                juce::Justification::centred,
                false);

    area.removeFromTop (20.0f);

    g.setColour (juce::Colour (0xffe89b3c));
    g.setFont (juce::Font (juce::FontOptions (15.0f)));
    g.drawText ("Fase 0 - Esqueleto y Passthrough",
                area.removeFromTop (28.0f),
                juce::Justification::centred,
                false);

    const auto paramCount = audioProcessor.getParameters().size();
    g.setColour (juce::Colour (0xffb0b0b0));
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText (juce::String (paramCount) + " parametros APVTS registrados | 32/64-bit",
                area.removeFromTop (24.0f),
                juce::Justification::centred,
                false);
}

void SolisAudioProcessorEditor::resized()
{
}
