#ifndef __COLOR_EQUALITY__
#define __COLOR_EQUALITY__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Equality of colors for the tests, as Java's `ColorRgb.equals`: every component
is the same number.
*/
inline bool operator==(const ColorRgb &a, const ColorRgb &b)
{
    return a.getR() == b.getR() && a.getG() == b.getG() && a.getB() == b.getB();
}

#endif
