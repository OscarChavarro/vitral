package vsdk.toolkit.render.doom;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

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
(`WebGLGizmo2DDrawListRenderer`...).
*/
public final class DoomBspTreePainter
{
    /// The size of the font of the indexes of the nodes and of the leaves, in units of the drawing
    public static final double NODE_FONT_SIZE = 13.0;
    public static final double LEAF_FONT_SIZE = 10.0;
    public static final int MINIMUM_FONT_SIZE = 7;
    /// The thickness of the frame of a selected node, in pixels
    public static final double SELECTION_WIDTH = 4.0;
    private static final ColorRgb ARC_COLOR = new ColorRgb(0.55, 0.57, 0.6);
    private static final ColorRgb FRAME_COLOR = new ColorRgb(0.25, 0.27, 0.3);
    private static final ColorRgb TEXT_COLOR = new ColorRgb(0.0, 0.0, 0.0);

    private DoomBspTreePainter()
    {
    }

    /**
    @param outRef list that receives the drawing, in pixels of the view from its upper left corner
    @param selectionsRef the color of the selection of each node (by its index among the nodes of the map), or null for a
    node that is not selected; the array may be shorter than the nodes
    @param leafSelectionsRef the same for the leaves (by their index among the sub sectors of the map), or null for none
    @param centerX the point of the drawing at the center of the view
    @param scale pixels by unit of the drawing
    */
    /// BORROW: `outRef`, `selectionsRef`, `leafSelectionsRef`: valid during the call.
    public static void paintTree(Gizmo2DDrawList outRef, DoomBspTreeLayout layout, ColorRgb[] selectionsRef,
                                 ColorRgb[] leafSelectionsRef, double centerX, double centerY, double scale,
                                 double viewWidth, double viewHeight)
    {
        final View view = new View(centerX, centerY, scale, viewWidth, viewHeight);
        for ( int box = 1; box < layout.getNumberOfBoxes(); box++ ) {
            final int parent = layout.getParent(box);
            final double x0 = view.x(layout.getX(parent));
            final double y0 = view.y(layout.getY(parent) + layout.getHeight(parent) / 2.0);
            final double x1 = view.x(layout.getX(box));
            final double y1 = view.y(layout.getY(box) - layout.getHeight(box) / 2.0);
            if ( view.sees(Math.min(x0, x1), Math.min(y0, y1), Math.max(x0, x1), Math.max(y0, y1)) ) {
                outRef.addOverlayLine(x0, y0, x1, y1, ARC_COLOR, 1.0);
            }
        }
        for ( int box = 0; box < layout.getNumberOfBoxes(); box++ ) {
            paintBox(outRef, layout, box,
                selectionOf(layout, box, layout.isLeaf(box) ? leafSelectionsRef : selectionsRef), view);
        }
    }

    /**
    The point of the drawing under a pixel of the view: {x, y}
    */
    public static double[] toDrawing(double pixelX, double pixelY, double centerX, double centerY, double scale,
                                     double viewWidth, double viewHeight)
    {
        return new double[] {centerX + (pixelX - viewWidth / 2.0) / scale,
            centerY + (pixelY - viewHeight / 2.0) / scale};
    }

    /// BORROW: `selectionsRef`: valid during the call.
    /// BORROW (return): element of `selectionsRef`.
    private static ColorRgb selectionOf(DoomBspTreeLayout layout, int box, ColorRgb[] selectionsRef)
    {
        if ( selectionsRef == null || layout.getElement(box) >= selectionsRef.length ) {
            return null;
        }
        return selectionsRef[layout.getElement(box)];
    }

    /// BORROW: `outRef`, `selectionRef`: valid during the call.
    private static void paintBox(Gizmo2DDrawList outRef, DoomBspTreeLayout layout, int box, ColorRgb selectionRef,
                                 View view)
    {
        final double width = layout.getWidth(box) * view.scale;
        final double height = layout.getHeight(box) * view.scale;
        final double left = view.x(layout.getX(box)) - width / 2.0;
        final double top = view.y(layout.getY(box)) - height / 2.0;
        final double border = selectionRef == null ? 1.0 : SELECTION_WIDTH;
        if ( !view.sees(left - border, top - border, left + width + border, top + height + border) ) {
            return;
        }
        outRef.addOverlayRectangle(left - border, top - border, width + 2.0 * border, height + 2.0 * border,
            selectionRef == null ? FRAME_COLOR : selectionRef);
        outRef.addOverlayRectangle(left, top, width, height, layout.getColor(box));
        final int fontSize = (int)Math.round(
            (layout.isLeaf(box) ? LEAF_FONT_SIZE : NODE_FONT_SIZE) * view.scale);
        if ( fontSize >= MINIMUM_FONT_SIZE ) {
            final String text = DoomBspNodePainter.getChildName(layout.isLeaf(box) ?
                layout.getElement(box) | DoomBspNode.LEAF_FLAG : layout.getElement(box));
            outRef.addOverlayLabel(left + width / 2.0, top + height / 2.0, text, TEXT_COLOR, fontSize,
                Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    /**
    The place of the drawing in the view
    */
    private static final class View
    {
        private final double centerX;
        private final double centerY;
        private final double scale;
        private final double width;
        private final double height;

        private View(double inCenterX, double inCenterY, double inScale, double inWidth, double inHeight)
        {
            centerX = inCenterX;
            centerY = inCenterY;
            scale = inScale;
            width = inWidth;
            height = inHeight;
        }

        private double x(double drawingX)
        {
            return (drawingX - centerX) * scale + width / 2.0;
        }

        private double y(double drawingY)
        {
            return (drawingY - centerY) * scale + height / 2.0;
        }

        private boolean sees(double left, double top, double right, double bottom)
        {
            return right >= 0.0 && bottom >= 0.0 && left <= width && top <= height;
        }
    }
}
