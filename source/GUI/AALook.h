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

    inline juce::Font barlowCondensedSemiBoldItalic(const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::BarlowCondensedSemiBoldItalic_ttf, BinaryData::BarlowCondensedSemiBoldItalic_ttfSize);
        return AAUITools::makeFont(typeface, fontHeight);
    }

    inline juce::Font barlowCondensedBold(const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize);
        return AAUITools::makeFont(typeface, fontHeight);
    }

    inline juce::Font permanentMarker(const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::PermanentMarkerRegular_ttf, BinaryData::PermanentMarkerRegular_ttfSize);
        return AAUITools::makeFont(typeface, fontHeight);
    }

    inline juce::Font arimoBold(const float fontHeight)
    {
        static const juce::Typeface::Ptr typeface = juce::Typeface::createSystemTypefaceFor(
            BinaryData::ArimoBold_ttf, BinaryData::ArimoBold_ttfSize);
        return AAUITools::makeFont(typeface, fontHeight);
    }
}
