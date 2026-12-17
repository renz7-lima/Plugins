#include "PluginEditor.h"

// ==============================================================================
// DIBUJO PERSONALIZADO DE PERILLAS Y PALANCAS TELEFUNKEN / KRONOSON V76
// ==============================================================================
void V76LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, const float rotaryStartAngle,
                                       const float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Sombra realista proyectada sobre el panel
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 4.0f, radius * 2.0f, radius * 2.0f);

    int knobType = slider.getProperties().getWithDefault ("knobType", 0);

    if (knobType == 0)
    {
        // --- 1. PERILLA BLANCA CLÁSICA (LEVEL) ---
        g.setColour (juce::Colour (0xff222222));
        for (int i = 0; i <= 10; ++i)
        {
            float tickAngle = rotaryStartAngle + (i / 10.0f) * (rotaryEndAngle - rotaryStartAngle);
            auto p1 = centre.getPointOnCircumference (radius + 2.0f, tickAngle);
            auto p2 = centre.getPointOnCircumference (radius + 6.0f, tickAngle);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, (i % 5 == 0) ? 1.8f : 1.0f);
        }

        juce::ColourGradient whiteGrad (juce::Colour (0xfff7f6f0), centre.x - radius * 0.4f, centre.y - radius * 0.4f,
                                        juce::Colour (0xffd2cfc4), centre.x + radius * 0.6f, centre.y + radius * 0.6f, false);
        g.setGradientFill (whiteGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (juce::Colour (0xff9a968b));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

        // Línea indicadora negra grabada
        auto pStart = centre.getPointOnCircumference (radius * 0.25f, angle);
        auto pEnd   = centre.getPointOnCircumference (radius * 0.92f, angle);
        g.setColour (juce::Colour (0xff1a1a1a));
        g.drawLine (pStart.x, pStart.y, pEnd.x, pEnd.y, 2.5f);
    }
    else if (knobType == 1)
    {
        // --- 2. PERILLA METÁLICA RANURADA (VERSTÄRKUNG) ---
        juce::ColourGradient metalGrad (juce::Colour (0xffd8d5c8), centre.x - radius, centre.y - radius,
                                        juce::Colour (0xff78756a), centre.x + radius, centre.y + radius, false);
        g.setGradientFill (metalGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (juce::Colour (0xff3a3832));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

        // Ranura de tornillo central
        auto p1 = centre.getPointOnCircumference (radius * 0.85f, angle);
        auto p2 = centre.getPointOnCircumference (radius * 0.85f, angle + juce::MathConstants<float>::pi);
        g.setColour (juce::Colour (0xff2b2925));
        g.drawLine (p1.x, p1.y, p2.x, p2.y, 3.2f);
    }
    else
    {
        // --- 3. SELECTORES ESTRIADOS DE BAQUELITA NEGRA (FILTROS) ---
        g.setColour (juce::Colour (0xff181818));
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Estrías alrededor del borde
        g.setColour (juce::Colour (0xff353535));
        for (int i = 0; i < 16; ++i)
        {
            float fluteAngle = angle + (i * juce::MathConstants<float>::twoPi / 16.0f);
            auto p1 = centre.getPointOnCircumference (radius * 0.72f, fluteAngle);
            auto p2 = centre.getPointOnCircumference (radius * 0.98f, fluteAngle);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, 1.5f);
        }

        // Centro metálico
        g.setColour (juce::Colour (0xff505050));
        g.fillEllipse (centre.x - radius * 0.35f, centre.y - radius * 0.35f, radius * 0.7f, radius * 0.7f);

        // Punto blanco indicador
        auto dot = centre.getPointOnCircumference (radius * 0.65f, angle);
        g.setColour (juce::Colours::white);
        g.fillEllipse (dot.x - 2.2f, dot.y - 2.2f, 4.4f, 4.4f);
    }
}

void V76LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                       bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    auto switchBox = bounds.removeFromLeft (28.0f).withSizeKeepingCentre (22.0f, 22.0f);
    auto centre = switchBox.getCentre();

    // Base hexagonal metálica del interruptor
    g.setColour (juce::Colour (0xff4a4a4a));
    g.fillEllipse (switchBox);
    g.setColour (juce::Colour (0xffb0b0b0));
    g.drawEllipse (switchBox.reduced (1.5f), 2.0f);

    // Hueco interior negro
    g.setColour (juce::Colour (0xff121212));
    g.fillEllipse (switchBox.reduced (5.5f));

    // Palanca cromada (arriba = ON, abajo = OFF)
    bool isOn = button.getToggleState();
    float leverY = isOn ? (centre.y - 8.0f) : (centre.y + 8.0f);

    g.setColour (juce::Colour (0xffe5e5e5));
    g.drawLine (centre.x, centre.y, centre.x, leverY, 3.8f);
    g.fillEllipse (centre.x - 3.0f, leverY - 3.0f, 6.0f, 6.0f);

    // LED piloto ámbar discreto cuando está activo
    if (isOn)
    {
        g.setColour (juce::Colour (0xffffaa00));
        g.fillEllipse (switchBox.getRight() + 3.0f, centre.y - 2.5f, 5.0f, 5.0f);
    }

    // Texto grabado estilo alemán
    g.setColour (juce::Colour (0xff2a2a2a));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (button.getButtonText(), (int) switchBox.getRight() + 12, 0,
                (int) bounds.getWidth() - 12, button.getHeight(), juce::Justification::centredLeft);
}

// ==============================================================================
// EDITOR PRINCIPAL DEL CHASIS KRONOSON V76
// ==============================================================================
SaturadorAudioProcessorEditor::SaturadorAudioProcessorEditor (SaturadorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&v76LookAndFeel);

    // 1. Perilla blanca LEVEL
    levelSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    levelSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    levelSlider.getProperties().set ("knobType", 0);
    addAndMakeVisible (levelSlider);

    // 2. Perilla ranurada Verstärkung (Ganancia)
    gainSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    gainSlider.getProperties().set ("knobType", 1);
    addAndMakeVisible (gainSlider);

    // 3. Selector discreto High Cut (Gerade / 3 kHz)
    hiCutSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    hiCutSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    hiCutSlider.setRotaryParameters (juce::MathConstants<float>::pi * 1.75f, juce::MathConstants<float>::pi * 2.25f, true);
    hiCutSlider.getProperties().set ("knobType", 2);
    addAndMakeVisible (hiCutSlider);

    // 4. Selector discreto Low Cut (Gerade / 80 Hz / 300 Hz / 80+300 Hz)
    loCutSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    loCutSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    loCutSlider.setRotaryParameters (juce::MathConstants<float>::pi * 1.65f, juce::MathConstants<float>::pi * 2.35f, true);
    loCutSlider.getProperties().set ("knobType", 2);
    addAndMakeVisible (loCutSlider);

    // 5. Palancas izquierdas
    addAndMakeVisible (bypassToggle);
    addAndMakeVisible (micToggle);
    addAndMakeVisible (padToggle);
    addAndMakeVisible (phaseToggle);

    // Conectar parámetros
    gainAtt   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "GAIN", gainSlider);
    levelAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "LEVEL", levelSlider);
    hiCutAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "HI_CUT", hiCutSlider);
    loCutAtt  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "LO_CUT", loCutSlider);

    bypassAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "BYPASS", bypassToggle);
    micAtt    = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "MIC_MODE", micToggle);
    padAtt    = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "PAD", padToggle);
    phaseAtt  = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "PHASE", phaseToggle);

    setSize (520, 440);
}

SaturadorAudioProcessorEditor::~SaturadorAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void SaturadorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1a1a)); // Fondo neutro alrededor del asa

    // --- 1. ASA DE CUERO MARRÓN SUPERIOR CON COSTURAS BLANCAS ---
    auto handleArea = juce::Rectangle<float> (145.0f, 8.0f, 230.0f, 46.0f);
    juce::Path leatherStrap;
    leatherStrap.startNewSubPath (handleArea.getX() + 18.0f, handleArea.getBottom());
    leatherStrap.quadraticTo (handleArea.getCentreX(), handleArea.getY(), handleArea.getRight() - 18.0f, handleArea.getBottom());

    g.setColour (juce::Colour (0xff4a2e1b));
    g.strokePath (leatherStrap, juce::PathStrokeType (16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

    // Costura blanca punteada
    g.setColour (juce::Colour (0xffe8e4d8));
    float dashes[] = { 4.0f, 4.0f };
    juce::Path dashedStitch;
    juce::PathStrokeType (1.2f).createDashedStroke (dashedStitch, leatherStrap, dashes, 2);
    g.strokePath (dashedStitch, juce::PathStrokeType (1.2f));

    // Herrajes cromados del asa
    g.setColour (juce::Colour (0xffcccccc));
    g.fillRoundedRectangle (handleArea.getX() + 6.0f, handleArea.getBottom() - 7.0f, 24.0f, 8.0f, 2.0f);
    g.fillRoundedRectangle (handleArea.getRight() - 30.0f, handleArea.getBottom() - 7.0f, 24.0f, 8.0f, 2.0f);

    // --- 2. CAJA DE MADERA CLARA (ROBLE / ABEDUL) ---
    auto woodBox = juce::Rectangle<float> (16.0f, 48.0f, (float) getWidth() - 32.0f, (float) getHeight() - 58.0f);
    juce::ColourGradient woodGrad (juce::Colour (0xffe3c898), woodBox.getX(), woodBox.getY(),
                                   juce::Colour (0xffcfa972), woodBox.getRight(), woodBox.getBottom(), false);
    g.setGradientFill (woodGrad);
    g.fillRoundedRectangle (woodBox, 4.0f);

    // Vetas sutiles de madera
    g.setColour (juce::Colour (0xffb88e58).withAlpha (0.25f));
    for (float y = woodBox.getY() + 6.0f; y < woodBox.getBottom() - 6.0f; y += 9.0f)
        g.drawLine (woodBox.getX() + 2.0f, y, woodBox.getRight() - 2.0f, y, 1.0f);

    // --- 3. PLACA FRONTAL DE ALUMINIO ANODIZADO ---
    auto metalFace = woodBox.reduced (16.0f);
    juce::ColourGradient alumGrad (juce::Colour (0xffd6d8d7), metalFace.getX(), metalFace.getY(),
                                   juce::Colour (0xffb4b7b5), metalFace.getRight(), metalFace.getBottom(), false);
    g.setGradientFill (alumGrad);
    g.fillRect (metalFace);
    g.setColour (juce::Colour (0xff6e706f));
    g.drawRect (metalFace, 1.5f);

    // Tornillos metálicos perimetrales
    auto drawScrew = [&g](float cx, float cy)
    {
        g.setColour (juce::Colour (0xff555555));
        g.fillEllipse (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xffe0e0e0));
        g.fillEllipse (cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
        g.setColour (juce::Colour (0xff333333));
        g.drawLine (cx - 2.5f, cy - 2.5f, cx + 2.5f, cy + 2.5f, 1.2f);
    };

    drawScrew (metalFace.getX() + 12.0f, metalFace.getY() + 12.0f);
    drawScrew (metalFace.getCentreX(),    metalFace.getY() + 12.0f);
    drawScrew (metalFace.getRight() - 12.0f, metalFace.getY() + 12.0f);
    drawScrew (metalFace.getX() + 12.0f, metalFace.getBottom() - 12.0f);
    drawScrew (metalFace.getCentreX(),    metalFace.getBottom() - 12.0f);
    drawScrew (metalFace.getRight() - 12.0f, metalFace.getBottom() - 12.0f);

    // --- 4. LOGO DE MARCA: KRONOSON ---
    g.setColour (juce::Colour (0xff1f2428));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("KRONOSON", (int) metalFace.getRight() - 165, (int) metalFace.getY() + 16, 110, 20, juce::Justification::right);

    g.setColour (juce::Colour (0xff2b6cb0));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("audio", (int) metalFace.getRight() - 52, (int) metalFace.getY() + 16, 45, 20, juce::Justification::left);

    // Etiqueta de la perilla blanca LEVEL
    g.setColour (juce::Colour (0xff2a2a2a));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("LEVEL", 65, 345, 80, 18, juce::Justification::centred);

    // --- 5. MÓDULO CENTRAL HUNDIDO (ESTILO TELEFUNKEN V76) ---
    auto moduleBox = juce::Rectangle<float> (205.0f, 108.0f, 250.0f, 285.0f);
    g.setColour (juce::Colour (0xff9b9a8e));
    g.fillRect (moduleBox);
    g.setColour (juce::Colour (0xff525149));
    g.drawRect (moduleBox, 2.0f);

    // Pestillo metálico vertical izquierdo del módulo V76
    auto latchBox = juce::Rectangle<float> (222.0f, 125.0f, 42.0f, 165.0f);
    g.setColour (juce::Colour (0xff5a5952));
    g.fillRect (latchBox);
    juce::ColourGradient latchMetal (juce::Colour (0xffc2c1b8), latchBox.getX(), latchBox.getY(),
                                     juce::Colour (0xff8a8980), latchBox.getRight(), latchBox.getBottom(), false);
    g.setGradientFill (latchMetal);
    g.fillRect (latchBox.reduced (6.0f, 12.0f));

    // Etiquetas alemanas grabadas en el módulo V76
    g.setColour (juce::Colour (0xff1c1c1a));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("Verstarkung", 295, 130, 110, 16, juce::Justification::centred);
    g.drawText ("dB", 300, 168, 30, 14, juce::Justification::centred);

    // Etiquetas selector superior (Gerade / 3 kHz)
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("Gerade", 325, 202, 48, 14, juce::Justification::right);
    g.drawText ("3kHz",   382, 202, 42, 14, juce::Justification::left);

    // Etiquetas selector inferior (Gerade / 80Hz / 300Hz / 80+300Hz)
    g.drawText ("Gerade",   305, 295, 45, 14, juce::Justification::right);
    g.drawText ("80Hz",     332, 272, 40, 14, juce::Justification::right);
    g.drawText ("300Hz",    382, 272, 45, 14, juce::Justification::left);
    g.drawText ("80+300Hz", 398, 295, 55, 14, juce::Justification::left);

    // Grabado inferior histórico: V76 Nr. 112
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("V76", 220, 345, 220, 18, juce::Justification::centred);
    g.setFont (juce::FontOptions (12.0f, juce::Font::plain));
    g.drawText ("Nr. 112", 220, 362, 220, 16, juce::Justification::centred);
}

void SaturadorAudioProcessorEditor::resized()
{
    // 4 Interruptores de palanca en la columna izquierda
    bypassToggle.setBounds (65, 115, 120, 28);
    micToggle.setBounds    (65, 150, 120, 28);
    padToggle.setBounds    (65, 185, 120, 28);
    phaseToggle.setBounds  (65, 220, 120, 28);

    // Perilla blanca LEVEL abajo a la izquierda
    levelSlider.setBounds  (70, 272, 70, 70);

    // Perilla ranurada Verstärkung (Ganancia) arriba en el módulo central
    gainSlider.setBounds   (352, 146, 48, 48);

    // Selectores negros estriados de filtros en el módulo central
    hiCutSlider.setBounds  (352, 218, 48, 48);
    loCutSlider.setBounds  (352, 284, 48, 48);
}
