package vsdk.toolkit.render.doom;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The matrices of 3 sectors, seen at the scale 10 in a view of 30 x 30 pixels centered on the matrix, which fills it.
*/
class DoomSectorReachRejectionTablePainterTest
{
    private static final double EPS = 1.0e-9;

    /**
    3 sectors, 9 bits: the pairs (0, 1) and (2, 0) rejected
    */
    private static DoomSectorReachRejectionTable table()
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(0x42);
        bytes.add(0x00);
        return new DoomSectorReachRejectionTable(3, bytes);
    }

    private static List<Gizmo2DDrawList.Primitive> paint(DoomSectorReachRejectionTable table, int from, int to)
    {
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        DoomSectorReachRejectionTablePainter.paintTable(list, table, from, to, 1.5, 1.5, 10.0, 30, 30);
        return list.getPrimitivesInDrawingOrder();
    }

    private static List<Gizmo2DDrawList.Primitive> ofKind(List<Gizmo2DDrawList.Primitive> primitives,
                                                          Gizmo2DDrawList.Kind kind)
    {
        ArrayList<Gizmo2DDrawList.Primitive> found = new ArrayList<Gizmo2DDrawList.Primitive>();
        for ( Gizmo2DDrawList.Primitive primitive : primitives ) {
            if ( primitive.getKind() == kind ) {
                found.add(primitive);
            }
        }
        return found;
    }

    @Test
    void given_table_when_cellsColored_then_eachKindOfCellHasItsColor()
    {
        // Arrange
        final DoomSectorReachRejectionTable table = table();

        // Action
        final ColorRgb rejected = DoomSectorReachRejectionTablePainter.getCellColor(table, 0, 1);
        final ColorRgb checked = DoomSectorReachRejectionTablePainter.getCellColor(table, 1, 0);
        final ColorRgb diagonal = DoomSectorReachRejectionTablePainter.getCellColor(table, 2, 2);

        // Assert
        assertThat(DoomSectorReachRejectionTablePainter.getCellColor(table, 2, 0)).isSameAs(rejected);
        assertThat(DoomSectorReachRejectionTablePainter.getCellColor(table, 0, 2)).isSameAs(checked);
        assertThat(DoomSectorReachRejectionTablePainter.getCellColor(table, 0, 0)).isSameAs(diagonal);
        assertThat(rejected).isNotSameAs(checked);
        assertThat(diagonal).isNotSameAs(checked);
    }

    @Test
    void given_shortLump_when_cellColored_then_aMissingBitHasItsOwnColor()
    {
        // Arrange: 3 sectors need 2 bytes; the lump has 1, so the pair (2, 2) and beyond are missing
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(0x00);
        final DoomSectorReachRejectionTable table = new DoomSectorReachRejectionTable(3, bytes);

        // Action
        final ColorRgb missing = DoomSectorReachRejectionTablePainter.getCellColor(table, 2, 1);

        // Assert: (2, 1) is the bit 7, in the lump; (2, 2) is on the diagonal
        assertThat(missing).isSameAs(DoomSectorReachRejectionTablePainter.getCellColor(table, 0, 1));
        bytes.clear();
        final DoomSectorReachRejectionTable empty = new DoomSectorReachRejectionTable(3, bytes);
        assertThat(DoomSectorReachRejectionTablePainter.getCellColor(empty, 2, 1))
            .isNotSameAs(DoomSectorReachRejectionTablePainter.getCellColor(table, 0, 1))
            .isNotSameAs(DoomSectorReachRejectionTablePainter.getCellColor(table, 0, 0));
    }

    @Test
    void given_table_when_painted_then_cellsOfTheSameColorSideBySideAreOneRectangle()
    {
        // Action
        final List<Gizmo2DDrawList.Primitive> polygons = ofKind(paint(table(), -1, -1), Gizmo2DDrawList.Kind.POLYGON);

        // Assert: the frame, then row 0 (diagonal, rejected, checked), row 1 (checked, diagonal, checked) and row 2
        // (rejected, checked, diagonal): no two neighbors share a color
        assertThat(polygons).hasSize(1 + 9);
        final Gizmo2DDrawList.Primitive frame = polygons.get(0);
        assertThat(frame.getX(0)).isCloseTo(-1.0, offset(EPS));

        // Action: a matrix without bits set
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        bytes.add(0x00);
        bytes.add(0x00);
        final List<Gizmo2DDrawList.Primitive> plain = ofKind(paint(new DoomSectorReachRejectionTable(3, bytes), -1, -1),
            Gizmo2DDrawList.Kind.POLYGON);

        // Assert: row 0 is the diagonal and two checked cells as one, row 1 three cells, row 2 two checked as one
        assertThat(plain).hasSize(1 + 2 + 3 + 2);
    }

    @Test
    void given_selectedCell_when_painted_then_itIsFramedInYellowOverBlack()
    {
        // Action
        final List<Gizmo2DDrawList.Primitive> lines = ofKind(paint(table(), 0, 2), Gizmo2DDrawList.Kind.LINE);

        // Assert: the grid (2 columns and 2 rows) and the two frames, the yellow one last
        assertThat(lines).hasSize(4 + 8);
        final Gizmo2DDrawList.Primitive top = lines.get(lines.size() - 4);
        assertThat(top.getColor().r()).isCloseTo(1.0, offset(EPS));
        assertThat(top.getColor().g()).isCloseTo(1.0, offset(EPS));
        assertThat(top.getColor().b()).isCloseTo(0.0, offset(EPS));
        assertThat(top.getX(0)).isCloseTo(20.0, offset(EPS));
        assertThat(top.getY(0)).isCloseTo(0.0, offset(EPS));
        assertThat(top.getX(1)).isCloseTo(30.0, offset(EPS));
    }

    @Test
    void given_points_when_picked_then_onlyCellsOutOfTheDiagonalAreFound()
    {
        // Arrange
        final DoomSectorReachRejectionTable table = table();

        // Action and assert: the cell (from, to) is at the column to and the row from
        assertThat(DoomSectorReachRejectionTablePainter.pickCell(table, 1.5, 0.5)).isEqualTo(1);
        assertThat(DoomSectorReachRejectionTablePainter.pickCell(table, 0.2, 2.9)).isEqualTo(6);
        assertThat(DoomSectorReachRejectionTablePainter.pickCell(table, 1.5, 1.5))
            .isEqualTo(DoomSectorReachRejectionTablePainter.NO_CELL);
        assertThat(DoomSectorReachRejectionTablePainter.pickCell(table, -0.1, 0.5))
            .isEqualTo(DoomSectorReachRejectionTablePainter.NO_CELL);
        assertThat(DoomSectorReachRejectionTablePainter.pickCell(table, 3.0, 0.5))
            .isEqualTo(DoomSectorReachRejectionTablePainter.NO_CELL);
    }

    @Test
    void given_pixel_when_toDrawing_then_itIsThePointOfTheMatrixUnderIt()
    {
        // Action
        final double[] point = DoomSectorReachRejectionTablePainter.toDrawing(25.0, 5.0, 1.5, 1.5, 10.0, 30, 30);

        // Assert
        assertThat(point[0]).isCloseTo(2.5, offset(EPS));
        assertThat(point[1]).isCloseTo(0.5, offset(EPS));
    }

    @Test
    void given_scales_when_indexStepFound_then_itIsTheSmallestRoundStepThatLeavesRoom()
    {
        // Action and assert
        assertThat(DoomSectorReachRejectionTablePainter.getIndexStep(20.0, 15.0)).isEqualTo(1);
        assertThat(DoomSectorReachRejectionTablePainter.getIndexStep(10.0, 15.0)).isEqualTo(2);
        assertThat(DoomSectorReachRejectionTablePainter.getIndexStep(1.0, 15.0)).isEqualTo(20);
        assertThat(DoomSectorReachRejectionTablePainter.getIndexStep(0.3, 14.0)).isEqualTo(50);
    }
}
