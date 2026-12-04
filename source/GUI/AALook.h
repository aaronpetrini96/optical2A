#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Utilities/AAUITools.h"

namespace AAFonts
{
    inline juce::Font barlowCondensedMedium(const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize);
        return AAUITools::makeFont(typeface, fontHeight);
    }

    inline juce::Font barlowCondensedSemiBold(const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        return AAUITools::makeFont(typeface, fontHeight);
    }
}
