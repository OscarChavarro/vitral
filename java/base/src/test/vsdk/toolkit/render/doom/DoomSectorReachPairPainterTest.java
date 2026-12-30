package vsdk.toolkit.render.doom;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachPair;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

import static org.assertj.core.api.Assertions.assertThat;

/**
The HUD of the cells of the REJECT matrix of two rooms side by side, split by the line x = 64: the sector 0 at the left,
the sector 1 at the right.
*/
class DoomSectorReachPairPainterTest
{
    private static DoomMap twoRooms(ArrayList<Integer> rejectBytes)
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
        sectors.add(new DoomSector(-16, 96, "NUKAGE1", "CEIL3_5", 255, 0, 0));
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
        return new DoomMap("E1M1", new DoomSkyBackground("F_SKY1", "SKY1"), vertices, sectors, sides, lines, segs,
            subSectors, nodes, new DoomLineBlockGrid(new ArrayList<Short>()),
            new DoomSectorReachRejectionTable(2, rejectBytes));
    }

    private static ArrayList<Integer> bytes(int value)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(value);
        return bytes;
    }

    @Test
    void given_rejectedPair_when_hudRowsMade_then_theyNameBothSectorsAndTheSetBit()
    {
        // Arrange: the bit 1 is the pair (0, 1)
        final DoomSectorReachPair pair = new DoomSectorReachPair(twoRooms(bytes(0x02)), 0, 1);

        // Action
        final ArrayList<String> rows = DoomSectorReachPairPainter.getHudRows(pair);

        // Assert
        assertThat(rows).containsExactly("Reject: sector 0 to sector 1", "bit 1: rejected, the sight is not checked");
    }

    @Test
    void given_checkedAndMissingPairs_when_hudRowsMade_then_theySayWhatTheBitIs()
    {
        // Arrange
        final DoomSectorReachPair checked = new DoomSectorReachPair(twoRooms(bytes(0x02)), 1, 0);
        final DoomSectorReachPair missing = new DoomSectorReachPair(twoRooms(new ArrayList<Integer>()), 1, 0);

        // Action
        final ArrayList<String> checkedRows = DoomSectorReachPairPainter.getHudRows(checked);
        final ArrayList<String> missingRows = DoomSectorReachPairPainter.getHudRows(missing);

        // Assert
        assertThat(checkedRows).containsExactly("Reject: sector 1 to sector 0", "bit 0: the sight is checked");
        assertThat(missingRows.get(1)).isEqualTo("no bit: the lump is shorter than the sectors need");
    }

    @Test
    void given_pair_when_hudPainted_then_itsRowsGoUnderTheNameOfTheMap()
    {
        // Arrange
        final DoomSectorReachPair pair = new DoomSectorReachPair(twoRooms(bytes(0x02)), 0, 1);
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomSectorReachPairPainter.paintHud(list, pair);

        // Assert: two labels, at the rows of the table of a leaf
        final List<Gizmo2DDrawList.Primitive> labels = list.getPrimitivesInDrawingOrder();
        assertThat(labels).hasSize(2);
        assertThat(labels.get(0).getText()).isEqualTo("Reject: sector 0 to sector 1");
        assertThat(labels.get(0).getX(0)).isEqualTo(DoomBspLeafPainter.HUD_MARGIN);
        assertThat(labels.get(1).getY(0))
            .isEqualTo(DoomBspLeafPainter.HUD_TOP + 2.0 * DoomBspLeafPainter.HUD_ROW_HEIGHT);
    }
}
