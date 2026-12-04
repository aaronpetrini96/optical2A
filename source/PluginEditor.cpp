#include "PluginEditor.h"

AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor(AudioPluginAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(panelLA2ALeft);
    addAndMakeVisible(panelLA2ARight);
    if (audioProcessor.getMainBusNumInputChannels() == 1)
    {
        panelLA2ARight.setEnabled(false);
        panelLA2ARight.setAlpha(0.4f);
    }

    const auto savedWidth = static_cast<int>(audioProcessor.apvts.state.getProperty(editorWidthID, guiWidth));
    setResizable(true, true);
    setResizeLimits(guiWidth * 3/4, guiHeight * 3/4, guiWidth * 6/4, guiHeight * 6/4);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(guiWidth) / static_cast<double>(guiHeight));
    setSize(savedWidth, savedWidth * guiHeight / guiWidth);
}

void AudioPluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void AudioPluginAudioProcessorEditor::resized()
{
    const auto boundsF = getLocalBounds().toFloat();
    const auto panelHeight = boundsF.getHeight() * 0.5f;
    panelLA2ALeft.setBounds(boundsF.withHeight(panelHeight).toNearestInt());
    panelLA2ARight.setBounds(boundsF.withY(panelHeight).withHeight(panelHeight).toNearestInt());
    audioProcessor.apvts.state.setProperty(editorWidthID, getWidth(), nullptr);
}
