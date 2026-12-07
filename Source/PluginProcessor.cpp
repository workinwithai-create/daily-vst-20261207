#include "PluginProcessor.h"
#include "PluginEditor.h"

AuroraVoice::AuroraVoice()
{
    osc1.initialise([](float x) { return std::sin(x); }); // sine for choir-like
    osc2.initialise([](float x) { return x < 0 ? -1.0f : 1.0f; }); // square for body
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
}

void AuroraVoice::startNote(int midiNoteNumber, float vel, juce::SynthesiserSound*, int)
{
    currentNote = static_cast<float>(midiNoteNumber);
    velocity = vel;
    adsr.noteOn();
    updateFrequency();
}

void AuroraVoice::stopNote(float, bool allowTailOff)
{
    adsr.noteOff();
    if (!allowTailOff || !adsr.isActive())
        clearCurrentNote();
}

void AuroraVoice::updateFrequency()
{
    auto freq = juce::MidiMessage::getMidiNoteInHertz(currentNote);
    osc1.setFrequency(freq);
    osc2.setFrequency(freq * (1.0f + detuneAmount * 0.01f));
}

void AuroraVoice::updateParameters(float cutoff, float resonance, float attack, float decay, float sustain, float release, float detune, float aftertouchAmt)
{
    detuneAmount = detune;
    aftertouchAmount = aftertouchAmt;
    adsrParams.attack = attack;
    adsrParams.decay = decay;
    adsrParams.sustain = sustain;
    adsrParams.release = release;
    adsr.setParameters(adsrParams);

    auto modulatedCutoff = cutoff + aftertouch * aftertouchAmount * 4000.0f;
    filter.setCutoffFrequency(juce::jlimit(20.0f, 20000.0f, modulatedCutoff));
    filter.setResonance(juce::jlimit(0.1f, 1.0f, resonance));
}

void AuroraVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (!adsr.isActive())
    {
        clearCurrentNote();
        return;
    }

    for (int sample = 0; sample < numSamples; ++sample)
    {
        auto env = adsr.getNextSample();
        auto s1 = osc1.processSample(0.0f) * 0.4f;
        auto s2 = osc2.processSample(0.0f) * 0.3f;
        auto mixed = (s1 + s2) * env * velocity;

        // Apply filter
        mixed = filter.processSample(0, mixed);

        for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
            outputBuffer.addSample(ch, startSample + sample, mixed);
    }
}

// Processor

PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    for (int i = 0; i < 16; ++i)
        synth.addVoice(new AuroraVoice());

    synth.addSound(new juce::SynthesiserSound());
}

PluginProcessor::~PluginProcessor() {}

void PluginProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);

    juce::dsp::ProcessSpec spec{ sampleRate, static_cast<juce::uint32>(samplesPerBlock), static_cast<juce::uint32>(getTotalNumOutputChannels()) };
    limiter.prepare(spec);
    limiter.setThreshold(-1.0f);
    limiter.setRelease(100.0f);

    masterGainSmoothed.reset(sampleRate, 0.05);
    cutoffSmoothed.reset(sampleRate, 0.05);
    resonanceSmoothed.reset(sampleRate, 0.05);
    attackSmoothed.reset(sampleRate, 0.05);
    decaySmoothed.reset(sampleRate, 0.05);
    sustainSmoothed.reset(sampleRate, 0.05);
    releaseSmoothed.reset(sampleRate, 0.05);
    detuneSmoothed.reset(sampleRate, 0.05);
    aftertouchAmtSmoothed.reset(sampleRate, 0.05);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<AuroraVoice*>(synth.getVoice(i)))
            voice->updateParameters(1000.0f, 0.5f, 0.1f, 0.3f, 0.7f, 0.5f, 5.0f, 0.5f);
}

void PluginProcessor::releaseResources() {}

bool PluginProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Update smoothed params
    auto* cutoffParam = apvts.getRawParameterValue("cutoff");
    auto* resonanceParam = apvts.getRawParameterValue("resonance");
    auto* attackParam = apvts.getRawParameterValue("attack");
    auto* decayParam = apvts.getRawParameterValue("decay");
    auto* sustainParam = apvts.getRawParameterValue("sustain");
    auto* releaseParam = apvts.getRawParameterValue("release");
    auto* detuneParam = apvts.getRawParameterValue("detune");
    auto* aftertouchAmtParam = apvts.getRawParameterValue("aftertouchAmt");
    auto* gainParam = apvts.getRawParameterValue("gain");

    cutoffSmoothed.setTargetValue(cutoffParam->load());
    resonanceSmoothed.setTargetValue(resonanceParam->load());
    attackSmoothed.setTargetValue(attackParam->load());
    decaySmoothed.setTargetValue(decayParam->load());
    sustainSmoothed.setTargetValue(sustainParam->load());
    releaseSmoothed.setTargetValue(releaseParam->load());
    detuneSmoothed.setTargetValue(detuneParam->load());
    aftertouchAmtSmoothed.setTargetValue(aftertouchAmtParam->load());
    masterGainSmoothed.setTargetValue(gainParam->load());

    // Handle MIDI for aftertouch and sustain (Synthesiser handles notes and sustain CC)
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();
        if (msg.isChannelPressure())
            currentAftertouch = msg.getChannelPressureValue() / 127.0f;
    }

    // Update all voices with current params and aftertouch
    float c = cutoffSmoothed.getNextValue();
    float r = resonanceSmoothed.getNextValue();
    float a = attackSmoothed.getNextValue();
    float d = decaySmoothed.getNextValue();
    float s = sustainSmoothed.getNextValue();
    float rel = releaseSmoothed.getNextValue();
    float det = detuneSmoothed.getNextValue();
    float atAmt = aftertouchAmtSmoothed.getNextValue();

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<AuroraVoice*>(synth.getVoice(i)))
        {
            voice->setAftertouch(currentAftertouch);
            voice->updateParameters(c, r, a, d, s, rel, det, atAmt);
        }
    }

    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

    // Apply master gain
    float gain = masterGainSmoothed.getNextValue();
    buffer.applyGain(gain);

    // Safety limiter
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    limiter.process(context);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

void PluginProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void PluginProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Master Gain", 0.0f, 1.0f, 0.7f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cutoff", "Filter Cutoff", 20.0f, 20000.0f, 2000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Filter Resonance", 0.1f, 1.0f, 0.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("attack", "Attack", 0.001f, 2.0f, 0.2f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("decay", "Decay", 0.001f, 2.0f, 0.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sustain", "Sustain", 0.0f, 1.0f, 0.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("release", "Release", 0.001f, 5.0f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("detune", "Detune", 0.0f, 50.0f, 8.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("aftertouchAmt", "Aftertouch Amount", 0.0f, 1.0f, 0.6f));

    return { params.begin(), params.end() };
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
