#ifndef __RGB_COLOR_PALETTE_PAINTER__
#define __RGB_COLOR_PALETTE_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class Gizmo2DDrawList;
class RGBColorPalette;

/**
Presents an `RGBColorPalette` as 2D overlay primitives (see
`Gizmo2DDrawList`), for a HUD over a viewport: a vertical bar made of one
horizontal band per color, from the first color at the top to the last one
at the bottom, framed by a white rectangle, with the name of the palette
over it. The bar takes `HEIGHT_FRACTION` of the height of the viewport and
stands near its right edge. When a color is selected, two white triangles at
the sides of the bar point to its band: the color is shown inside the
palette that gives it its meaning.

The backends that draw the list are the `RGBColorPaletteRenderer`s of each
adapter (`OpenGL1RGBColorPaletteRenderer`...).

C++ counterpart of Java's `vsdk.toolkit.render.RGBColorPalettePainter`.
*/
class RGBColorPalettePainter {
public:
    static const double HEIGHT_FRACTION;
    enum { MINIMUM_BAR_WIDTH = 24 };
    static const double BAR_WIDTH_FRACTION;
    enum { RIGHT_MARGIN = 48 };
    enum { BORDER_GAP = 2 };
    static const double BORDER_WIDTH;
    enum { TRIANGLE_SIZE = 12 };
    enum { TRIANGLE_GAP = 4 };
    enum { FONT_SIZE = 20 };

    /**
    Adds the bar of a palette to a list (nothing for an empty palette).
    @param out list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param palette the palette to present
    @param name the name written over the bar, such as `"palette[0]"`
    @param selectedColor the index of the color the triangles point to, or
    -1 for none
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    static void paint(Gizmo2DDrawList* out, const RGBColorPalette* palette,
                      const String& name, int selectedColor,
                      int viewportWidth, int viewportHeight);

private:
    static void addFrame(Gizmo2DDrawList* out, double x, double y,
                         double width, double height);
    static void addPointers(Gizmo2DDrawList* out, int left, int barWidth,
                            double y);
};

#endif
