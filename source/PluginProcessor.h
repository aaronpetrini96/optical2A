//
// Created by Aaron Petrini on 29/11/2026.
//

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <RTNeural/RTNeural.h>
#include "Utilities/ParamNames.h"
#include "DSP/GainReductionEstimator.h"

class AudioPluginAudioProcessor : public juce::AudioProcessor,
private juce::AudioProcessorParameter::Listener
{
public:
    AudioPluginAudioProcessor();
    ~AudioPluginAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;

    //======================= PARAMETER LAYOUT =======================
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts {*this, nullptr, "Parameters", createParameterLayout()};

    static constexpr size_t numChannels {2};
    std::array<std::atomic<float>, numChannels> gainReductionDb {};

private:
    const float smoothingTime {0.02f};
    const float peakReductionSmoothingTime {0.3f};
    const float calibrationGain {juce::Decibels::decibelsToGain(8.f)};

    using ModelType = RTNeural::ModelT<float, 3, 1, RTNeural::GRULayerT<float, 3, 32, RTNeural::SampleRateCorrectionMode::LinInterp>, RTNeural::DenseT<float, 32, 1>>;
    std::array<ModelType, numChannels> models;
    juce::dsp::FirstOrderTPTFilter<float> dcBlocker;

    struct ChannelParams
    {
        juce::AudioParameterFloat* gainParam {nullptr};
        juce::AudioParameterFloat* peakReductionParam {nullptr};
        juce::AudioParameterBool* modeParam {nullptr};
        juce::AudioParameterFloat* mixParam {nullptr};
        juce::AudioParameterBool* bypassParam {nullptr};

        juce::SmoothedValue<float>
        gainParamSmoother,
        peakReductionParamSmoother,
        modeParamSmoother,
        mixParamSmoother,
        bypassParamSmoother;

        std::array<juce::RangedAudioParameter*, 5> getAllParams() const
        {
            return {gainParam, peakReductionParam, modeParam, mixParam, bypassParam};
        }
    };

    std::array<ChannelParams, numChannels> channelParams;
    juce::AudioParameterBool* stereoLinkParam {nullptr};
    std::atomic<bool> isRestoringState {false};
    std::atomic<juce::RangedAudioParameter*> paramBeingCopied {nullptr};
    juce::AudioParameterBool* bypassParam {nullptr};
    juce::SmoothedValue<float> bypassParamSmoother;
    std::array<GainReductionEstimator, numChannels> gainReductionEstimators;

    std::vector<std::pair<juce::RangedAudioParameter*, juce::SmoothedValue<float>*>> smootherBindings;

//  ======== PARAMETERS FUNCTIONS ========
    // === ParamGetter ===
    template <typename ParamType>
    ParamType* getParam(const juce::String& paramID)
    {
        auto* param = dynamic_cast<ParamType*>(apvts.getParameter(paramID));
        jassert(param != nullptr);
        return param;
    }

    void linkParameters();

    enum class SmootherUpdateMode
    {
        initialize,
        liveInRealTime
    };

    void updateSmootherFromParams(SmootherUpdateMode init);
    float processCompressorSample(size_t channel, float dry);

    void parameterValueChanged(int parameterIndex, float newValue) override;
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;
    juce::RangedAudioParameter* getLinkedParam(const juce::String& parameterID) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioPluginAudioProcessor)
};
