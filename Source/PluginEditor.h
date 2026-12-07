#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class PluginEditor : public juce::AudioProcessorEditor
{
public:
    PluginEditor(PluginProcessor&);
    ~PluginEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;

    juce::Slider gainSlider, cutoffSlider, resonanceSlider, attackSlider, decaySlider, sustainSlider, releaseSlider, detuneSlider, aftertouchSlider;
    juce::Label gainLabel, cutoffLabel, resonanceLabel, attackLabel, decayLabel, sustainLabel, releaseLabel, detuneLabel, aftertouchLabel;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> gainAttach, cutoffAttach, resAttach, attAttach, decAttach, susAttach, relAttach, detAttach, atAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};
