package vsdk.toolkit.environment.geometry.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Bounds2Di;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector2Di;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The tests of DoomBspLeafPolygons, with their helpers.
*/
class DoomBspLeafPolygonsTest
{
    /**
    Two square rooms side by side, split by the line x = 64, which is the
    partition of the only node and has one seg for each side
    */
    static DoomMap twoRooms()
    {
        ArrayList<Vector2Di> vertices = new ArrayList<Vector2Di>();
        vertices.add(new Vector2Di(0, 0));
        vertices.add(new Vector2Di(64, 0));
        vertices.add(new Vector2Di(128, 0));
        vertices.add(new Vector2Di(128, 128));
        vertices.add(new Vector2Di(64, 128));
        vertices.add(new Vector2Di(0, 128));
        ArrayList<DoomSector> sectors = new ArrayList<DoomSector>();
        sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
        sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 1));
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 0));
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 4, 4, 0, 0, 0, 1));
        ArrayList<DoomBspLineSegment> segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
        segs.add(new DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
        ArrayList<DoomBspLeaf> subSectors = new ArrayList<DoomBspLeaf>();
        subSectors.add(new DoomBspLeaf(1, 0));
        subSectors.add(new DoomBspLeaf(1, 1));
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(new DoomBspNode(new Vector2Di(64, 0), new Vector2Di(0, 128),
            new Bounds2Di(new Vector2Di(64, 0), new Vector2Di(128, 128)),
            new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(64, 128)), 0 | DoomBspNode.LEAF_FLAG,
            1 | DoomBspNode.LEAF_FLAG));
        ArrayList<Short> blockWords = new ArrayList<Short>();
        ArrayList<Integer> rejectBytes = new ArrayList<Integer>();
        return new DoomMap("TEST", new DoomSkyBackground("F_SKY1", "SKY1"), vertices, sectors, sides, lines, segs,
            subSectors, nodes, new DoomLineBlockGrid(blockWords), new DoomSectorSightTable(2, rejectBytes));
    }

    /**
    Positive for a polygon that goes counterclockwise
    */
    static double signedArea(ArrayList<Vector2Dd> polygon)
    {
        double area = 0.0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector2Dd a = polygon.get(i);
            final Vector2Dd b = polygon.get((i + 1) % polygon.size());
            area += a.x * b.y - b.x * a.y;
        }
        return area / 2.0;
    }

    static double perimeter(ArrayList<Vector2Dd> polygon)
    {
        double length = 0.0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector2Dd a = polygon.get(i);
            final Vector2Dd b = polygon.get((i + 1) % polygon.size());
            length += Math.sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
        }
        return length;
    }

    static Vector2Dd centroid(ArrayList<Vector2Dd> polygon)
    {
        Vector2Dd sum = new Vector2Dd();
        for ( int i = 0; i < polygon.size(); i++ ) {
            sum = sum.add(polygon.get(i));
        }
        return sum.multiply(1.0 / (double)polygon.size());
    }

    /**
    True when every vertex of the segs of the sub sector is on one line: the sub
    sector has no area
    */
    static boolean isFlat(DoomMap map, int subSector)
    {
        final DoomBspLeaf leaf = map.getLeaves().get(subSector);
        final DoomBspLineSegment first = map.getLineSegments().get(leaf.getFirstLineSegment());
        final Vector2Di origin = map.getVertices().get(first.getStartVertex());
        final Vector2Di direction = map.getVertices().get(first.getEndVertex()).subtract(origin);
        for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
            final DoomBspLineSegment seg = map.getLineSegments().get(leaf.getFirstLineSegment() + i);
            final int[] ends = { seg.getStartVertex(), seg.getEndVertex() };
            for ( int j = 0; j < 2; j++ ) {
                final Vector2Di relative = map.getVertices().get(ends[j]).subtract(origin);
                if ( (long)direction.x() * relative.y() != (long)direction.y() * relative.x() ) {
                    return false;
                }
            }
        }
        return true;
    }

    /**
    Whether the boundary of each sector is closed: every vertex starts as many of its edges as it ends (the sectors
    61 and 62 of E4M1 of The Ultimate Doom are open)
    */
    static ArrayList<Boolean> closedSectors(DoomMap map)
    {
        final int vertices = map.getVertices().size();
        final int sectors = map.getSectors().size();
        int[] balance = new int[vertices * sectors];
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            if ( line.getFrontSide() != DoomLine.NO_SIDE ) {
                final int sector = map.getLineSides().get(line.getFrontSide()).getSector();
                balance[sector * vertices + line.getStartVertex()]++;
                balance[sector * vertices + line.getEndVertex()]--;
            }
            if ( line.getBackSide() != DoomLine.NO_SIDE ) {
                final int sector = map.getLineSides().get(line.getBackSide()).getSector();
                balance[sector * vertices + line.getEndVertex()]++;
                balance[sector * vertices + line.getStartVertex()]--;
            }
        }
        ArrayList<Boolean> closed = new ArrayList<Boolean>();
        for ( int sector = 0; sector < sectors; sector++ ) {
            boolean balanced = true;
            for ( int vertex = 0; vertex < vertices && balanced; vertex++ ) {
                balanced = balance[sector * vertices + vertex] == 0;
            }
            closed.add(balanced);
        }
        return closed;
    }

    /**
    The sector of a sub sector: the one of the side of its first seg
    */
    static int sectorOf(DoomMap map, int subSector)
    {
        final DoomBspLineSegment seg =
            map.getLineSegments().get(map.getLeaves().get(subSector).getFirstLineSegment());
        final DoomLine line = map.getLines().get(seg.getLine());
        return map.getLineSides().get(seg.getSide() == 0 ? line.getFrontSide() : line.getBackSide()).getSector();
    }

    /**
    The area of the closed sectors of a map, from its lines: each side of a line is an
    edge of the boundary of its sector, with the sector on its right
    */
    static double sectorsArea(DoomMap map, ArrayList<Boolean> closed)
    {
        double area = 0.0;
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            final Vector2Di a = map.getVertices().get(line.getStartVertex());
            final Vector2Di b = map.getVertices().get(line.getEndVertex());
            final double cross = (double)a.x() * b.y() - (double)b.x() * a.y();
            if ( line.getFrontSide() != DoomLine.NO_SIDE &&
                 closed.get(map.getLineSides().get(line.getFrontSide()).getSector()) ) {
                area -= cross / 2.0;
            }
            if ( line.getBackSide() != DoomLine.NO_SIDE &&
                 closed.get(map.getLineSides().get(line.getBackSide()).getSector()) ) {
                area += cross / 2.0;
            }
        }
        return area;
    }

    /**
    Checks the polygons of a map: only the sub sectors without area have no
    polygon, every polygon goes counterclockwise, the center of each one that is
    not too thin to hold it is in its own sub sector, and together the ones of
    the closed sectors cover those sectors, but for one percent
    */
    static void checkPolygons(DoomMap map)
    {
        final DoomBspLeafPolygons polygons = new DoomBspLeafPolygons(map);
        expectEq(map.getLeaves().size(), polygons.getPolygonCount());
        final ArrayList<Boolean> closed = closedSectors(map);
        int empty = 0;
        int outside = 0;
        double area = 0.0;
        for ( int i = 0; i < polygons.getPolygonCount(); i++ ) {
            final ArrayList<Vector2Dd> polygon = polygons.getPolygon(i);
            area += polygon.size() == 0 || !closed.get(sectorOf(map, i)) ? 0.0 : signedArea(polygon);
            if ( polygon.size() == 0 ) {
                empty += isFlat(map, i) ? 0 : 1;
                continue;
            }
            expectGt(signedArea(polygon), 0.0, map.getName() + ", sub sector " + i);
            final Vector2Dd center = centroid(polygon);
            final Vector2Di point = new Vector2Di((int)Math.floor(center.x + 0.5), (int)Math.floor(center.y + 0.5));
            // The centroid rounded to integers is inside the polygons that are not slivers (about four units wide
            // at least: the node builders of some WADs leave slivers of one unit, and thin triangles)
            if ( signedArea(polygon) > 64.0 && signedArea(polygon) > 2.0 * perimeter(polygon) &&
                 map.leafAt(point) != i ) {
                outside++;
            }
        }
        expectEq(0, empty, map.getName());
        expectEq(0, outside, map.getName());
        // The vertices that the node builder added to split segs are rounded to
        // integers, and some sectors are not closed
        final double expected = sectorsArea(map, closed);
        expectNear(expected, area, 0.01 * expected, map.getName());
    }

    @Test
    void cutsTheBoundsWithThePartitionsAndTheSegs()
    {
        // Action
        final DoomBspLeafPolygons polygons = new DoomBspLeafPolygons(twoRooms());

        // Assert
        expectEq(2, polygons.getPolygonCount());
        expectDoubleEq(64.0 * 128.0, signedArea(polygons.getPolygon(0)));
        expectDoubleEq(64.0 * 128.0, signedArea(polygons.getPolygon(1)));
        expectDoubleEq(96.0, centroid(polygons.getPolygon(0)).x);
        expectDoubleEq(32.0, centroid(polygons.getPolygon(1)).x);
    }

    /**
    The polygons of every map of a WAD file of the tests are in their sub sectors, and the WAD has the maps given
    */
    static void expectEachPolygonInItsSubSector(String fileName, int mapCount) throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound(fileName));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final ArrayList<Integer> maps = DoomMapPersistence.findMaps(directory);

        // Action and assert
        for ( int i = 0; i < maps.size(); i++ ) {
            checkPolygons(DoomMapPersistence.importMap(in, directory, maps.get(i),
                new DoomSkyBackground("F_SKY1", "SKY1")));
        }
        in.close();
        expectEq(mapCount, maps.size());
    }

    @Test
    void eachPolygonOfTheMapsOfTheDoomWadIsInItsSubSector() throws IOException
    {
        expectEachPolygonInItsSubSector("doom.wad", 36);
    }

    @Test
    void eachPolygonOfTheMapsOfTheSharewareWadIsInItsSubSector() throws IOException
    {
        expectEachPolygonInItsSubSector("doomShareware.wad", 36);
    }
}
