#pragma once
#include <juce_core/juce_core.h>

namespace ParamNames
{
    struct ParamName
    {
        juce::String id;
        juce::String name;
    };

    // === OPT-2A ===
    inline ParamName getOPT2AGainNames() { return {"OPT2AGain", "OPT-2A Gain"}; }
    inline ParamName getOPT2APeakReductionNames() { return {"OPT2APeakReduction", "OPT-2A Peak Reduction"}; }
    inline ParamName getOPT2AModeNames() { return {"OPT2AMode", "OPT-2A Mode"}; }
//    inline ParamName getOPT2AMixNames() { return {"OPT2AMix", "OPT-2A Mix"}; }
//    inline ParamName getOPT2ABypassNames() { return {"OPT2ABypass", "OPT-2A Bypass"}; }
}
