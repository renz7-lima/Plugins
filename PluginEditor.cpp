#include "PluginEditor.h"
#include "BinaryData.h"

// ==============================================================================
// MOTOR DE RENDERIZADO DE PERILLAS Y PALANCAS REALISTAS
// ==============================================================================
void V76LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, const float rotaryStartAngle,
                                       const float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (width * 0.10f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    int knobType = slider.getProperties().getWithDefault ("knobType", 0);

    // Escala radial en las perillas blancas (LEVEL / MIX)
    if (knobType == 0)
    {
        g.setColour (juce::Colour (0xff1a1a18).withAlpha (0.85f));
        for (int i = 0; i <= 10; ++i)
        {
            float tickAngle = rotaryStartAngle + (i / 10.0f) * (rotaryEndAngle - rotaryStartAngle);
            auto p1 = centre.getPointOnCircumference (radius * 1.04f, tickAngle);
            auto p2 = centre.getPointOnCircumference (radius * 1.15f, tickAngle);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, (i % 5 == 0) ? 1.8f : 1.0f);
        }
    }

    // Sombra proyectada sobre el chasis
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - radius + radius * 0.09f, centre.y - radius + radius * 0.15f, radius * 2.0f, radius * 2.0f);

    juce::Image knobImg;
    if (knobType == 0)
        knobImg = juce::ImageCache::getFromMemory (BinaryData::knob_white_png, BinaryData::knob_white_pngSize);
    else if (knobType == 1)
        knobImg = juce::ImageCache::getFromMemory (BinaryData::knob_metal_png, BinaryData::knob_metal_pngSize);
    else
        knobImg = juce::ImageCache::getFromMemory (BinaryData::knob_black_png, BinaryData::knob_black_pngSize);

    if (knobImg.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        float scaleX = (radius * 2.0f) / (float) knobImg.getWidth();
        float scaleY = (radius * 2.0f) / (float) knobImg.getHeight();

        auto transform = juce::AffineTransform::translation (-knobImg.getWidth() * 0.5f, -knobImg.getHeight() * 0.5f)
                             .scaled (scaleX, scaleY)
                             .rotated (angle)
                             .translated (centre.x, centre.y);

        g.drawImageTransformed (knobImg, transform);
    }
}

void V76LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                       bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    float h = bounds.getHeight();
    bool isBypassBtn = button.getProperties().getWithDefault ("isBypass", false);

    if (isBypassBtn)
    {
        // --- BOTÓN PULSADOR MINIMALISTA CIRCULAR PARA BYPASS ---
        auto btnArea = bounds.withSizeKeepingCentre (h * 0.88f, h * 0.88f);
        auto centre = btnArea.getCentre();
        float r = btnArea.getWidth() / 2.0f;
        bool isBypassed = button.getToggleState();

        // Bisel metálico oscuro
        g.setColour (juce::Colour (0xff262624));
        g.fillEllipse (btnArea);

        // Anillo LED (Ámbar encendido cuando está ACTIVO, apagado en Bypass)
        if (!isBypassed)
        {
            g.setColour (juce::Colour (0xffff9900).withAlpha (0.45f));
            g.fillEllipse (btnArea.expanded (2.5f));
            g.setColour (juce::Colour (0xffffc800));
            g.drawEllipse (btnArea.reduced (1.5f), 2.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xff4a4a48));
            g.drawEllipse (btnArea.reduced (1.5f), 1.5f);
        }

        // Centro pulsador cepillado
        juce::ColourGradient capGrad (juce::Colour (0xff585856), centre.x - r * 0.5f, centre.y - r * 0.5f,
                                      juce::Colour (0xff222220), centre.x + r * 0.6f, centre.y + r * 0.6f, false);
        g.setGradientFill (capGrad);
        g.fillEllipse (btnArea.reduced (3.5f));

        // Icono clásico de encendido (Power)
        g.setColour (!isBypassed ? juce::Colour (0xffffd040) : juce::Colour (0xff888886));
        juce::Path powerArc;
        powerArc.addCentredArc (centre.x, centre.y, r * 0.36f, r * 0.36f, 0.0f, 0.55f, juce::MathConstants<float>::twoPi - 0.55f, true);
        g.strokePath (powerArc, juce::PathStrokeType (1.6f));
        g.drawLine (centre.x, centre.y - r * 0.44f, centre.x, centre.y - r * 0.08f, 1.6f);
        return;
    }

    // --- INTERRUPTORES DE PALANCA METÁLICOS ---
    auto switchBox = bounds.removeFromLeft (h * 1.15f).withSizeKeepingCentre (h * 0.95f, h * 0.95f);
    auto centre = switchBox.getCentre();
    bool isOn = button.getToggleState();

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (switchBox.reduced (switchBox.getWidth() * 0.15f).translated (1.5f, 2.5f));

    auto switchImg = juce::ImageCache::getFromMemory (BinaryData::switch_up_png, BinaryData::switch_up_pngSize);
    if (switchImg.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        float scaleX = switchBox.getWidth() / (float) switchImg.getWidth();
        float scaleY = switchBox.getHeight() / (float) switchImg.getHeight();

        auto transform = juce::AffineTransform::translation (-switchImg.getWidth() * 0.5f, -switchImg.getHeight() * 0.5f)
                             .scaled (scaleX, isOn ? scaleY : scaleY * 0.72f)
                             .translated (centre.x, isOn ? centre.y : (centre.y + h * 0.12f));

        g.drawImageTransformed (switchImg, transform);
    }

    if (isOn)
    {
        float ledX = switchBox.getRight() + 2.0f;
        g.setColour (juce::Colour (0xffff8800).withAlpha (0.45f));
        g.fillEllipse (ledX - 3.0f, centre.y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xffffc400));
        g.fillEllipse (ledX, centre.y - 2.2f, 4.4f, 4.4f);
    }

    g.setColour (juce::Colour (0xff1a1a18).withAlpha (0.92f));
    g.setFont (juce::FontOptions (h * 0.42f, juce::Font::bold));
    g.drawText (button.getButtonText(), (int) switchBox.getRight() + 9, 0,
                (int) bounds.getWidth() - 9, (int) h, juce::Justification::centredLeft);
}

// ==============================================================================
// EDITOR PRINCIPAL KRONOSON V76 (CON VU ILUMINADO Y PRESETS POR CATEGORÍA)
// ==============================================================================
SaturadorAudioProcessorEditor::SaturadorAudioProcessorEditor (SaturadorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&v76LookAndFeel);

    cachedBackground = juce::ImageCache::getFromMemory (BinaryData::fondo_png, BinaryData::fondo_pngSize);
    logoImage        = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    vuMeterImage     = juce::ImageCache::getFromMemory (BinaryData::vu_meter_png, BinaryData::vu_meter_pngSize);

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

    bypassToggle.getProperties().set ("isBypass", true);
    addAndMakeVisible (bypassToggle);
    addAndMakeVisible (micToggle);
    addAndMakeVisible (padToggle);
    addAndMakeVisible (phaseToggle);
    addAndMakeVisible (autoGainToggle);
    addAndMakeVisible (vuSourceToggle);

    // Configurar navegador de presets estilo UAD
    auto stylePresetBtn = [this](juce::TextButton& btn)
    {
        btn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff23221f));
        btn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3a3832));
        btn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe8dfc8));
        addAndMakeVisible (btn);
    };

    stylePresetBtn (prevPresetBtn);
    stylePresetBtn (nextPresetBtn);
    stylePresetBtn (presetMenuBtn);

    presetMenuBtn.setButtonText (audioProcessor.getPresets()[audioProcessor.getCurrentProgram()].name);

    presetMenuBtn.onClick = [this] { showPresetMenu(); };
    prevPresetBtn.onClick = [this]
    {
        int total = audioProcessor.getNumPrograms();
        int next  = (audioProcessor.getCurrentProgram() - 1 + total) % total;
        audioProcessor.loadPreset (next);
        presetMenuBtn.setButtonText (audioProcessor.getPresets()[next].name);
    };
    nextPresetBtn.onClick = [this]
    {
        int total = audioProcessor.getNumPrograms();
        int next  = (audioProcessor.getCurrentProgram() + 1) % total;
        audioProcessor.loadPreset (next);
        presetMenuBtn.setButtonText (audioProcessor.getPresets()[next].name);
    };

    gainAtt     = std::make_unique<SliderAttachment> (audioProcessor.apvts, "GAIN_STEP", gainSlider);
    levelAtt    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "LEVEL", levelSlider);
    mixAtt      = std::make_unique<SliderAttachment> (audioProcessor.apvts, "MIX", mixSlider);
    hiCutAtt    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "HI_CUT", hiCutSlider);
    loCutAtt    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "LO_CUT", loCutSlider);

    bypassAtt   = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "BYPASS", bypassToggle);
    micAtt      = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "MIC_MODE", micToggle);
    padAtt      = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "PAD", padToggle);
    phaseAtt    = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "PHASE", phaseToggle);
    autoGainAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "AUTO_GAIN", autoGainToggle);
    vuSourceAtt = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "VU_OUT", vuSourceToggle);

    setResizable (true, true);
    setResizeLimits (560, 346, 1280, 792);
    getConstrainer()->setFixedAspectRatio (640.0 / 396.0);

    setSize (680, 421);
    startTimerHz (60); // Refresco fluido a 60 FPS para la aguja del VU y el display
}

SaturadorAudioProcessorEditor::~SaturadorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SaturadorAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu mainMenu;
    const auto& allPresets = audioProcessor.getPresets();

    // Agrupar presets por categoría estilo UAD (INIT, VOCAL, BASS/808, DRUMS, KEYS, MASTER, LO-FI)
    juce::StringArray categories;
    for (const auto& p : allPresets)
        categories.addIfNotAlreadyThere (p.category);

    for (const auto& cat : categories)
    {
        juce::PopupMenu subMenu;
        for (int i = 0; i < (int) allPresets.size(); ++i)
        {
            if (allPresets[i].category == cat)
            {
                bool isCurrent = (i == audioProcessor.getCurrentProgram());
                subMenu.addItem (i + 1, allPresets[i].name, true, isCurrent);
            }
        }
        mainMenu.addSubMenu (cat, subMenu);
    }

    mainMenu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetMenuBtn),
                            [this, &allPresets](int result)
                            {
                                if (result > 0)
                                {
                                    int idx = result - 1;
                                    audioProcessor.loadPreset (idx);
                                    presetMenuBtn.setButtonText (allPresets[idx].name);
                                }
                            });
}

void SaturadorAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    float scale = getWidth() / 640.0f;
    // Zona interactiva sobre el pestillo metálico central para cambiar idioma (Alemán <-> Inglés)
    auto latchZone = juce::Rectangle<float> (292.0f * scale, 155.0f * scale, 56.0f * scale, 65.0f * scale);
    if (latchZone.contains (e.position))
    {
        isEnglishMode = !isEnglishMode;
        repaint();
    }
}

void SaturadorAudioProcessorEditor::timerCallback()
{
    bool isBypassed = *audioProcessor.apvts.getRawParameterValue ("BYPASS") > 0.5f;
    bool measureOut = *audioProcessor.apvts.getRawParameterValue ("VU_OUT") > 0.5f;

    float targetDb = -20.0f;
    if (!isBypassed)
    {
        float rawDb = measureOut ? audioProcessor.outputLevelDb.load() : audioProcessor.inputLevelDb.load();
        // Calibración estándar de VU: 0 VU = -14 dBFS en DAW
        targetDb = juce::jlimit (-20.0f, 3.0f, rawDb + 14.0f);
    }

    // Balística realista de aguja analógica (ataque rápido, caída suave)
    float coeff = (targetDb > smoothedVuDb) ? 0.32f : 0.12f;
    smoothedVuDb += (targetDb - smoothedVuDb) * coeff;

    repaint();
}

void SaturadorAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (cachedBackground.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageWithin (cachedBackground, 0, 0, getWidth(), getHeight(),
                           juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.fillAll (juce::Colour (0xff2b2b2b));
    }

    float scale = getWidth() / 640.0f;
    bool isBypassed = *audioProcessor.apvts.getRawParameterValue ("BYPASS") > 0.5f;

    // 1. PLACA METÁLICA REAL KRONOSON (logo.png) CON SOMBRA PROYECTADA
    if (logoImage.isValid())
    {
        auto logoRect = juce::Rectangle<float> (66.0f * scale, 38.0f * scale, 148.0f * scale, 36.0f * scale);
        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.fillRoundedRectangle (logoRect.translated (2.0f * scale, 3.0f * scale), 3.0f * scale);

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageWithin (logoImage, (int) logoRect.getX(), (int) logoRect.getY(),
                           (int) logoRect.getWidth(), (int) logoRect.getHeight(),
                           juce::RectanglePlacement::stretchToFit);
    }

    // 2. MEDIDOR VU ANALÓGICO (vu_meter.png) + LUZ INTERNA ÁMBAR + AGUJA A 60 FPS
    auto vuRect = juce::Rectangle<float> (66.0f * scale, 84.0f * scale, 152.0f * scale, 98.0f * scale);
    if (vuMeterImage.isValid())
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (vuRect.translated (2.0f * scale, 3.0f * scale), 4.0f * scale);

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageWithin (vuMeterImage, (int) vuRect.getX(), (int) vuRect.getY(),
                           (int) vuRect.getWidth(), (int) vuRect.getHeight(),
                           juce::RectanglePlacement::stretchToFit);

        // Cristal interior del medidor
        auto dialInner = vuRect.reduced (14.0f * scale, 13.0f * scale);

        // Efecto de bombilla encendida cuando NO está en Bypass (y apagada en Bypass)
        if (!isBypassed)
        {
            juce::ColourGradient bulbGlow (juce::Colour (0xffffb300).withAlpha (0.34f),
                                           dialInner.getCentreX(), dialInner.getBottom() - 6.0f * scale,
                                           juce::Colour (0xffff7700).withAlpha (0.04f),
                                           dialInner.getX(), dialInner.getY(), true);
            g.setGradientFill (bulbGlow);
            g.fillRoundedRectangle (dialInner, 4.0f * scale);
        }
        else
        {
            g.setColour (juce::Colours::black.withAlpha (0.38f));
            g.fillRoundedRectangle (dialInner, 4.0f * scale);
        }

        // Dibujar la aguja física oscilar (-20 dB = -42 deg, +3 dB = +42 deg)
        float normNeedle = juce::jmap (smoothedVuDb, -20.0f, 3.0f, 0.0f, 1.0f);
        float needleAngle = juce::jmap (normNeedle, -0.74f, 0.74f); // Radianes desde vertical

        auto pivot = juce::Point<float> (dialInner.getCentreX(), dialInner.getBottom() + 14.0f * scale);
        float needleLen = dialInner.getHeight() * 0.94f;
        auto tip = pivot.getPointOnCircumference (needleLen, needleAngle);

        // Sombra de la aguja sobre la escala
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.drawLine (pivot.x + 2.0f * scale, pivot.y, tip.x + 2.0f * scale, tip.y + 2.0f * scale, 1.8f * scale);

        // Aguja metálica oscura
        g.setColour (juce::Colour (0xff1a1612));
        g.drawLine (pivot.x, pivot.y, tip.x, tip.y, 1.6f * scale);
    }

    // Etiquetas LEVEL y MIX abajo a la izquierda
    g.setColour (juce::Colour (0xff181816).withAlpha (0.90f));
    g.setFont (juce::FontOptions (11.0f * scale, juce::Font::bold));
    g.drawText ("LEVEL", (int) (74.0f * scale),  (int) (334.0f * scale), (int) (70.0f * scale), (int) (16.0f * scale), juce::Justification::centred);
    g.drawText ("MIX",   (int) (172.0f * scale), (int) (334.0f * scale), (int) (70.0f * scale), (int) (16.0f * scale), juce::Justification::centred);

    // 3. MÓDULO DERECHO V76: DISPLAY ÁMBAR TIPO UAD + ETIQUETAS (ALEMÁN / INGLÉS)
    g.setColour (juce::Colour (0xff141412).withAlpha (0.90f));
    g.setFont (juce::FontOptions (11.0f * scale, juce::Font::bold));
    g.drawText (isEnglishMode ? "Gain" : "Verstarkung",
                (int) (392.0f * scale), (int) (74.0f * scale), (int) (130.0f * scale), (int) (16.0f * scale), juce::Justification::centred);

    // Ventanita iluminada estilo UAD mostrando los dB exactos (+3 a +76)
    static const char* stepLabels[12] = { "+3", "+9", "+18", "+24", "+34", "+40", "+46", "+52", "+58", "+64", "+70", "+76" };
    int stepIdx = juce::jlimit (0, 11, static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("GAIN_STEP")));

    auto dbWindow = juce::Rectangle<float> (382.0f * scale, 106.0f * scale, 34.0f * scale, 20.0f * scale);
    g.setColour (juce::Colour (0xff24221c));
    g.fillRoundedRectangle (dbWindow.expanded (1.5f * scale), 3.0f * scale);
    g.setColour (!isBypassed ? juce::Colour (0xfff5e8c7) : juce::Colour (0xff8a8475));
    g.fillRoundedRectangle (dbWindow, 2.0f * scale);

    g.setColour (juce::Colour (0xff181612));
    g.setFont (juce::FontOptions (11.0f * scale, juce::Font::bold));
    g.drawText (stepLabels[stepIdx], dbWindow.toNearestInt(), juce::Justification::centred);
    g.drawText ("dB", (int) (382.0f * scale), (int) (127.0f * scale), (int) (34.0f * scale), (int) (13.0f * scale), juce::Justification::centred);

    // Etiquetas de los 2 selectores negros
    juce::String flatWord = isEnglishMode ? "Flat" : "Gerade";
    g.setFont (juce::FontOptions (10.0f * scale, juce::Font::bold));
    g.drawText (flatWord, (int) (406.0f * scale), (int) (148.0f * scale), (int) (48.0f * scale), (int) (14.0f * scale), juce::Justification::right);
    g.drawText ("3kHz",   (int) (470.0f * scale), (int) (148.0f * scale), (int) (42.0f * scale), (int) (14.0f * scale), juce::Justification::left);

    g.drawText (flatWord,   (int) (382.0f * scale), (int) (242.0f * scale), (int) (46.0f * scale), (int) (14.0f * scale), juce::Justification::right);
    g.drawText ("80Hz",     (int) (410.0f * scale), (int) (220.0f * scale), (int) (40.0f * scale), (int) (14.0f * scale), juce::Justification::right);
    g.drawText ("300Hz",    (int) (470.0f * scale), (int) (220.0f * scale), (int) (46.0f * scale), (int) (14.0f * scale), juce::Justification::left);
    g.drawText ("80+300Hz", (int) (486.0f * scale), (int) (242.0f * scale), (int) (60.0f * scale), (int) (14.0f * scale), juce::Justification::left);

    // Grabado inferior V76 + indicador discreto de idioma
    g.setFont (juce::FontOptions (17.0f * scale, juce::Font::bold));
    g.drawText ("V76", (int) (345.0f * scale), (int) (298.0f * scale), (int) (225.0f * scale), (int) (22.0f * scale), juce::Justification::centred);
}

void SaturadorAudioProcessorEditor::paintOverChildren (juce::Graphics&)
{
}

void SaturadorAudioProcessorEditor::resized()
{
    float scale = getWidth() / 640.0f;

    // 1. Botón BYPASS circular minimalista al lado de la placa KRONOSON
    bypassToggle.setBounds ((int) (224.0f * scale), (int) (41.0f * scale), (int) (30.0f * scale), (int) (30.0f * scale));

    // 2. Selector IN | OUT del medidor VU (justo a la derecha del medidor)
    vuSourceToggle.setBounds ((int) (222.0f * scale), (int) (118.0f * scale), (int) (68.0f * scale), (int) (24.0f * scale));

    // 3. Navegador de Presets estilo UAD arriba en el marco superior
    int presetY = (int) (38.0f * scale);
    int presetH = (int) (22.0f * scale);
    prevPresetBtn.setBounds ((int) (355.0f * scale), presetY, (int) (22.0f * scale), presetH);
    presetMenuBtn.setBounds ((int) (379.0f * scale), presetY, (int) (164.0f * scale), presetH);
    nextPresetBtn.setBounds ((int) (545.0f * scale), presetY, (int) (22.0f * scale), presetH);

    // 4. Palancas en dos filas limpias debajo del medidor VU
    int swH = (int) (24.0f * scale);
    micToggle.setBounds      ((int) (66.0f * scale),  (int) (194.0f * scale), (int) (96.0f * scale), swH);
    padToggle.setBounds      ((int) (168.0f * scale), (int) (194.0f * scale), (int) (96.0f * scale), swH);
    phaseToggle.setBounds    ((int) (66.0f * scale),  (int) (224.0f * scale), (int) (96.0f * scale), swH);
    autoGainToggle.setBounds ((int) (168.0f * scale), (int) (224.0f * scale), (int) (96.0f * scale), swH);

    // 5. Perillas blancas LEVEL y MIX abajo a la izquierda
    int knobSmall = (int) (68.0f * scale);
    levelSlider.setBounds ((int) (75.0f * scale),  (int) (264.0f * scale), knobSmall, knobSmall);
    mixSlider.setBounds   ((int) (173.0f * scale), (int) (264.0f * scale), knobSmall, knobSmall);

    // 6. Controles del módulo verde oliva V76
    int modKnob = (int) (48.0f * scale);
    gainSlider.setBounds  ((int) (436.0f * scale), (int) (92.0f * scale),  modKnob, modKnob);
    hiCutSlider.setBounds ((int) (436.0f * scale), (int) (166.0f * scale), modKnob, modKnob);
    loCutSlider.setBounds ((int) (436.0f * scale), (int) (234.0f * scale), modKnob, modKnob);
}
