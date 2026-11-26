#include "PluginProcessor.h"

JohnPorkCallProcessor::JohnPorkCallProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout JohnPorkCallProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 }, "Call", juce::StringArray { "Answer", "Decline" }, 0));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "grit", 1 }, "Grit",
        juce::NormalisableRange<float> (0.0f, 1.0f), 0.3f));

    return layout;
}

bool JohnPorkCallProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
           && out == layouts.getMainInputChannelSet();
}

void JohnPorkCallProcessor::updateFilters (int mode)
{
    if (mode == 0)
    {
        // ANSWER: classic telephone band, roughly 400 Hz to 3.4 kHz
        *highPass.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 400.0f);
        *lowPass.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass  (sr, 3400.0f);
    }
    else
    {
        // DECLINE: muffled, like the line getting cut
        *highPass.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 300.0f);
        *lowPass.state  = *juce::dsp::IIR::Coefficients<float>::makeLowPass  (sr, 900.0f);
    }
    lastMode = mode;
}

void JohnPorkCallProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    highPass.prepare (spec);
    lowPass.prepare (spec);
    compressor.prepare (spec);
    compressor.setThreshold (-18.0f);
    compressor.setRatio (4.0f);
    compressor.setAttack (5.0f);
    compressor.setRelease (80.0f);

    lastMode = -1;
    updateFilters ((int) apvts.getRawParameterValue ("mode")->load());
    lastMode = (int) apvts.getRawParameterValue ("mode")->load();
}

void JohnPorkCallProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int mode = (int) apvts.getRawParameterValue ("mode")->load();
    const float grit = apvts.getRawParameterValue ("grit")->load();

    if (mode != lastMode)
        updateFilters (mode);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    highPass.process (ctx);
    lowPass.process (ctx);

    // Distortion (more in "answer" mode, the speaker crunch)
    const float gain = 1.0f + grit * (mode == 0 ? 6.0f : 3.0f);
    const float norm = 1.0f / std::tanh (gain);

    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            data[i] = std::tanh (data[i] * gain) * norm;
    }

    // Decline only: sample-rate reduction + bit reduction
    if (mode == 1)
    {
        const int holdSamples = 6;
        const float levels = 64.0f; // about 6 bits

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                if (holdCounter[ch] <= 0)
                {
                    held[ch] = std::round (data[i] * levels) / levels;
                    holdCounter[ch] = holdSamples;
                }
                --holdCounter[ch];
                data[i] = held[ch];
            }
        }
    }

    compressor.process (ctx);

    buffer.applyGain (mode == 1 ? 0.5f : 1.0f);
}

juce::AudioProcessorEditor* JohnPorkCallProcessor::createEditor()
{
    // Simple auto-generated UI: a Call dropdown (Answer/Decline) and a Grit knob
    return new juce::GenericAudioProcessorEditor (*this);
}

void JohnPorkCallProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void JohnPorkCallProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JohnPorkCallProcessor();
}
