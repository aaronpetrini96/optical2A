#pragma once

#include "PluginProcessor.h"
#include "GUI/Panels/PanelLA2A.h"
#include "GUI/Panels/HeaderPanel.h"

class AudioPluginAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AudioPluginAudioProcessorEditor(AudioPluginAudioProcessor&);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    AudioPluginAudioProcessor& audioProcessor;

    const int guiWidth {890};
    const int guiHeight {342};

    HeaderPanel headerPanel;
    PanelLA2A panelLA2A {audioProcessor};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioPluginAudioProcessorEditor)
};
