#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct Factory { const char* name; float input, drive, output; int character; bool autoGain; float hpf; };
const Factory kFactory[GoodPreAudioProcessor::kNumFactory] = {
    { "Clean Capture",   0.0f,  0.0f,  0.0f, 0, false, 20.0f },
    { "Console Punch",       8.0f, 32.0f, -8.0f, 0, false, 20.0f },
    { "Warm Vocal",      6.0f, 48.0f, -6.0f, 0, false, 20.0f },
    { "Bass Weight",     5.0f, 38.0f, -5.0f, 0, false, 20.0f },
    { "Drum Bite",      10.0f, 58.0f, -10.0f, 0, false, 20.0f },
    { "Acoustic Detail", 3.0f, 18.0f, -3.0f, 0, false, 20.0f },
    // nuevos: aprovechan Character, Auto Gain y el filtro pasaaltos
    { "Warm DI",         4.0f, 30.0f,  0.0f, 1, true,  20.0f },
    { "Iron Bass DI",    6.0f, 45.0f,  0.0f, 2, true,  30.0f },
    { "Tight Guitar DI", 5.0f, 35.0f,  0.0f, 1, true,  80.0f },
    { "Vocal Air",       6.0f, 12.0f,  0.0f, 0, true,  80.0f }
};
// Subida de nivel (dB) que mete el Drive con ruido rosa a -18 dBFS RMS, cada 10 % de Drive (medida con Saturator.h)
const double kBoostDb[gp::NumCharacters][11] = {
    { 0.0, 0.5, 1.5, 2.9, 4.5, 6.1, 7.6, 9.0, 10.3, 11.6, 12.7 },
    { 0.0, 0.5, 1.6, 3.2, 5.0, 7.0, 8.9, 10.8, 12.5, 14.2, 15.7 },
    { 0.0, 0.6, 1.9, 3.7, 5.8, 7.8, 9.6, 11.4, 12.9, 14.4, 15.7 }
};
const char* const kParamIds[] = { "input", "drive", "output", "polarity", "character", "autogain", "hpf" };
}

GoodPreAudioProcessor::GoodPreAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "GOODPRE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout GoodPreAudioProcessor::createParameterLayout()
{
    using P = juce::AudioProcessorValueTreeState;
    P::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> ("input", "Input", juce::NormalisableRange<float> (-24.0f, 36.0f, 0.1f), 0.0f, "dB"));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("drive", "Drive", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, "%"));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("output", "Output", juce::NormalisableRange<float> (-36.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.add (std::make_unique<juce::AudioParameterBool> ("polarity", "Polarity", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> ("character", "Character", juce::StringArray { "Clean", "Warm", "Iron" }, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> ("autogain", "Auto Gain", false));
    {
        juce::NormalisableRange<float> r (20.0f, 300.0f, 1.0f);
        r.setSkewForCentre (80.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> ("hpf", "High Pass", r, 20.0f, "Hz"));
    }
    return layout;
}

bool GoodPreAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void GoodPreAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    oversampling.reset();
    oversampling.initProcessing ((size_t) kChunk);
    latencySamples = (int) std::lround (oversampling.getLatencyInSamples());
    setLatencySamples (latencySamples);                                   // el DAW compensa el sobremuestreo
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) kChunk, 2 };
    dryDelay.prepare (spec);
    dryDelay.setDelay ((float) latencySamples);
    dryDelay.reset();
    satCoefs.set (sampleRate * 4.0);
    rmsCoef = 1.0 - std::exp (-1.0 / (0.3 * sampleRate));
    for (auto& f : hpf) f.reset();
    for (auto& s : sat) s = {};
    for (auto& m : msIn) m = 0.0;
    for (auto& m : msOut) m = 0.0;
    sIn.reset (sampleRate, 0.02);  sOut.reset (sampleRate, 0.02);  sDrive.reset (sampleRate, 0.02);
    sWet.reset (sampleRate, 0.01); sHpMix.reset (sampleRate, 0.02); sComp.reset (sampleRate, 0.03);
    sChar.reset (sampleRate, 0.025); sHpFreq.reset (sampleRate, 0.03);
    needsInit = true; wetActive = false; lastHpFreq = 0.0f; clipHold = 0;
}

void GoodPreAudioProcessor::releaseResources() {}

double GoodPreAudioProcessor::autoGainDb (int character, double drive)
{
    const double pos = juce::jlimit (0.0, 1.0, drive) * 10.0;
    const int i = juce::jmin (9, (int) pos);
    const double f = pos - i;
    const auto* t = kBoostDb[juce::jlimit (0, gp::NumCharacters - 1, character)];
    return -(t[i] + (t[i + 1] - t[i]) * f);
}

void GoodPreAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (getTotalNumInputChannels(), 2);
    const int total = buffer.getNumSamples();
    for (int ch = getTotalNumOutputChannels(); ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);

    const float inputDb  = parameters.getRawParameterValue ("input")->load();
    const float drive    = parameters.getRawParameterValue ("drive")->load() / 100.0f;
    const float outputDb = parameters.getRawParameterValue ("output")->load();
    const bool invert    = parameters.getRawParameterValue ("polarity")->load() > 0.5f;
    const int character  = juce::jlimit (0, gp::NumCharacters - 1, (int) std::lround (parameters.getRawParameterValue ("character")->load()));
    pAuto = parameters.getRawParameterValue ("autogain")->load() > 0.5f;
    pHpf  = parameters.getRawParameterValue ("hpf")->load();
    pDrive = drive;

    const float inGain  = juce::Decibels::decibelsToGain (inputDb);
    const float outGain = juce::Decibels::decibelsToGain (outputDb) * (invert ? -1.0f : 1.0f);
    const float hpOn = pHpf > 21.0f ? 1.0f : 0.0f;
    const float wetTarget = drive > 0.001f ? 1.0f : 0.0f;

    if (needsInit)
    {
        sIn.setCurrentAndTargetValue (inGain); sOut.setCurrentAndTargetValue (outGain); sDrive.setCurrentAndTargetValue (drive);
        sWet.setCurrentAndTargetValue (wetTarget); sHpMix.setCurrentAndTargetValue (hpOn);
        sHpFreq.setCurrentAndTargetValue (juce::jmax (25.0f, pHpf));
        curChar = prevChar = character; charFade = 1.0f; sChar.setCurrentAndTargetValue (1.0f);
        sComp.setCurrentAndTargetValue (1.0f);
        needsInit = false;
    }
    if (character != curChar)            // cambio de caracter: fundido entre las dos curvas
    {
        prevChar = curChar; curChar = character;
        sChar.setCurrentAndTargetValue (0.0f); sChar.setTargetValue (1.0f);
    }
    sIn.setTargetValue (inGain); sOut.setTargetValue (outGain); sDrive.setTargetValue (drive);
    sWet.setTargetValue (wetTarget); sHpMix.setTargetValue (hpOn); sHpFreq.setTargetValue (juce::jmax (25.0f, pHpf));

    blockInPeak = blockOutPeak = 0.0f;
    for (int pos = 0; pos < total; pos += kChunk)
        processChunk (buffer, pos, juce::jmin (kChunk, total - pos), channels);

    const float decay = (float) std::exp (-(double) total / (sr * 0.4));
    inputPeak.store (juce::jmax (blockInPeak, inputPeak.load() * decay));
    outputPeak.store (juce::jmax (blockOutPeak, outputPeak.load() * decay));
    inputRms.store ((float) std::sqrt (juce::jmax (msIn[0], channels > 1 ? msIn[1] : 0.0)));
    outputRms.store ((float) std::sqrt (juce::jmax (msOut[0], channels > 1 ? msOut[1] : 0.0)));
    if (blockOutPeak >= 1.0f) clipHold = (int) (sr * 1.5); else clipHold = juce::jmax (0, clipHold - total);
    outputClip.store (clipHold > 0);
}

void GoodPreAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int n, int channels)
{
    // ---- valores suavizados, uno por muestra
    float inG[kChunk], outG[kChunk], wetM[kChunk], hpM[kChunk], compG[kChunk];
    for (int i = 0; i < n; ++i)
    {
        inG[i] = sIn.getNextValue(); outG[i] = sOut.getNextValue();
        driveArr[i] = sDrive.getNextValue(); wetM[i] = sWet.getNextValue(); hpM[i] = sHpMix.getNextValue();
        charArr[i] = sChar.getNextValue();
        double compDb = 0.0;
        if (pAuto)
            compDb = (1.0 - charArr[i]) * autoGainDb (prevChar, driveArr[i]) + charArr[i] * autoGainDb (curChar, driveArr[i]);
        sComp.setTargetValue (juce::Decibels::decibelsToGain ((float) compDb));
        compG[i] = sComp.getNextValue();
    }
    const float hz = sHpFreq.getNextValue();
    for (int i = 1; i < n; ++i) sHpFreq.getNextValue();
    if (std::abs (hz - lastHpFreq) > 0.002f * hz) { for (auto& f : hpf) f.setHighPass (hz, sr); lastHpFreq = hz; }

    // ---- 1. entrada: pasaaltos opcional, ganancia, medidores
    for (int ch = 0; ch < channels; ++ch)
    {
        float* data = buffer.getWritePointer (ch, start);
        for (int i = 0; i < n; ++i)
        {
            const double x = data[i];
            const double hp = hpf[ch].process (x);
            const float v = (float) ((x + (hp - x) * hpM[i]) * inG[i]);
            blockInPeak = juce::jmax (blockInPeak, std::abs (v));
            msIn[ch] += rmsCoef * ((double) v * v - msIn[ch]);
            wetBuf[ch][i] = v;
            dryDelay.pushSample (ch, v);
            dryBuf[ch][i] = dryDelay.popSample (ch);
        }
    }

    // ---- 2. saturacion sobremuestreada x4 (solo cuando hace falta)
    const bool needWet = sWet.isSmoothing() || sWet.getTargetValue() > 0.0f || wetM[0] > 0.0f;
    if (needWet)
    {
        if (! wetActive) { oversampling.reset(); for (auto& s : sat) s = {}; wetActive = true; }
        float* ptrs[2] = { wetBuf[0], wetBuf[1] };
        juce::dsp::AudioBlock<float> block (ptrs, (size_t) channels, (size_t) n);
        auto up = oversampling.processSamplesUp (block);
        const int numUp = (int) up.getNumSamples();
        const bool fading = charArr[n - 1] < 1.0f || charArr[0] < 1.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            float* d = up.getChannelPointer ((size_t) ch);
            for (int k = 0; k < numUp; ++k)
            {
                const int b = juce::jmin (n - 1, k >> 2);
                const double dr = driveArr[b], x = d[k];
                double s;
                if (fading)
                {
                    const double f = charArr[b];
                    s = (1.0 - f) * gp::saturate (prevChar, x, dr, sat[ch], satCoefs) + f * gp::saturate (curChar, x, dr, sat[ch], satCoefs);
                }
                else
                    s = gp::saturate (curChar, x, dr, sat[ch], satCoefs);
                d[k] = (float) (x + dr * (s - x));
            }
        }
        oversampling.processSamplesDown (block);
        if (! sWet.isSmoothing() && sWet.getTargetValue() <= 0.0f) wetActive = false;
    }
    else
        wetActive = false;

    // ---- 3. mezcla seca/saturada, auto gain, salida, medidores
    for (int ch = 0; ch < channels; ++ch)
    {
        float* data = buffer.getWritePointer (ch, start);
        for (int i = 0; i < n; ++i)
        {
            const float m = needWet ? wetM[i] : 0.0f;
            const float mixed = dryBuf[ch][i] * (1.0f - m) + wetBuf[ch][i] * m;
            const float y = mixed * compG[i] * outG[i];
            blockOutPeak = juce::jmax (blockOutPeak, std::abs (y));
            msOut[ch] += rmsCoef * ((double) y * y - msOut[ch]);
            data[i] = y;
        }
    }
}

//==============================================================================
const char* GoodPreAudioProcessor::factoryName (int index) { return kFactory[juce::jlimit (0, kNumFactory - 1, index)].name; }

void GoodPreAudioProcessor::applyPreset (int index)
{
    const auto& f = kFactory[juce::jlimit (0, kNumFactory - 1, index)];
    const float values[7] = { f.input, f.drive, f.output, 0.0f, (float) f.character, f.autoGain ? 1.0f : 0.0f, f.hpf };
    for (int i = 0; i < 7; ++i)
        if (i != 3)                                  // la polaridad no es parte del preset
            if (auto* p = parameters.getParameter (kParamIds[i]))
                p->setValueNotifyingHost (p->convertTo0to1 (values[i]));
}

bool GoodPreAudioProcessor::factoryMatches (int index) const
{
    const auto& f = kFactory[juce::jlimit (0, kNumFactory - 1, index)];
    auto v = [this] (const char* id) { return parameters.getRawParameterValue (id)->load(); };
    return std::abs (v ("input") - f.input) < 0.06f && std::abs (v ("drive") - f.drive) < 0.06f && std::abs (v ("output") - f.output) < 0.06f
        && (int) std::lround (v ("character")) == f.character && (v ("autogain") > 0.5f) == f.autoGain && std::abs (v ("hpf") - f.hpf) < 0.6f;
}

juce::File GoodPreAudioProcessor::userPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("GoodPre").getChildFile ("Presets");
}

juce::StringArray GoodPreAudioProcessor::getUserPresetNames() const
{
    juce::StringArray names;
    for (auto& f : userPresetDirectory().findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

bool GoodPreAudioProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;
    auto dir = userPresetDirectory();
    if (! dir.createDirectory().wasOk()) return false;
    juce::XmlElement xml ("GoodPrePreset");
    xml.setAttribute ("name", name);
    for (auto* id : kParamIds)
        if (auto* p = parameters.getParameter (id))
            xml.setAttribute (id, (double) p->convertFrom0to1 (p->getValue()));
    return xml.writeTo (dir.getChildFile (name + ".xml"));
}

bool GoodPreAudioProcessor::loadUserPreset (const juce::String& name)
{
    auto xml = juce::XmlDocument::parse (userPresetDirectory().getChildFile (name + ".xml"));
    if (xml == nullptr || ! xml->hasTagName ("GoodPrePreset")) return false;
    for (auto* id : kParamIds)
        if (xml->hasAttribute (id))
            if (auto* p = parameters.getParameter (id))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) xml->getDoubleAttribute (id)));
    return true;
}

bool GoodPreAudioProcessor::deleteUserPreset (const juce::String& name)
{
    return userPresetDirectory().getChildFile (name + ".xml").deleteFile();
}

//==============================================================================
void GoodPreAudioProcessor::snapshotParams (juce::ValueTree& dest) const
{
    dest = juce::ValueTree ("AB");
    for (auto* id : kParamIds)
        if (auto* p = parameters.getParameter (id))
            dest.setProperty (id, (double) p->convertFrom0to1 (p->getValue()), nullptr);
}

void GoodPreAudioProcessor::restoreSnapshot (const juce::ValueTree& src)
{
    for (auto* id : kParamIds)
        if (src.hasProperty (id))
            if (auto* p = parameters.getParameter (id))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) (double) src.getProperty (id)));
}

void GoodPreAudioProcessor::switchAb (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot && abState[1 - slot].isValid()) return;
    snapshotParams (abState[abSlot]);                 // guarda lo que se estaba oyendo
    abSlot = slot;
    if (abState[slot].isValid()) restoreSnapshot (abState[slot]);
}

void GoodPreAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void GoodPreAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (parameters.state.getType())) parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* GoodPreAudioProcessor::createEditor() { return new GoodPreAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GoodPreAudioProcessor(); }
