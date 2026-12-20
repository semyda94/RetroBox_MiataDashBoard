#pragma once

#include "themes/alt1.h"
#include "themes/stock.h"

namespace gauge {

// Every available theme, in the order the button steps through them. The first
// one is the default. To add a theme: copy a file in themes/, give it its own
// namespace and id, include it above and list it here.
constexpr Theme THEMES[] = {
    stock::THEME,
    alt1::THEME,
};
constexpr int THEME_COUNT = sizeof(THEMES) / sizeof(THEMES[0]);

}  // namespace gauge
