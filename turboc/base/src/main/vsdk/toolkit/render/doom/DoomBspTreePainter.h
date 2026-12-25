#ifndef __DOOM_BSP_TREE_PAINTER__
#define __DOOM_BSP_TREE_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class DoomBspTreeLayout;
class Gizmo2DDrawList;

/**
Presents the BSP of a map of the Doom engine as a binary tree (the drawing of
DoomBspTreeLayout) in a view of pixels: the arcs from each node to its two
children as gray lines, and each box filled with its color, framed in dark
gray, with the index of its node (`12`) or of its sub sector (`s12`) in
black. The boxes of the selected nodes and of the selected leaves have a
thick frame of the color of their selection.

The view shows the drawing at a scale (pixels by unit of the drawing) with a
point of the drawing at its center; what is out of the view is left out, and
the indexes are left out when their font would be smaller than
MINIMUM_FONT_SIZE pixels.

The backends that draw the list are those of Gizmo2DDrawList
(`OpenGL1Gizmo2DDrawListRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspTreePainter`.
C++ port notes: the selections are an array of pointers with its length,
NULL where Java has null; toDrawing gives its point in a parameter.
*/
class DoomBspTreePainter
{
  public:
    /// The size of the font of the indexes of the nodes and of the leaves, in units of the drawing
    static const double NODE_FONT_SIZE;
    static const double LEAF_FONT_SIZE;
    enum { MINIMUM_FONT_SIZE = 7 };
    /// The thickness of the frame of a selected node, in pixels
    static const double SELECTION_WIDTH;

  private:
    static const ColorRgb ARC_COLOR;
    static const ColorRgb FRAME_COLOR;
    static const ColorRgb TEXT_COLOR;

    /**
    The place of the drawing in the view
    */
    class View
    {
      private:
        double centerX;
        double centerY;
        double scale;
        double width;
        double height;

      public:
        View(double inCenterX, double inCenterY, double inScale, double inWidth, double inHeight)
            : centerX(inCenterX), centerY(inCenterY), scale(inScale), width(inWidth), height(inHeight)
        {
        }

        double getScale() const { return scale; }

        double x(double drawingX) const
        {
            return (drawingX - centerX) * scale + width / 2.0;
        }

        double y(double drawingY) const
        {
            return (drawingY - centerY) * scale + height / 2.0;
        }

        BOOLEAN sees(double left, double top, double right, double bottom) const
        {
            return right >= 0.0 && bottom >= 0.0 && left <= width && top <= height;
        }
    };

    // No instances
    DoomBspTreePainter();

    /// BORROW: `selectionsRef`: valid during the call; never deleted here.
    /// BORROW (return): element of `selectionsRef`; never deleted by the caller.
    static const ColorRgb *selectionOf(const DoomBspTreeLayout &layout, long box, const ColorRgb *const *selectionsRef,
                                       long selectionCount);

    /// BORROW: `outRef`, `selectionRef`: valid during the call; never deleted here.
    static void paintBox(Gizmo2DDrawList *outRef, const DoomBspTreeLayout &layout, long box, const ColorRgb *selectionRef,
                         const View &view);

  public:
    /**
    @param outRef list that receives the drawing, in pixels of the view from its upper left corner
    @param selectionsRef the color of the selection of each node (by its index among the nodes of the map), or NULL for a
    node that is not selected; the array may be NULL, or shorter than the nodes
    @param selectionCount the length of selections
    @param leafSelectionsRef the same for the leaves (by their index among the sub sectors of the map), or NULL for none
    @param leafSelectionCount the length of leafSelections
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    /// BORROW: `outRef`, `selectionsRef`, `leafSelectionsRef`: valid during the call; never deleted
    /// here.
    static void paintTree(Gizmo2DDrawList *outRef, const DoomBspTreeLayout &layout, const ColorRgb *const *selectionsRef,
                          long selectionCount, const ColorRgb *const *leafSelectionsRef, long leafSelectionCount,
                          double centerX, double centerY, double scale, double viewWidth, double viewHeight);

    /**
    The point of the drawing under a pixel of the view
    @param outPointRef receives {x, y}
    */
    /// BORROW: `outPointRef`: valid during the call; never deleted here.
    static void toDrawing(double pixelX, double pixelY, double centerX, double centerY, double scale,
                          double viewWidth, double viewHeight, double *outPointRef);
};

#endif
