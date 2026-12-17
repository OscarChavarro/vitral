package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Bounds2Di;
import vsdk.toolkit.common.linealAlgebra.Vector2Di;

/**
Maps for the tests of the leaves of the BSP.
*/
public final class DoomBspLeafTestFixtures
{
    private DoomBspLeafTestFixtures()
    {
    }

    /**
    A square room from (0, 0) to (128, 128), one sector with four walls, split
    by the only node along x = 64 without a wall there: the leaf 0, at the right
    of the partition (x > 64), has the segs 0 to 2 (the top, right and bottom
    walls of its half), the leaf 1 the segs 3 to 5, and the half of each leaf
    on x = 64 is an opening.
    */
    public static DoomMap splitRoom()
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
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 0));
        final int[][] walls = new int[][] {{4, 3}, {3, 2}, {2, 1}, {1, 0}, {0, 5}, {5, 4}};
        final int[] angles = new int[] {0, -0x4000, -0x8000, -0x8000, 0x4000, 0};
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        ArrayList<DoomBspLineSegment> segs = new ArrayList<DoomBspLineSegment>();
        for ( int i = 0; i < walls.length; i++ ) {
            lines.add(new DoomLine(walls[i][0], walls[i][1], 1, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex()));
            segs.add(new DoomBspLineSegment(walls[i][0], walls[i][1], angles[i], i, 0, 0));
        }
        ArrayList<DoomBspLeaf> subSectors = new ArrayList<DoomBspLeaf>();
        subSectors.add(new DoomBspLeaf(3, 0));
        subSectors.add(new DoomBspLeaf(3, 3));
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(new DoomBspNode(new Vector2Di(64, 0), new Vector2Di(0, 128),
            new Bounds2Di(new Vector2Di(64, 0), new Vector2Di(128, 128)),
            new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(64, 128)), 0 | DoomBspNode.LEAF_FLAG,
            1 | DoomBspNode.LEAF_FLAG));
        ArrayList<Short> blockWords = new ArrayList<Short>();
        ArrayList<Integer> rejectBytes = new ArrayList<Integer>();
        return new DoomMap("TEST", new DoomSkyBackground("F_SKY1", "SKY1"), vertices, sectors, sides, lines, segs,
            subSectors, nodes, new DoomLineBlockGrid(blockWords), new DoomSectorSightTable(1, rejectBytes));
    }
}
