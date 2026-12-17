#include "PluginEditor.h"
#include "BinaryData.h"
#include <vector>

namespace
{
    // Algoritmo Flood-Fill: borra ÚNICAMENTE el fondo blanco exterior y conserva el 4K original
    juce::Image removeWhiteBackgroundFloodFill (const void* data, int size)
    {
        auto raw = juce::ImageCache::getFromMemory (data, size);
        if (!raw.isValid())
            return {};

        auto img = raw.convertedToFormat (juce::Image::ARGB);
        int w = img.getWidth();
        int h = img.getHeight();

        auto isWhiteBg = [&img](int x, int y) -> bool
        {
            auto c = img.getPixelAt (x, y);
            return c.getRed() > 235 && c.getGreen() > 235 && c.getBlue() > 235;
        };

        std::vector<uint8_t> visited ((size_t) (w * h), 0);
        std::vector<std::pair<int, int>> stack;
        stack.reserve ((size_t) (w * h / 4));

        auto pushIfWhite = [&](int x, int y)
        {
            if (x >= 0 && x < w && y >= 0 && y < h)
            {
                size_t idx = (size_t) (y * w + x);
                if (!visited[idx] && isWhiteBg (x, y))
                {
                    visited[idx] = 1;
                    stack.emplace_back (x, y);
                }
            }
        };

        for (int x = 0; x < w; ++x)
        {
            pushIfWhite (x, 0);
            pushIfWhite (x, h - 1);
        }
        for (int y = 0; y < h; ++y)
        {
            pushIfWhite (0, y);
            pushIfWhite (w - 1, y);
        }

        while (!stack.empty())
        {
            auto [cx, cy] = stack.back();
            stack.pop_back();

            img.setPixelAt (cx, cy, juce::Colours::transparentBlack);

            pushIfWhite (cx + 1, cy);
            pushIfWhite (cx - 1, cy);
            pushIfWhite (cx, cy + 1);
            pushIfWhite (cx, cy - 1);
        }

        int minX = w, minY = h, maxX = 0, maxY = 0;
        bool hasOpaque = false;

        for (int y = 1; y < h - 1; ++y)
        {
            for (int x = 1; x < w - 1; ++x)
            {
                auto c = img.getPixelAt (x, y);
                if (c.getAlpha() == 0)
                    continue;

                int transparentNeighbors = 0;
                if (img.getPixelAt (x + 1, y).getAlpha() == 0) ++transparentNeighbors;
                if (img.getPixelAt (x - 1, y).getAlpha() == 0) ++transparentNeighbors;
                if (img.getPixelAt (x, y + 1).getAlpha() == 0) ++transparentNeighbors;
                if (img.getPixelAt (x, y - 1).getAlpha() == 0) ++transparentNeighbors;

                if (transparentNeighbors > 0 && c.getRed() > 210 && c.getGreen() > 210 && c.getBlue() > 210)
                {
                    img.setPixelAt (x, y, juce::Colours::transparentBlack);
                    continue;
                }

                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
                hasOpaque = true;
            }
        }

        if (!hasOpaque || maxX <= minX || maxY <= minY)
            return img;

        return img.getClippedImage (juce::Rectangle<int> (minX, minY, maxX - minX + 1, maxY - minY + 1));
    }

    // Dibuja tipografía industrial grabada en bajo relieve sobre el metal
    void drawEngravedText (juce::Graphics& g, const juce::String& text, int x, int y, int w, int h,
                           float fontSize, juce::Justification just, float kerning = 0.08f, bool isBold = true)
    {
        juce::Font font (juce::FontOptions ("Bahnschrift", fontSize, isBold ? juce::Font::bold : juce::Font::plain));
        font.setExtraKerningFactor (kerning);
        g.setFont (font);

        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawText (text, x, y + 1, w, h, just, false);

        g.setColour (juce::Colour (0xff151513).withAlpha (0.92f));
        g.drawText (text, x, y, w, h, just, false);
    }

    void drawSoftCircularShadow (juce::Graphics& g, juce::Point<float> centre, float radius)
    {
        juce::ColourGradient shadowGrad (juce::Colours::black.withAlpha (0.60f), centre.x + radius * 0.08f, centre.y + radius * 0.14f,
                                         juce::Colours::transparentBlack, centre.x + radius * 1.18f, centre.y + radius * 1.18f, true);
        g.setGradientFill (shadowGrad);
        g.fillEllipse (centre.x - radius * 1.12f, centre.y - radius * 1.08f, radius * 2.28f, radius * 2.28f);
    }

    void drawSoftRectShadow (juce::Graphics& g, juce::Rectangle<float> rect, float expand)
    {
        for (int i = 4; i >= 1; --i)
        {
            float step = (expand / 4.0f) * i;
            g.setColour (juce::Colours::black.withAlpha (0.09f * (5 - i)));
            g.fillRoundedRectangle (rect.expanded (step).translated (expand * 0.25f, expand * 0.45f), 4.0f);
        }
    }

    juce::Image& getWhiteKnobImg()
    {
        static juce::Image img = removeWhiteBackgroundFloodFill (BinaryData::knob_white_jpeg, BinaryData::knob_white_jpegSize);
        return img;
    }

    juce::Image& getMetalKnobImg()
    {
        static juce::Image img = removeWhiteBackgroundFloodFill (BinaryData::knob_metal_jpeg, BinaryData::knob_metal_jpegSize);
        return img;
    }

    juce::Image& getBlackKnobImg()
    {
        static juce::Image img = removeWhiteBackgroundFloodFill (BinaryData::knob_black_jpeg, BinaryData::knob_black_jpegSize);
        return img;
    }

    juce::Image& getSwitchImg()
    {
        static juce::Image img = removeWhiteBackgroundFloodFill (BinaryData::switch_up_jpeg, BinaryData::switch_up_jpegSize);
        return img;
    }
}

// ==============================================================================
// MOTOR DE RENDERIZADO DE PERILLAS Y PALANCAS REALISTAS
// ==============================================================================
void V76LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, const float rotaryStartAngle,
                                       const float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (width * 0.11f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    int knobType = slider.getProperties().getWithDefault ("knobType", 0);

    if (knobType == 0)
    {
        g.setColour (juce::Colour (0xff1a1a18).withAlpha (0.85f));
        for (int i = 0; i <= 10; ++i)
        {
            float tickAngle = rotaryStartAngle + (i / 10.0f) * (rotaryEndAngle - rotaryStartAngle);
            auto p1 = centre.getPointOnCircumference (radius * 1.05f, tickAngle);
            auto p2 = centre.getPointOnCircumference (radius * 1.17f, tickAngle);
            g.drawLine (p1.x, p1.y, p2.x, p2.y, (i % 5 == 0) ? 1.8f : 1.0f);
        }
    }
    else if (knobType == 2)
    {
        int numSteps = slider.getProperties().getWithDefault ("numSteps", 2);
        for (int i = 0; i < numSteps; ++i)
        {
            float stepFrac = (numSteps > 1) ? (i / (float) (numSteps - 1)) : 0.0f;
            float dotAngle = rotaryStartAngle + stepFrac * (rotaryEndAngle - rotaryStartAngle);
            auto dotPos = centre.getPointOnCircumference (radius * 1.16f, dotAngle);

            g.setColour (juce::Colours::white.withAlpha (0.30f));
            g.fillEllipse (dotPos.x - 1.8f, dotPos.y - 1.0f, 3.6f, 3.6f);
            g.setColour (juce::Colour (0xff181816));
            g.fillEllipse (dotPos.x - 1.8f, dotPos.y - 1.8f, 3.6f, 3.6f);
        }
    }

    drawSoftCircularShadow (g, centre, radius);

    juce::Image& knobImg = (knobType == 0) ? getWhiteKnobImg()
                         : (knobType == 1) ? getMetalKnobImg()
                                           : getBlackKnobImg();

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
        auto btnArea = bounds.withSizeKeepingCentre (h * 0.88f, h * 0.88f);
        auto centre = btnArea.getCentre();
        float r = btnArea.getWidth() / 2.0f;
        bool isBypassed = button.getToggleState();

        g.setColour (juce::Colour (0xff262624));
        g.fillEllipse (btnArea);

        if (!isBypassed)
        {
            g.setColour (juce::Colour (0xffff3b1f).withAlpha (0.42f));
            g.fillEllipse (btnArea.expanded (2.8f));
            g.setColour (juce::Colour (0xffff5533));
            g.drawEllipse (btnArea.reduced (1.5f), 2.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xff4a4a48));
            g.drawEllipse (btnArea.reduced (1.5f), 1.5f);
        }

        juce::ColourGradient capGrad (juce::Colour (0xff585856), centre.x - r * 0.5f, centre.y - r * 0.5f,
                                      juce::Colour (0xff222220), centre.x + r * 0.6f, centre.y + r * 0.6f, false);
        g.setGradientFill (capGrad);
        g.fillEllipse (btnArea.reduced (3.5f));

        g.setColour (!isBypassed ? juce::Colour (0xffff7755) : juce::Colour (0xff888886));
        juce::Path powerArc;
        powerArc.addCentredArc (centre.x, centre.y, r * 0.36f, r * 0.36f, 0.0f, 0.55f, juce::MathConstants<float>::twoPi - 0.55f, true);
        g.strokePath (powerArc, juce::PathStrokeType (1.6f));
        g.drawLine (centre.x, centre.y - r * 0.44f, centre.x, centre.y - r * 0.08f, 1.6f);
        return;
    }

    auto switchBox = bounds.removeFromLeft (h * 1.15f).withSizeKeepingCentre (h * 1.05f, h * 1.05f);
    auto centre = switchBox.getCentre();
    bool isOn = button.getToggleState();

    auto& switchImg = getSwitchImg();
    if (switchImg.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        float aspect = (float) switchImg.getWidth() / (float) switchImg.getHeight();
        float drawH = switchBox.getHeight();
        float drawW = drawH * aspect;

        auto transform = juce::AffineTransform::translation (-switchImg.getWidth() * 0.5f, -switchImg.getHeight() * 0.5f)
                             .scaled (drawW / (float) switchImg.getWidth(),
                                      (isOn ? drawH : drawH * 0.72f) / (float) switchImg.getHeight())
                             .translated (centre.x, isOn ? centre.y : (centre.y + h * 0.12f));

        g.drawImageTransformed (switchImg, transform);
    }

    if (isOn)
    {
        float ledX = switchBox.getRight() + 1.0f;
        g.setColour (juce::Colour (0xffff4400).withAlpha (0.45f));
        g.fillEllipse (ledX - 3.0f, centre.y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xffff8800));
        g.fillEllipse (ledX, centre.y - 2.2f, 4.4f, 4.4f);
    }

    drawEngravedText (g, button.getButtonText(), (int) switchBox.getRight() + 8, 0,
                      (int) bounds.getWidth() - 8, (int) h, h * 0.43f, juce::Justification::centredLeft, 0.06f, true);
}

// ==============================================================================
// EDITOR PRINCIPAL KRONOSON V76 (TIPOGRAFÍA GRABADA + ALINEACIÓN DE FILTROS)
// ==============================================================================
SaturadorAudioProcessorEditor::SaturadorAudioProcessorEditor (SaturadorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&v76LookAndFeel);

    cachedBackground = juce::ImageCache::getFromMemory (BinaryData::fondo_png, BinaryData::fondo_pngSize);
    logoImage        = removeWhiteBackgroundFloodFill (BinaryData::logo_jpeg, BinaryData::logo_jpegSize);
    vuMeterImage     = removeWhiteBackgroundFloodFill (BinaryData::vu_meter_jpeg, BinaryData::vu_meter_jpegSize);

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

    hiCutSlider.getProperties().set ("numSteps", 2);
    hiCutSlider.setRotaryParameters (juce::MathConstants<float>::pi * 1.80f, juce::MathConstants<float>::pi * 2.20f, true);

    loCutSlider.getProperties().set ("numSteps", 4);
    loCutSlider.setRotaryParameters (juce::MathConstants<float>::pi * 1.68f, juce::MathConstants<float>::pi * 2.32f, true);

    bypassToggle.getProperties().set ("isBypass", true);
    addAndMakeVisible (bypassToggle);
    addAndMakeVisible (micToggle);
    addAndMakeVisible (padToggle);
    addAndMakeVisible (phaseToggle);
    addAndMakeVisible (autoGainToggle);
    addAndMakeVisible (vuSourceToggle);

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
    startTimerHz (60);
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
        targetDb = juce::jlimit (-20.0f, 3.0f, rawDb + 14.0f);
    }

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

    // 1. PLACA METÁLICA KRONOSON EN 4K ORIGINAL
    if (logoImage.isValid())
    {
        auto logoRect = juce::Rectangle<float> (66.0f * scale, 40.0f * scale, 146.0f * scale, 32.0f * scale);
        drawSoftRectShadow (g, logoRect, 4.0f * scale);

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageWithin (logoImage, (int) logoRect.getX(), (int) logoRect.getY(),
                           (int) logoRect.getWidth(), (int) logoRect.getHeight(),
                           juce::RectanglePlacement::stretchToFit);
    }

    // 2. MEDIDOR VU EN 4K ORIGINAL + AGUJA ROJA FINA + BOMBILLA PILOTO ROJA
    auto vuRect = juce::Rectangle<float> (66.0f * scale, 84.0f * scale, 146.0f * scale, 96.0f * scale);
    if (vuMeterImage.isValid())
    {
        drawSoftRectShadow (g, vuRect, 5.0f * scale);

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageWithin (vuMeterImage, (int) vuRect.getX(), (int) vuRect.getY(),
                           (int) vuRect.getWidth(), (int) vuRect.getHeight(),
                           juce::RectanglePlacement::stretchToFit);

        auto dialInner = vuRect.reduced (16.0f * scale, 15.0f * scale);
        {
            juce::Graphics::ScopedSaveState clipState (g);
            g.reduceClipRegion (dialInner.toNearestInt());

            if (!isBypassed)
            {
                juce::ColourGradient warmGlow (juce::Colour (0xffff6600).withAlpha (0.28f),
                                               dialInner.getCentreX(), dialInner.getBottom(),
                                               juce::Colour (0xffffaa00).withAlpha (0.04f),
                                               dialInner.getX(), dialInner.getY(), true);
                g.setGradientFill (warmGlow);
                g.fillRect (dialInner);
            }
            else
            {
                g.setColour (juce::Colours::black.withAlpha (0.42f));
                g.fillRect (dialInner);
            }

            float normNeedle = juce::jmap (smoothedVuDb, -20.0f, 3.0f, 0.0f, 1.0f);
            float needleAngle = juce::jmap (normNeedle, -0.68f, 0.68f);

            auto pivot = juce::Point<float> (dialInner.getCentreX(), dialInner.getBottom() + 18.0f * scale);
            float needleLen = dialInner.getHeight() * 1.02f;
            auto tip = pivot.getPointOnCircumference (needleLen, needleAngle);

            g.setColour (juce::Colours::black.withAlpha (0.30f));
            g.drawLine (pivot.x + 1.5f * scale, pivot.y, tip.x + 1.5f * scale, tip.y + 1.5f * scale, 1.3f * scale);

            g.setColour (juce::Colour (0xffc81d11));
            g.drawLine (pivot.x, pivot.y, tip.x, tip.y, 1.35f * scale);

            g.setColour (juce::Colour (0xff242220));
            g.fillEllipse (pivot.x - 6.0f * scale, pivot.y - 6.0f * scale, 12.0f * scale, 12.0f * scale);
        }

        auto bulbPos = juce::Point<float> (vuRect.getCentreX(), vuRect.getBottom() - 7.5f * scale);
        float br = 3.5f * scale;

        g.setColour (juce::Colour (0xff2b2b2b));
        g.fillEllipse (bulbPos.x - br * 1.35f, bulbPos.y - br * 1.35f, br * 2.7f, br * 2.7f);

        if (!isBypassed)
        {
            g.setColour (juce::Colour (0xffff1e00).withAlpha (0.55f));
            g.fillEllipse (bulbPos.x - br * 2.8f, bulbPos.y - br * 2.8f, br * 5.6f, br * 5.6f);
            g.setColour (juce::Colour (0xffff2a00));
            g.fillEllipse (bulbPos.x - br, bulbPos.y - br, br * 2.0f, br * 2.0f);
            g.setColour (juce::Colour (0xffffccaa));
            g.fillEllipse (bulbPos.x - br * 0.45f, bulbPos.y - br * 0.45f, br * 0.9f, br * 0.9f);
        }
        else
        {
            g.setColour (juce::Colour (0xff4a120c));
            g.fillEllipse (bulbPos.x - br, bulbPos.y - br, br * 2.0f, br * 2.0f);
        }
    }

    // Etiquetas grabadas LEVEL y MIX abajo a la izquierda
    drawEngravedText (g, "LEVEL", (int) (74.0f * scale),  (int) (334.0f * scale), (int) (70.0f * scale), (int) (16.0f * scale), 11.5f * scale, juce::Justification::centred, 0.12f, true);
    drawEngravedText (g, "MIX",   (int) (172.0f * scale), (int) (334.0f * scale), (int) (70.0f * scale), (int) (16.0f * scale), 11.5f * scale, juce::Justification::centred, 0.12f, true);

    // 3. MÓDULO DERECHO V76
    juce::String gainTitle = isEnglishMode ? "GAIN" : juce::String (juce::CharPointer_UTF8 ("VERST\xC3\x84RKUNG"));
    drawEngravedText (g, gainTitle,
                      (int) (392.0f * scale), (int) (72.0f * scale), (int) (136.0f * scale), (int) (18.0f * scale),
                      11.5f * scale, juce::Justification::centred, 0.10f, true);

    static const char* stepLabels[12] = { "+3", "+9", "+18", "+24", "+34", "+40", "+46", "+52", "+58", "+64", "+70", "+76" };
    int stepIdx = juce::jlimit (0, 11, static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("GAIN_STEP")));

    auto dbWindow = juce::Rectangle<float> (382.0f * scale, 106.0f * scale, 34.0f * scale, 20.0f * scale);
    g.setColour (juce::Colour (0xff24221c));
    g.fillRoundedRectangle (dbWindow.expanded (1.5f * scale), 3.0f * scale);
    g.setColour (!isBypassed ? juce::Colour (0xfff5e8c7) : juce::Colour (0xff8a8475));
    g.fillRoundedRectangle (dbWindow, 2.0f * scale);

    g.setColour (juce::Colour (0xff181612));
    g.setFont (juce::FontOptions ("Bahnschrift", 11.5f * scale, juce::Font::bold));
    g.drawText (stepLabels[stepIdx], dbWindow.toNearestInt(), juce::Justification::centred);
    drawEngravedText (g, "dB", (int) (382.0f * scale), (int) (127.0f * scale), (int) (34.0f * scale), (int) (13.0f * scale), 10.5f * scale, juce::Justification::centred, 0.08f, true);

    juce::String flatWord = isEnglishMode ? "Flat" : "Gerade";
    drawEngravedText (g, flatWord, (int) (396.0f * scale), (int) (153.0f * scale), (int) (46.0f * scale), (int) (14.0f * scale), 10.5f * scale, juce::Justification::right, 0.04f, true);
    drawEngravedText (g, "3kHz",   (int) (478.0f * scale), (int) (153.0f * scale), (int) (42.0f * scale), (int) (14.0f * scale), 10.5f * scale, juce::Justification::left,  0.04f, true);

    drawEngravedText (g, flatWord,   (int) (378.0f * scale), (int) (244.0f * scale), (int) (44.0f * scale), (int) (14.0f * scale), 10.0f * scale, juce::Justification::right, 0.03f, true);
    drawEngravedText (g, "80Hz",     (int) (406.0f * scale), (int) (221.0f * scale), (int) (38.0f * scale), (int) (14.0f * scale), 10.0f * scale, juce::Justification::right, 0.03f, true);
    drawEngravedText (g, "300Hz",    (int) (476.0f * scale), (int) (221.0f * scale), (int) (44.0f * scale), (int) (14.0f * scale), 10.0f * scale, juce::Justification::left,  0.03f, true);
    drawEngravedText (g, "80+300Hz", (int) (494.0f * scale), (int) (244.0f * scale), (int) (58.0f * scale), (int) (14.0f * scale), 10.0f * scale, juce::Justification::left,  0.03f, true);

    drawEngravedText (g, "V 7 6", (int) (345.0f * scale), (int) (298.0f * scale), (int) (230.0f * scale), (int) (26.0f * scale),
                      20.0f * scale, juce::Justification::centred, 0.25f, true);
}

void SaturadorAudioProcessorEditor::paintOverChildren (juce::Graphics&)
{
}

void SaturadorAudioProcessorEditor::resized()
{
    float scale = getWidth() / 640.0f;

    bypassToggle.setBounds ((int) (222.0f * scale), (int) (41.0f * scale), (int) (30.0f * scale), (int) (30.0f * scale));
    vuSourceToggle.setBounds ((int) (218.0f * scale), (int) (118.0f * scale), (int) (84.0f * scale), (int) (24.0f * scale));

    int presetY = (int) (38.0f * scale);
    int presetH = (int) (22.0f * scale);
    prevPresetBtn.setBounds ((int) (355.0f * scale), presetY, (int) (22.0f * scale), presetH);
    presetMenuBtn.setBounds ((int) (379.0f * scale), presetY, (int) (164.0f * scale), presetH);
    nextPresetBtn.setBounds ((int) (545.0f * scale), presetY, (int) (22.0f * scale), presetH);

    int swH = (int) (24.0f * scale);
    micToggle.setBounds      ((int) (66.0f * scale),  (int) (194.0f * scale), (int) (102.0f * scale), swH);
    padToggle.setBounds      ((int) (172.0f * scale), (int) (194.0f * scale), (int) (102.0f * scale), swH);
    phaseToggle.setBounds    ((int) (66.0f * scale),  (int) (224.0f * scale), (int) (102.0f * scale), swH);
    autoGainToggle.setBounds ((int) (172.0f * scale), (int) (224.0f * scale), (int) (102.0f * scale), swH);

    int knobSmall = (int) (68.0f * scale);
    levelSlider.setBounds ((int) (75.0f * scale),  (int) (264.0f * scale), knobSmall, knobSmall);
    mixSlider.setBounds   ((int) (173.0f * scale), (int) (264.0f * scale), knobSmall, knobSmall);

    int modKnob = (int) (48.0f * scale);
    gainSlider.setBounds  ((int) (436.0f * scale), (int) (92.0f * scale),  modKnob, modKnob);
    hiCutSlider.setBounds ((int) (436.0f * scale), (int) (166.0f * scale), modKnob, modKnob);
    loCutSlider.setBounds ((int) (436.0f * scale), (int) (234.0f * scale), modKnob, modKnob);
}
