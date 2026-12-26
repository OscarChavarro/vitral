#ifndef __VSDK_VECTOR_FONT__
#define __VSDK_VECTOR_FONT__

#include "java/lang/String.h"

class Calligraphic2DBuffer;

/**
A font made of straight strokes, for the devices that draw lines: calligraphic
displays, plotters and vector files. It can be drawn at any size and angle.

Each glyph is over a grid of WIDTH x HEIGHT units, with y up from the line
where the text stands. It has the printable characters of ASCII; small letters
are drawn as capitals, and the other characters are blank. `VgaFont` is the
font of the devices that draw pixels.
*/
class VectorFont
{
  public:
    static constexpr int WIDTH = 4;
    static constexpr int HEIGHT = 6;
    /** From a character to the next one, over the height of the text */
    static constexpr double ADVANCE = 0.8;

    /**
    @return the polylines of a character: two digits (x and y) for each
    vertex, and a space between polylines. Empty if nothing is drawn
    */
    /// BORROW (return): constant text of the program.
    static const char *getPolylines(char character);

    /** @return from the left side of the first character to the right one of the last */
    static double getTextWidth(const java::String &text, double height);

    /**
    Adds the lines of a text, in the order in which they are drawn.
    @param x and `y` lower left corner of the text, with y up
    @param height of the letters, in the units of x and y
    @param outLines keeps the lines that it had
    */
    static void addText(const java::String &text, double x, double y, double height,
        Calligraphic2DBuffer &outLines);
};

#endif
