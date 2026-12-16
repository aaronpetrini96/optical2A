#include "PluginEditor.h"

AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor(AudioPluginAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    addAndMakeVisible(panelLA2ALeft);
    if (!isMono)
        addAndMakeVisible(panelLA2ARight);

    const auto savedWidth = static_cast<int>(audioProcessor.apvts.state.getProperty(editorWidthID, guiWidth));
    setResizable(true, true);
    setResizeLimits(guiWidth * 3/4, editorHeight * 3/4, guiWidth * 6/4, editorHeight * 6/4);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(guiWidth) / static_cast<double>(editorHeight));
    setSize(savedWidth, savedWidth * editorHeight / guiWidth);
}

void AudioPluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void AudioPluginAudioProcessorEditor::resized()
{
    const auto boundsF = getLocalBounds().toFloat();
    const auto panelHeight = boundsF.getHeight() / (isMono ? 1.f : 2.f);
    panelLA2ALeft.setBounds(boundsF.withHeight(panelHeight).toNearestInt());
    panelLA2ARight.setBounds(boundsF.withY(panelHeight).withHeight(panelHeight).toNearestInt());
    audioProcessor.apvts.state.setProperty(editorWidthID, getWidth(), nullptr);
}
