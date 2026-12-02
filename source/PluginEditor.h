#pragma once

#include "PluginProcessor.h"
#include "GUI/Panels/PanelLA2A.h"
// #include "GUI/Panels/HeaderPanel.h"

class AudioPluginAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AudioPluginAudioProcessorEditor(AudioPluginAudioProcessor&);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    AudioPluginAudioProcessor& audioProcessor;

    const int guiWidth {890};
    const int guiHeight {605};

    // HeaderPanel headerPanel { audioProcessor};
    PanelLA2A panelLA2ALeft {audioProcessor, 0};
    PanelLA2A panelLA2ARight {audioProcessor, 1};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioPluginAudioProcessorEditor)
};
