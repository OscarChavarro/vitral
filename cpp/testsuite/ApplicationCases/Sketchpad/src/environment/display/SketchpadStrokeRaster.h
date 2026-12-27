#ifndef __SKETCHPAD_STROKE_RASTER__
#define __SKETCHPAD_STROKE_RASTER__

#include "java/lang/String.h"

class RGBImageUncompressed;

/**
Draws lines and stroke letters with smooth borders over an image, in pixels
with y down. For the captures and for the panels around the scope.
*/
class SketchpadStrokeRaster {
  public:
    /** @param opacity 0..1 */
    static void drawLine(RGBImageUncompressed &image, double x0, double y0, double x1, double y1, double width,
        const int color[3], double opacity);
    static void fillRectangle(RGBImageUncompressed &image, int x, int y, int width, int height, const int color[3]);
    /**
    @param x and `y` left side and middle of the text
    @return its right side
    */
    static double drawText(RGBImageUncompressed &image, const java::String &text, double x, double y, double height,
        double lineWidth, const int color[3]);
    static double getTextWidth(const java::String &text, double height);
};

#endif
