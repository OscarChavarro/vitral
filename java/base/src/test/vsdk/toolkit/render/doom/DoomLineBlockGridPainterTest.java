package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Bounds2Di;
import vsdk.toolkit.common.linealAlgebra.Vector2Di;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomLineSideIndex;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The BLOCKMAP of two rooms side by side, split by the two sided line 0 at
x = 64, with the one sided line 1 along their floor: 2 x 1 blocks at (0, 0),
the block 0 with the list at word 6 (its head, the lines 0 and 1) and the
block 1 with the list at word 10 (its head and the line 1), seen in a plan
view of 400 x 200 pixels where a map unit is a pixel.
*/
class DoomLineBlockGridPainterTest
{
    private static final double EPS = 1.0e-6;

    private static DoomLineBlockGrid grid()
    {
        final short[] lump = { 0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1 };
        ArrayList<Short> words = new ArrayList<Short>();
        for ( int i = 0; i < lump.length; i++ ) {
            words.add(lump[i]);
        }
        return new DoomLineBlockGrid(words);
    }

    private static DoomMap twoRooms()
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
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "STARTAN3", 0));
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 4, 4, 0, 0, 0, 1));
        lines.add(new DoomLine(0, 1, 1, 0, 0, 2, DoomLineSideIndex.NO_SIDE.getIndex()));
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
            subSectors, nodes, grid(), new DoomSectorReachRejectionTable(2, new ArrayList<Integer>()));
    }

    private static Camera planCamera()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        double half = 100.0 * DoomViewerPlanView.FILL;
        DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
        camera.updateVectors();
        return camera;
    }

    private static ArrayList<Integer> integers(int... values)
    {
        ArrayList<Integer> list = new ArrayList<Integer>();
        for ( int i = 0; i < values.length; i++ ) {
            list.add(values[i]);
        }
        return list;
    }

    private static void expectColor(Gizmo3DDrawList.Primitive primitive, double r, double g, double b)
    {
        final ColorRgb color = primitive.getColor(0);
        assertThat(color.getR()).isCloseTo(r, offset(EPS));
        assertThat(color.getG()).isCloseTo(g, offset(EPS));
        assertThat(color.getB()).isCloseTo(b, offset(EPS));
    }

    @Test
    void given_selections_when_blocksAsked_then_theyAreEveryBlockOneBlockOrThoseOfTheList()
    {
        // Arrange
        final DoomLineBlockGrid grid = grid();

        // Assert
        assertThat(DoomLineBlockGridPainter.getSelectedBlocks(grid, -1, -1)).isEqualTo(integers(0, 1));
        assertThat(DoomLineBlockGridPainter.getSelectedBlocks(grid, 1, -1)).isEqualTo(integers(1));
        assertThat(DoomLineBlockGridPainter.getSelectedBlocks(grid, 5, -1)).isEmpty();
        assertThat(DoomLineBlockGridPainter.getSelectedBlocks(grid, -1, 0)).isEqualTo(integers(0));
    }

    @Test
    void given_wordsOfAList_when_lineAsked_then_itIsTheWordOrNoneForTheEnd()
    {
        // Arrange
        final DoomLineBlockGrid grid = grid();

        // Assert
        assertThat(DoomLineBlockGridPainter.getSelectedLine(grid, 0, 0)).isEqualTo(0);
        assertThat(DoomLineBlockGridPainter.getSelectedLine(grid, 0, 2)).isEqualTo(1);
        assertThat(DoomLineBlockGridPainter.getSelectedLine(grid, 0, 3)).isEqualTo(-1);
        assertThat(DoomLineBlockGridPainter.getSelectedLine(grid, 0, -1)).isEqualTo(-1);
        assertThat(DoomLineBlockGridPainter.isOneSided(twoRooms(), 0)).isFalse();
        assertThat(DoomLineBlockGridPainter.isOneSided(twoRooms(), 1)).isTrue();
    }

    @Test
    void given_wholeGrid_when_hudRowsMade_then_theySayItsSizeItsBoxAndTheColors()
    {
        // Action
        final ArrayList<String> rows = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, -1, -1);

        // Assert
        assertThat(rows).containsExactly("Block map: 2 x 1 blocks of 128 x 128", "from (0, 0) to (256, 128), 2 lists",
            "yellow: two sided lines", "red: one sided lines, which stop every body");
    }

    @Test
    void given_offsetOfABlock_when_hudRowsMade_then_theySayTheBlockItsListAndItsLines()
    {
        // Action
        final ArrayList<String> rows = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), 1, -1, -1);

        // Assert
        assertThat(rows).containsExactly("Block 1: column 1, row 0, (128, 0) to (256, 128), offset 10", "list 1",
            "head 0: the engine checks the line 0 too", "one sided: 1");
    }

    @Test
    void given_wordsOfAList_when_hudRowsMade_then_theLastRowSaysWhatTheWordIs()
    {
        // Action
        final ArrayList<String> head = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, 0, 0);
        final ArrayList<String> line = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, 0, 1);
        final ArrayList<String> end = DoomLineBlockGridPainter.getHudRows(grid(), twoRooms(), -1, 0, 3);

        // Assert
        assertThat(head).containsExactly("List 0: block 0", "Block 0: column 0, row 0, (0, 0) to (128, 128), offset 6",
            "head 0: the engine checks the line 0 too", "one sided: 1", "two sided: 0",
            "word 0: 0, the head of the list, read as the line 0");
        assertThat(line.get(line.size() - 1)).isEqualTo("word 1: line 0");
        assertThat(end.get(end.size() - 1)).isEqualTo("word 3: -1, the end of the list");
    }

    @Test
    void given_grid_when_painted_then_grayLinesBetweenBlocksAndAWhiteBorderWithTheOrigin()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomLineBlockGridPainter.paintGrid(list, grid(), 128.0, planCamera());

        // Assert: one line between the two columns; four sides and the square of the origin
        assertThat(list.getPrimitives()).hasSize(2);
        assertThat(list.getPrimitives().get(0).getNumberOfVertices()).isEqualTo(6);
        assertThat(list.getPrimitives().get(1).getNumberOfVertices()).isEqualTo(4 * 6 + 6);
        expectColor(list.getPrimitives().get(0), 0.55, 0.55, 0.55);
        expectColor(list.getPrimitives().get(1), 1.0, 1.0, 1.0);
        assertThat(list.getPrimitives().get(0).getVertex(0).x()).isCloseTo(128.0,
            offset(DoomLineBlockGridPainter.GRID_WIDTH));
    }

    @Test
    void given_block_when_painted_then_aVeilAndAFrameOfCyan()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomLineBlockGridPainter.paintBlocks(list, grid(), integers(1), 128.0, planCamera());

        // Assert
        assertThat(list.getPrimitives()).hasSize(2);
        assertThat(list.getPrimitives().get(0).getNumberOfVertices()).isEqualTo(6);
        assertThat(list.getPrimitives().get(0).getOpacity()).isCloseTo(DoomLineBlockGridPainter.BLOCK_VEIL_OPACITY,
            offset(EPS));
        assertThat(list.getPrimitives().get(1).getNumberOfVertices()).isEqualTo(4 * 6);
        expectColor(list.getPrimitives().get(1), 0.0, 1.0, 1.0);
    }

    @Test
    void given_lines_when_painted_then_yellowTwoSidedRedOneSidedAndWhiteTheSelected()
    {
        // Arrange
        Gizmo3DDrawList all = new Gizmo3DDrawList();
        Gizmo3DDrawList selected = new Gizmo3DDrawList();

        // Action
        DoomLineBlockGridPainter.paintLines(all, twoRooms(), integers(0, 1, 7), -1,
            DoomLineBlockGridPainter.LINE_WIDTH, 128.0, planCamera());
        DoomLineBlockGridPainter.paintLines(selected, twoRooms(), integers(0, 1), 1,
            DoomLineBlockGridPainter.BLOCK_LINE_WIDTH, 128.0, planCamera());

        // Assert: the line 7 is not a line of the map
        assertThat(all.getPrimitives()).hasSize(2);
        expectColor(all.getPrimitives().get(0), 1.0, 1.0, 0.0);
        expectColor(all.getPrimitives().get(1), 1.0, 0.3, 0.25);
        assertThat(selected.getPrimitives()).hasSize(2);
        expectColor(selected.getPrimitives().get(0), 1.0, 1.0, 0.0);
        expectColor(selected.getPrimitives().get(1), 1.0, 1.0, 1.0);
    }
}
