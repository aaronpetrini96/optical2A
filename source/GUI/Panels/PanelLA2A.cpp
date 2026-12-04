#include "PanelLA2A.h"

PanelLA2A::PanelLA2A(AudioPluginAudioProcessor& processor, size_t channelIndex) : audioProcessor(processor), channel(channelIndex)
{
    for (auto* label : {&la2aGainLabel, &la2aPeakReductionLabel, &la2aMixLabel, &gainReductionLabel})
        addAndMakeVisible(*label);
    for (auto& label : channelLabels)
        addAndMakeVisible(label);

    addAndMakeVisible(grMeterLA2A);

    for (auto* imageKnob : {&la2aGainDial, &la2aPeakReductionDial})
    {
        imageKnob->setMouseDragSensitivity(bigKnobMouseDragSensitivity);
        addAndMakeVisible(*imageKnob);
    }

    la2aMixKnob.setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::black);
    la2aMixKnob.setColour(juce::Slider::thumbColourId, juce::Colours::black);
    la2aMixKnob.setMouseDragSensitivity(200);
    la2aMixKnob.onValueChange = [this]
    {
        if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
            la2aMixLabel.setText(juce::String(juce::roundToInt(la2aMixKnob.getValue() * 100.0)) + "%");
    };
    la2aMixKnob.onDragStart = [this] { la2aMixKnob.onValueChange(); };
    addAndMakeVisible(la2aMixKnob);

    addAndMakeVisible(la2aModeSwitch);
    addAndMakeVisible(la2aBypassSwitch);
    la2aBypassSwitch.onClick = [this] { repaint(); };
    addAndMakeVisible(la2aLinkSwitch);
    juce::Desktop::getInstance().addGlobalMouseListener(this);
}

PanelLA2A::~PanelLA2A()
{
    juce::Desktop::getInstance().removeGlobalMouseListener(this);
}

void PanelLA2A::paint(juce::Graphics& g)
{
    const auto boundsF = getLocalBounds().toFloat();
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(clearBackground, boundsF, juce::RectanglePlacement::fillDestination);

    const auto scaleFont = AAFonts::barlowCondensedSemiBold(knobSize * 0.12f);
    const auto scaleInset = knobSize * 0.125f;
    const auto scaleLineThickness = knobSize * 0.0125f;
    const auto scaleTickLength = knobSize * 0.05f;
    for (const auto* dial : {&la2aGainDial, &la2aPeakReductionDial})
        AAUITools::drawKnobArcScale(g, dial->getBounds().toFloat().reduced(scaleInset), dial->getRotaryParameters().startAngleRadians, dial->getRotaryParameters().endAngleRadians,
                                    11, scaleTickLength, scaleLineThickness, scaleLabels, scaleFont, juce::Colours::black);
}

void PanelLA2A::resized()
{
    const auto bounds = getLocalBounds().toFloat();
    const auto grMeterWidth = bounds.getWidth() * 0.6f;
    const auto grMeterHeight = bounds.getHeight() * 0.125f;
    const auto grMeterBounds = bounds.withSizeKeepingCentre(grMeterWidth, grMeterHeight).withY(bounds.getHeight() * 0.01f);
    grMeterLA2A.setBounds(grMeterBounds.toNearestInt());
    gainReductionLabel.setFont(AAFonts::barlowCondensedSemiBold(grMeterHeight * 0.65f));
    gainReductionLabel.setBounds(grMeterBounds.withY(grMeterBounds.getBottom() + grMeterHeight * 0.1f).toNearestInt());

    const auto boundsF = bounds.withTrimmedTop(grMeterHeight * 0.85f);
    const auto boundsFHeight = boundsF.getHeight();
    const auto boundsFWidth = boundsF.getWidth();

    knobSize = boundsFHeight * 0.72f;
    const auto knobBounds = boundsF.withSizeKeepingCentre(knobSize, knobSize);
    const auto knobsGap = knobSize * 0.75f;
    const auto gainDialBounds = knobBounds.translated(-knobsGap, 0.f);
    const auto reductionDialBounds = knobBounds.translated(knobsGap, 0.f);
    la2aGainDial.setBounds(gainDialBounds.toNearestInt());
    la2aPeakReductionDial.setBounds(reductionDialBounds.toNearestInt());

    const auto bigKnobLabelBounds = boundsF.withSize(boundsFWidth * 0.25f, boundsFHeight * 0.2f);
    const auto bigKnobLabelCY = boundsF.getCentreY() + (knobSize + bigKnobLabelBounds.getHeight()) * 0.475f;
    for (auto* label : {&la2aGainLabel, &la2aPeakReductionLabel})
        label->setFont(AAFonts::barlowCondensedSemiBold(bigKnobLabelBounds.getHeight() * 0.525f));
    la2aGainLabel.setBounds(bigKnobLabelBounds.withCentre({gainDialBounds.getCentreX(), bigKnobLabelCY}).toNearestInt());
    la2aPeakReductionLabel.setBounds(bigKnobLabelBounds.withCentre({reductionDialBounds.getCentreX(), bigKnobLabelCY}).toNearestInt());

    const auto switchSize = boundsFHeight * 0.325f;
    const auto sideControlsCX = boundsFWidth * 0.127f;
    const auto switchSquare = juce::Rectangle<float>(switchSize, switchSize).withCentre({sideControlsCX, boundsF.getCentreY()});
    const auto switchCentreOffsetY = (boundsFHeight + switchSize) / 6.f;
    const auto bypassSwitchBounds = switchSquare.translated(0.f, -switchCentreOffsetY);
    la2aBypassSwitch.setBounds(bypassSwitchBounds.toNearestInt());
    const auto modeSwitchBounds = switchSquare.translated(0.f, switchCentreOffsetY);
    la2aModeSwitch.setBounds(modeSwitchBounds.toNearestInt());

    const auto rightControlsCX = boundsFWidth - sideControlsCX;
    const auto linkSwitchBounds = switchSquare.withCentre({rightControlsCX, boundsF.getCentreY() - switchCentreOffsetY});
    la2aLinkSwitch.setBounds(linkSwitchBounds.toNearestInt());

    const auto mixKnobSize = knobSize * 0.33f;
    const auto mixKnobBounds = juce::Rectangle<float>(mixKnobSize, mixKnobSize).withCentre({rightControlsCX, boundsF.getCentreY() + switchCentreOffsetY});
    la2aMixKnob.setBounds(mixKnobBounds.toNearestInt());
    const auto mixLabelBounds = mixKnobBounds.withHeight(bigKnobLabelBounds.getHeight()).withY(mixKnobBounds.getBottom() - bigKnobLabelBounds.getHeight() * 0.1f);
    la2aMixLabel.setFont(AAFonts::barlowCondensedSemiBold(mixLabelBounds.getHeight() * 0.4f));
    la2aMixLabel.setBounds(mixLabelBounds.toNearestInt());

    const auto rackEarWidth = boundsFWidth * 0.036f;
    for (size_t ear = 0; ear < channelLabels.size(); ++ear)
    {
        const auto earCX = rackEarWidth * 0.5f + static_cast<float>(ear) * (bounds.getWidth() - rackEarWidth);
        const auto channelLabelBounds = juce::Rectangle<float>(bounds.getHeight() * 0.7f, rackEarWidth).withCentre({earCX, bounds.getCentreY()});
        channelLabels[ear].setFont(AAFonts::barlowCondensedMedium(channelLabelBounds.getHeight() * 0.75f).withExtraKerningFactor(0.15f));
        channelLabels[ear].setBounds(channelLabelBounds.toNearestInt());
        channelLabels[ear].setTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, channelLabelBounds.getCentreX(), channelLabelBounds.getCentreY()));
    }
}

void PanelLA2A::paintOverChildren(juce::Graphics& g)
{
    if (! la2aBypassSwitch.getToggleState())
        return;

    g.fillAll(juce::Colours::black.withAlpha(0.5f));
}

void PanelLA2A::mouseUp(const juce::MouseEvent&)
{
    la2aMixLabel.setText("MIX");
}
