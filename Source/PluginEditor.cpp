#include "PluginEditor.h"

PluginEditor::PluginEditor(PluginProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    // Dark cinematic UI notes: deep navy (#0a0a1a) background, cyan/purple sliders, soft glow labels for cinematic feel

    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& name, const juce::String& paramId)
    {
        addAndMakeVisible(slider);
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::cyan.withAlpha(0.8f));
        slider.setColour(juce::Slider::thumbColourId, juce::Colours::purple);

        addAndMakeVisible(label);
        label.setText(name, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::lightcyan);
        label.attachToComponent(&slider, false);
    };

    setupSlider(gainSlider, gainLabel, "Gain", "gain");
    setupSlider(cutoffSlider, cutoffLabel, "Cutoff", "cutoff");
    setupSlider(resonanceSlider, resonanceLabel, "Resonance", "resonance");
    setupSlider(attackSlider, attackLabel, "Attack", "attack");
    setupSlider(decaySlider, decayLabel, "Decay", "decay");
    setupSlider(sustainSlider, sustainLabel, "Sustain", "sustain");
    setupSlider(releaseSlider, releaseLabel, "Release", "release");
    setupSlider(detuneSlider, detuneLabel, "Detune", "detune");
    setupSlider(aftertouchSlider, aftertouchLabel, "Aftertouch", "aftertouchAmt");

    gainAttach = std::make_unique<Attachment>(processor.getAPVTS(), "gain", gainSlider);
    cutoffAttach = std::make_unique<Attachment>(processor.getAPVTS(), "cutoff", cutoffSlider);
    resAttach = std::make_unique<Attachment>(processor.getAPVTS(), "resonance", resonanceSlider);
    attAttach = std::make_unique<Attachment>(processor.getAPVTS(), "attack", attackSlider);
    decAttach = std::make_unique<Attachment>(processor.getAPVTS(), "decay", decaySlider);
    susAttach = std::make_unique<Attachment>(processor.getAPVTS(), "sustain", sustainSlider);
    relAttach = std::make_unique<Attachment>(processor.getAPVTS(), "release", releaseSlider);
    detAttach = std::make_unique<Attachment>(processor.getAPVTS(), "detune", detuneSlider);
    atAttach = std::make_unique<Attachment>(processor.getAPVTS(), "aftertouchAmt", aftertouchSlider);

    setSize(700, 500);
}

PluginEditor::~PluginEditor() {}

void PluginEditor::paint(juce::Graphics& g)
{
    // Dark cinematic background
    g.fillAll(juce::Colour(0x0a0a1a));

    g.setColour(juce::Colours::cyan.withAlpha(0.3f));
    g.drawRect(getLocalBounds(), 2);

    g.setColour(juce::Colours::lightcyan);
    g.setFont(24.0f);
    g.drawText("Aurora Sustain Choir", getLocalBounds().removeFromTop(40), juce::Justification::centred);
    g.setFont(14.0f);
    g.drawText("Live pad with aftertouch expression & sustain pedal holds", getLocalBounds().removeFromTop(60).removeFromBottom(20), juce::Justification::centred);
}

void PluginEditor::resized()
{
    auto area = getLocalBounds().reduced(20).removeFromTop(getHeight() - 80);
    auto sliderWidth = area.getWidth() / 5;
    auto sliderHeight = area.getHeight() / 2;

    gainSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    cutoffSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    resonanceSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    attackSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    decaySlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));

    area = getLocalBounds().reduced(20).removeFromBottom(getHeight() / 2 - 40);
    sustainSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    releaseSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    detuneSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
    aftertouchSlider.setBounds(area.removeFromLeft(sliderWidth).reduced(10).removeFromTop(sliderHeight));
}
