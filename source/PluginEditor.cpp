#include "PluginEditor.h"

AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor(AudioPluginAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(headerPanel);
    addAndMakeVisible(panelLA2ALeft);
    addAndMakeVisible(panelLA2ARight);
    if (audioProcessor.getMainBusNumInputChannels() == 1)
    {
        panelLA2ARight.setEnabled(false);
        panelLA2ARight.setAlpha(0.4f);
    }
    setSize(guiWidth, guiHeight);
}

void AudioPluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void AudioPluginAudioProcessorEditor::resized()
{
    const auto boundsF = getLocalBounds().toFloat();
    const auto headerHeight = boundsF.getHeight() * 0.064f;
    const auto panelHeight = (boundsF.getHeight() - headerHeight) * 0.5f;
    headerPanel.setBounds(boundsF.withHeight(headerHeight).toNearestInt());
    panelLA2ALeft.setBounds(boundsF.withY(headerHeight).withHeight(panelHeight).toNearestInt());
    panelLA2ARight.setBounds(boundsF.withY(headerHeight + panelHeight).withHeight(panelHeight).toNearestInt());
}
