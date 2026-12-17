#include "PluginProcessor.h"
#include "PluginEditor.h"

SaturadorAudioProcessor::SaturadorAudioProcessor()
    : AudioProcessor (BusesProperties()
                     .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SaturadorAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("DRIVE", "Drive", 1.0f, 10.0f, 1.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("TONE", "Tono", juce::NormalisableRange<float>(500.0f, 18000.0f, 1.0f, 0.3f), 12000.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("OUTPUT", "Volumen", 0.0f, 1.5f, 0.8f));

    return { params.begin(), params.end() };
}

void SaturadorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    lowPassFilter.prepare (spec);
    lowPassFilter.reset();
}

bool SaturadorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SaturadorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    float drive = *apvts.getRawParameterValue ("DRIVE");
    float tone  = *apvts.getRawParameterValue ("TONE");
    float out   = *apvts.getRawParameterValue ("OUTPUT");

    *lowPassFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (getSampleRate(), tone);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* data = buffer.getWritePointer (channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            data[sample] = std::tanh (data[sample] * drive);
        }
    }

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    lowPassFilter.process (context);

    buffer.applyGain (out);
}

juce::AudioProcessorEditor* SaturadorAudioProcessor::createEditor()
{
    return new SaturadorAudioProcessorEditor (*this);
}

void SaturadorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SaturadorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SaturadorAudioProcessor();
}
