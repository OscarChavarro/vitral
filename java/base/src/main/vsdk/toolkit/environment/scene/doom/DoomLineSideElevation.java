package vsdk.toolkit.environment.scene.doom;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.media.doom.DoomMapMedia;

/**
The elevation of a side of a line of a map of the Doom engine (an oriented edge): its wall seen from the front, from
inside its sector. It is a rectangle as long as the line and from the floor to the ceiling of the sector, with the start
of the side at the left, and the parts with the images of the side where DoomMapSurfaces places them: the whole wall of a
line of one side, or the upper, the lower and the masked middle parts of a line of two sides. What no part covers is the
opening to the sector behind.
*/
public class DoomLineSideElevation
{
    private final int lineSide;
    private final double length;
    private final double floor;
    private final double ceiling;
    private final ArrayList<DoomLineSideElevationPart> parts;
    // Of the upper, the middle and the lower part, as the side has them
    private final String[] textureNames;

    /**
    @param line the index of the line in DoomMap.getLines()
    @param side its front side (0) or its back side (1), which the line has
    */
    public DoomLineSideElevation(DoomMap map, DoomMapMedia media, int line, int side)
    {
        final DoomLine l = map.getLines().get(line);
        final Vector2Di start = map.getVertices().get(side == 0 ? l.getStartVertex() : l.getEndVertex());
        final Vector2Di end = map.getVertices().get(side == 0 ? l.getEndVertex() : l.getStartVertex());
        final DoomSector sector = map.getSectors().get(map.getLineSector(line, side));
        lineSide = l.getSide(side);
        length = distance(start, end.x(), end.y());
        floor = sector.getFloorHeight();
        ceiling = sector.getCeilingHeight();
        parts = new ArrayList<DoomLineSideElevationPart>();
        final DoomLineSide record = map.getLineSides().get(lineSide);
        textureNames = new String[] { record.getUpperTexture(), record.getMiddleTexture(), record.getLowerTexture() };
        final DoomMapSurfaces surfaces = DoomMapSurfaces.ofLineSide(map, media, line, side);
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            addPart(start, surfaces.getSurface(i));
        }
    }

    /**
    The elevation of a side, by its index in DoomMap.getLineSides(), in the first line that has it; null when none has
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomLineSideElevation ofLineSide(DoomMap map, DoomMapMedia media, int lineSide)
    {
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            for ( int side = 0; side < 2; side++ ) {
                if ( line.hasSide(side) && line.getSide(side) == lineSide ) {
                    return new DoomLineSideElevation(map, media, i, side);
                }
            }
        }
        return null;
    }

    private static double distance(Vector2Di start, double x, double y)
    {
        return Math.sqrt((x - start.x()) * (x - start.x()) + (y - start.y()) * (y - start.y()));
    }

    /**
    A quad of the wall (its corners go from the start at the bottom, as those of DoomMapSurfaces), cut to the floor and
    the ceiling, which a sector behind with a higher floor or a lower ceiling may pass
    */
    private void addPart(Vector2Di start, DoomSurface quad)
    {
        final Vector3Dd low = quad.getVertices().get(0);
        final Vector3Dd high = quad.getVertices().get(2);
        final double bottom = low.z() > floor ? low.z() : floor;
        final double top = high.z() < ceiling ? high.z() : ceiling;
        if ( top <= bottom ) {
            return;
        }
        // The row goes down one texel for each map unit
        final double rowAtTheFloorOfTheMap = quad.getTexels().get(0).y() + low.z();
        parts.add(new DoomLineSideElevationPart(quad.getImage(), distance(start, low.x(), low.y()),
            distance(start, high.x(), high.y()), bottom, top, quad.getTexels().get(0).x(), quad.getTexels().get(2).x(),
            rowAtTheFloorOfTheMap - bottom, rowAtTheFloorOfTheMap - top, quad.isScrolling(),
            quad.getSidePart()));
    }

    /**
    The index of the side in DoomMap.getLineSides()
    */
    public int getLineSide()
    {
        return lineSide;
    }

    public double getLength()
    {
        return length;
    }

    public double getFloor()
    {
        return floor;
    }

    public double getCeiling()
    {
        return ceiling;
    }

    /**
    The height of the sector, 0 for a closed door
    */
    public double getHeight()
    {
        return ceiling > floor ? ceiling - floor : 0.0;
    }

    public ArrayList<DoomLineSideElevationPart> getParts()
    {
        return parts;
    }

    /**
    The name of the texture of a part of the side, as the side has it: "-" for none
    @param sidePart DoomMapDynamicState.UPPER, MIDDLE or LOWER
    */
    public String getTextureName(int sidePart)
    {
        return textureNames[sidePart];
    }

    /**
    The height of the middle of what is seen of a part of the side
    @param sidePart DoomMapDynamicState.UPPER, MIDDLE or LOWER
    @return the height in map units, or NaN when nothing of it is seen
    */
    public double getCenterOfSidePart(int sidePart)
    {
        double bottom = Double.NaN;
        double top = Double.NaN;
        for ( int i = 0; i < parts.size(); i++ ) {
            final DoomLineSideElevationPart part = parts.get(i);
            if ( part.getSidePart() == sidePart ) {
                bottom = Double.isNaN(bottom) || part.getBottom() < bottom ? part.getBottom() : bottom;
                top = Double.isNaN(top) || part.getTop() > top ? part.getTop() : top;
            }
        }
        return (bottom + top) / 2.0;
    }
}
