#pragma once
#include <JuceHeader.h>
#include "Saturator.h"

class GoodPreAudioProcessor final : public juce::AudioProcessor
{
public:
    GoodPreAudioProcessor();
    ~GoodPreAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GoodPre"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Medidores: pico (con caida suave), nivel RMS con balistica de VU (300 ms) y aviso de clip
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f }, inputRms { 0.0f }, outputRms { 0.0f };
    std::atomic<bool> outputClip { false };

    // Presets de fabrica y de usuario
    static constexpr int kNumFactory = 10;
    static const char* factoryName (int index);
    void applyPreset (int index);
    bool factoryMatches (int index) const;
    static juce::File userPresetDirectory();
    juce::StringArray getUserPresetNames() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);

    // Comparacion A/B
    int getAbSlot() const { return abSlot; }
    void switchAb (int slot);

    int getLatencyForTests() const { return latencySamples; }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void setHighPass (double fc, double fs)
        {
            const double w = 2.0 * juce::MathConstants<double>::pi * fc / fs, c = std::cos (w), al = std::sin (w) / (2.0 * 0.70710678);
            const double a0 = 1.0 + al;
            b0 = (1.0 + c) * 0.5 / a0; b1 = -(1.0 + c) / a0; b2 = b0; a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
        }
        double process (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void reset() { z1 = z2 = 0.0; }
    };

    static constexpr int kChunk = 32;
    void processChunk (juce::AudioBuffer<float>& buffer, int start, int n, int channels);
    void snapshotParams (juce::ValueTree& dest) const;
    void restoreSnapshot (const juce::ValueTree& src);
    static double autoGainDb (int character, double drive);

    juce::dsp::Oversampling<float> oversampling { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 256 };
    double sr = 44100.0;
    int latencySamples = 0;
    bool needsInit = true, wetActive = false;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> sIn, sOut, sDrive, sWet, sHpMix, sComp, sChar;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> sHpFreq;
    float lastHpFreq = 0.0f;
    Biquad hpf[2];
    gp::SatState sat[2];
    gp::SatCoefs satCoefs;
    int curChar = 0, prevChar = 0;
    float charFade = 1.0f;

    // parametros del bloque actual
    float pDrive = 0.0f, pHpf = 20.0f;
    bool pAuto = false;

    // medidores
    double msIn[2] = { 0, 0 }, msOut[2] = { 0, 0 };
    float blockInPeak = 0.0f, blockOutPeak = 0.0f;
    int clipHold = 0;
    double rmsCoef = 0.0;

    // buffers de trabajo
    float wetBuf[2][kChunk], dryBuf[2][kChunk];
    float driveArr[kChunk], charArr[kChunk];

    // A/B
    int abSlot = 0;
    juce::ValueTree abState[2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GoodPreAudioProcessor)
};
