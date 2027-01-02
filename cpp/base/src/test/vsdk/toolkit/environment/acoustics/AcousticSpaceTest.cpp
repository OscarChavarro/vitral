#include <memory>
#include <string>
#include <gtest/gtest.h>
#include "java/io/FileInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSpaceValidator.h"
#include "vsdk/toolkit/io/acoustics/AcousticSpaceReader.h"

/* `AcousticSpace` and `AcousticSpaceValidator`, with the environments of etc/acoustics */

typedef std::unique_ptr<AcousticSpace> Space;

static Space spaceOf(const char *name) {
    const std::string path = std::string(VITRAL_REPOSITORY_ROOT "/etc/acoustics/") + name + ".bsp.json";
    java::FileInputStream input(path.c_str());
    return Space(AcousticSpaceReader::read(&input));
}

/* The same space, with another kind in one of its cells */
static Space withKind(const AcousticSpace &space, int cell, AcousticCellKind kind) {
    const BinarySpacePartitionTree &source = space.getSubdivision().getTree();
    BinarySpacePartitionTree *tree = new BinarySpacePartitionTree();
    for ( int i = 0; i < source.getPlaneCount(); i++ ) {
        tree->addPlane(source.getPlane(i));
    }
    for ( int i = 0; i < source.getNodeCount(); i++ ) {
        const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(i);
        tree->addNode(source.getPlaneIndexOf(node), source.getChild(node, 0), source.getChild(node, 1),
            source.getBounds(node));
    }
    java::ArrayList<java::ArrayList<int>> leafPolygons;
    java::ArrayList<AcousticCellKind> kinds;
    for ( int i = 0; i < source.getLeafCount(); i++ ) {
        tree->addLeaf(source.getBounds(BinarySpacePartitionElement::ofLeaf(i)));
        leafPolygons.add(space.getSubdivision().getPolygonsOf(i));
        kinds.add(i == cell ? kind : space.getKind(i));
    }
    tree->finish();
    java::ArrayList<int> planes;
    java::ArrayList<AcousticPolygon> polygons;
    for ( int i = 0; i < space.getPolygonCount(); i++ ) {
        planes.add(space.getSubdivision().getPlaneIndexOf(i));
        polygons.add(space.getPolygon(i));
    }
    return Space(new AcousticSpace(new BinarySpacePartitionSubdivision(tree, space.getSubdivision().getTolerance(),
        planes, leafPolygons), space.getLinks(), polygons, kinds, space.hasWholeWalls()));
}

static int countOf(const AcousticSpace &space, AcousticCellKind kind) {
    int count = 0;
    for ( int i = 0; i < space.getCellCount(); i++ ) {
        count += space.getKind(i) == kind ? 1 : 0;
    }
    return count;
}

/* The cell with a point, or -1 if no covered link joins it to another cell */
static int acrossWall(const AcousticSpace &space, int cell, const Vector3Dd &point) {
    const int other = space.findCell(point);
    const java::ArrayList<int> &links = space.getLinks().getLinksOf(cell);
    for ( int i = 0; i < links.size(); i++ ) {
        const BinarySpacePartitionLink &link = space.getLinks().getLink(links.get(i));
        if ( !link.isOpen() && link.getOtherLeaf(cell) == other ) {
            return other;
        }
    }
    return -1;
}

TEST(AcousticSpaceTest, given_theEnvironments_when_validated_then_theirKindsAgreeWithTheirPolygons) {
    const char *names[] = {"box", "rooms", "office"};
    for ( const char *name : names ) {
        const Space space = spaceOf(name);
        const java::ArrayList<java::String> problems = AcousticSpaceValidator::validate(*space);
        EXPECT_TRUE(problems.isEmpty()) << name << ": " << problems.get(0).c_str();
        EXPECT_TRUE(space->hasWholeWalls());
    }
}

/* From a room to the other: in by a side of the wall, and out by the other */
TEST(AcousticSpaceTest, given_twoRooms_when_theWallIsCrossed_then_theWayGoesThroughASolidCell) {
    const Space space = spaceOf("rooms");
    const int first = space->findCell(Vector3Dd(3, 1, 1));

    const int wall = acrossWall(*space, first, Vector3Dd(4.075, 1, 1));
    ASSERT_GE(wall, 0);
    const int second = acrossWall(*space, wall, Vector3Dd(5, 1, 1));

    EXPECT_EQ(space->getKind(first), AcousticCellKind::AIR);
    EXPECT_TRUE(space->isSolid(wall));
    ASSERT_GE(second, 0);
    EXPECT_EQ(space->getKind(second), AcousticCellKind::AIR);
    EXPECT_NE(first, second);
}

TEST(AcousticSpaceTest, given_twoRoomsWithADoor_when_theDirectReachIsFound_then_goesThroughTheDoor) {
    const Space space = spaceOf("rooms");
    const int first = space->findCell(Vector3Dd(3, 1, 1));
    const int second = space->findCell(Vector3Dd(5, 1, 1));

    const BinarySpacePartitionLeafMatrix reach = space->findDirectReach();

    EXPECT_EQ(space->listAirWays().size(), 2);
    EXPECT_TRUE(reach.contains(first, second));
    EXPECT_EQ(reach.getRow(first).getCount(), 3);
    EXPECT_EQ(reach.getRow(space->findCell(Vector3Dd(4.075, 1, 1))).getCount(), 1);
}

/* Around a building, no convex cell can have all of the outside */
TEST(AcousticSpaceTest, given_theOutside_when_itIsNotConvex_then_hasSeveralCellsThatAreJoined) {
    const Space space = spaceOf("rooms");
    java::ArrayList<int> pending;
    pending.add(space->findCell(Vector3Dd(-1, -1, 1)));

    for ( int i = 0; i < pending.size(); i++ ) {
        ASSERT_EQ(space->getKind(pending.get(i)), AcousticCellKind::OUTSIDE);
        const java::ArrayList<int> &links = space->getLinks().getLinksOf(pending.get(i));
        for ( int j = 0; j < links.size(); j++ ) {
            const BinarySpacePartitionLink &link = space->getLinks().getLink(links.get(j));
            if ( link.isOpen() && !pending.contains(link.getOtherLeaf(pending.get(i))) ) {
                pending.add(link.getOtherLeaf(pending.get(i)));
            }
        }
    }

    EXPECT_GT(pending.size(), 1);
    EXPECT_EQ(pending.size(), countOf(*space, AcousticCellKind::OUTSIDE));
    EXPECT_EQ(space->getKind(space->findCell(Vector3Dd(10, 6, 1))), AcousticCellKind::OUTSIDE);
}

TEST(AcousticSpaceTest, given_furniture_when_read_then_hasSolidCellsOfItsOwn) {
    const Space space = spaceOf("office");

    EXPECT_EQ(countOf(*space, AcousticCellKind::FURNITURE), 18);
    for ( int i = 0; i < space->getCellCount(); i++ ) {
        EXPECT_EQ(space->isSolid(i), space->getKind(i) == AcousticCellKind::FURNITURE ||
            space->getKind(i) == AcousticCellKind::WALL);
    }
}

TEST(AcousticSpaceTest, given_aCellOfAnotherKind_when_validated_then_hasProblems) {
    const Space space = spaceOf("rooms");
    const int wall = space->findCell(Vector3Dd(4.075, 1, 1));
    const int door = space->findCell(Vector3Dd(4.075, 2.5, 1));
    const int outside = space->findCell(Vector3Dd(-1, -1, 1));

    EXPECT_FALSE(AcousticSpaceValidator::validate(*withKind(*space, wall, AcousticCellKind::AIR)).isEmpty());
    EXPECT_FALSE(AcousticSpaceValidator::validate(*withKind(*space, door, AcousticCellKind::WALL)).isEmpty());
    EXPECT_FALSE(AcousticSpaceValidator::validate(*withKind(*space, outside, AcousticCellKind::AIR)).isEmpty());
    EXPECT_TRUE(AcousticSpaceValidator::validate(*withKind(*space, door, AcousticCellKind::AIR)).isEmpty());
}

TEST(AcousticSpaceTest, given_aPointOutOfTheDomain_when_itsCellIsFound_then_isRefused) {
    const Space space = spaceOf("box");

    EXPECT_THROW(space->findCell(Vector3Dd(100, 0, 0)), java::IllegalArgumentException);
    EXPECT_THROW(space->findCell(Vector3Dd(0, 0, 0.0/0.0)), java::IllegalArgumentException);
}
