#pragma once
#include <juce_core/juce_core.h>

namespace ParamNames
{
    struct ParamName
    {
        juce::String id;
        juce::String name;
    };

    inline juce::String getChannelSuffix(const size_t channel) {return channel == 0 ? "L" : "R";}
    inline ParamName    getOPT2AGainNames(const size_t channel) { return {"OPT2AGain" + getChannelSuffix(channel), "OPT-2A Gain " + getChannelSuffix(channel)}; }
    inline ParamName    getOPT2APeakReductionNames(const size_t channel) { return {"OPT2APeakReduction" + getChannelSuffix(channel), "OPT-2A Peak Reduction " + getChannelSuffix(channel)}; }
    inline ParamName    getOPT2AModeNames(const size_t channel) { return {"OPT2AMode" + getChannelSuffix(channel), "OPT-2A Mode " + getChannelSuffix(channel)}; }
    inline ParamName    getOPT2AMixNames(const size_t channel) { return {"OPT2AMix" + getChannelSuffix(channel), "OPT-2A Mix " + getChannelSuffix(channel)}; }
    inline ParamName    getOPT2ABypassNames(const size_t channel) { return {"OPT2ABypass" + getChannelSuffix(channel), "OPT-2A Bypass " + getChannelSuffix(channel)}; }
    inline ParamName    getStereoLinkNames() {return {"StereoLink", "Stereo Link"}; }
    inline ParamName    getBypassNames() { return {"Bypass", "Bypass"}; }
}
