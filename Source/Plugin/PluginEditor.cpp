#include "Plugin/PluginEditor.h"

#include <algorithm>

SolisAudioProcessorEditor::SolisAudioProcessorEditor (SolisAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor)
{
    setSize (960, 560);
    startTimerHz (30);
}

SolisAudioProcessorEditor::~SolisAudioProcessorEditor()
{
    stopTimer();
}

void SolisAudioProcessorEditor::timerCallback()
{
    const auto& mb = audioProcessor.getMeterBridge();
    vuInDb      = 0.5f * (mb.vuInLeftDb.load (std::memory_order_relaxed) + mb.vuInRightDb.load (std::memory_order_relaxed));
    vuOutDb     = 0.5f * (mb.vuOutLeftDb.load (std::memory_order_relaxed) + mb.vuOutRightDb.load (std::memory_order_relaxed));
    peakOutDb   = mb.peakOutDb.load (std::memory_order_relaxed);
    osFactor    = mb.activeOsFactor.load (std::memory_order_relaxed);
    latencySamp = mb.latencySamples.load (std::memory_order_relaxed);
    repaint();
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

    auto area = card.reduced (36.0f);

    g.setColour (juce::Colour (0xff9a9a9a));
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText ("KRONOSON", area.removeFromTop (24.0f), juce::Justification::centred, false);

    g.setColour (juce::Colour (0xfff2f2f2));
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 44.0f, juce::Font::plain)));
    g.drawText ("Solis", area.removeFromTop (56.0f), juce::Justification::centred, false);

    area.removeFromTop (16.0f);
    g.setColour (juce::Colour (0xffe89b3c));
    g.setFont (juce::Font (juce::FontOptions (15.0f)));
    g.drawText ("Fase 1 - Core DSP, Oversampling, Dry/Wet, Delta y Metering",
                area.removeFromTop (28.0f), juce::Justification::centred, false);

    area.removeFromTop (32.0f);

    auto drawBar = [&] (const juce::String& label, float db, float minDb, float maxDb)
    {
        auto row = area.removeFromTop (36.0f);
        g.setColour (juce::Colour (0xffc8c8c8));
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawText (label, row.removeFromLeft (110.0f), juce::Justification::centredLeft, false);

        const auto valueText = (db <= minDb + 0.1f) ? "-inf" : juce::String (db, 1) + " dB";
        g.drawText (valueText, row.removeFromRight (90.0f), juce::Justification::centredRight, false);

        const auto barBg = row.reduced (8.0f, 10.0f);
        g.setColour (juce::Colour (0xff262626));
        g.fillRoundedRectangle (barBg, 4.0f);

        const float norm = std::clamp ((db - minDb) / (maxDb - minDb), 0.0f, 1.0f);
        if (norm > 0.0f)
        {
            g.setColour (db >= 0.0f ? juce::Colour (0xffd9534f) : juce::Colour (0xffe89b3c));
            g.fillRoundedRectangle (barBg.withWidth (barBg.getWidth() * norm), 4.0f);
        }
    };

    drawBar ("VU IN",      vuInDb,    -20.0f, 3.0f);
    drawBar ("VU OUT",     vuOutDb,   -20.0f, 3.0f);
    drawBar ("ISP OUT",    peakOutDb, -60.0f, 3.0f);

    area.removeFromTop (28.0f);
    g.setColour (juce::Colour (0xff9a9a9a));
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("Oversampling activo: " + juce::String (osFactor) + "x"
                + "   |   Latencia reportada: " + juce::String (latencySamp) + " samples"
                + "   |   Parametros APVTS: " + juce::String (audioProcessor.getParameters().size()),
                area.removeFromTop (24.0f), juce::Justification::centred, false);
}

void SolisAudioProcessorEditor::resized()
{
}
