#pragma once
#include "../../PluginProcessor.h"
#include "../AALook.h"
#include "../Components/RotaryImageKnob.h"
#include "../Components/ArcImageKnob.h"
#include "../Components/GRDistressorMeter.h"
#include "../Components/AAMetalToggleSwitch.h"
#include "../../Utilities/ParamNames.h"

class PanelLA2A : public juce::Component
{
public:
    PanelLA2A(AudioPluginAudioProcessor& processor, size_t channelIndex);
    ~PanelLA2A() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& event) override;
    void paintOverChildren(juce::Graphics& g) override;

private:
    float knobSize {0.f};
    const int bigKnobMouseDragSensitivity{350};
    AudioPluginAudioProcessor& audioProcessor;
    const size_t channel;

//   IMAGE LOADING
    const juce::Image clearBackground {juce::ImageCache::getFromMemory(BinaryData::panelWithEars_png, BinaryData::panelWithEars_pngSize)};
    const juce::Image la2aKnobImage {juce::ImageCache::getFromMemory(BinaryData::knobLa2aBase_png, BinaryData::knobLa2aBase_pngSize)};
    const juce::Image la2aKnobRotorImage {juce::ImageCache::getFromMemory(BinaryData::knobLa2aRotorCentred_png, BinaryData::knobLa2aRotorCentred_pngSize)};
    const juce::Image la2aMixKnobImage {juce::ImageCache::getFromMemory(BinaryData::whiteKnob2_png, BinaryData::whiteKnob2_pngSize)};

//   KNOBS
    RotaryImageKnob la2aGainDial {*audioProcessor.apvts.getParameter(ParamNames::getOPT2AGainNames(channel).id), la2aKnobImage, la2aKnobRotorImage};
    RotaryImageKnob la2aPeakReductionDial {*audioProcessor.apvts.getParameter(ParamNames::getOPT2APeakReductionNames(channel).id), la2aKnobImage, la2aKnobRotorImage};
    ArcImageKnob la2aMixKnob {*audioProcessor.apvts.getParameter(ParamNames::getOPT2AMixNames(channel).id), la2aMixKnobImage};

//    KNOB SCALES
    const juce::StringArray scaleLabels {"0", "20", "40", "60", "80", "100"};

//   SWITCHES
    AAMetalToggleSwitch la2aModeSwitch {*audioProcessor.apvts.getParameter(ParamNames::getOPT2AModeNames(channel).id), "LIMIT", "COMPRESSION"};
    AAMetalToggleSwitch la2aBypassSwitch {*audioProcessor.apvts.getParameter(ParamNames::getOPT2ABypassNames(channel).id), "OFF", "ON"};
    AAMetalToggleSwitch la2aLinkSwitch {*audioProcessor.apvts.getParameter(ParamNames::getStereoLinkNames().id), "LINKED", "DUAL-MONO"};

//    LABELS
    AAUITools::PrintedText la2aGainLabel {"GAIN", juce::Colours::black, juce::Justification::centredTop};
    AAUITools::PrintedText la2aPeakReductionLabel {"PEAK REDUCTION", juce::Colours::black, juce::Justification::centredTop};
    AAUITools::PrintedText la2aMixLabel {"MIX", juce::Colours::black, juce::Justification::centredTop};

//    GAIN REDUCTION
    GRDistressorMeter grMeterLA2A {audioProcessor.gainReductionDb[channel], juce::Colours::black};
    AAUITools::PrintedText gainReductionLabel {"GAIN REDUCTION", juce::Colours::black, juce::Justification::centredTop};

    const juce::String channelName {channel == 0 ? "LEFT CHANNEL" : "RIGHT CHANNEL"};
    std::array<AAUITools::PrintedText, 2> channelLabels {AAUITools::PrintedText {channelName}, AAUITools::PrintedText {channelName}};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelLA2A)
};
