#pragma once

#include <JuceHeader.h>

class AuroraVoice : public juce::SynthesiserVoice
{
public:
    AuroraVoice();

    bool canPlaySound(juce::SynthesiserSound*) override { return true; }

    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override;
    void stopNote(float velocity, bool allowTailOff) override;
    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override;

    void setCurrentPlaybackSampleRate(double newRate) override
    {
        sampleRate = newRate;
        osc1.setSampleRate(newRate);
        osc2.setSampleRate(newRate);
        adsr.setSampleRate(newRate);
        juce::dsp::ProcessSpec spec{ newRate, 512, 1 };
        filter.prepare(spec);
    }
    void setAftertouch(float value) { aftertouch = value; }
    void updateParameters(float cutoff, float resonance, float attack, float decay, float sustain, float release, float detune, float aftertouchAmt);

private:
    juce::dsp::Oscillator<float> osc1, osc2;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::ADSR adsr;
    juce::ADSR::Parameters adsrParams;

    float currentNote = 60.0f;
    float velocity = 0.0f;
    float aftertouch = 0.0f;
    float detuneAmount = 0.0f;
    float aftertouchAmount = 0.5f;
    double sampleRate = 44100.0;

    void updateFrequency();
};

class PluginProcessor : public juce::AudioProcessor
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Aurora Sustain Choir"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

private:
    juce::AudioProcessorValueTreeState apvts;
    juce::Synthesiser synth;
    juce::dsp::Limiter<float> limiter;

    juce::SmoothedValue<float> masterGainSmoothed;
    juce::SmoothedValue<float> cutoffSmoothed;
    juce::SmoothedValue<float> resonanceSmoothed;
    juce::SmoothedValue<float> attackSmoothed;
    juce::SmoothedValue<float> decaySmoothed;
    juce::SmoothedValue<float> sustainSmoothed;
    juce::SmoothedValue<float> releaseSmoothed;
    juce::SmoothedValue<float> detuneSmoothed;
    juce::SmoothedValue<float> aftertouchAmtSmoothed;

    float currentAftertouch = 0.0f;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginProcessor)
};
