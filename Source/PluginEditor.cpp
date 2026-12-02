#include "PluginEditor.h"

namespace
{
const juce::Colour background (0xff10191d);
const juce::Colour chassis (0xff25353b);
const juce::Colour panel (0xff1c2a30);
const juce::Colour edge (0xff41535a);
const juce::Colour brass (0xffd4a45b);
const juce::Colour ivory (0xffeee6d5);
const juce::Colour softText (0xff9eacab);

juce::Point<float> pointOnDial (float centreX, float centreY, float radius, float angle)
{
    return { centreX + std::sin (angle) * radius,
             centreY - std::cos (angle) * radius };
}

juce::String signedDb (float value)
{
    return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
}

void drawScrew (juce::Graphics& g, float x, float y)
{
    g.setColour (juce::Colour (0xff121b1e));
    g.fillEllipse (x - 3.3f, y - 3.3f, 6.6f, 6.6f);
    g.setColour (juce::Colour (0xff718084));
    g.drawLine (x - 1.8f, y + 1.8f, x + 1.8f, y - 1.8f, 0.8f);
}

void drawVuMeter (juce::Graphics& g, juce::Rectangle<float> bounds, float level, bool clip = false)
{
    g.setColour (juce::Colour (0xff0c1214));
    g.fillRoundedRectangle (bounds.translated (0.0f, 3.0f), 7.0f);
    g.setColour (juce::Colour (0xff627175));
    g.fillRoundedRectangle (bounds, 7.0f);
    auto face = bounds.reduced (5.0f);
    g.setColour (juce::Colour (0xffd8d1bf));
    g.fillRoundedRectangle (face, 4.0f);
    g.setColour (juce::Colour (0xff938f83));
    g.drawRoundedRectangle (face, 4.0f, 0.8f);

    const auto cx = face.getCentreX();
    const auto cy = face.getBottom() - 13.0f;
    const auto radius = juce::jmin (face.getWidth() * 0.46f, face.getHeight() * 0.76f);
    constexpr float start = juce::MathConstants<float>::pi * (5.0f / 3.0f);
    constexpr float end = juce::MathConstants<float>::pi * (7.0f / 3.0f);

    juce::Path arc;
    arc.addCentredArc (cx, cy, radius, radius, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff555a55));
    g.strokePath (arc, juce::PathStrokeType (1.0f));

    for (int i = 0; i <= 20; ++i)
    {
        const float t = (float) i / 20.0f;
        const float a = start + (end - start) * t;
        const auto outer = pointOnDial (cx, cy, radius, a);
        const float tick = (i % 2 == 0 ? 8.0f : 4.5f);
        const auto inner = pointOnDial (cx, cy, radius - tick, a);
        g.setColour (i >= 18 ? juce::Colour (0xffa64d3a) : juce::Colour (0xff4b524d));
        g.drawLine (outer.x, outer.y, inner.x, inner.y, i % 2 == 0 ? 1.0f : 0.7f);
    }

    const juce::String ticks[] = { "-24", "-18", "-12", "-6", "-3", "0" };
    for (int i = 0; i < 6; ++i)
    {
        const float t = (float) i / 5.0f;
        const float a = start + (end - start) * t;
        const auto labelPoint = pointOnDial (cx, cy, radius - 18.0f, a);
        g.setColour (juce::Colour (0xff454943));
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
        g.drawText (ticks[i], juce::Rectangle<float> (labelPoint.x - 12.0f, labelPoint.y - 5.0f, 24.0f, 10.0f), juce::Justification::centred);
    }

    const float db = juce::jlimit (-24.0f, 0.0f, juce::Decibels::gainToDecibels (level, -24.0f));
    const float position = juce::jmap (db, -24.0f, 0.0f, 0.0f, 1.0f);
    const float needleAngle = start + (end - start) * position;
    const auto needleTip = pointOnDial (cx, cy, radius - 5.0f, needleAngle);
    g.setColour (juce::Colour (0xffad4838));
    g.drawLine (cx, cy, needleTip.x, needleTip.y, 1.7f);
    g.setColour (juce::Colour (0xff594c40));
    g.fillEllipse (cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
    g.setColour (juce::Colour (0xfff2ebd9));
    g.fillEllipse (cx - 1.0f, cy - 1.0f, 2.0f, 2.0f);

    // LED de clip (se enciende 1,5 s despues de tocar 0 dBFS)
    const auto led = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ face.getRight() - 11.0f, face.getY() + 11.0f });
    g.setColour (clip ? juce::Colour (0xffe5483a) : juce::Colour (0xff6f564f));
    g.fillEllipse (led);
    g.setColour (juce::Colour (0xff3a2b27));
    g.drawEllipse (led, 0.8f);
    if (clip) { g.setColour (juce::Colour (0x55e5483a)); g.fillEllipse (led.expanded (3.0f)); }
}
}

void GoodPreLookAndFeel::drawRotarySlider (juce::Graphics& g, int, int, int width, int height,
                                            float sliderPos, float startAngle, float endAngle,
                                            juce::Slider& slider)
{
    if (slider.getName() == "hpf")
    {
        const float cx = (float) width * 0.5f, cy = (float) height * 0.5f, r = (float) juce::jmin (width, height) * 0.34f;
        const float a = startAngle + sliderPos * (endAngle - startAngle);
        juce::Path track, active;
        track.addCentredArc (cx, cy, r + 4.0f, r + 4.0f, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff4b5c61));
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (sliderPos > 0.001f)
        {
            active.addCentredArc (cx, cy, r + 4.0f, r + 4.0f, 0.0f, startAngle, a, true);
            g.setColour (brass);
            g.strokePath (active, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        juce::ColourGradient metal (juce::Colour (0xffc3bba9), cx - r * 0.5f, cy - r, juce::Colour (0xff595d59), cx + r * 0.55f, cy + r, false);
        g.setGradientFill (metal);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (juce::Colour (0xff111719));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
        const auto tip = pointOnDial (cx, cy, r * 0.78f, a);
        g.setColour (juce::Colour (0xffeee5d1));
        g.drawLine (cx, cy, tip.x, tip.y, 2.2f);
        return;
    }
    const float diameter = (float) juce::jmin (width, height) * 0.70f;
    const float cx = (float) width * 0.5f;
    const float cy = (float) height * 0.51f;
    const float radius = diameter * 0.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    g.setColour (juce::Colour (0xff11191c));
    g.fillEllipse (cx - radius - 2.0f, cy - radius + 3.0f, diameter + 4.0f, diameter + 4.0f);

    juce::Path track;
    track.addCentredArc (cx, cy, radius + 5.0f, radius + 5.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff4b5c61));
    g.strokePath (track, juce::PathStrokeType (4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    for (int i = 0; i <= 20; ++i)
    {
        const float t = (float) i / 20.0f;
        const float tickAngle = startAngle + t * (endAngle - startAngle);
        const float tickOuter = radius + 16.0f;
        const float tickInner = radius + (i % 2 == 0 ? 8.0f : 11.0f);
        const auto innerTick = pointOnDial (cx, cy, tickInner, tickAngle);
        const auto outerTick = pointOnDial (cx, cy, tickOuter, tickAngle);
        g.setColour (i % 2 == 0 ? juce::Colour (0xffd1a65f) : juce::Colour (0xff879293));
        g.drawLine (innerTick.x, innerTick.y, outerTick.x, outerTick.y, i % 2 == 0 ? 1.2f : 0.8f);
    }

    if (sliderPos > 0.001f)
    {
        juce::Path active;
        active.addCentredArc (cx, cy, radius + 5.0f, radius + 5.0f, 0.0f, startAngle, angle, true);
        g.setColour (brass);
        g.strokePath (active, juce::PathStrokeType (4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::ColourGradient metal (juce::Colour (0xffc3bba9), cx - radius * 0.5f, cy - radius,
                                 juce::Colour (0xff595d59), cx + radius * 0.55f, cy + radius, false);
    g.setGradientFill (metal);
    g.fillEllipse (cx - radius, cy - radius, diameter, diameter);
    g.setColour (juce::Colour (0xff111719));
    g.drawEllipse (cx - radius, cy - radius, diameter, diameter, 1.5f);

    const float inner = radius * 0.76f;
    g.setColour (juce::Colour (0xff858579));
    g.fillEllipse (cx - inner, cy - inner, inner * 2.0f, inner * 2.0f);
    g.setColour (juce::Colour (0xff424947));
    g.drawEllipse (cx - inner, cy - inner, inner * 2.0f, inner * 2.0f, 1.0f);

    const float pointerLength = radius * 0.58f;
    const auto pointerTip = pointOnDial (cx, cy, pointerLength, angle);
    g.setColour (juce::Colour (0xffeee5d1));
    g.drawLine (cx, cy, pointerTip.x, pointerTip.y, juce::jmax (2.0f, radius * 0.055f));
    g.setColour (juce::Colour (0xff3d4340));
    g.fillEllipse (cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
}

namespace
{
constexpr int kFooterH = 86;
constexpr int kUserBase = 101, kCustomId = 1000;
}

GoodPreAudioProcessorEditor::GoodPreAudioProcessorEditor (GoodPreAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (980, 520);
    setResizable (true, true);
    setResizeLimits (760, 460, 1360, 800);
    setLookAndFeel (&lookAndFeel);

    for (auto* slider : { &input, &drive, &output })
    {
        slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider->setColour (juce::Slider::rotarySliderFillColourId, brass);
        slider->setColour (juce::Slider::rotarySliderOutlineColourId, edge);
        slider->setColour (juce::Slider::thumbColourId, ivory);
        addAndMakeVisible (*slider);
    }
    hpf.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    hpf.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    hpf.setName ("hpf");
    addAndMakeVisible (hpf);

    inputAttachment = std::make_unique<Attachment> (p.parameters, "input", input);
    driveAttachment = std::make_unique<Attachment> (p.parameters, "drive", drive);
    outputAttachment = std::make_unique<Attachment> (p.parameters, "output", output);
    hpfAttachment = std::make_unique<Attachment> (p.parameters, "hpf", hpf);
    input.setName ("input");
    drive.setName ("drive");
    output.setName ("output");
    // doble clic = valor por defecto
    input.setDoubleClickReturnValue (true, 0.0);
    drive.setDoubleClickReturnValue (true, 0.0);
    output.setDoubleClickReturnValue (true, 0.0);
    hpf.setDoubleClickReturnValue (true, 20.0);

    for (auto* label : { &inputLabel, &driveLabel, &outputLabel, &inputDescription, &driveDescription, &outputDescription,
                         &inputValue, &driveValue, &outputValue,
                         &presetLabel, &inputMeterLabel, &outputMeterLabel, &polarityLabel,
                         &hpfLabel, &hpfValue, &characterLabel, &autoLabel })
        addAndMakeVisible (*label);

    auto setupLabel = [] (juce::Label& label, const juce::String& text, float size, juce::Colour colour,
                          juce::Justification justification, bool bold = false)
    {
        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)));
        label.setColour (juce::Label::textColourId, colour);
        label.setJustificationType (justification);
        label.setInterceptsMouseClicks (false, false);
    };

    setupLabel (inputLabel, "PREAMP", 11.0f, softText, juce::Justification::centred, true);
    setupLabel (driveLabel, "DRIVE", 11.0f, softText, juce::Justification::centred, true);
    setupLabel (outputLabel, "OUTPUT", 11.0f, softText, juce::Justification::centred, true);
    setupLabel (inputDescription, "MIC / LINE GAIN", 8.0f, softText, juce::Justification::centred, true);
    setupLabel (driveDescription, "4x SOFT SATURATION", 8.0f, softText, juce::Justification::centred, true);
    setupLabel (outputDescription, "LEVEL MATCH", 8.0f, softText, juce::Justification::centred, true);
    setupLabel (inputValue, "0.0 dB", 13.0f, ivory, juce::Justification::centred, true);
    setupLabel (driveValue, "0 %", 13.0f, ivory, juce::Justification::centred, true);
    setupLabel (outputValue, "0.0 dB", 13.0f, ivory, juce::Justification::centred, true);
    setupLabel (inputMeterLabel, "INPUT", 10.0f, softText, juce::Justification::centredLeft, true);
    setupLabel (outputMeterLabel, "OUTPUT", 10.0f, softText, juce::Justification::centredLeft, true);
    setupLabel (polarityLabel, "POLARITY", 10.0f, softText, juce::Justification::centredLeft, true);
    setupLabel (presetLabel, "QUICK START", 9.0f, softText, juce::Justification::centredLeft, true);
    setupLabel (hpfLabel, "HIGH PASS", 9.0f, softText, juce::Justification::centredLeft, true);
    setupLabel (hpfValue, "OFF", 12.0f, ivory, juce::Justification::centredLeft, true);
    setupLabel (characterLabel, "CHARACTER", 9.0f, softText, juce::Justification::centredLeft, true);
    setupLabel (autoLabel, "AUTO GAIN", 10.0f, softText, juce::Justification::centredLeft, true);

    // los valores se pueden escribir: doble clic sobre el numero
    auto makeEditable = [this] (juce::Label& label, const char* id)
    {
        label.setInterceptsMouseClicks (true, false);
        label.setEditable (false, true, false);
        label.setColour (juce::Label::backgroundWhenEditingColourId, juce::Colour (0xff172328));
        label.setColour (juce::Label::textWhenEditingColourId, ivory);
        label.onTextChange = [this, &label, id]
        {
            const float v = label.getText().retainCharacters ("0123456789.-+").getFloatValue();
            if (auto* prm = processor.parameters.getParameter (id))
                prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        };
    };
    makeEditable (inputValue, "input");
    makeEditable (driveValue, "drive");
    makeEditable (outputValue, "output");
    inputValue.setTooltip ("Doble clic para escribir un valor");
    driveValue.setTooltip ("Doble clic para escribir un valor");
    outputValue.setTooltip ("Doble clic para escribir un valor");

    // presets
    presets.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff172328));
    presets.setColour (juce::ComboBox::textColourId, ivory);
    presets.setColour (juce::ComboBox::outlineColourId, edge);
    presets.setColour (juce::ComboBox::arrowColourId, brass);
    presets.setJustificationType (juce::Justification::centredLeft);
    rebuildPresetList();
    presets.onChange = [this]
    {
        const int id = presets.getSelectedId();
        if (id >= 1 && id <= GoodPreAudioProcessor::kNumFactory)
        {
            userActive = false;
            processor.applyPreset (id - 1);
        }
        else if (id >= kUserBase && id < kCustomId)
        {
            const auto name = presets.getText();
            if (processor.loadUserPreset (name)) { userActive = true; activeUserName = name; captureUserSnapshot(); }
        }
    };
    addAndMakeVisible (presets);

    auto styleButton = [] (juce::TextButton& b, const juce::String& text)
    {
        b.setButtonText (text);
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff172328));
        b.setColour (juce::TextButton::buttonOnColourId, brass);
        b.setColour (juce::TextButton::textColourOffId, ivory);
        b.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a1f1e));
    };
    styleButton (saveButton, "SAVE");
    styleButton (deleteButton, "DEL");
    saveButton.setTooltip ("Guardar los ajustes actuales como preset propio");
    deleteButton.setTooltip ("Borrar el preset propio elegido");
    saveButton.onClick = [this] { askPresetName(); };
    deleteButton.onClick = [this] { deleteSelectedUserPreset(); };
    addAndMakeVisible (saveButton);
    addAndMakeVisible (deleteButton);

    // comparacion A/B
    for (int i = 0; i < 2; ++i)
    {
        auto& b = abButton[i];
        styleButton (b, i == 0 ? "A" : "B");
        b.setClickingTogglesState (true);
        b.setRadioGroupId (4242);
        b.setToggleState (i == processor.getAbSlot(), juce::dontSendNotification);
        b.onClick = [this, i] { processor.switchAb (i); };
        b.setTooltip ("Compara dos ajustes: lo que cambies en B no toca A");
        addAndMakeVisible (b);
    }

    // caracter
    const char* charNames[3] = { "CLEAN", "WARM", "IRON" };
    const char* charTips[3] = { "Saturacion simetrica (la original de GoodPre)", "Asimetrica: suma armonicos pares, mas calida", "Estilo transformador: los graves saturan antes" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = characterButton[i];
        styleButton (b, charNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (4243);
        b.setTooltip (charTips[i]);
        b.onClick = [this, i]
        {
            if (auto* prm = processor.parameters.getParameter ("character"))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                prm->endChangeGesture();
            }
        };
        addAndMakeVisible (b);
    }

    autoGain.setButtonText ("");
    autoGain.setColour (juce::ToggleButton::tickColourId, brass);
    autoGain.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (0xff57656a));
    autoGain.setTooltip ("Compensa lo que sube el volumen al aumentar el Drive (referencia: senal a -18 dBFS RMS)");
    autoGain.getToggleStateValue().referTo (processor.parameters.getParameterAsValue ("autogain"));
    addAndMakeVisible (autoGain);
    hpf.setTooltip ("Filtro pasaaltos (12 dB/oct). Al minimo esta apagado");

    polarity.setButtonText ("INV");
    polarity.setColour (juce::ToggleButton::textColourId, ivory);
    polarity.setColour (juce::ToggleButton::tickColourId, brass);
    polarity.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (0xff57656a));
    polarity.setTooltip ("Invert signal polarity");
    polarity.getToggleStateValue().referTo (processor.parameters.getParameterAsValue ("polarity"));
    addAndMakeVisible (polarity);

    addAndMakeVisible (tooltipWindow);
    startTimerHz (30);
}

GoodPreAudioProcessorEditor::~GoodPreAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void GoodPreAudioProcessorEditor::rebuildPresetList (const juce::String& select)
{
    presets.clear (juce::dontSendNotification);
    for (int i = 0; i < GoodPreAudioProcessor::kNumFactory; ++i)
        presets.addItem (GoodPreAudioProcessor::factoryName (i), i + 1);
    const auto users = processor.getUserPresetNames();
    if (! users.isEmpty())
    {
        presets.addSeparator();
        presets.addSectionHeading ("My presets");
        for (int i = 0; i < users.size(); ++i)
            presets.addItem (users[i], kUserBase + i);
        presets.addSeparator();
    }
    presets.addItem ("Custom Settings", kCustomId);
    int id = kCustomId;
    if (select.isNotEmpty())
        for (int i = 0; i < users.size(); ++i)
            if (users[i] == select) id = kUserBase + i;
    presets.setSelectedId (id, juce::dontSendNotification);
}

void GoodPreAudioProcessorEditor::captureUserSnapshot()
{
    static const char* ids[] = { "input", "drive", "output", "character", "autogain", "hpf" };
    for (int i = 0; i < 6; ++i) userSnapshot[(size_t) i] = processor.parameters.getRawParameterValue (ids[i])->load();
}

bool GoodPreAudioProcessorEditor::userSnapshotMatches() const
{
    static const char* ids[] = { "input", "drive", "output", "character", "autogain", "hpf" };
    for (int i = 0; i < 6; ++i)
        if (std::abs (processor.parameters.getRawParameterValue (ids[i])->load() - userSnapshot[(size_t) i]) > 0.06f) return false;
    return true;
}

void GoodPreAudioProcessorEditor::askPresetName()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", userActive ? activeUserName : juce::String(), "");
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int result)
    {
        const auto name = w->getTextEditorContents ("name").trim();
        if (result == 1 && name.isNotEmpty() && processor.saveUserPreset (name))
        {
            userActive = true; activeUserName = juce::File::createLegalFileName (name);
            captureUserSnapshot();
            rebuildPresetList (activeUserName);
        }
        delete w;
    }), false);
}

void GoodPreAudioProcessorEditor::deleteSelectedUserPreset()
{
    const int id = presets.getSelectedId();
    if (id < kUserBase || id >= kCustomId) return;
    const auto name = presets.getText();
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                      .withTitle ("Borrar preset").withMessage ("Borrar \"" + name + "\"?")
                                      .withButton ("Borrar", 1).withButton ("Cancelar", 0).withAssociatedComponent (this),
                                  [this, name] (int result)
    {
        if (result == 1 && processor.deleteUserPreset (name)) { userActive = false; rebuildPresetList(); }
    });
}

void GoodPreAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    auto outer = getLocalBounds().toFloat().reduced (7.0f);
    g.setColour (juce::Colour (0xff080d0f));
    g.fillRoundedRectangle (outer.translated (0.0f, 3.0f), 12.0f);
    g.setColour (chassis);
    g.fillRoundedRectangle (outer, 12.0f);
    g.setColour (juce::Colour (0xff526269));
    g.drawRoundedRectangle (outer, 12.0f, 1.0f);

    auto work = getLocalBounds().reduced (20);
    const auto header = work.removeFromTop (62);
    const auto footer = work.removeFromBottom (kFooterH);
    auto body = work;
    const int gap = 12;
    const int metersWidth = juce::jlimit (236, 304, body.getWidth() / 3);
    const auto controlsArea = body.withWidth (body.getWidth() - metersWidth - gap);
    auto metersArea = body.withX (controlsArea.getRight() + gap).withWidth (metersWidth);

    g.setColour (juce::Colour (0xff34464c));
    g.drawHorizontalLine (header.getBottom(), 20.0f, (float) getWidth() - 20.0f);

    auto controls = controlsArea.toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (controls, 9.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (controls, 9.0f, 0.9f);
    auto meters = metersArea.toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (meters, 9.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (meters, 9.0f, 0.9f);

    const int cardGap = 7;
    const int cardW = (controlsArea.getWidth() - cardGap * 2) / 3;
    for (int i = 0; i < 3; ++i)
    {
        auto card = juce::Rectangle<int> (controlsArea.getX() + i * (cardW + cardGap), controlsArea.getY(), cardW, controlsArea.getHeight()).toFloat().reduced (5.0f, 0.0f);
        g.setColour (juce::Colour (0xff24333a));
        g.fillRoundedRectangle (card, 7.0f);
        g.setColour (juce::Colour (0xff34454b));
        g.drawRoundedRectangle (card, 7.0f, 0.8f);
        drawScrew (g, card.getX() + 9.0f, card.getY() + 9.0f);
        drawScrew (g, card.getRight() - 9.0f, card.getY() + 9.0f);
        drawScrew (g, card.getX() + 9.0f, card.getBottom() - 9.0f);
        drawScrew (g, card.getRight() - 9.0f, card.getBottom() - 9.0f);
    }

    auto headerTitle = juce::Rectangle<float> (38.0f, 17.0f, 220.0f, 33.0f);
    g.setColour (brass);
    g.fillRoundedRectangle (juce::Rectangle<float> (24.0f, 20.0f, 4.0f, 33.0f), 2.0f);
    g.setColour (ivory);
    g.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
    g.drawText ("GoodPre", headerTitle, juce::Justification::centredLeft);
    g.setColour (softText);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("ANALOG-STYLE PREAMPLIFIER   /   STEREO",
                juce::Rectangle<float> (40.0f, 49.0f, 320.0f, 14.0f), juce::Justification::centredLeft);

    g.setColour (softText);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("DUAL VU  /  dBFS RMS",
                juce::Rectangle<float> ((float) metersArea.getX() + 16.0f, (float) metersArea.getY() + 10.0f,
                                        (float) metersArea.getWidth() - 32.0f, 16.0f), juce::Justification::centredLeft);

    auto meterInner = metersArea.reduced (15, 30);
    const int labelH = 16;
    const int meterGap = 13;
    const int oneH = (meterInner.getHeight() - labelH * 2 - meterGap) / 2;
    auto inBounds = juce::Rectangle<float> ((float) meterInner.getX(), (float) (meterInner.getY() + labelH),
                                            (float) meterInner.getWidth(), (float) oneH);
    auto outBounds = juce::Rectangle<float> ((float) meterInner.getX(), (float) (meterInner.getY() + labelH + oneH + meterGap + labelH),
                                             (float) meterInner.getWidth(), (float) oneH);
    drawVuMeter (g, inBounds, processor.inputRms.load());
    drawVuMeter (g, outBounds, processor.outputRms.load(), processor.outputClip.load());

    g.setColour (juce::Colour (0xff34464c));
    g.drawHorizontalLine (footer.getY(), 20.0f, (float) getWidth() - 20.0f);
}

void GoodPreAudioProcessorEditor::resized()
{
    auto work = getLocalBounds().reduced (20);
    auto header = work.removeFromTop (62);
    auto footer = work.removeFromBottom (kFooterH);
    auto body = work;
    const int gap = 12;
    const int metersWidth = juce::jlimit (236, 304, body.getWidth() / 3);
    const auto controlsArea = body.withWidth (body.getWidth() - metersWidth - gap);
    auto metersArea = body.withX (controlsArea.getRight() + gap).withWidth (metersWidth);

    // cabecera: A/B + presets + guardar/borrar
    const int right = getWidth() - 24;
    deleteButton.setBounds (right - 44, 29, 44, 29);
    saveButton.setBounds (right - 44 - 6 - 48, 29, 48, 29);
    presets.setBounds (saveButton.getX() - 6 - 200, 29, 200, 29);
    presetLabel.setBounds (presets.getX(), 13, 200, 14);
    abButton[1].setBounds (presets.getX() - 12 - 32, 29, 32, 29);
    abButton[0].setBounds (abButton[1].getX() - 4 - 32, 29, 32, 29);

    const int cardGap = 7;
    const int cardW = (controlsArea.getWidth() - cardGap * 2) / 3;
    juce::Label* titleLabels[] = { &inputLabel, &driveLabel, &outputLabel };
    juce::Label* valueLabels[] = { &inputValue, &driveValue, &outputValue };
    juce::Slider* sliders[] = { &input, &drive, &output };
    const int dialDiameter = juce::jmax (94, juce::jmin (190, cardW - 14, controlsArea.getHeight() - 80));
    juce::Label* descriptions[] = { &inputDescription, &driveDescription, &outputDescription };

    for (int i = 0; i < 3; ++i)
    {
        const int x = controlsArea.getX() + i * (cardW + cardGap) + 5;
        const int y = controlsArea.getY() + 8;
        const int w = cardW - 10;
        titleLabels[i]->setBounds (x + 10, y + 7, w - 20, 20);
        const int centerX = x + w / 2;
        const int dialY = y + 28;
        sliders[i]->setBounds (centerX - dialDiameter / 2, dialY, dialDiameter, dialDiameter);
        valueLabels[i]->setBounds (x + 5, dialY + dialDiameter + 2, w - 10, 22);
        descriptions[i]->setBounds (x + 5, dialY + dialDiameter + 22, w - 10, 15);
    }

    const int meterX = metersArea.getX() + 15;
    const int meterW = metersArea.getWidth() - 30;
    const int meterInnerY = metersArea.getY() + 30;
    const int labelH = 16;
    const int meterGap = 13;
    const int meterH = (metersArea.getHeight() - 60 - labelH * 2 - meterGap) / 2;
    inputMeterLabel.setBounds (meterX, meterInnerY, meterW, labelH);
    outputMeterLabel.setBounds (meterX, meterInnerY + labelH + meterH + meterGap, meterW, labelH);

    // pie: pasaaltos, caracter, auto gain, polaridad
    const int fy = footer.getY() + 8;
    hpfLabel.setBounds (footer.getX() + 8, fy, 90, 14);
    hpf.setBounds (footer.getX() + 2, fy + 12, 62, 62);
    hpfValue.setBounds (footer.getX() + 68, fy + 33, 70, 22);

    const int cx = footer.getX() + 170;
    characterLabel.setBounds (cx, fy + 4, 120, 14);
    for (int i = 0; i < 3; ++i)
        characterButton[i].setBounds (cx + i * 70, fy + 28, 66, 32);

    const int ax = cx + 3 * 70 + 36;
    autoLabel.setBounds (ax + 38, fy + 30, 90, 24);
    autoGain.setBounds (ax, fy + 27, 46, 30);

    polarityLabel.setBounds (footer.getRight() - 126, footer.getY() + 35, 70, 24);
    polarity.setBounds (footer.getRight() - 54, footer.getY() + 32, 46, 30);
    juce::ignoreUnused (header);
}

void GoodPreAudioProcessorEditor::timerCallback()
{
    auto v = [this] (const char* id) { return processor.parameters.getRawParameterValue (id)->load(); };
    const float inputDb = v ("input"), driveAmount = v ("drive"), outputDb = v ("output"), hpfHz = v ("hpf");
    if (! inputValue.isBeingEdited())  inputValue.setText (signedDb (inputDb), juce::dontSendNotification);
    if (! driveValue.isBeingEdited())  driveValue.setText (juce::String (driveAmount, 1) + " %", juce::dontSendNotification);
    if (! outputValue.isBeingEdited()) outputValue.setText (signedDb (outputDb), juce::dontSendNotification);
    hpfValue.setText (hpfHz > 21.0f ? juce::String ((int) std::lround (hpfHz)) + " Hz" : juce::String ("OFF"), juce::dontSendNotification);

    // preset elegido: de fabrica, propio o "Custom"
    int selectedId = kCustomId;
    for (int i = 0; i < GoodPreAudioProcessor::kNumFactory; ++i)
        if (processor.factoryMatches (i)) { selectedId = i + 1; break; }
    if (selectedId == kCustomId && userActive && userSnapshotMatches())
        for (int i = 0; i < presets.getNumItems(); ++i)
            if (presets.getItemId (i) >= kUserBase && presets.getItemId (i) < kCustomId && presets.getItemText (i) == activeUserName)
                selectedId = presets.getItemId (i);
    if (presets.getSelectedId() != selectedId)
        presets.setSelectedId (selectedId, juce::dontSendNotification);

    const int ch = juce::jlimit (0, 2, (int) std::lround (v ("character")));
    for (int i = 0; i < 3; ++i)
        if (characterButton[i].getToggleState() != (i == ch)) characterButton[i].setToggleState (i == ch, juce::dontSendNotification);
    for (int i = 0; i < 2; ++i)
        if (abButton[i].getToggleState() != (i == processor.getAbSlot())) abButton[i].setToggleState (i == processor.getAbSlot(), juce::dontSendNotification);
    deleteButton.setEnabled (presets.getSelectedId() >= kUserBase && presets.getSelectedId() < kCustomId);

    auto db = [] (float lin) { return juce::Decibels::gainToDecibels (lin, -100.0f); };
    inputMeterLabel.setText ("INPUT   RMS " + juce::String (db (processor.inputRms.load()), 1) + "   PK " + juce::String (db (processor.inputPeak.load()), 1) + " dBFS", juce::dontSendNotification);
    outputMeterLabel.setText ("OUTPUT   RMS " + juce::String (db (processor.outputRms.load()), 1) + "   PK " + juce::String (db (processor.outputPeak.load()), 1) + " dBFS", juce::dontSendNotification);
    repaint();
}
