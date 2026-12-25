#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

/*
C++ counterpart of Java's `DoomBspLeafBoundaryTest`: the boundaries of the two
leaves of DoomBspLeafTestFixtures::splitRoom.
*/
static const double EPS = 1.0e-6;

static DoomBspLeafBoundary boundaryOf(const DoomMap &map, long leaf)
{
    const DoomBspLeafPolygons polygons(map);
    return DoomBspLeafBoundary(map, DoomBspTree(map.getNodes()), polygons.getPolygon(leaf), leaf);
}

TEST(DoomBspLeafBoundaryTest, given_leafSplitByAPartition_when_bounded_then_threeWallsAndTheOpeningOfTheNode)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    long walls = 0;
    long segs = 0;
    long i;

    // Action
    const DoomBspLeafBoundary boundary = boundaryOf(map, 0);

    // Assert
    EXPECT_EQ(boundary.getLeaf(), 0);
    EXPECT_EQ(boundary.getEdgeCount(), 4);
    for (i = 0; i < boundary.getEdgeCount(); i++)
    {
        if (boundary.isWall(i))
        {
            walls++;
            segs |= 1L << boundary.getEdgeLineSegment(i);
            EXPECT_EQ(boundary.getEdgePartitionNode(i), DoomBspTree::NO_NODE);
        }
        else
        {
            EXPECT_EQ(boundary.getEdgeLineSegment(i), DoomBspLeafBoundary::NO_LINE_SEGMENT);
            EXPECT_EQ(boundary.getEdgePartitionNode(i), 0);
            EXPECT_NEAR(boundary.getEdgeStart(i).x(), 64.0, EPS);
            EXPECT_NEAR(boundary.getEdgeEnd(i).x(), 64.0, EPS);
        }
    }
    EXPECT_EQ(walls, 3);
    EXPECT_EQ(segs, 7);
}

TEST(DoomBspLeafBoundaryTest, given_leaf_when_bounded_then_centerIsInsideAndEdgesAreClosed)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();
    long i;

    // Action
    const DoomBspLeafBoundary boundary = boundaryOf(map, 1);
    const Vector2Dd center = boundary.getCenter();

    // Assert
    EXPECT_NEAR(center.x(), 32.0, EPS);
    EXPECT_NEAR(center.y(), 64.0, EPS);
    for (i = 0; i < boundary.getEdgeCount(); i++)
    {
        const Vector2Dd &end = boundary.getEdgeEnd(i);
        const Vector2Dd &next = boundary.getEdgeStart((i + 1) % boundary.getEdgeCount());
        EXPECT_NEAR(end.x(), next.x(), EPS);
        EXPECT_NEAR(end.y(), next.y(), EPS);
    }
}

TEST(DoomBspLeafBoundaryTest, given_leafWithoutArea_when_bounded_then_noEdges)
{
    // Arrange
    const DoomMap map = DoomBspLeafTestFixtures::splitRoom();

    // Action
    const DoomBspLeafBoundary boundary(map, DoomBspTree(map.getNodes()), ArrayList<Vector2Dd>(), 0);

    // Assert
    EXPECT_EQ(boundary.getEdgeCount(), 0);
    EXPECT_NEAR(boundary.getCenter().x(), 0.0, EPS);
}

VITRAL_TEST_MAIN()
