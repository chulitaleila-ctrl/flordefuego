#include "PluginProcessor.h"
#include "PluginEditor.h"

FlorDeFuegoAudioProcessor::FlorDeFuegoAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameters())
{
    formats.registerBasicFormats();
}

juce::AudioProcessorValueTreeState::ParameterLayout FlorDeFuegoAudioProcessor::createParameters()
{
    using P = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<P>("sampleA", "Voice layer", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<P>("sampleB", "Instrument layer", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<P>("wet", "Harmony", 0.0f, 1.0f, 0.65f));
    p.add(std::make_unique<P>("mix", "Output mix", 0.0f, 1.0f, 0.8f));
    p.add(std::make_unique<P>("shift1", "Voice I", -12.0f, 12.0f, 4.0f));
    p.add(std::make_unique<P>("shift2", "Voice II", -24.0f, 24.0f, 7.0f));
    p.add(std::make_unique<P>("space", "Phase drift", 0.0f, 1.0f, 0.25f));
    return p;
}

void FlorDeFuegoAudioProcessor::prepareToPlay(double sr, int)
{
    currentRate = sr;
    pitchBuffer.setSize(2, juce::jmax(2048, (int) (sr * 0.25)));
    pitchBuffer.clear();
    writePosition = 0;
    readHead[0] = 0.0f;
    readHead[1] = 0.5f;
}

void FlorDeFuegoAudioProcessor::releaseResources() {}

bool FlorDeFuegoAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void FlorDeFuegoAudioProcessor::loadSample(int slot, const juce::File& file)
{
    if (slot < 0 || slot > 1 || !file.existsAsFile()) return;
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (!reader) return;
    auto s = std::make_shared<Sample>();
    const int length = (int) juce::jmin((juce::int64) (reader->lengthInSamples), (juce::int64) (reader->sampleRate * 120.0));
    if (length <= 0) return;
    s->audio.setSize((int) juce::jlimit((juce::int64) 1, (juce::int64) 2, reader->numChannels), length);
    reader->read(&s->audio, 0, length, 0, true, true);
    s->rate = reader->sampleRate;
    s->name = file.getFileName();
    std::atomic_store(&samples[slot], s);
}

juce::String FlorDeFuegoAudioProcessor::getSampleName(int slot) const
{
    if (slot < 0 || slot > 1) return {};
    auto s = std::atomic_load(&samples[slot]);
    return s ? s->name : "No sample loaded";
}

float FlorDeFuegoAudioProcessor::shiftedSample(int channel, float semitones, int head)
{
    const int size = pitchBuffer.getNumSamples();
    const float ratio = std::pow(2.0f, semitones / 12.0f);
    const float grain = (float) (currentRate * 0.12);
    float phase = readHead[head];
    float offset = phase * grain;
    float readPos = (float) writePosition - offset;
    while (readPos < 0.0f) readPos += (float) size;
    const int i0 = ((int) readPos) % size;
    const int i1 = (i0 + 1) % size;
    const float frac = readPos - std::floor(readPos);
    const float a = pitchBuffer.getSample(juce::jmin(channel, 1), i0);
    const float b = pitchBuffer.getSample(juce::jmin(channel, 1), i1);
    const float out = a + (b - a) * frac;

    phase += (1.0f - ratio) / grain;
    if (phase >= 1.0f) phase -= 1.0f;
    if (phase < 0.0f) phase += 1.0f;
    readHead[head] = phase;
    return out;
}

void FlorDeFuegoAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels(), n = buffer.getNumSamples();
    auto* aGain = parameters.getRawParameterValue("sampleA");
    auto* bGain = parameters.getRawParameterValue("sampleB");
    const float wet = parameters.getRawParameterValue("wet")->load();
    const float mix = parameters.getRawParameterValue("mix")->load();
    const float shift1 = parameters.getRawParameterValue("shift1")->load();
    const float shift2 = parameters.getRawParameterValue("shift2")->load();
    const float drift = parameters.getRawParameterValue("space")->load();
    auto sa = std::atomic_load(&samples[0]);
    auto sb = std::atomic_load(&samples[1]);
    static thread_local double posA = 0.0, posB = 0.0;

    for (int i = 0; i < n; ++i)
    {
        float in[2] = { 0.0f, 0.0f };
        for (int c = 0; c < channels; ++c) in[juce::jmin(c, 1)] = buffer.getSample(c, i);
        float layer[2] = { in[0], in[1] };
        auto addSample = [&](const std::shared_ptr<Sample>& s, double& pos, float gain)
        {
            if (!s || gain <= 0.0001f) return;
            const int idx = (int) pos;
            if (idx >= s->audio.getNumSamples()) pos = 0.0, (void)0;
            const int p = (int) pos;
            for (int c = 0; c < 2; ++c)
                layer[c] += s->audio.getSample(juce::jmin(c, s->audio.getNumChannels() - 1), p) * gain;
            pos += s->rate / currentRate;
        };
        addSample(sa, posA, aGain->load());
        addSample(sb, posB, bGain->load());

        for (int c = 0; c < channels; ++c)
        {
            const int cc = juce::jmin(c, 1);
            pitchBuffer.setSample(cc, writePosition, layer[cc]);
        }
        const float h1 = 0.5f * (shiftedSample(0, shift1, 0) + shiftedSample(1, shift1, 0));
        const float h2 = 0.5f * (shiftedSample(0, shift2, 1) + shiftedSample(1, shift2, 1));
        const float flame = std::sin((float) (writePosition * 0.0007) + drift * 6.28318f) * drift;
        const float harmony = (h1 * 0.55f + h2 * 0.45f) * wet;
        for (int c = 0; c < channels; ++c)
        {
            const float dry = layer[juce::jmin(c, 1)];
            buffer.setSample(c, i, (dry * (1.0f - mix) + (dry + harmony * (1.0f + flame * 0.18f)) * mix));
        }
        writePosition = (writePosition + 1) % pitchBuffer.getNumSamples();
    }
}

void FlorDeFuegoAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void FlorDeFuegoAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* FlorDeFuegoAudioProcessor::createEditor()
{
    return new FlorDeFuegoAudioProcessorEditor(*this);
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FlorDeFuegoAudioProcessor();
}
