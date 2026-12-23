#pragma once
#include "PluginProcessor.h"

class FlorDeFuegoAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit FlorDeFuegoAudioProcessorEditor(FlorDeFuegoAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    FlorDeFuegoAudioProcessor& processor;
    juce::Label title, credit, sampleALabel, sampleBLabel;
    juce::TextButton loadA { "LOAD VOICE" }, loadB { "LOAD GUITAR / TEXTURE" };
    juce::Slider voice, instrument, harmony, mix, interval1, interval2, drift;
    juce::Label labels[7];
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> attachments[7];
    void styleSlider(juce::Slider&, const juce::String&, int);
    void chooseFile(int slot);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FlorDeFuegoAudioProcessorEditor)
};
