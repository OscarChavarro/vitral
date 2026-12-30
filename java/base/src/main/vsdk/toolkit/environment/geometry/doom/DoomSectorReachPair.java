package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
An ordered pair of different sectors of a map of the Doom engine, a cell of
the matrix of its REJECT lump (DoomSectorReachRejectionTable): the sector
where a monster is (from, the row) and the sector of its target (to, the
column), with what the matrix says of them and where each sector is.

The place of a sector is its center, the centroid of the area of its sub
sectors (the convex polygons of DoomBspLeafPolygons), at the middle of the
height between its floor and its ceiling; a sector without area has the mean
of the ends of its lines instead. The sight line is the segment between both
centers, as a frame of one height at each end (DoomMapLineFrame) whose ends
have the indexes of the sectors, so that it is drawn as a line of the map
with their numbers.
*/
public class DoomSectorReachPair
{
    private final int from;
    private final int to;
    private final boolean covered;
    private final boolean rejected;
    private final Vector2Dd fromCenter;
    private final Vector2Dd toCenter;
    private final int fromHeight;
    private final int toHeight;

    /**
    PRE: isValid(map, from, to)
    @param inFrom the index of the sector where the monster is, among the sectors of the map
    @param inTo the index of the sector of its target
    */
    public DoomSectorReachPair(DoomMap map, int inFrom, int inTo)
    {
        final DoomSectorReachRejectionTable table = map.getSectorReachRejectionTable();
        final DoomBspLeafPolygons polygons = new DoomBspLeafPolygons(map);
        from = inFrom;
        to = inTo;
        covered = table.getSectorCount() == map.getSectors().size() && table.covers(from, to);
        rejected = covered && table.isRejected(from, to);
        fromCenter = calculateSectorCenter(map, polygons, from);
        toCenter = calculateSectorCenter(map, polygons, to);
        fromHeight = middleHeightOf(map.getSectors().get(from));
        toHeight = middleHeightOf(map.getSectors().get(to));
    }

    /**
    Whether a pair is a cell of the matrix that a viewer may show: two different sectors of the map
    */
    public static boolean isValid(DoomMap map, int from, int to)
    {
        final int count = map.getSectors().size();
        return from >= 0 && to >= 0 && from < count && to < count && from != to;
    }

    public int getFrom()
    {
        return from;
    }

    public int getTo()
    {
        return to;
    }

    /**
    Whether the REJECT lump has the bit of the pair (a shorter lump than the sectors need does not)
    */
    public boolean isCovered()
    {
        return covered;
    }

    /**
    Whether the bit of the pair is set: the engine does not check the line of sight from one sector to the other
    */
    public boolean isRejected()
    {
        return rejected;
    }

    public Vector2Dd getFromCenter()
    {
        return fromCenter;
    }

    public Vector2Dd getToCenter()
    {
        return toCenter;
    }

    /**
    The segment from the center of the first sector to the center of the second one, each end at the middle height of
    its sector and with the index of its sector
    */
    public DoomMapLineFrame getSightLine()
    {
        return new DoomMapLineFrame(-1, columnOf(from, fromCenter, fromHeight), columnOf(to, toCenter, toHeight));
    }

    /**
    The centroid of the area of the sub sectors of a sector, or the mean of the ends of its lines when they have no
    area, or the origin when it has neither
    @param sector the index of the sector among the sectors of the map
    */
    public static Vector2Dd calculateSectorCenter(DoomMap map, DoomBspLeafPolygons polygons, int sector)
    {
        double area = 0.0;
        double x = 0.0;
        double y = 0.0;
        for ( int leaf = 0; leaf < map.getLeaves().size() && leaf < polygons.getPolygonCount(); leaf++ ) {
            if ( map.getLeafSector(leaf) != sector ) {
                continue;
            }
            final ArrayList<Vector2Dd> polygon = polygons.getPolygon(leaf);
            for ( int i = 0; i < polygon.size(); i++ ) {
                final Vector2Dd a = polygon.get(i);
                final Vector2Dd b = polygon.get((i + 1) % polygon.size());
                final double cross = a.x() * b.y() - b.x() * a.y();
                area += cross;
                x += (a.x() + b.x()) * cross;
                y += (a.y() + b.y()) * cross;
            }
        }
        if ( Math.abs(area) > 1.0e-9 ) {
            return new Vector2Dd(x / (3.0 * area), y / (3.0 * area));
        }
        return calculateLineCenter(map, sector);
    }

    private static Vector2Dd calculateLineCenter(DoomMap map, int sector)
    {
        double x = 0.0;
        double y = 0.0;
        int count = 0;
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            if ( map.getLineSector(i, 0) != sector && map.getLineSector(i, 1) != sector ) {
                continue;
            }
            final DoomLine line = map.getLines().get(i);
            final Vector2Di start = map.getVertices().get(line.getStartVertex());
            final Vector2Di end = map.getVertices().get(line.getEndVertex());
            x += start.x() + end.x();
            y += start.y() + end.y();
            count += 2;
        }
        return count == 0 ? new Vector2Dd(0.0, 0.0) : new Vector2Dd(x / count, y / count);
    }

    private static int middleHeightOf(DoomSector sector)
    {
        return (sector.getFloorHeight() + sector.getCeilingHeight()) / 2;
    }

    private static DoomMapVertexColumn columnOf(int sector, Vector2Dd center, int height)
    {
        final ArrayList<Integer> heights = new ArrayList<Integer>();
        heights.add(height);
        return new DoomMapVertexColumn(sector, new Vector2Di((int)Math.round(center.x()), (int)Math.round(center.y())),
            heights);
    }
}
