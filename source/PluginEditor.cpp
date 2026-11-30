#include "PluginEditor.h"

AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor(AudioPluginAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(headerPanel);
    addAndMakeVisible(panelLA2A);
    setSize(guiWidth, guiHeight);
}

void AudioPluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void AudioPluginAudioProcessorEditor::resized()
{
    const auto boundsF = getLocalBounds().toFloat();
    const auto headerHeight = boundsF.getHeight() * 0.122f;
    headerPanel.setBounds(boundsF.withHeight(headerHeight).toNearestInt());
    panelLA2A.setBounds(boundsF.withTrimmedTop(headerHeight).toNearestInt());
}
