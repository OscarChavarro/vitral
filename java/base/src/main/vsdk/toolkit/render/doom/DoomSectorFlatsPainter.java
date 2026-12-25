package vsdk.toolkit.render.doom;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Places the flats of a DoomSector in the HUD of a viewport: its ceiling over its floor, in the upper left corner, each one
as a square of SIZE_FRACTION of the smaller side of the viewport with its name over it, such as "Ceiling: CEIL3_5". A
flat that is the one of the sky shows the texture of the sky, as the engine does, and its name says so.

An adapter draws, in this order: the list of paintBackground (gray where a flat is missing), each flat that has an image
as a textured rectangle (calculateRectangle and calculateTextureCoordinates), and the list of paintFrame (the yellow
frame of each flat and its name over it, over black).
*/
public final class DoomSectorFlatsPainter
{
    public static final int CEILING = 0;
    public static final int FLOOR = 1;
    public static final double SIZE_FRACTION = 0.22;
    /** The distance from the flats to the sides of the viewport, in pixels */
    public static final int MARGIN = 24;
    public static final double FRAME_WIDTH = 3.0;
    public static final int FONT_SIZE = 20;
    /** The room for the name over each flat, in pixels */
    public static final int NAME_HEIGHT = 32;
    private static final ColorRgb YELLOW = new ColorRgb(1.0, 1.0, 0.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static final ColorRgb MISSING = new ColorRgb(0.35, 0.35, 0.35);

    private DoomSectorFlatsPainter()
    {
    }

    /**
    The side of each flat, in pixels
    */
    public static double getSize(int viewportWidth, int viewportHeight)
    {
        return SIZE_FRACTION * Math.min(viewportWidth, viewportHeight);
    }

    /**
    The place of a flat in the viewport: left, top, right and bottom, in pixels from its upper left corner
    @param flat CEILING or FLOOR
    */
    public static double[] calculateRectangle(int flat, int viewportWidth, int viewportHeight)
    {
        final double size = getSize(viewportWidth, viewportHeight);
        final double top = MARGIN + NAME_HEIGHT + flat * (size + NAME_HEIGHT);
        return new double[] {MARGIN, top, MARGIN + size, top + size};
    }

    /**
    The texture coordinates at the left, top, right and bottom of a flat, for an image of width x height texels whose
    rows go up from 0, as those of VITRAL: the whole image of a flat, upright, and the square of the left of a wider
    one, such as a sky
    */
    public static double[] calculateTextureCoordinates(int width, int height)
    {
        final double side = Math.min(width, height);
        return new double[] {0.0, 1.0, side / width, 1.0 - side / height};
    }

    /**
    The name of the flat of a sector, as the WAD names it
    @param flat CEILING or FLOOR
    */
    public static String getFlatName(DoomSector sector, int flat)
    {
        return flat == CEILING ? sector.getCeilingFlat() : sector.getFloorFlat();
    }

    /**
    Whether the flat of a sector is the one of the sky
    @param flat CEILING or FLOOR
    */
    public static boolean isSky(DoomSector sector, int flat, DoomSkyBackground sky)
    {
        return !sky.getFlat().isEmpty() && getFlatName(sector, flat).equalsIgnoreCase(sky.getFlat());
    }

    /**
    The name of the image that a flat of a sector shows: the flat, or the wall texture of the sky (see isSky)
    @param flat CEILING or FLOOR
    */
    public static String getImageName(DoomSector sector, int flat, DoomSkyBackground sky)
    {
        return isSky(sector, flat, sky) ? sky.getTexture() : getFlatName(sector, flat);
    }

    /**
    The name over a flat, such as "Ceiling: CEIL3_5" or "Ceiling: F_SKY1 (sky SKY1)", with "-" for a flat without a
    name
    @param flat CEILING or FLOOR
    */
    public static String getLabel(DoomSector sector, int flat, DoomSkyBackground sky)
    {
        final String name = getFlatName(sector, flat);
        return (flat == CEILING ? "Ceiling: " : "Floor: ") + (name.isEmpty() ? "-" : name) +
            (isSky(sector, flat, sky) ? " (sky " + sky.getTexture() + ")" : "");
    }

    /**
    Adds what is behind the images of the flats
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paintBackground(Gizmo2DDrawList outRef, int viewportWidth, int viewportHeight)
    {
        for ( int flat = CEILING; flat <= FLOOR; flat++ ) {
            final double[] r = calculateRectangle(flat, viewportWidth, viewportHeight);
            outRef.addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1], MISSING);
        }
    }

    /**
    Adds the frame of each flat, with its name over it
    @param measurerRef measures the text as the backend draws it, to put it over black
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    public static void paintFrame(Gizmo2DDrawList outRef, DoomSector sector, DoomSkyBackground sky, int viewportWidth,
                                  int viewportHeight, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        for ( int flat = CEILING; flat <= FLOOR; flat++ ) {
            final double[] r = calculateRectangle(flat, viewportWidth, viewportHeight);
            outRef.addOverlayLine(r[0], r[1], r[2], r[1], YELLOW, FRAME_WIDTH);
            outRef.addOverlayLine(r[2], r[1], r[2], r[3], YELLOW, FRAME_WIDTH);
            outRef.addOverlayLine(r[2], r[3], r[0], r[3], YELLOW, FRAME_WIDTH);
            outRef.addOverlayLine(r[0], r[3], r[0], r[1], YELLOW, FRAME_WIDTH);
            final String label = getLabel(sector, flat, sky);
            final double width = measurerRef.getTextWidth(label, FONT_SIZE);
            final double center = r[1] - NAME_HEIGHT / 2.0;
            outRef.addOverlayRectangle(r[0] - 4.0, center - (NAME_HEIGHT - 6) / 2.0, width + 8.0, NAME_HEIGHT - 6,
                BLACK);
            outRef.addOverlayLabel(r[0] + width / 2.0, center, label, YELLOW, FONT_SIZE,
                Gizmo2DDrawList.Alignment.CENTER);
        }
    }
}
