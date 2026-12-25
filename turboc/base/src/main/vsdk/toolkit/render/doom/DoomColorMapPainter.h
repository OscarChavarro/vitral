#ifndef __DOOM_COLOR_MAP_PAINTER__
#define __DOOM_COLOR_MAP_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/RGBColorPalettePainter.h"

class DoomColorMap;
class Gizmo2DDrawList;
class RGBColorPalette;

/**
Presents a `DoomColorMap` as 2D overlay primitives (see `Gizmo2DDrawList`),
for a HUD over a viewport: the bar of a palette A (`RGBColorPalettePainter`)
and, at its right, the bar of the palette B that the map gives
(`DoomColorMap::remap`), with "A", a hollow arrow and "B" over them. Band i of
B is the color of A at the index that the map gives to i: the color that the
Doom engine draws for a texel i under the light of the map. Both bars take
the height of the bar of a palette, and B stands where that bar stands.

The backends that draw the list are the `DoomColorMapRenderer`s of each
adapter (`OpenGL1DoomColorMapRenderer`...).

C++ counterpart of Java's `vsdk.toolkit.render.doom.DoomColorMapPainter`.
*/
class DoomColorMapPainter {
public:
    enum { BAR_GAP = 48 };
    enum { FONT_SIZE = RGBColorPalettePainter::FONT_SIZE };
    static const double ARROW_LENGTH;
    static const double ARROW_HEAD_LENGTH;
    static const double ARROW_HEAD_HALF_HEIGHT;
    static const double ARROW_SHAFT_HALF_HEIGHT;
    static const double ARROW_LINE_WIDTH;

    /**
    Adds the bars of a palette and of the palette that a map gives it.
    @param outRef list that receives the primitives, in pixels of the viewport
    from its upper left corner
    @param originalRef the palette A (one of PLAYPAL)
    @param mapRef the light map applied to it
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    /// BORROW: `outRef`, `originalRef`, `mapRef`: valid during the call; never deleted here.
    static void paint(Gizmo2DDrawList* outRef, const RGBColorPalette* originalRef,
                      const DoomColorMap* mapRef, int viewportWidth,
                      int viewportHeight);

private:
    /** The outline of a hollow arrow that points to the right, centered at (x, y). */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void addArrow(Gizmo2DDrawList* outRef, double x, double y);
};

#endif
