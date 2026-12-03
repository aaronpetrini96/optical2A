//
// Created by Aaron Petrini on 01/12/2026.
//

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../AALook.h"

class AAMetalToggleSwitch : public juce::Button
{
public:
    AAMetalToggleSwitch(juce::RangedAudioParameter& parameter, const juce::String& topText = {}, const juce::String& bottomText = {})
    : juce::Button({}), topLabel(topText, juce::Colours::black, juce::Justification::centredTop), bottomLabel(bottomText, juce::Colours::black, juce::Justification::centredBottom), attachment(parameter, *this)
    {
        for (auto* label : {&topLabel, &bottomLabel})
            addAndMakeVisible(*label);
    }

    void paintButton(juce::Graphics& g, bool, bool) override
    {
        const auto boundsF = getLocalBounds().toFloat();
        const auto switchSize = boundsF.getHeight() * 0.9f;
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(getToggleState() ? switchImageUP : switchImageDOWN, boundsF.withSizeKeepingCentre(switchSize, switchSize), juce::RectanglePlacement::centred);
    }

    void resized() override
    {
        const auto boundsF = getLocalBounds().toFloat();
        const auto boundsFHeight = boundsF.getHeight();

        const auto labelHeight = boundsFHeight * 0.25f;
        for (auto* label : {&topLabel, &bottomLabel})
            label->setFont(AAFonts::barlowCondensedSemiBold(labelHeight * 0.95f));
        topLabel.setBounds(boundsF.withHeight(labelHeight).toNearestInt());
        bottomLabel.setBounds(boundsF.withHeight(labelHeight).withBottomY(boundsFHeight).toNearestInt());
    }

    void mouseDown(const juce::MouseEvent&) override {}
    void mouseUp(const juce::MouseEvent&) override {}

    void mouseDrag(const juce::MouseEvent& event) override
    {
        const auto dragDistanceY = static_cast<float>(event.getDistanceFromDragStartY());
        if (std::abs(dragDistanceY) > static_cast<float>(getHeight()) * 0.2f)
            setToggleState(dragDistanceY < 0.f, juce::sendNotificationSync);
    }

private:
    const juce::Image switchImageUP {juce::ImageCache::getFromMemory(BinaryData::switchUP_png, BinaryData::switchUP_pngSize)};
    const juce::Image switchImageDOWN {juce::ImageCache::getFromMemory(BinaryData::switchDOWN_png, BinaryData::switchDOWN_pngSize)};

    AAUITools::PrintedText topLabel, bottomLabel;
    juce::ButtonParameterAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AAMetalToggleSwitch)
};
