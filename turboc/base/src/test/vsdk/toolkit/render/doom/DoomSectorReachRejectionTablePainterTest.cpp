#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachRejectionTablePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomSectorReachRejectionTablePainterTest`: the
matrices of 3 sectors, seen at the scale 10 in a view of 30 x 30 pixels
centered on the matrix, which fills it. C++ port note: Java's isSameAs is the
comparison of the addresses of the colors.
*/
static const double EPS = 1.0e-9;

/**
3 sectors, 9 bits: the pairs (0, 1) and (2, 0) rejected
*/
static DoomSectorReachRejectionTable table()
{
    ArrayList<unsigned char> bytes;
    bytes.add(0x42);
    bytes.add(0x00);
    return DoomSectorReachRejectionTable(3, bytes);
}

static ArrayList<Gizmo2DDrawList::Primitive> paint(const DoomSectorReachRejectionTable &table, long from, long to)
{
    Gizmo2DDrawList list;
    DoomSectorReachRejectionTablePainter::paintTable(&list, table, from, to, 1.5, 1.5, 10.0, 30, 30);
    return list.getPrimitivesInDrawingOrder();
}

static ArrayList<Gizmo2DDrawList::Primitive> ofKind(const ArrayList<Gizmo2DDrawList::Primitive> &primitives,
                                                    Gizmo2DDrawList::Kind::Value kind)
{
    ArrayList<Gizmo2DDrawList::Primitive> found;
    long i;

    for (i = 0; i < primitives.size(); i++)
    {
        if (primitives.get(i).getKind() == kind)
        {
            found.add(primitives.get(i));
        }
    }
    return found;
}

TEST(DoomSectorReachRejectionTablePainterTest, given_table_when_cellsColored_then_eachKindOfCellHasItsColor)
{
    // Arrange
    const DoomSectorReachRejectionTable matrix = table();

    // Action
    const ColorRgb *rejected = &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 0, 1);
    const ColorRgb *checked = &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 1, 0);
    const ColorRgb *diagonal = &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 2, 2);

    // Assert
    EXPECT_TRUE(&DoomSectorReachRejectionTablePainter::getCellColor(matrix, 2, 0) == rejected);
    EXPECT_TRUE(&DoomSectorReachRejectionTablePainter::getCellColor(matrix, 0, 2) == checked);
    EXPECT_TRUE(&DoomSectorReachRejectionTablePainter::getCellColor(matrix, 0, 0) == diagonal);
    EXPECT_TRUE(rejected != checked);
    EXPECT_TRUE(diagonal != checked);
}

TEST(DoomSectorReachRejectionTablePainterTest, given_shortLump_when_cellColored_then_aMissingBitHasItsOwnColor)
{
    // Arrange: 3 sectors need 2 bytes; the lump has 1, so the pair (2, 2) and beyond are missing
    ArrayList<unsigned char> bytes;
    bytes.add(0x00);
    const DoomSectorReachRejectionTable matrix(3, bytes);

    // Action
    const ColorRgb *missing = &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 2, 1);

    // Assert: (2, 1) is the bit 7, in the lump; (2, 2) is on the diagonal
    EXPECT_TRUE(missing == &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 0, 1));
    bytes.clear();
    const DoomSectorReachRejectionTable empty(3, bytes);
    const ColorRgb *none = &DoomSectorReachRejectionTablePainter::getCellColor(empty, 2, 1);
    EXPECT_TRUE(none != &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 0, 1));
    EXPECT_TRUE(none != &DoomSectorReachRejectionTablePainter::getCellColor(matrix, 0, 0));
}

TEST(DoomSectorReachRejectionTablePainterTest, given_table_when_painted_then_cellsOfTheSameColorSideBySideAreOneRectangle)
{
    // Action
    const ArrayList<Gizmo2DDrawList::Primitive> polygons =
        ofKind(paint(table(), -1, -1), Gizmo2DDrawList::Kind::POLYGON);

    // Assert: the frame, then row 0 (diagonal, rejected, checked), row 1 (checked, diagonal, checked) and row 2
    // (rejected, checked, diagonal): no two neighbors share a color
    ASSERT_EQ(polygons.size(), 1 + 9);
    EXPECT_NEAR(polygons.get(0).getX(0), -1.0, EPS);

    // Action: a matrix without bits set
    ArrayList<unsigned char> bytes;
    bytes.add(0x00);
    bytes.add(0x00);
    const ArrayList<Gizmo2DDrawList::Primitive> plain =
        ofKind(paint(DoomSectorReachRejectionTable(3, bytes), -1, -1), Gizmo2DDrawList::Kind::POLYGON);

    // Assert: row 0 is the diagonal and two checked cells as one, row 1 three cells, row 2 two checked as one
    EXPECT_EQ(plain.size(), 1 + 2 + 3 + 2);
}

TEST(DoomSectorReachRejectionTablePainterTest, given_selectedCell_when_painted_then_itIsFramedInYellowOverBlack)
{
    // Action
    const ArrayList<Gizmo2DDrawList::Primitive> lines = ofKind(paint(table(), 0, 2), Gizmo2DDrawList::Kind::LINE);

    // Assert: the grid (2 columns and 2 rows) and the two frames, the yellow one last
    ASSERT_EQ(lines.size(), 4 + 8);
    const Gizmo2DDrawList::Primitive &top = lines.get(lines.size() - 4);
    EXPECT_NEAR(top.getColor().r(), 1.0, EPS);
    EXPECT_NEAR(top.getColor().g(), 1.0, EPS);
    EXPECT_NEAR(top.getColor().b(), 0.0, EPS);
    EXPECT_NEAR(top.getX(0), 20.0, EPS);
    EXPECT_NEAR(top.getY(0), 0.0, EPS);
    EXPECT_NEAR(top.getX(1), 30.0, EPS);
}

TEST(DoomSectorReachRejectionTablePainterTest, given_points_when_picked_then_onlyCellsOutOfTheDiagonalAreFound)
{
    // Arrange
    const DoomSectorReachRejectionTable matrix = table();

    // Action and assert: the cell (from, to) is at the column to and the row from
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::pickCell(matrix, 1.5, 0.5), 1);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::pickCell(matrix, 0.2, 2.9), 6);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::pickCell(matrix, 1.5, 1.5),
              (long)DoomSectorReachRejectionTablePainter::NO_CELL);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::pickCell(matrix, -0.1, 0.5),
              (long)DoomSectorReachRejectionTablePainter::NO_CELL);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::pickCell(matrix, 3.0, 0.5),
              (long)DoomSectorReachRejectionTablePainter::NO_CELL);
}

TEST(DoomSectorReachRejectionTablePainterTest, given_pixel_when_toDrawing_then_itIsThePointOfTheMatrixUnderIt)
{
    // Action
    double point[2];
    DoomSectorReachRejectionTablePainter::toDrawing(25.0, 5.0, 1.5, 1.5, 10.0, 30, 30, point);

    // Assert
    EXPECT_NEAR(point[0], 2.5, EPS);
    EXPECT_NEAR(point[1], 0.5, EPS);
}

TEST(DoomSectorReachRejectionTablePainterTest, given_scales_when_indexStepFound_then_itIsTheSmallestRoundStepThatLeavesRoom)
{
    // Action and assert
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::getIndexStep(20.0, 15.0), 1);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::getIndexStep(10.0, 15.0), 2);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::getIndexStep(1.0, 15.0), 20);
    EXPECT_EQ(DoomSectorReachRejectionTablePainter::getIndexStep(0.3, 14.0), 50);
}

VITRAL_TEST_MAIN()
