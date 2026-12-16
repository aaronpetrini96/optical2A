//
// Created by Aaron Petrini on 29/11/2026.
//
#include "PluginProcessor.h"
#include "BinaryData.h"
#include "PluginEditor.h"

AudioPluginAudioProcessor::AudioPluginAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    linkParameters();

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
    const auto delaySamples = juce::jmax(1.f, static_cast<float>(sampleRate / 44100.0));
    for (auto& model : models)
    {
        model.get<0>().prepare(delaySamples);
        model.reset();
    }

    dcBlocker.setType(juce::dsp::FirstOrderTPTFilterType::highpass);
    dcBlocker.setCutoffFrequency(5.f);
    dcBlocker.prepare({sampleRate, static_cast<juce::uint32>(samplesPerBlock), static_cast<juce::uint32>(models.size())});

    for (auto& estimator : gainReductionEstimators)
        estimator.prepare(sampleRate);

    for (const auto& binding : smootherBindings)
        binding.second->reset(sampleRate, smoothingTime);
    for (auto& params : channelParams)
        params.peakReductionParamSmoother.reset(sampleRate, peakReductionSmoothingTime);

    updateSmootherFromParams(SmootherUpdateMode::initialize);

    const auto warmUpSamples = static_cast<int>(sampleRate * 0.5);
    for (int ch = 0; ch < static_cast<int>(models.size()); ++ch)
    {
        const auto& params = channelParams[static_cast<size_t>(ch)];
        const auto peakReduction = params.peakReductionParam->get() * 0.01f;
        const auto limit = params.modeParam->get() ? 1.f : 0.f;
        alignas(RTNEURAL_DEFAULT_ALIGNMENT) float frame[3] {0.f, peakReduction, limit};
        for (int n = 0; n < warmUpSamples; ++n)
        {
            dcBlocker.processSample(ch, models[static_cast<size_t>(ch)].forward(frame));
        }
    }
}

void AudioPluginAudioProcessor::releaseResources()
{
}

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

    updateSmootherFromParams(SmootherUpdateMode::liveInRealTime);

    const auto isSilent = buffer.getMagnitude(0, buffer.getNumSamples()) < 1e-5f;

    auto* const* channels = buffer.getArrayOfWritePointers();

    for (auto& estimator : gainReductionEstimators)
        estimator.resetPeak();

    for (int n = 0; n < buffer.getNumSamples(); ++n)
    {
        const auto bypass = bypassParamSmoother.getNextValue();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const auto dry = channels[ch][n];
            const auto wet = processCompressorSample(static_cast<size_t>(ch), dry);
            auto& params = channelParams[static_cast<size_t>(ch)];
            const auto unitBypass = params.bypassParamSmoother.getNextValue();
            const auto mix = params.mixParamSmoother.getNextValue() * (1.f - bypass) * (1.f - unitBypass);
            channels[ch][n] = dry * (1.f - mix) + wet * mix;
        }
    }

    if (isSilent)
        buffer.clear();

    for (size_t ch = 0; ch < static_cast<size_t>(buffer.getNumChannels()); ++ch)
    {
        if (bypassParam->get() || channelParams[ch].bypassParam->get())
            continue;
        const auto blockGainReductionDb = gainReductionEstimators[ch].getGainReductionDb();
        if (blockGainReductionDb > gainReductionDb[ch].load())
            gainReductionDb[ch].store(blockGainReductionDb);
    }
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
double AudioPluginAudioProcessor::getTailLengthSeconds() const { return 5.0; }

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
        {
            isRestoringState = true;
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            for (auto* param : getParameters())
                if (auto* rangedParam = dynamic_cast<juce::RangedAudioParameter*>(param))
                    rangedParam->setValueNotifyingHost(rangedParam->convertTo0to1(apvts.getRawParameterValue(rangedParam->paramID)->load()));
            isRestoringState = false;
        }
}

juce::AudioProcessorParameter* AudioPluginAudioProcessor::getBypassParameter() const
{
    return bypassParam;
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    constexpr int versionHint = 1;
    ParamNames::ParamName names{};
    for (size_t ch = 0; ch < numChannels; ++ch)
    {
        names = ParamNames::getOPT2AGainNames(ch);
        params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float> {-12.f, 24.f, 0.1f}, 0.f));
        names = ParamNames::getOPT2APeakReductionNames(ch);
        params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float> {0.f, 100.f, 0.1f}, 50.f));
        names = ParamNames::getOPT2AModeNames(ch);
        const auto modeAttributes = juce::AudioParameterBoolAttributes()
                                        .withStringFromValueFunction([] (bool isLimit, int) { return juce::String(isLimit ? "Limit" : "Comp"); })
                                        .withValueFromStringFunction([] (const juce::String& text) { return text.equalsIgnoreCase("Limit"); });
        params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false, modeAttributes));
        names = ParamNames::getOPT2AMixNames(ch);
        params.emplace_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(names.id, versionHint), names.name, juce::NormalisableRange<float> {0.f, 1.f, 0.01f}, 1.f));
        names = ParamNames::getOPT2ABypassNames(ch);
        params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    }

    names = ParamNames::getStereoLinkNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    names = ParamNames::getBypassNames();
    params.emplace_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(names.id, versionHint), names.name, false));
    return {params.begin(), params.end()};
}

void AudioPluginAudioProcessor::linkParameters()
{
    stereoLinkParam = getParam<juce::AudioParameterBool>(ParamNames::getStereoLinkNames().id);
    bypassParam = getParam<juce::AudioParameterBool>(ParamNames::getBypassNames().id);
    smootherBindings.emplace_back(bypassParam, &bypassParamSmoother);
    for (size_t ch = 0; ch < numChannels; ++ch)
    {
        auto& params = channelParams[ch];
        params.gainParam = getParam<juce::AudioParameterFloat>(ParamNames::getOPT2AGainNames(ch).id);
        params.peakReductionParam = getParam<juce::AudioParameterFloat>(ParamNames::getOPT2APeakReductionNames(ch).id);
        params.modeParam = getParam<juce::AudioParameterBool>(ParamNames::getOPT2AModeNames(ch).id);
        params.mixParam = getParam<juce::AudioParameterFloat>(ParamNames::getOPT2AMixNames(ch).id);
        params.bypassParam = getParam<juce::AudioParameterBool>(ParamNames::getOPT2ABypassNames(ch).id);

        smootherBindings.emplace_back(params.gainParam, &params.gainParamSmoother);
        smootherBindings.emplace_back(params.peakReductionParam, &params.peakReductionParamSmoother);
        smootherBindings.emplace_back(params.modeParam, &params.modeParamSmoother);
        smootherBindings.emplace_back(params.mixParam, &params.mixParamSmoother);
        smootherBindings.emplace_back(params.bypassParam, &params.bypassParamSmoother);

        for (auto* param : params.getAllParams())
            param->addListener(this);
    }
    stereoLinkParam->addListener(this);
}

void AudioPluginAudioProcessor::updateSmootherFromParams(SmootherUpdateMode init)
{
    for (const auto& [param, smoother] : smootherBindings)
    {
        const auto targetValue = param->convertFrom0to1(param->getValue());
        if (init == SmootherUpdateMode::initialize)
            smoother->setCurrentAndTargetValue(targetValue);
        else
            smoother->setTargetValue(targetValue);
    }
}

float AudioPluginAudioProcessor::processCompressorSample(const size_t channel, const float dry)
{
    auto& params = channelParams[channel];
    const auto peakReduction = params.peakReductionParamSmoother.getNextValue() * 0.01f;
    const auto limit = params.modeParamSmoother.getNextValue();
    const auto gain = juce::Decibels::decibelsToGain(params.gainParamSmoother.getNextValue());

    alignas(RTNEURAL_DEFAULT_ALIGNMENT) float frame[3] {dry * calibrationGain, peakReduction, limit};
    const auto modelOutput = dcBlocker.processSample(static_cast<int>(channel), models[channel].forward(frame)) / calibrationGain;
    gainReductionEstimators[channel].processSample(dry, modelOutput);

    return gain * modelOutput;
}

void AudioPluginAudioProcessor::parameterValueChanged(int parameterIndex, float newValue)
{
    if (!stereoLinkParam->get() || isRestoringState)
        return;

    auto* changedParam = static_cast<juce::RangedAudioParameter*>(getParameters()[parameterIndex]);
    if (changedParam == stereoLinkParam)
    {
        const auto topParams = channelParams[0].getAllParams();
        const auto bottomParams = channelParams[1].getAllParams();
        for (size_t index = 0; index < topParams.size(); ++index)
        {
            paramBeingCopied = bottomParams[index];
            bottomParams[index]->beginChangeGesture();
            bottomParams[index]->setValueNotifyingHost(topParams[index]->getValue());
            bottomParams[index]->endChangeGesture();
            paramBeingCopied = nullptr;
        }
    }
    else if (changedParam != paramBeingCopied)
    {
        auto* linkedParam = getLinkedParam(changedParam->paramID);
        paramBeingCopied = linkedParam;
        linkedParam->setValueNotifyingHost(newValue);
        paramBeingCopied = nullptr;
    }
}

void AudioPluginAudioProcessor::parameterGestureChanged(int parameterIndex, bool gestureIsStarting)
{
    auto* changedParam = dynamic_cast<juce::RangedAudioParameter*>(getParameters()[parameterIndex]);
    if (!stereoLinkParam->get() || changedParam == stereoLinkParam || changedParam == paramBeingCopied)
        return;

    auto* linkedParam = getLinkedParam(changedParam->paramID);
    paramBeingCopied = linkedParam;
    if (gestureIsStarting)
        linkedParam->beginChangeGesture();
    else
        linkedParam->endChangeGesture();
    paramBeingCopied = nullptr;
}

juce::RangedAudioParameter* AudioPluginAudioProcessor::getLinkedParam(const juce::String& parameterID) const
{
    const size_t partnerChannel = parameterID.getLastCharacter() == 'L' ? 1 : 0;
    return apvts.getParameter(parameterID.dropLastCharacters(1) + ParamNames::getChannelSuffix(partnerChannel));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}