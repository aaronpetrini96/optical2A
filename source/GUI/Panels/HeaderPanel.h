#pragma once
#include "../VCLook.h"

class HeaderPanel : public juce::Component
{
public:
    HeaderPanel() = default;
    void paint(juce::Graphics& g) override
    {
        g.fillAll(VCColors::almostBlack);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderPanel)
};
