#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionCell.h"

static const double TOLERANCE = 1e-6;

static const AxisAlignedBoundingBox BOX(Vector3Dd(-8, -8, -8), Vector3Dd(8, 8, 8));

static BinarySpacePartitionElement node(int index) { return BinarySpacePartitionElement::ofNode(index); }
static BinarySpacePartitionElement leaf(int index) { return BinarySpacePartitionElement::ofLeaf(index); }

/* A tree with one plane, and a leaf at each side */
static void buildTreeOfPlane(BinarySpacePartitionTree &tree, const InfinitePlane &plane) {
    tree.addPlane(plane);
    tree.addNode(0, leaf(0), leaf(1), BOX);
    tree.addLeaf(BOX);
    tree.addLeaf(BOX);
    tree.finish();
}

static BinarySpacePartitionCell cutBox(const InfinitePlane &plane, int side) {
    BinarySpacePartitionTree tree;
    buildTreeOfPlane(tree, plane);
    return BinarySpacePartitionCell::ofElement(tree, leaf(side), TOLERANCE);
}

static Vector3Dd centerOf(const java::ArrayList<Vector3Dd> &corners) {
    Vector3Dd sum;
    for ( long i = 0; i < corners.size(); i++ ) {
        sum = sum.add(corners.get(i));
    }
    return sum.multiply(1.0/corners.size());
}

/* A point inside, between the middles of the walls */
static Vector3Dd centerOf(const BinarySpacePartitionCell &cell) {
    java::ArrayList<Vector3Dd> middles;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        middles.add(centerOf(cell.getWallPolygon(i)));
    }
    return centerOf(middles);
}

/* If the corners of each wall are on its plane, counterclockwise from out of the cell, and all the others are inside */
static void expectConvex(const BinarySpacePartitionCell &cell, double tolerance) {
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        const java::ArrayList<Vector3Dd> &polygon = cell.getWallPolygon(i);
        const Vector3Dd &normal = cell.getWallNormal(i);
        const Vector3Dd middle = centerOf(polygon);
        ASSERT_NEAR(1, normal.length(), 1e-12);
        for ( long k = 0; k < polygon.size(); k++ ) {
            const Vector3Dd corner = polygon.get(k).subtract(middle);
            const Vector3Dd next = polygon.get((k + 1) % polygon.size()).subtract(middle);
            ASSERT_NEAR(0, corner.dotProduct(normal), tolerance);
            ASSERT_GT(corner.crossProduct(next).dotProduct(normal), 0);
        }
        for ( int other = 0; other < cell.getWallCount(); other++ ) {
            const java::ArrayList<Vector3Dd> &corners = cell.getWallPolygon(other);
            for ( long k = 0; k < corners.size(); k++ ) {
                ASSERT_LE(corners.get(k).subtract(middle).dotProduct(normal), tolerance);
            }
        }
    }
}

/* The number of corners of a cell, without the ones that several walls repeat */
static int cornerCountOf(const BinarySpacePartitionCell &cell, double tolerance) {
    java::ArrayList<Vector3Dd> corners;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        const java::ArrayList<Vector3Dd> &polygon = cell.getWallPolygon(i);
        for ( long k = 0; k < polygon.size(); k++ ) {
            bool isNew = true;
            for ( long j = 0; j < corners.size() && isNew; j++ ) {
                isNew = corners.get(j).distance(polygon.get(k)) > tolerance;
            }
            if ( isNew ) {
                corners.add(polygon.get(k));
            }
        }
    }
    return (int)corners.size();
}

static int sideCountOf(const BinarySpacePartitionCell &cell) {
    int count = 0;
    for ( int i = 0; i < cell.getWallCount(); i++ ) {
        count += (int)cell.getWallPolygon(i).size();
    }
    return count;
}

TEST(BinarySpacePartitionCellTest, given_aBox_when_itsCellIsMade_then_itHasItsSixSidesAndItsVolume) {
    // 1. Arrange
    const AxisAlignedBoundingBox box(Vector3Dd(-1, -2, -3), Vector3Dd(4, 5, 6));

    // 2. Action
    const BinarySpacePartitionCell cell = BinarySpacePartitionCell::ofBox(box, TOLERANCE);

    // 3. Assert
    ASSERT_EQ(6, cell.getWallCount());
    EXPECT_FALSE(cell.isEmpty());
    EXPECT_NEAR(5*7*9, cell.getVolume(), 1e-9);
    EXPECT_EQ(box.getMin(), cell.getBounds().getMin());
    EXPECT_EQ(box.getMax(), cell.getBounds().getMax());
    EXPECT_EQ(8, cornerCountOf(cell, TOLERANCE));
    expectConvex(cell, 1e-12);
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(BinarySpacePartitionCell::NO_PLANE, cell.getWallPlaneIndex(i));
    }
}

TEST(BinarySpacePartitionCellTest, given_aToleranceThatIsNotPositive_when_aCellIsMade_then_itIsRejected) {
    EXPECT_THROW(BinarySpacePartitionCell::ofBox(BOX, 0), java::IllegalArgumentException);
    EXPECT_THROW(BinarySpacePartitionCell::ofBox(BOX, -1), java::IllegalArgumentException);
}

TEST(BinarySpacePartitionCellTest, given_aFlatBox_when_itsCellIsMade_then_itIsEmpty) {
    for ( int axis = 0; axis < 3; axis++ ) {
        const AxisAlignedBoundingBox box(BOX.getMin(), BOX.getMax().withComponent(axis, -8));
        EXPECT_TRUE(BinarySpacePartitionCell::ofBox(box, TOLERANCE).isEmpty());
    }
}

TEST(BinarySpacePartitionCellTest, given_aPlaneAcrossABox_when_itCutsIt_then_eachSideHasAWallOfThePlane) {
    // 1. Arrange: x = 4, with a normal of length 2
    const InfinitePlane plane(2, 0, 0, -8);

    // 2. Action
    const BinarySpacePartitionCell front = cutBox(plane, 0);
    const BinarySpacePartitionCell back = cutBox(plane, 1);

    // 3. Assert
    EXPECT_NEAR(4*16*16, front.getVolume(), 1e-9);
    EXPECT_NEAR(12*16*16, back.getVolume(), 1e-9);
    ASSERT_EQ(6, front.getWallCount());
    ASSERT_EQ(6, back.getWallCount());
    EXPECT_EQ(0, front.getWallPlaneIndex(5));
    EXPECT_EQ(0, back.getWallPlaneIndex(5));
    EXPECT_TRUE(front.getWallNormal(5).epsilonEquals(Vector3Dd(-1, 0, 0), 1e-12));
    EXPECT_TRUE(back.getWallNormal(5).epsilonEquals(Vector3Dd(1, 0, 0), 1e-12));
    expectConvex(front, 1e-9);
    expectConvex(back, 1e-9);
}

TEST(BinarySpacePartitionCellTest, given_aPlaneThatOnlyTouchesABox_when_itCutsIt_then_oneSideIsTheBoxAndTheOtherIsEmpty) {
    const InfinitePlane planes[] = {
        InfinitePlane(1, 0, 0, -8), InfinitePlane(1, 1, 0, -16), InfinitePlane(1, 1, 1, -24), InfinitePlane(0, 0, 1, -9)};
    for ( const InfinitePlane &plane : planes ) {
        // 2. Action
        const BinarySpacePartitionCell front = cutBox(plane, 0);
        const BinarySpacePartitionCell back = cutBox(plane, 1);

        // 3. Assert
        EXPECT_TRUE(front.isEmpty());
        EXPECT_EQ(0, front.getVolume());
        EXPECT_EQ(AxisAlignedBoundingBox::empty().getMin(), front.getBounds().getMin());
        EXPECT_EQ(6, back.getWallCount());
        EXPECT_NEAR(16*16*16, back.getVolume(), 1e-9);
    }
}

TEST(BinarySpacePartitionCellTest, given_aPlaneNearerThanTheTolerance_when_itCutsABox_then_theThinSideIsEmpty) {
    EXPECT_TRUE(cutBox(InfinitePlane(1, 0, 0, -8 + 0.5*TOLERANCE), 0).isEmpty());
    EXPECT_FALSE(cutBox(InfinitePlane(1, 0, 0, -8 + 3*TOLERANCE), 0).isEmpty());
}

TEST(BinarySpacePartitionCellTest, given_aPlaneAcrossACorner_when_itCutsABox_then_theCornerIsATetrahedron) {
    // 2. Action
    const BinarySpacePartitionCell corner = cutBox(InfinitePlane(1, 1, 1, -21), 0);
    const BinarySpacePartitionCell rest = cutBox(InfinitePlane(1, 1, 1, -21), 1);

    // 3. Assert
    EXPECT_EQ(4, corner.getWallCount());
    EXPECT_EQ(4, cornerCountOf(corner, TOLERANCE));
    EXPECT_NEAR(27.0/6, corner.getVolume(), 1e-9);
    EXPECT_EQ(7, rest.getWallCount());
    EXPECT_EQ(10, cornerCountOf(rest, TOLERANCE));
    EXPECT_NEAR(16*16*16 - 27.0/6, rest.getVolume(), 1e-9);
}

TEST(BinarySpacePartitionCellTest, given_planes_when_theirSectionIsAsked_then_itIsThePartInsideTheCell) {
    // 1. Arrange
    const BinarySpacePartitionCell cell = BinarySpacePartitionCell::ofBox(BOX, TOLERANCE);

    // 2. Action
    const java::ArrayList<Vector3Dd> hexagon = cell.getSection(InfinitePlane(3, 3, 3, 0));
    const java::ArrayList<Vector3Dd> outside = cell.getSection(InfinitePlane(0, 1, 0, -9));

    // 3. Assert
    ASSERT_EQ(6, hexagon.size());
    EXPECT_TRUE(outside.isEmpty());
    for ( long i = 0; i < hexagon.size(); i++ ) {
        const Vector3Dd &corner = hexagon.get(i);
        EXPECT_NEAR(8*java::Math::sqrt(2.0), corner.length(), 1e-9);
        EXPECT_GT(corner.crossProduct(hexagon.get((i + 1) % 6)).dotProduct(Vector3Dd(1, 1, 1)), 0);
    }
    EXPECT_TRUE(cutBox(InfinitePlane(1, 0, 0, -9), 0).getSection(InfinitePlane(1, 0, 0, 0)).isEmpty());
}

TEST(BinarySpacePartitionCellTest, given_aPlaneWithoutANormal_when_itCutsACell_then_itIsRejected) {
    EXPECT_THROW(cutBox(InfinitePlane(0, 0, 0, 1), 0), java::IllegalArgumentException);
    EXPECT_THROW(BinarySpacePartitionCell::ofBox(BOX, TOLERANCE).getSection(InfinitePlane(0, 0, 0, 1)),
        java::IllegalArgumentException);
}

TEST(BinarySpacePartitionCellTest, given_aLeafOfTwoNodes_when_itsCellIsMade_then_itIsThePartOfItsParent) {
    // 1. Arrange: x = 0 splits the box, and y = 0 its front. The leaf 0 is behind both
    BinarySpacePartitionTree tree;
    tree.addPlane(InfinitePlane(1, 0, 0, 0));
    tree.addPlane(InfinitePlane(0, 1, 0, 0));
    tree.addNode(0, node(1), leaf(0), BOX);
    tree.addNode(1, leaf(1), leaf(0), BOX);
    tree.addLeaf(BOX);
    tree.addLeaf(BOX);
    tree.finish();

    // 2. Action
    const BinarySpacePartitionCell ofParent = BinarySpacePartitionCell::ofElement(tree, leaf(0), TOLERANCE);
    const BinarySpacePartitionCell ofRoot = BinarySpacePartitionCell::ofElement(tree, node(0), TOLERANCE).cut(
        tree, node(0), 1);

    // 3. Assert
    EXPECT_NEAR(8*8*16, ofParent.getVolume(), 1e-9);
    EXPECT_NEAR(8*16*16, ofRoot.getVolume(), 1e-9);
}

static const int LEVELS = 6;
static const int NODE_COUNT = (1 << LEVELS) - 1;

static double coordinate(java::Random &random) { return 16*random.nextDouble() - 8; }

/* All the branches have `LEVELS` nodes, with planes across the box, multiplied by `scale` */
static void buildRandomTree(BinarySpacePartitionTree &tree, java::Random &random, double scale) {
    const AxisAlignedBoundingBox box(BOX.getMin().multiply(scale), BOX.getMax().multiply(scale));
    for ( int i = 0; i < NODE_COUNT; i++ ) {
        // One of each two is across an axis, as in the maps of a game
        const int axis = random.nextInt(6);
        const Vector3Dd normal = axis < 3 ? Vector3Dd().withComponent(axis, 1) :
            Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
        const Vector3Dd point = Vector3Dd(coordinate(random), coordinate(random), coordinate(random)).multiply(scale);
        tree.addPlane(InfinitePlane(normal, point));
        BinarySpacePartitionElement children[2];
        for ( int side = 0; side < 2; side++ ) {
            const int child = 2*i + 1 + side;
            children[side] = child < NODE_COUNT ? node(child) : leaf(child - NODE_COUNT);
        }
        tree.addNode(i, children[0], children[1], box);
    }
    for ( int i = 0; i <= NODE_COUNT; i++ ) {
        tree.addLeaf(box);
    }
    tree.finish();
}

TEST(BinarySpacePartitionCellTest, given_randomTrees_when_theirCellsAreMade_then_theyFillTheBoxAndHaveTheirPoints) {
    int emptyLeaves = 0;
    for ( int seed = 0; seed < 40; seed++ ) {
        // 1. Arrange
        java::Random random(seed);
        BinarySpacePartitionTree tree;
        buildRandomTree(tree, random, 1);
        double volume = 0;
        for ( int i = 0; i < tree.getLeafCount(); i++ ) {
            // 2. Action
            const BinarySpacePartitionCell cell = BinarySpacePartitionCell::ofElement(tree, leaf(i), TOLERANCE);

            // 3. Assert
            volume += cell.getVolume();
            if ( cell.isEmpty() ) {
                emptyLeaves++;
                continue;
            }
            ASSERT_EQ(i, tree.findLeaf(centerOf(cell)));
            expectConvex(cell, 10*TOLERANCE);
            // Euler: each edge is of two walls
            ASSERT_EQ(2, cornerCountOf(cell, 20*TOLERANCE) - sideCountOf(cell)/2 + cell.getWallCount());
        }
        ASSERT_NEAR(16*16*16, volume, 0.001);
    }
    EXPECT_GT(emptyLeaves, 0);
}

TEST(BinarySpacePartitionCellTest, given_randomTrees_when_aNodeIsCut_then_itsPartsAreTheCellsOfItsChildren) {
    java::Random random(5);
    BinarySpacePartitionTree tree;
    buildRandomTree(tree, random, 1);
    for ( int i = 0; i < NODE_COUNT; i++ ) {
        const BinarySpacePartitionCell cell = BinarySpacePartitionCell::ofElement(tree, node(i), TOLERANCE);
        double volume = 0;
        for ( int side = 0; side < 2; side++ ) {
            // 2. Action
            const BinarySpacePartitionCell part = cell.cut(tree, node(i), side);
            const BinarySpacePartitionCell child = BinarySpacePartitionCell::ofElement(
                tree, tree.getChild(node(i), side), TOLERANCE);

            // 3. Assert
            volume += part.getVolume();
            ASSERT_EQ(child.getWallCount(), part.getWallCount());
            ASSERT_EQ(child.getVolume(), part.getVolume());
        }
        ASSERT_NEAR(cell.getVolume(), volume, 1e-4);
    }
}

TEST(BinarySpacePartitionCellTest, given_aSceneInOtherUnits_when_itsToleranceIsInThem_then_itsCellsAreTheSame) {
    // 1. Arrange
    const double scale = 1.0/1024;
    java::Random random(9);
    java::Random sameRandom(9);
    BinarySpacePartitionTree tree;
    BinarySpacePartitionTree scaledTree;
    buildRandomTree(tree, random, 1);
    buildRandomTree(scaledTree, sameRandom, scale);
    for ( int i = 0; i < tree.getLeafCount(); i++ ) {
        // 2. Action
        const BinarySpacePartitionCell cell = BinarySpacePartitionCell::ofElement(tree, leaf(i), TOLERANCE);
        const BinarySpacePartitionCell scaled = BinarySpacePartitionCell::ofElement(scaledTree, leaf(i), TOLERANCE*scale);

        // 3. Assert
        ASSERT_EQ(cell.getWallCount(), scaled.getWallCount());
        for ( int wall = 0; wall < cell.getWallCount(); wall++ ) {
            ASSERT_EQ(cell.getWallPlaneIndex(wall), scaled.getWallPlaneIndex(wall));
            ASSERT_EQ(cell.getWallPolygon(wall).size(), scaled.getWallPolygon(wall).size());
        }
    }
}
