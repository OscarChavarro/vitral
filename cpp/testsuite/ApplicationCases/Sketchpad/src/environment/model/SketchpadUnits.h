#ifndef __SKETCHPAD_UNITS__
#define __SKETCHPAD_UNITS__

#include "vsdk/toolkit/media/font/VectorFont.h"

/**
Sizes of the drawing. A page unit is one inch of the historical display when
the window has its default scale, where the scope shows 7 x 7 inches
(decision "page unit" of the ledger).
*/
class SketchpadUnits {
  public:
    static constexpr double DEFAULT_SCOPE_HALF_SIZE = 3.5;
    /** Addresses of the scope in each axis */
    static const int SCOPE_ADDRESSES = 1024;
    /** 1/8 inch over the default half size */
    static constexpr double PICK_TOLERANCE = 0.125 / DEFAULT_SCOPE_HALF_SIZE;
    /** Characters of a text in the historical mode */
    static const int MAXIMUM_TEXT_LENGTH = 36;
    /** Advance of a character over its height */
    static constexpr double CHARACTER_ADVANCE = VectorFont::ADVANCE;
    /** A sign and five digits */
    static const int DIGITS_LENGTH = 6;
};

#endif
