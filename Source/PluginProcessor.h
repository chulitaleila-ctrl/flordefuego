#pragma once
#include <JuceHeader.h>
#include <memory>

class FlorDeFuegoAudioProcessor : public juce::AudioProcessor
{
public:
    FlorDeFuegoAudioProcessor();
    ~FlorDeFuegoAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FlorDeFuego"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void loadSample(int slot, const juce::File& file);
    juce::String getSampleName(int slot) const;
    juce::AudioProcessorValueTreeState parameters;

private:
    struct Sample { juce::AudioBuffer<float> audio; double rate = 44100.0; juce::String name; };
    std::shared_ptr<Sample> samples[2];
    juce::AudioFormatManager formats;
    juce::AudioBuffer<float> pitchBuffer;
    int writePosition = 0;
    double currentRate = 44100.0;
    float readHead[2] = { 0.0f, 0.5f };
    juce::Random random;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    float shiftedSample(int channel, float semitones, int head);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FlorDeFuegoAudioProcessor)
};
