// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Meters.h"
#include "ConvectFonts.h"

namespace convect::ui {
inline juce::Font font(float px,bool bold=false) {
    using namespace convectfonts;
    static const auto regular = juce::Typeface::createSystemTypefaceFor(IBMPlexSansRegular_ttf,IBMPlexSansRegular_ttfSize);
    static const auto semi = juce::Typeface::createSystemTypefaceFor(IBMPlexSansSemiBold_ttf,IBMPlexSansSemiBold_ttfSize);
    return juce::Font(juce::FontOptions(bold ? semi : regular).withPointHeight(px));
}

struct Binding {
    virtual ~Binding() = default;
    virtual void begin(Param) = 0;
    virtual void set(Param,float) = 0;
    virtual void end(Param) = 0;
    virtual float get(Param) const = 0;
};
}
