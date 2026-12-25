package vsdk.toolkit.render.doom;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevation;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Places a DoomLineSideElevation in the HUD of a viewport: the wall of an oriented edge seen from the front, in the upper
right corner, with the proportions of the map. It is WIDTH_FRACTION of the viewport wide, or less for a wall so high that
it would be higher than HEIGHT_FRACTION of the viewport.

An adapter draws, in this order: the list of paintBackground (black where the wall opens to the sector behind, and gray
where a texture is missing), each part that has an image as a textured rectangle (calculateRectangle and
calculateTextureCoordinates), and the list of paintFrame (the yellow frame of the edge, over it its name and its size in
map units, the names of the textures at its left, each one at the middle of the height of its part, and OPENING inside a
side with no part of a wall, where only the sector behind is seen).
*/
public final class DoomLineSideElevationPainter
{
    public static final double WIDTH_FRACTION = 0.3;
    public static final double HEIGHT_FRACTION = 0.6;
    /** The distance from the frame to the sides of the viewport, in pixels */
    public static final int MARGIN = 24;
    public static final double FRAME_WIDTH = 3.0;
    public static final int FONT_SIZE = 20;
    /** The room for the name over the frame, in pixels */
    public static final int NAME_HEIGHT = 32;
    /** The distance from the names of the textures to the frame, in pixels */
    public static final int NAME_GAP = 10;
    /** The least distance between the names of two textures, in pixels */
    public static final int NAME_STEP = 26;
    public static final String OPENING = "opening";
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static final ColorRgb MISSING = new ColorRgb(0.35, 0.35, 0.35);

    private DoomLineSideElevationPainter()
    {
    }

    /**
    The pixels of a map unit
    */
    public static double getScale(DoomLineSideElevation elevation, int viewportWidth, int viewportHeight)
    {
        final double byWidth = elevation.getLength() > 0.0 ?
            viewportWidth * WIDTH_FRACTION / elevation.getLength() : 0.0;
        final double byHeight = elevation.getHeight() > 0.0 ?
            viewportHeight * HEIGHT_FRACTION / elevation.getHeight() : byWidth;
        return byWidth < byHeight ? byWidth : byHeight;
    }

    /**
    The left side of the frame, in pixels from the left of the viewport
    @param scale the pixels of a map unit (getScale)
    */
    public static double getLeft(DoomLineSideElevation elevation, int viewportWidth, double scale)
    {
        return viewportWidth - MARGIN - elevation.getLength() * scale;
    }

    /**
    The place of a part in the viewport: left, top, right and bottom, in pixels from its upper left corner
    */
    public static double[] calculateRectangle(DoomLineSideElevation elevation, DoomLineSideElevationPart part,
                                              int viewportWidth, int viewportHeight)
    {
        final double scale = getScale(elevation, viewportWidth, viewportHeight);
        final double left = getLeft(elevation, viewportWidth, scale);
        final double top = MARGIN + NAME_HEIGHT;
        return new double[] {
            left + part.getStart() * scale, top + (elevation.getCeiling() - part.getTop()) * scale,
            left + part.getEnd() * scale, top + (elevation.getCeiling() - part.getBottom()) * scale
        };
    }

    /**
    The texture coordinates at the left, top, right and bottom of a part, for an image of width x height texels that
    repeats and whose rows go up from 0, as those of VITRAL
    @param tic the tic of the animation, from 0, which moves the parts that scroll
    */
    public static double[] calculateTextureCoordinates(DoomLineSideElevationPart part, int width, int height, int tic)
    {
        final double scroll = part.isScrolling() ? tic % width : 0.0;
        return new double[] {
            (part.getFirstColumn() + scroll) / width, 1.0 - part.getTopRow() / height,
            (part.getLastColumn() + scroll) / width, 1.0 - part.getBottomRow() / height
        };
    }

    /**
    Adds what is behind the images of the parts
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintBackground(Gizmo2DDrawList outRef, DoomLineSideElevation elevation, int viewportWidth,
                                       int viewportHeight)
    {
        final double scale = getScale(elevation, viewportWidth, viewportHeight);
        outRef.addOverlayRectangle(getLeft(elevation, viewportWidth, scale), MARGIN + NAME_HEIGHT,
            elevation.getLength() * scale, elevation.getHeight() * scale, BLACK);
        for ( int i = 0; i < elevation.getParts().size(); i++ ) {
            if ( elevation.getParts().get(i).getImage().isEmpty() ) {
                final double[] r =
                    calculateRectangle(elevation, elevation.getParts().get(i), viewportWidth, viewportHeight);
                outRef.addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1], MISSING);
            }
        }
    }

    /**
    Adds the frame of the wall, with its name and its size over it
    @param measurerRef measures the text as the backend draws it, to keep it in the viewport
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    public static void paintFrame(Gizmo2DDrawList outRef, DoomLineSideElevation elevation, int viewportWidth,
                                  int viewportHeight, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final double scale = getScale(elevation, viewportWidth, viewportHeight);
        final double left = getLeft(elevation, viewportWidth, scale);
        final double right = viewportWidth - MARGIN;
        final double top = MARGIN + NAME_HEIGHT;
        final double bottom = top + elevation.getHeight() * scale;
        outRef.addOverlayLine(left, top, right, top, YELLOW, FRAME_WIDTH);
        outRef.addOverlayLine(right, top, right, bottom, YELLOW, FRAME_WIDTH);
        outRef.addOverlayLine(right, bottom, left, bottom, YELLOW, FRAME_WIDTH);
        outRef.addOverlayLine(left, bottom, left, top, YELLOW, FRAME_WIDTH);

        final String name = getName(elevation);
        final double half = measurerRef.getTextWidth(name, FONT_SIZE) / 2.0;
        final double center = (left + right) / 2.0;
        outRef.addOverlayLabel(center + half > right ? right - half : center, MARGIN + NAME_HEIGHT / 2.0, name, YELLOW,
            FONT_SIZE, Gizmo2DDrawList.Alignment.CENTER);
        paintTextureNames(outRef, elevation, left, calculateTextureNameHeights(elevation, scale), measurerRef);
        if ( elevation.getParts().isEmpty() ) {
            outRef.addOverlayLabel(center, (top + bottom) / 2.0, OPENING, YELLOW, FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    /**
    The heights of the names of the textures of the upper, the middle and the lower part, in pixels from the top of the
    viewport: the middle of each part, or lower when the name before it is nearer than NAME_STEP; NaN for a part that is
    not seen
    */
    public static double[] calculateTextureNameHeights(DoomLineSideElevation elevation, double scale)
    {
        final double[] heights = new double[3];
        double least = 0.0;
        for ( int i = DoomMapDynamicState.UPPER; i <= DoomMapDynamicState.LOWER; i++ ) {
            final double center =
                MARGIN + NAME_HEIGHT + (elevation.getCeiling() - elevation.getCenterOfSidePart(i)) * scale;
            heights[i] = center < least ? least : center;
            if ( !Double.isNaN(center) ) {
                least = heights[i] + NAME_STEP;
            }
        }
        return heights;
    }

    /**
    Adds the names of the textures of the parts that are seen, at the left of the frame and over black
    */
    /// BORROW: `outRef`, `heightsRef`, `measurerRef`: valid during the call.
    private static void paintTextureNames(Gizmo2DDrawList outRef, DoomLineSideElevation elevation, double left,
                                          double[] heightsRef, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        for ( int i = DoomMapDynamicState.UPPER; i <= DoomMapDynamicState.LOWER; i++ ) {
            if ( Double.isNaN(heightsRef[i]) ) {
                continue;
            }
            final String name = elevation.getTextureName(i);
            final double width = measurerRef.getTextWidth(name, FONT_SIZE);
            final double right = left - NAME_GAP;
            outRef.addOverlayRectangle(right - width - 4.0, heightsRef[i] - NAME_STEP / 2.0, width + 8.0, NAME_STEP, BLACK);
            outRef.addOverlayLabel(right - width / 2.0, heightsRef[i], name, YELLOW, FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    /**
    The name of the side and its size in map units, such as "sideDef[483]  64 x 72"
    */
    public static String getName(DoomLineSideElevation elevation)
    {
        return "sideDef[" + elevation.getLineSide() + "]  " + Math.round(elevation.getLength()) + " x " +
            Math.round(elevation.getHeight());
    }
}
