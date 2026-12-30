#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomSectorReachPairPainterTest`: the HUD of the
cells of the REJECT matrix of two rooms side by side, split by the line
x = 64: the sector 0 at the left, the sector 1 at the right.
*/
static const double EPS = 1.0e-9;

static DoomMap twoRooms(const ArrayList<unsigned char> &rejectBytes)
{
    ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, String("FLOOR4_8"), String("CEIL3_5"), 160, 0, 0));
    sectors.add(DoomSector(-16, 96, String("NUKAGE1"), String("CEIL3_5"), 255, 0, 0));
    ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), String("-"), String("-"), String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(0, 0), String("-"), String("-"), String("-"), 0));
    ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
    ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    return DoomMap(String("E1M1"), DoomSkyBackground(String("F_SKY1"), String("SKY1")), vertices, sectors, sides,
                   lines, segs, subSectors, nodes, DoomLineBlockGrid(ArrayList<short>()),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

static ArrayList<unsigned char> bytes(unsigned char value)
{
    ArrayList<unsigned char> made;
    made.add(value);
    return made;
}

TEST(DoomSectorReachPairPainterTest, given_rejectedPair_when_hudRowsMade_then_theyNameBothSectorsAndTheSetBit)
{
    // Arrange: the bit 1 is the pair (0, 1)
    const DoomMap map = twoRooms(bytes(0x02));
    const DoomSectorReachPair pair(map, 0, 1);

    // Action
    const ArrayList<String> rows = DoomSectorReachPairPainter::getHudRows(pair);

    // Assert
    ASSERT_EQ(rows.size(), 2);
    EXPECT_STREQ(rows.get(0).c_str(), "Reject: sector 0 to sector 1");
    EXPECT_STREQ(rows.get(1).c_str(), "bit 1: rejected, the sight is not checked");
}

TEST(DoomSectorReachPairPainterTest, given_checkedAndMissingPairs_when_hudRowsMade_then_theySayWhatTheBitIs)
{
    // Arrange
    const DoomMap checkedMap = twoRooms(bytes(0x02));
    const DoomMap missingMap = twoRooms(ArrayList<unsigned char>());
    const DoomSectorReachPair checked(checkedMap, 1, 0);
    const DoomSectorReachPair missing(missingMap, 1, 0);

    // Action
    const ArrayList<String> checkedRows = DoomSectorReachPairPainter::getHudRows(checked);
    const ArrayList<String> missingRows = DoomSectorReachPairPainter::getHudRows(missing);

    // Assert
    ASSERT_EQ(checkedRows.size(), 2);
    EXPECT_STREQ(checkedRows.get(0).c_str(), "Reject: sector 1 to sector 0");
    EXPECT_STREQ(checkedRows.get(1).c_str(), "bit 0: the sight is checked");
    EXPECT_STREQ(missingRows.get(1).c_str(), "no bit: the lump is shorter than the sectors need");
}

TEST(DoomSectorReachPairPainterTest, given_pair_when_hudPainted_then_itsRowsGoUnderTheNameOfTheMap)
{
    // Arrange
    const DoomMap map = twoRooms(bytes(0x02));
    const DoomSectorReachPair pair(map, 0, 1);
    Gizmo2DDrawList list;

    // Action
    DoomSectorReachPairPainter::paintHud(&list, pair);

    // Assert: two labels, at the rows of the table of a leaf
    const ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 2);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "Reject: sector 0 to sector 1");
    EXPECT_NEAR(labels.get(0).getX(0), DoomBspLeafPainter::HUD_MARGIN, EPS);
    EXPECT_NEAR(labels.get(1).getY(0), DoomBspLeafPainter::HUD_TOP + 2.0 * DoomBspLeafPainter::HUD_ROW_HEIGHT, EPS);
}

VITRAL_TEST_MAIN()
