#ifndef __VIEWPORT_DECORATION_PAINTER__
#define __VIEWPORT_DECORATION_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Camera;
class Gizmo2DDrawList;
class GizmoPrimitiveSink;
class Viewport;
class ViewportSet;

/**
Presentation of the decorations of the viewports of a `ViewportSet`, shared
by every adapter that draws them:

- The border of a viewport (`paintBorder`): a frame, highlighted when the
  viewport is the selected one, around a black area, in the normalized
  device coordinates of the whole surface of the set.
- The reference grid (`paintGrid`): lines over the plane z = 0 (turned to
  face the camera in the orthogonal side views), in world coordinates.
- The title (`paintTitle`): a label at the upper left corner of the
  viewport, whose area (its border included, so it can be easily pointed)
  is informed to the viewport, for interaction.

The adapters draw the primitives with their 3D and 2D draw list renderers.
*/
class ViewportDecorationPainter {
private:
    ViewportDecorationPainter();

public:
    // Sizes, in pixels, designed for legacy resolutions; they are enlarged
    // for bigger screens by the element scaler of the viewport set
    static const int BASE_TITLE_FONT_SIZE = 14;
    static const int BASE_TITLE_BORDER_X = 4;
    static const int BASE_TITLE_BORDER_Y = 1;

    /// Number of cells of the grid along each axis (an even number)
    static const int GRID_CELLS = 14;
    /// Side of a cell of the grid
    static constexpr double GRID_CELL_SIZE = 1.0;
    static const ColorRgb GRID_COLOR;
    static const ColorRgb GRID_AXES_COLOR;

    static const ColorRgb SELECTED_BORDER_COLOR;
    static const ColorRgb BORDER_COLOR;
    static const ColorRgb BORDER_INTERIOR_COLOR;

    /**
    Adds the border of a viewport: a rectangle covering its area, in the
    color of the border (highlighted if the viewport is the selected one),
    and a black rectangle inside it, two border widths away from its edges.
    Nothing is added for an inactive viewport, or one without border.
    @param outRef sink receiving the polygons, in the normalized device
    coordinates of the whole surface of the set (z = 0)
    @param viewportSetRef set the viewport belongs to
    @param viewportRef the viewport
    */
    /// BORROW: `outRef`, `viewportSetRef`, `viewportRef`: valid during the call; never deleted
    /// here.
    static void paintBorder(GizmoPrimitiveSink* outRef, ViewportSet* viewportSetRef,
                            const Viewport* viewportRef);

    /**
    @param cameraRef camera that views the grid
    @return the transformation of the grid: the identity (plane z = 0),
    except for an orthogonal camera that looks at it from a side, for which
    the grid is turned to face it
    */
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static Matrix4x4d calculateGridTransform(const Camera* cameraRef);

    /**
    Adds the reference grid: `GRID_CELLS` x `GRID_CELLS` cells of
    `GRID_CELL_SIZE` centered at the origin, in `GRID_COLOR`, with the two
    lines through the origin in `GRID_AXES_COLOR`, drawn last.
    @param outRef sink receiving the segments, one pixel wide, in world
    coordinates
    @param cameraRef camera that views the grid (see `calculateGridTransform`)
    */
    /// BORROW: `outRef`, `cameraRef`: valid during the call; never deleted here.
    static void paintGrid(GizmoPrimitiveSink* outRef, const Camera* cameraRef);

    /**
    Adds the title of a viewport, as given by the viewport set (it follows
    the active camera and the language selected by the user), in the color
    the set gives it (it depends on whether the viewport is selected) and in
    a size that follows the screen resolution (see `ViewportElementScaler`),
    and informs the viewport of the area of the title.
    @param outRef list receiving the label, in pixels of the viewport from its
    upper left corner
    @param viewportSetRef set the viewport belongs to
    @param viewportRef the viewport
    @param measurerRef measures the text as the backend draws it
    */
    /// BORROW: `outRef`, `viewportSetRef`, `viewportRef`, `measurerRef`: valid during the call;
    /// never deleted here.
    static void paintTitle(Gizmo2DDrawList* outRef, ViewportSet* viewportSetRef,
                           Viewport* viewportRef,
                           const InputGizmo2DPainter::TextMeasurer* measurerRef);
};

#endif
