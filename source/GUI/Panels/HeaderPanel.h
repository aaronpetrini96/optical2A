#pragma once
#include "../VCLook.h"
#include "../../PluginProcessor.h"

class HeaderPanel : public juce::Component
{
public:
    explicit HeaderPanel(AudioPluginAudioProcessor& processor)
    : stereoLinkButtonAttachment(processor.apvts, ParamNames::getStereoLinkNames().id, linkIconButton)
    {
        const auto linkOffIcon = juce::Drawable::createFromImageData(BinaryData::linkOFF_svg, BinaryData::linkOFF_svgSize);
        const auto linkOnIcon = juce::Drawable::createFromImageData(BinaryData::linkON_svg, BinaryData::linkON_svgSize);
        linkIconButton.setImages(linkOffIcon.get(), nullptr, nullptr, nullptr, linkOnIcon.get());
        linkIconButton.setEdgeIndent(0);
        linkIconButton.setColour(juce::DrawableButton::backgroundColourId, juce::Colours::transparentBlack);
        linkIconButton.setColour(juce::DrawableButton::backgroundOnColourId, juce::Colours::transparentBlack);
        linkIconButton.setClickingTogglesState(true);
        addAndMakeVisible(linkIconButton);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(VCColors::almostBlack);
    }

    void resized() override
    {
        const auto boundsF = getLocalBounds().toFloat();
        const auto boundsFWidth = boundsF.getWidth();
        const auto boundsFHeight = boundsF.getHeight();
        const auto iconSize = boundsFHeight * 0.5f;
        const auto linkIconButtonBounds = boundsF.withSizeKeepingCentre(iconSize, iconSize).withRightX(boundsFWidth - iconSize * 0.5f);
        linkIconButton.setBounds(linkIconButtonBounds.toNearestInt());
    }

private:
    juce::DrawableButton linkIconButton {"Stereo Link Button", juce::DrawableButton::ImageFitted};
    juce::AudioProcessorValueTreeState::ButtonAttachment stereoLinkButtonAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderPanel)
};
