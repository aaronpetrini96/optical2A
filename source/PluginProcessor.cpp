//
// Created by Aaron Petrini on 29/11/2026.
//
#include "PluginProcessor.h"
#include "BinaryData.h"
#include "PluginEditor.h"
#include "Utilities/ParamNames.h"

AudioPluginAudioProcessor::AudioPluginAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    peakReductionParameter = apvts.getRawParameterValue(ParamNames::getOPT2APeakReductionNames().id);
    limitParameter = apvts.getRawParameterValue(ParamNames::getOPT2AModeNames().id);
    gainParameter = apvts.getRawParameterValue(ParamNames::getOPT2AGainNames().id);

    const auto modelJson = nlohmann::json::parse(BinaryData::compressor_json,
                                                 BinaryData::compressor_json + BinaryData::compressor_jsonSize);
    for (auto& model : models)
    {
        RTNeural::torch_helpers::loadGRU<float>(modelJson, "gru.", model.get<0>());
        RTNeural::torch_helpers::loadDense<float>(modelJson, "output.", model.get<1>());
    }
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor() = default;

void AudioPluginAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const auto delaySamples = static_cast<float>(sampleRate / 44100.0);
    for (auto& model : models)
    {
        model.get<0>().prepare(delaySamples);
        model.reset();
    }

    dcBlocker.setType(juce::dsp::FirstOrderTPTFilterType::highpass);
    dcBlocker.setCutoffFrequency(5.f);
    dcBlocker.prepare({sampleRate, static_cast<juce::uint32>(samplesPerBlock), static_cast<juce::uint32>(models.size())});

    const auto peakReduction = peakReductionParameter->load() * 0.01f;
    const auto limit = limitParameter->load();
    alignas(RTNEURAL_DEFAULT_ALIGNMENT) float frame[3] {0.f, peakReduction, limit};
    const auto warmUpSamples = static_cast<int>(sampleRate * 0.5);

    for (int ch = 0; ch < static_cast<int>(models.size()); ++ch)
    {
        for (int n = 0; n < warmUpSamples; ++n)
        {
            dcBlocker.processSample(ch, models[static_cast<size_t>(ch)].forward(frame));
        }
    }

    previousGain = juce::Decibels::decibelsToGain(gainParameter->load());
}

void AudioPluginAudioProcessor::releaseResources() {}

bool AudioPluginAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return output == layouts.getMainInputChannelSet();
}

void AudioPluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const float peakReduction = peakReductionParameter->load() / 100.f;
    const float limit = limitParameter->load();
    alignas(RTNEURAL_DEFAULT_ALIGNMENT) float frame[3] {0.f, peakReduction, limit};

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* samples = buffer.getWritePointer(ch);
        auto& model = models[static_cast<size_t>(ch)];

        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            frame[0] = samples[n];
            samples[n] = dcBlocker.processSample(ch, model.forward(frame));
        }
    }

    const float gain = juce::Decibels::decibelsToGain(gainParameter->load());
    buffer.applyGainRamp(0, buffer.getNumSamples(), previousGain, gain);
    previousGain = gain;
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor(*this);
}

bool AudioPluginAudioProcessor::hasEditor() const { return true; }

const juce::String AudioPluginAudioProcessor::getName() const { return JucePlugin_Name; }
bool AudioPluginAudioProcessor::acceptsMidi() const { return false; }
bool AudioPluginAudioProcessor::producesMidi() const { return false; }
bool AudioPluginAudioProcessor::isMidiEffect() const { return false; }
double AudioPluginAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int AudioPluginAudioProcessor::getNumPrograms() { return 1; }
int AudioPluginAudioProcessor::getCurrentProgram() { return 0; }
void AudioPluginAudioProcessor::setCurrentProgram(int) {}
const juce::String AudioPluginAudioProcessor::getProgramName(int) { return {}; }
void AudioPluginAudioProcessor::changeProgramName(int, const juce::String&) {}

void AudioPluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void AudioPluginAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {ParamNames::getOPT2APeakReductionNames().id, 1}, ParamNames::getOPT2APeakReductionNames().name,
                                                           juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 50.f));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID {ParamNames::getOPT2AModeNames().id, 1}, ParamNames::getOPT2AModeNames().name, false));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {ParamNames::getOPT2AGainNames().id, 1}, ParamNames::getOPT2AGainNames().name,
                                                           juce::NormalisableRange<float>(-12.f, 24.f, 0.1f), 0.f));
    return layout;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}