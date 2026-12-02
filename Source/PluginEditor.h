#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class GoodPreLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

class GoodPreAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GoodPreAudioProcessorEditor (GoodPreAudioProcessor&);
    ~GoodPreAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void rebuildPresetList (const juce::String& select = {});
    void captureUserSnapshot();
    bool userSnapshotMatches() const;
    void askPresetName();
    void deleteSelectedUserPreset();

    GoodPreAudioProcessor& processor;
    GoodPreLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 600 };
    juce::ComboBox presets;
    juce::TextButton saveButton, deleteButton, abButton[2], characterButton[3];
    juce::Label presetLabel, inputLabel, driveLabel, outputLabel;
    juce::Label inputDescription, driveDescription, outputDescription;
    juce::Label inputValue, driveValue, outputValue;
    juce::Label inputMeterLabel, outputMeterLabel, polarityLabel;
    juce::Label hpfLabel, hpfValue, characterLabel, autoLabel;
    juce::Slider input, drive, output, hpf;
    juce::ToggleButton polarity { "" }, autoGain { "" };
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> inputAttachment, driveAttachment, outputAttachment, hpfAttachment;
    bool userActive = false;
    juce::String activeUserName;
    std::array<float, 6> userSnapshot {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GoodPreAudioProcessorEditor)
};
