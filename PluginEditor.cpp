#include "PluginEditor.h"

// ==============================================================================
// MOTOR DE RENDERIZADO DE CONTROLES ANALÓGICOS REALISTAS (KRONOSON V76)
// ==============================================================================
void V76LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, const float rotaryStartAngle,
                                       const float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (width * 0.08f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Sombra ambiental y direccional proyectada sobre el metal
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - radius + radius * 0.08f, centre.y - radius + radius * 0.14f, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillEllipse (centre.x - radius + radius * 0.16f, centre.y - radius + radius * 0.24f, radius * 2.0f, radius * 2.0f);

    int knobType = slider.getProperties().getWithDefault ("knobType", 0);

    if (knobType == 0)
    {
        // --- 1. PERILLA BLANCA/MARFIL ENVEJECIDA (LEVEL / MIX) ---
        g.setColour (juce::Colour (0xff1e1e1c).withAlpha (0.85f));
        for (int i = 0; i <= 10; ++i)
        {
            float tickAngle = rotaryStartAngle + (i / 10.0f) * (rotaryEndAngle - rotaryStartAngle);
            auto p1 = centre.getPointOnCircumference (radius * 1.03f, tickAngle);
            auto p2 = centre.getPointOnCircumference (radius * 1.14f, tickAngle);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, (i % 5 == 0) ? 1.8f : 1.0f);
        }

        // Cuerpo de baquelita marfil con volumen 3D
        juce::ColourGradient ivoryGrad (juce::Colour (0xfff4f1e6), centre.x - radius * 0.5f, centre.y - radius * 0.5f,
                                        juce::Colour (0xffb8b2a2), centre.x + radius * 0.7f, centre.y + radius * 0.7f, false);
        g.setGradientFill (ivoryGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Bisel interior iluminado (luz superior izquierda)
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.drawEllipse (centre.x - radius + 1.0f, centre.y - radius + 1.0f, (radius - 1.0f) * 2.0f, (radius - 1.0f) * 2.0f, 1.2f);

        // Borde exterior oscuro
        g.setColour (juce::Colour (0xff5c584e));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);

        // Depresión central sutil
        g.setColour (juce::Colour (0xffd8d3c5).withAlpha (0.5f));
        g.fillEllipse (centre.x - radius * 0.55f, centre.y - radius * 0.55f, radius * 1.1f, radius * 1.1f);

        // Línea indicadora grabada profunda
        auto pStart = centre.getPointOnCircumference (radius * 0.22f, angle);
        auto pEnd   = centre.getPointOnCircumference (radius * 0.94f, angle);
        g.setColour (juce::Colour (0xff141414));
        g.drawLine (pStart.x, pStart.y, pEnd.x, pEnd.y, juce::jmax (2.0f, radius * 0.08f));
    }
    else if (knobType == 1)
    {
        // --- 2. PERILLA METÁLICA RANURADA DE LATÓN/ACERO (VERSTÄRKUNG) ---
        juce::ColourGradient brassGrad (juce::Colour (0xffded9c8), centre.x - radius * 0.6f, centre.y - radius * 0.6f,
                                        juce::Colour (0xff5e5b50), centre.x + radius * 0.7f, centre.y + radius * 0.7f, false);
        g.setGradientFill (brassGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Anillo exterior metálico
        g.setColour (juce::Colour (0xff2b2924));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.drawEllipse (centre.x - radius + 1.2f, centre.y - radius + 1.2f, (radius - 1.2f) * 2.0f, (radius - 1.2f) * 2.0f, 1.0f);

        // Ranura profunda de tornillo con brillo en el borde
        auto p1 = centre.getPointOnCircumference (radius * 0.88f, angle);
        auto p2 = centre.getPointOnCircumference (radius * 0.88f, angle + juce::MathConstants<float>::pi);
        g.setColour (juce::Colour (0xff1a1916));
        g.drawLine (p1.x, p1.y, p2.x, p2.y, juce::jmax (2.5f, radius * 0.14f));
        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.drawLine (p1.x + 1.0f, p1.y + 1.0f, p2.x + 1.0f, p2.y + 1.0f, 1.0f);
    }
    else
    {
        // --- 3. SELECTORES DE BAQUELITA NEGRA ESTRIADA (FILTROS) ---
        juce::ColourGradient bakeliteGrad (juce::Colour (0xff2e2e2e), centre.x - radius * 0.5f, centre.y - radius * 0.5f,
                                           juce::Colour (0xff0c0c0c), centre.x + radius * 0.7f, centre.y + radius * 0.7f, false);
        g.setGradientFill (bakeliteGrad);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Estrías físicas con luz y sombra
        for (int i = 0; i < 18; ++i)
        {
            float fluteAngle = angle + (i * juce::MathConstants<float>::twoPi / 18.0f);
            auto p1 = centre.getPointOnCircumference (radius * 0.68f, fluteAngle);
            auto p2 = centre.getPointOnCircumference (radius * 0.98f, fluteAngle);
            g.setColour (juce::Colour (0xff424242));
            g.drawLine (p1.x, p1.y, p2.x, p2.y, 1.4f);
        }

        // Centro metálico hundido
        juce::ColourGradient capGrad (juce::Colour (0xff666666), centre.x - radius * 0.2f, centre.y - radius * 0.2f,
                                      juce::Colour (0xff262626), centre.x + radius * 0.3f, centre.y + radius * 0.3f, false);
        g.setGradientFill (capGrad);
        g.fillEllipse (centre.x - radius * 0.38f, centre.y - radius * 0.38f, radius * 0.76f, radius * 0.76f);

        // Punto blanco marfil indicador
        auto dot = centre.getPointOnCircumference (radius * 0.65f, angle);
        g.setColour (juce::Colour (0xfff2efe4));
        g.fillEllipse (dot.x - radius * 0.09f, dot.y - radius * 0.09f, radius * 0.18f, radius * 0.18f);
    }
}

void V76LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                       bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    float h = bounds.getHeight();
    auto switchBox = bounds.removeFromLeft (h * 1.1f).withSizeKeepingCentre (h * 0.85f, h * 0.85f);
    auto centre = switchBox.getCentre();
    float r = switchBox.getWidth() / 2.0f;

    // Sombra de la tuerca hexagonal sobre el aluminio
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (centre.x - r + 1.5f, centre.y - r + 2.5f, r * 2.0f, r * 2.0f);

    // Tuerca metálica cromada
    juce::ColourGradient nutGrad (juce::Colour (0xffe0e0e0), centre.x - r, centre.y - r,
                                  juce::Colour (0xff595959), centre.x + r, centre.y + r, false);
    g.setGradientFill (nutGrad);
    g.fillEllipse (switchBox);

    g.setColour (juce::Colour (0xff2a2a2a));
    g.drawEllipse (switchBox, 1.0f);

    // Cavidad interna negra
    g.setColour (juce::Colour (0xff0d0d0d));
    g.fillEllipse (switchBox.reduced (r * 0.45f));

    // Palanca cónica cromada con reflejo
    bool isOn = button.getToggleState();
    float leverY = isOn ? (centre.y - r * 0.85f) : (centre.y + r * 0.85f);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawLine (centre.x + 1.5f, centre.y + 1.5f, centre.x + 1.5f, leverY + 1.5f, r * 0.34f);

    g.setColour (juce::Colour (0xffdcdcdc));
    g.drawLine (centre.x, centre.y, centre.x, leverY, r * 0.32f);
    g.setColour (juce::Colours::white);
    g.drawLine (centre.x - 0.8f, centre.y, centre.x - 0.8f, leverY, r * 0.12f);

    // Punta redondeada de la palanca
    g.setColour (juce::Colour (0xffeaeaea));
    g.fillEllipse (centre.x - r * 0.22f, leverY - r * 0.22f, r * 0.44f, r * 0.44f);

    // Joya piloto ámbar cálida tipo válvula
    if (isOn)
    {
        float ledX = switchBox.getRight() + 3.0f;
        g.setColour (juce::Colour (0xffff8800).withAlpha (0.35f));
        g.fillEllipse (ledX - 3.0f, centre.y - 5.5f, 11.0f, 11.0f);
        g.setColour (juce::Colour (0xffffb700));
        g.fillEllipse (ledX, centre.y - 2.5f, 5.0f, 5.0f);
    }

    // Serigrafía industrial desgastada
    g.setColour (juce::Colour (0xff222220));
    g.setFont (juce::FontOptions (h * 0.44f, juce::Font::bold));
    g.drawText (button.getButtonText(), (int) switchBox.getRight() + 12, 0,
                (int) bounds.getWidth() - 12, (int) h, juce::Justification::centredLeft);
}

// ==============================================================================
// EDITOR PRINCIPAL REDIMENSIONABLE CON TEXTURAS PROCEDURALES REALISTAS
// ==============================================================================
SaturadorAudioProcessorEditor::SaturadorAudioProcessorEditor (SaturadorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&v76LookAndFeel);

    auto initKnob = [this](juce::Slider& s, int type)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.getProperties().set ("knobType", type);
        addAndMakeVisible (s);
    };

    initKnob (levelSlider, 0);
    initKnob (mixSlider,   0);
    initKnob (gainSlider,  1);
    initKnob (hiCutSlider, 2);
    initKnob (loCutSlider, 2);

    hiCutSlider.setRotaryParameters (juce::MathConstants<float>::pi * 1.75f, juce::MathConstants<float>::pi * 2.25f, true);
    loCutSlider.setRotaryParameters (juce::MathConstants<float>::pi * 1.65f, juce::MathConstants<float>::pi * 2.35f, true);

    addAndMakeVisible (bypassToggle);
    addAndMakeVisible (micToggle);
    addAndMakeVisible (padToggle);
    addAndMakeVisible (phaseToggle);
    addAndMakeVisible (autoGainToggle);

    gainAtt     = std::make_unique<SliderAttachment> (audioProcessor.apvts, "GAIN", gainSlider);
    levelAtt    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "LEVEL", levelSlider);
    mixAtt      = std::make_unique<SliderAttachment> (audioProcessor.apvts, "MIX", mixSlider);
    hiCutAtt    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "HI_CUT", hiCutSlider);
    loCutAtt    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "LO_CUT", loCutSlider);

    bypassAtt   = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "BYPASS", bypassToggle);
    micAtt      = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "MIC_MODE", micToggle);
    padAtt      = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "PAD", padToggle);
    phaseAtt    = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "PHASE", phaseToggle);
    autoGainAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "AUTO_GAIN", autoGainToggle);

    // Habilitar ventana redimensionable manteniendo proporción exacta (560 x 420)
    setResizable (true, true);
    setResizeLimits (440, 330, 1120, 840);
    getConstrainer()->setFixedAspectRatio (560.0 / 420.0);

    setSize (560, 420);
}

SaturadorAudioProcessorEditor::~SaturadorAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void SaturadorAudioProcessorEditor::generateHardwareTexture (int w, int h)
{
    if (w <= 0 || h <= 0) return;

    cachedBackground = juce::Image (juce::Image::RGB, w, h, true);
    juce::Graphics g (cachedBackground);
    juce::Random rng (761954); // Semilla fija para textura consistente

    float scale = w / 560.0f;

    // 1. GABINETE DE MADERA MACIZA CON TEXTURA ORGÁNICA
    juce::ColourGradient woodBase (juce::Colour (0xffd8b884), 0.0f, 0.0f,
                                   juce::Colour (0xffb68e56), (float) w, (float) h, false);
    g.setGradientFill (woodBase);
    g.fillAll();

    // Vetas y porosidad de la madera
    for (int y = 0; y < h; ++y)
    {
        float wave = std::sin (y * 0.08f) * 8.0f;
        float alpha = rng.nextFloat() * 0.14f;
        g.setColour ((rng.nextBool() ? juce::Colour (0xff6e4c23) : juce::Colour (0xfff0d6a8)).withAlpha (alpha));
        g.drawLine (0.0f, (float) y, (float) w, (float) y + wave * 0.2f, 1.0f);
    }

    // Bisel exterior de la madera
    g.setColour (juce::Colour (0xff4a3216));
    g.drawRect (0, 0, w, h, (int) juce::jmax (2.0f, 2.0f * scale));

    // Sombra interior que proyecta el marco de madera sobre el metal
    auto metalRect = juce::Rectangle<float> (18.0f * scale, 18.0f * scale, w - 36.0f * scale, h - 36.0f * scale);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRect (metalRect.expanded (2.0f * scale), 3.0f * scale);

    // 2. PLACA FRONTAL DE ALUMINIO ANODIZADO CEPILLADO
    juce::ColourGradient alumBase (juce::Colour (0xffcfd2d0), metalRect.getX(), metalRect.getY(),
                                   juce::Colour (0xffa3a7a5), metalRect.getRight(), metalRect.getBottom(), false);
    g.setGradientFill (alumBase);
    g.fillRect (metalRect);

    // Cepillado horizontal realista (miles de micro-líneas)
    int startY = (int) metalRect.getY();
    int endY   = (int) metalRect.getBottom();
    for (int y = startY; y < endY; ++y)
    {
        float lineAlpha = rng.nextFloat() * 0.075f;
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (lineAlpha));
        g.drawHorizontalLine (y, metalRect.getX(), metalRect.getRight());
    }

    // Grano fino metálico y pátina de suciedad sutil en bordes
    for (int i = 0; i < (int) (w * h * 0.06f); ++i)
    {
        float gx = metalRect.getX() + rng.nextFloat() * metalRect.getWidth();
        float gy = metalRect.getY() + rng.nextFloat() * metalRect.getHeight();
        g.setColour ((rng.nextBool() ? juce::Colours::black : juce::Colours::white).withAlpha (0.045f));
        g.fillRect (gx, gy, 1.2f, 1.2f);
    }

    // Pátina oscura alrededor de los bordes interiores del aluminio
    juce::ColourGradient edgeDirt (juce::Colours::transparentBlack, metalRect.getCentreX(), metalRect.getCentreY(),
                                   juce::Colour (0xff2b2925).withAlpha (0.32f), metalRect.getX(), metalRect.getY(), true);
    g.setGradientFill (edgeDirt);
    g.fillRect (metalRect);

    // 3. TORNILLOS INDUSTRIALES CON MANCHA DE ACEITE/USO
    auto drawAgedScrew = [&](float cx, float cy)
    {
        float sr = 5.5f * scale;
        // Halo sutil de suciedad alrededor del tornillo
        g.setColour (juce::Colour (0xff2a2824).withAlpha (0.28f));
        g.fillEllipse (cx - sr * 1.6f, cy - sr * 1.6f, sr * 3.2f, sr * 3.2f);

        g.setColour (juce::Colour (0xff222222));
        g.fillEllipse (cx - sr, cy - sr, sr * 2.0f, sr * 2.0f);

        juce::ColourGradient screwMetal (juce::Colour (0xffe6e6e6), cx - sr * 0.6f, cy - sr * 0.6f,
                                         juce::Colour (0xff666666), cx + sr * 0.7f, cy + sr * 0.7f, false);
        g.setGradientFill (screwMetal);
        g.fillEllipse (cx - sr * 0.85f, cy - sr * 0.85f, sr * 1.7f, sr * 1.7f);

        // Ranura inclinada
        float rot = rng.nextFloat() * 3.14f;
        float dx = std::cos (rot) * sr * 0.7f;
        float dy = std::sin (rot) * sr * 0.7f;
        g.setColour (juce::Colour (0xff1a1a1a));
        g.drawLine (cx - dx, cy - dy, cx + dx, cy + dy, 1.4f * scale);
    };

    drawAgedScrew (metalRect.getX() + 14.0f * scale, metalRect.getY() + 14.0f * scale);
    drawAgedScrew (metalRect.getCentreX(),           metalRect.getY() + 14.0f * scale);
    drawAgedScrew (metalRect.getRight() - 14.0f * scale, metalRect.getY() + 14.0f * scale);
    drawAgedScrew (metalRect.getX() + 14.0f * scale, metalRect.getBottom() - 14.0f * scale);
    drawAgedScrew (metalRect.getCentreX(),           metalRect.getBottom() - 14.0f * scale);
    drawAgedScrew (metalRect.getRight() - 14.0f * scale, metalRect.getBottom() - 14.0f * scale);

    // 4. MÓDULO CENTRAL HUNDIDO V76 CON PÁTINA OLIVA/GRIS ENVEJECIDO
    auto modRect = juce::Rectangle<float> (230.0f * scale, 64.0f * scale, 285.0f * scale, 315.0f * scale);

    // Cavidad negra profunda alrededor del módulo (efecto encastrado real)
    g.setColour (juce::Colour (0xff121210));
    g.fillRect (modRect.expanded (3.0f * scale));
    g.setColour (juce::Colours::white.withAlpha (0.4f));
    g.drawLine (modRect.getX() - 3.0f * scale, modRect.getBottom() + 3.0f * scale,
                modRect.getRight() + 3.0f * scale, modRect.getBottom() + 3.0f * scale, 1.2f * scale);

    juce::ColourGradient modGrad (juce::Colour (0xff9e9c8e), modRect.getX(), modRect.getY(),
                                  juce::Colour (0xff78766a), modRect.getRight(), modRect.getBottom(), false);
    g.setGradientFill (modGrad);
    g.fillRect (modRect);

    // Textura granulada y desgaste en el módulo V76
    for (int i = 0; i < (int) (modRect.getWidth() * modRect.getHeight() * 0.08f); ++i)
    {
        float gx = modRect.getX() + rng.nextFloat() * modRect.getWidth();
        float gy = modRect.getY() + rng.nextFloat() * modRect.getHeight();
        g.setColour ((rng.nextBool() ? juce::Colour (0xff2b2a24) : juce::Colour (0xffcfcdc0)).withAlpha (0.06f));
        g.fillRect (gx, gy, 1.3f, 1.3f);
    }

    // Pestillo metálico industrial izquierdo del módulo V76
    auto latchBase = juce::Rectangle<float> (248.0f * scale, 84.0f * scale, 44.0f * scale, 185.0f * scale);
    g.setColour (juce::Colour (0xff242420));
    g.fillRect (latchBase);

    auto latchLever = latchBase.reduced (6.0f * scale, 12.0f * scale);
    juce::ColourGradient chromeGrad (juce::Colour (0xffd6d5cc), latchLever.getX(), latchLever.getY(),
                                     juce::Colour (0xff6e6d65), latchLever.getRight(), latchLever.getBottom(), false);
    g.setGradientFill (chromeGrad);
    g.fillRect (latchLever);
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawLine (latchLever.getX(), latchLever.getY(), latchLever.getRight(), latchLever.getY(), 1.5f * scale);

    // 5. TIPOGRAFÍA SERIGRAFIADA (KRONOSON AUDIO & V76)
    g.setColour (juce::Colour (0xff1a1d20));
    g.setFont (juce::FontOptions (17.0f * scale, juce::Font::bold));
    g.drawText ("KRONOSON", (int) (metalRect.getRight() - 185.0f * scale), (int) (metalRect.getY() + 18.0f * scale),
                (int) (125.0f * scale), (int) (22.0f * scale), juce::Justification::right);

    g.setColour (juce::Colour (0xff235789));
    g.setFont (juce::FontOptions (16.0f * scale, juce::Font::bold));
    g.drawText ("audio", (int) (metalRect.getRight() - 56.0f * scale), (int) (metalRect.getY() + 18.0f * scale),
                (int) (50.0f * scale), (int) (22.0f * scale), juce::Justification::left);

    // Etiquetas de LEVEL y MIX abajo a la izquierda
    g.setColour (juce::Colour (0xff222220));
    g.setFont (juce::FontOptions (11.5f * scale, juce::Font::bold));
    g.drawText ("LEVEL", (int) (42.0f * scale), (int) (356.0f * scale), (int) (76.0f * scale), (int) (18.0f * scale), juce::Justification::centred);
    g.drawText ("MIX",   (int) (128.0f * scale), (int) (356.0f * scale), (int) (76.0f * scale), (int) (18.0f * scale), juce::Justification::centred);

    // Etiquetas alemanas grabadas en el módulo V76
    g.setColour (juce::Colour (0xff181816));
    g.setFont (juce::FontOptions (12.0f * scale, juce::Font::bold));
    g.drawText ("Verstarkung", (int) (330.0f * scale), (int) (86.0f * scale), (int) (130.0f * scale), (int) (18.0f * scale), juce::Justification::centred);
    g.drawText ("dB",          (int) (330.0f * scale), (int) (128.0f * scale), (int) (35.0f * scale), (int) (16.0f * scale), juce::Justification::centred);

    // Selector superior (Gerade / 3kHz)
    g.setFont (juce::FontOptions (11.0f * scale, juce::Font::bold));
    g.drawText ("Gerade", (int) (352.0f * scale), (int) (172.0f * scale), (int) (52.0f * scale), (int) (16.0f * scale), juce::Justification::right);
    g.drawText ("3kHz",   (int) (418.0f * scale), (int) (172.0f * scale), (int) (45.0f * scale), (int) (16.0f * scale), juce::Justification::left);

    // Selector inferior (Gerade / 80Hz / 300Hz / 80+300Hz)
    g.drawText ("Gerade",   (int) (328.0f * scale), (int) (278.0f * scale), (int) (48.0f * scale), (int) (16.0f * scale), juce::Justification::right);
    g.drawText ("80Hz",     (int) (358.0f * scale), (int) (252.0f * scale), (int) (42.0f * scale), (int) (16.0f * scale), juce::Justification::right);
    g.drawText ("300Hz",    (int) (418.0f * scale), (int) (252.0f * scale), (int) (48.0f * scale), (int) (16.0f * scale), juce::Justification::left);
    g.drawText ("80+300Hz", (int) (436.0f * scale), (int) (278.0f * scale), (int) (62.0f * scale), (int) (16.0f * scale), juce::Justification::left);

    // Grabado limpio sin número de serie: V76
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("V76", (int) (245.0f * scale), (int) (332.0f * scale), (int) (255.0f * scale), (int) (24.0f * scale), juce::Justification::centred);
}

void SaturadorAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (cachedBackground.isNull() || cachedBackground.getWidth() != getWidth() || cachedBackground.getHeight() != getHeight())
        generateHardwareTexture (getWidth(), getHeight());

    g.drawImageAt (cachedBackground, 0, 0);
}

void SaturadorAudioProcessorEditor::resized()
{
    float scale = getWidth() / 560.0f;

    // 5 Interruptores de palanca en la columna izquierda
    int swX = (int) (46.0f * scale);
    int swW = (int) (155.0f * scale);
    int swH = (int) (28.0f * scale);

    bypassToggle.setBounds   (swX, (int) (72.0f * scale),  swW, swH);
    micToggle.setBounds      (swX, (int) (106.0f * scale), swW, swH);
    padToggle.setBounds      (swX, (int) (140.0f * scale), swW, swH);
    phaseToggle.setBounds    (swX, (int) (174.0f * scale), swW, swH);
    autoGainToggle.setBounds (swX, (int) (208.0f * scale), swW, swH);

    // Perillas blancas LEVEL y MIX abajo a la izquierda
    int knobSmall = (int) (72.0f * scale);
    levelSlider.setBounds ((int) (44.0f * scale),  (int) (276.0f * scale), knobSmall, knobSmall);
    mixSlider.setBounds   ((int) (130.0f * scale), (int) (276.0f * scale), knobSmall, knobSmall);

    // Controles del módulo central V76
    int modKnob = (int) (54.0f * scale);
    gainSlider.setBounds  ((int) (382.0f * scale), (int) (108.0f * scale), modKnob, modKnob);
    hiCutSlider.setBounds ((int) (382.0f * scale), (int) (190.0f * scale), modKnob, modKnob);
    loCutSlider.setBounds ((int) (382.0f * scale), (int) (266.0f * scale), modKnob, modKnob);
}
