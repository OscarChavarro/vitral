package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomMap, with their helpers.
*/
class DoomMapTest
{
    /**
    Two square rooms side by side, joined by a two-sided line at x = 64:

    5 ------- 4 ------- 3
    |  left   |  right  |
    | sector 0| sector 1|
    0 ------- 1 ------- 2

    The middle line goes from vertex 1 up to vertex 4, so its front (right)
    side faces the right room. The BSP has one node, the middle line.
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
        sectors.add(new DoomSector(0, 128, "FLOOR4_8", "F_SKY1", 160, 0, 0));
        sectors.add(new DoomSector(-16, 96, "NUKAGE1", "CEIL3_5", 255, 7, 3));
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "STEP1", "-", 1));
        sides.add(new DoomLineSide(new Vector2Di(8, -4), "-", "-", "-", 0));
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
        final short[] words = { 0, 0, 1, 1, 5, 0, 0, -1 };
        for ( int i = 0; i < 8; i++ ) {
            blockWords.add(words[i]);
        }
        ArrayList<Integer> rejectBytes = new ArrayList<Integer>();
        rejectBytes.add(0x06);
        return new DoomMap("E1M1", new DoomSkyBackground("F_SKY1", "SKY1"), vertices, sectors, sides, lines, segs,
            subSectors, nodes, new DoomLineBlockGrid(blockWords), new DoomSectorReachRejectionTable(2, rejectBytes));
    }

    @Test
    void theLeafOfALineSegmentIsTheOneWhoseRangeHasIt()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitLines();

        // Action and assert
        expectEq(0, map.getLineSegmentLeaf(0));
        expectEq(0, map.getLineSegmentLeaf(2));
        expectEq(1, map.getLineSegmentLeaf(3));
        expectEq(1, map.getLineSegmentLeaf(5));
        expectEq(-1, map.getLineSegmentLeaf(6));
    }

    @Test
    void theLineSegmentOfASideAtAPointIsTheOneThatHoldsItsProjection()
    {
        // Arrange
        final DoomMap split = DoomBspLeafTestFixtures.splitLines();
        final DoomMap rooms = twoRooms();

        // Action and assert: the halves of the line 0, a point beyond its end, the two sides of a line, and no seg
        expectEq(5, split.findLineSegment(0, 0, 20.0, 120.0));
        expectEq(0, split.findLineSegment(0, 0, 100.0, 120.0));
        expectEq(0, split.findLineSegment(0, 0, 140.0, 128.0));
        expectEq(3, split.findLineSegment(2, 0, 10.0, 4.0));
        expectEq(0, rooms.findLineSegment(0, 0, 70.0, 64.0));
        expectEq(1, rooms.findLineSegment(0, 1, 60.0, 64.0));
        expectEq(-1, split.findLineSegment(0, 1, 20.0, 120.0));
    }

    @Test
    void keepsTheLists()
    {
        // Action
        final DoomMap map = twoRooms();

        // Assert
        expectEq("E1M1", map.getName());
        expectEq("SKY1", map.getSkyBackground().getTexture());
        expectEq(map.getVertices().size(), 6);
        expectEq(map.getVertices().get(3), new Vector2Di(128, 128));
        expectEq(map.getSectors().get(1).getFloorHeight(), -16);
        expectEq("NUKAGE1", map.getSectors().get(1).getFloorFlat());
        expectEq(map.getSectors().get(1).getTag(), 3);
        expectEq(map.getLineSides().get(1).getTextureOffset(), new Vector2Di(8, -4));
        expectEq("STEP1", map.getLineSides().get(0).getLowerTexture());
        expectEq(map.getLines().get(0).getBackSide(), 1);
        expectEq(map.getLineSegments().get(1).getAngle(), -0x4000);
        expectEq(map.getLeaves().get(1).getFirstLineSegment(), 1);
        expectEq(map.getNodes().size(), 1);
        expectEq(map.getLineBlockGrid().getColumns(), 1);
        expectEq(map.getSectorReachRejectionTable().getSectorCount(), 2);
    }

    @Test
    void sectorsOfSegsAndSubSectors()
    {
        // Arrange
        final DoomMap map = twoRooms();

        // Assert: seg 0 runs along the front side, seg 1 along the back side
        expectEq(map.getLineSegmentFrontSector(0), 1);
        expectEq(map.getLineSegmentBackSector(0), 0);
        expectEq(map.getLineSegmentFrontSector(1), 0);
        expectEq(map.getLineSegmentBackSector(1), 1);
        expectEq(map.getLeafSector(0), 1);
        expectEq(map.getLeafSector(1), 0);
    }

    @Test
    void oneSidedLineHasNoBackSector()
    {
        // Arrange
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(), "-", "-", "STARTAN3", 0));
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(0, 1, 1, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
        ArrayList<DoomBspLineSegment> segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(0, 1, 0, 0, 0, 0));
        final DoomMap map = new DoomMap("MAP01", new DoomSkyBackground(), new ArrayList<Vector2Di>(),
            new ArrayList<DoomSector>(), sides, lines, segs, new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(), new DoomLineBlockGrid(), new DoomSectorReachRejectionTable());

        // Assert
        expectEq(map.getLineSegmentFrontSector(0), 0);
        expectEq(map.getLineSegmentBackSector(0), DoomMap.NO_SECTOR);
    }

    @Test
    void subSectorAtWalksTheBsp()
    {
        // Arrange
        final DoomMap map = twoRooms();

        // Assert
        expectEq(map.leafAt(new Vector2Di(100, 50)), 0);
        expectEq(map.leafAt(new Vector2Di(10, 50)), 1);
        expectEq(map.leafAt(new Vector2Di(64, 50)), 1);
    }

    @Test
    void subSectorAtWithoutNodes()
    {
        // Arrange
        final DoomMap map = new DoomMap("MAP01", new DoomSkyBackground(), new ArrayList<Vector2Di>(),
            new ArrayList<DoomSector>(), new ArrayList<DoomLineSide>(), new ArrayList<DoomLine>(),
            new ArrayList<DoomBspLineSegment>(), new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(), new DoomLineBlockGrid(), new DoomSectorReachRejectionTable());

        // Assert
        expectEq(map.leafAt(new Vector2Di(1000, -1000)), 0);
    }

    @Test
    void vertexBoundsHoldAllTheVertices()
    {
        // Action
        final Bounds2Di bounds = twoRooms().calculateVertexBounds();

        // Assert
        expectEq(bounds, new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(128, 128)));
    }

    @Test
    void vertexBoundsWithoutVertices()
    {
        // Arrange
        final DoomMap map = new DoomMap("MAP01", new DoomSkyBackground(), new ArrayList<Vector2Di>(),
            new ArrayList<DoomSector>(), new ArrayList<DoomLineSide>(), new ArrayList<DoomLine>(),
            new ArrayList<DoomBspLineSegment>(), new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(), new DoomLineBlockGrid(), new DoomSectorReachRejectionTable());

        // Assert
        expectEq(map.calculateVertexBounds(), new Bounds2Di());
    }
}
