#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"

/*
C++ counterpart of Java's `DoomMapVertexColumnTest`: the columns of 3D
vertices of the two rooms of DoomMapTest: the left one goes from 0 to 128 and
the right one from -16 to 96.
*/
namespace {

DoomMap twoRooms()
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("F_SKY1"), 160, 0, 0));
    sectors.add(DoomSector(-16, 96, java::String("NUKAGE1"), java::String("CEIL3_5"), 255, 7, 3));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("STEP1"), java::String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(8, -4), java::String("-"), java::String("-"), java::String("-"), 0));
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    java::ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    java::ArrayList<short> blockWords;
    const short words[] = { 0, 0, 1, 1, 5, 0, 0, -1 };
    for (int i = 0; i < 8; i++)
    {
        blockWords.add(words[i]);
    }
    java::ArrayList<unsigned char> rejectBytes;
    rejectBytes.add(0x06);
    return DoomMap(java::String("E1M1"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorSightTable(2, rejectBytes));
}

}

TEST(DoomMapVertexColumnTest, given_vertexBetweenTwoSectors_when_columnsMade_then_heightsOfBothInOrder)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Action
    const java::ArrayList<DoomMapVertexColumn> columns = DoomMapVertexColumn::columnsOf(map);

    // Assert
    ASSERT_EQ(columns.size(), 6);
    const DoomMapVertexColumn& column = columns.get(4);
    EXPECT_EQ(column.getIndex(), 4);
    EXPECT_EQ(column.getPosition(), Vector2Di(64, 128));
    ASSERT_EQ(column.getHeightCount(), 4);
    EXPECT_EQ(column.getLowest(), -16);
    EXPECT_EQ(column.getHeight(1), 0);
    EXPECT_EQ(column.getHeight(2), 96);
    EXPECT_EQ(column.getHighest(), 128);
}

TEST(DoomMapVertexColumnTest, given_vertexWithoutSegments_when_columnsMade_then_heightsOfItsSector)
{
    // Arrange
    const DoomMap map = twoRooms();

    // Action
    const DoomMapVertexColumn column = DoomMapVertexColumn::columnsOf(map).get(3);

    // Assert
    EXPECT_EQ(column.getHeightCount(), 2);
    EXPECT_EQ(column.getLowest(), -16);
    EXPECT_EQ(column.getHighest(), 96);
}

TEST(DoomMapVertexColumnTest, given_repeatedHeights_when_made_then_eachHeightOnce)
{
    // Arrange
    java::ArrayList<int> heights;
    heights.add(72);
    heights.add(-8);
    heights.add(72);

    // Action
    const DoomMapVertexColumn column(0, Vector2Di(1, 2), heights);

    // Assert
    EXPECT_EQ(column.getHeightCount(), 2);
    EXPECT_EQ(column.getLowest(), -8);
    EXPECT_EQ(column.getHighest(), 72);
}
