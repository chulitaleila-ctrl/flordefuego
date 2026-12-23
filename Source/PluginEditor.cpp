#include "PluginEditor.h"

FlorDeFuegoAudioProcessorEditor::FlorDeFuegoAudioProcessorEditor(FlorDeFuegoAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(620, 480);
    title.setText("FLOR DE FUEGO", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffffeee8));
    title.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(title);
    credit.setText("CREADO POR  ALEJANDRO FEIJOÓ", juce::dontSendNotification);
    credit.setFont(juce::Font(juce::FontOptions(11.0f)));
    credit.setColour(juce::Label::textColourId, juce::Colour(0xffef604c));
    credit.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(credit);

    juce::TextButton* buttons[] = { &loadA, &loadB };
    for (auto* b : buttons) {
        b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff311b1b));
        b->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffb09a));
        addAndMakeVisible(*b);
    }
    loadA.onClick = [this] { chooseFile(0); };
    loadB.onClick = [this] { chooseFile(1); };

    juce::Slider* sliders[] = { &voice, &instrument, &harmony, &mix, &interval1, &interval2, &drift };
    const juce::String names[] = { "VOICE LEVEL", "TEXTURE LEVEL", "HARMONY", "OUTPUT MIX", "VOICE I (SEMITONES)", "VOICE II (SEMITONES)", "PHASE DRIFT" };
    const juce::String ids[] = { "sampleA", "sampleB", "wet", "mix", "shift1", "shift2", "space" };
    for (int i = 0; i < 7; ++i) {
        styleSlider(*sliders[i], names[i], i);
        attachments[i] = std::make_unique<Attachment>(processor.parameters, ids[i], *sliders[i]);
    }
    sampleALabel.setColour(juce::Label::textColourId, juce::Colours::white);
    sampleBLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(sampleALabel); addAndMakeVisible(sampleBLabel);
}

void FlorDeFuegoAudioProcessorEditor::styleSlider(juce::Slider& s, const juce::String& name, int i)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 65, 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe34c35));
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff49302d));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffffc2a7));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    labels[i].setText(name, juce::dontSendNotification);
    labels[i].setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    labels[i].setColour(juce::Label::textColourId, juce::Colour(0xffffa28b));
    labels[i].setJustificationType(juce::Justification::centred);
    addAndMakeVisible(s); addAndMakeVisible(labels[i]);
}

void FlorDeFuegoAudioProcessorEditor::chooseFile(int slot)
{
    auto chooser = std::make_shared<juce::FileChooser>("Choose an audio file", juce::File{}, "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser, slot](const juce::FileChooser& fc) {
            auto f = fc.getResult();
            if (f.existsAsFile()) processor.loadSample(slot, f);
        });
}

void FlorDeFuegoAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090909));
    g.setColour(juce::Colour(0xff1b1010));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(12), 18.0f);
    g.setColour(juce::Colour(0xff6f211d));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(12), 18.0f, 1.2f);

    // Minimal black-flower / red-flame motif, drawn as vector artwork.
    auto flower = [&](float cx, float cy, float r) {
        g.setColour(juce::Colour(0xff030303));
        for (int k = 0; k < 8; ++k) {
            const float a = juce::MathConstants<float>::twoPi * k / 8.0f;
            juce::Path petal;
            petal.addEllipse(cx + std::cos(a) * r * 0.48f - r * 0.28f,
                             cy + std::sin(a) * r * 0.48f - r * 0.48f,
                             r * 0.56f, r * 0.96f);
            petal.applyTransform(juce::AffineTransform::rotation(a, cx, cy));
            g.fillPath(petal);
        }
        g.setColour(juce::Colour(0xffc73525));
        g.fillEllipse(cx - r * 0.12f, cy - r * 0.12f, r * 0.24f, r * 0.24f);
    };
    auto flame = [&](float x, float y, float h) {
        juce::Path p; p.startNewSubPath(x, y + h);
        p.cubicTo(x - 24, y + h * .65f, x + 12, y + h * .42f, x - 2, y);
        p.cubicTo(x + 27, y + h * .30f, x + 20, y + h * .76f, x, y + h);
        g.setColour(juce::Colour(0xffa92c20)); g.fillPath(p);
        p.applyTransform(juce::AffineTransform::translation(7, 5).scaled(.55f));
        g.setColour(juce::Colour(0xffff6943)); g.fillPath(p);
    };
    flower(42, 55, 18); flower(575, 420, 20);
    flame(42, 360, 65); flame(574, 60, 55);
}

void FlorDeFuegoAudioProcessorEditor::resized()
{
    title.setBounds(120, 22, 380, 38);
    credit.setBounds(120, 58, 380, 20);
    loadA.setBounds(38, 100, 245, 34);
    loadB.setBounds(337, 100, 245, 34);
    sampleALabel.setBounds(38, 135, 245, 20);
    sampleBLabel.setBounds(337, 135, 245, 20);
    sampleALabel.setText(processor.getSampleName(0), juce::dontSendNotification);
    sampleBLabel.setText(processor.getSampleName(1), juce::dontSendNotification);

    juce::Slider* s[] = { &voice, &instrument, &harmony, &mix, &interval1, &interval2, &drift };
    const int xs[] = { 32, 178, 324, 470, 105, 251, 397 };
    const int ys[] = { 190, 190, 190, 190, 340, 340, 340 };
    for (int i = 0; i < 7; ++i) {
        s[i]->setBounds(xs[i], ys[i], 118, 105);
        labels[i].setBounds(xs[i] - 8, ys[i] + 82, 134, 20);
    }
}
