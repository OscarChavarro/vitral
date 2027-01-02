#include <memory>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionReachability.h"

typedef java::ArrayList<java::ArrayList<Vector3Dd>> Polygons;
typedef std::unique_ptr<BinarySpacePartitionSubdivision> Subdivision;

static const double TOLERANCE = 1e-6;

static Subdivision divide(const Polygons &polygons) {
    return Subdivision(BinarySpacePartitionPolygonBuilder::build(polygons,
        AxisAlignedBoundingBox(Vector3Dd(-2, -2, -2), Vector3Dd(2, 2, 2)), TOLERANCE,
        BinarySpacePartitionPolygonBuilder::DEFAULT_SPLIT_WEIGHT));
}

static void addWall(Polygons &polygons, double x, double y0, double y1) {
    java::ArrayList<Vector3Dd> corners;
    corners.add(Vector3Dd(x, y0, -2));
    corners.add(Vector3Dd(x, y1, -2));
    corners.add(Vector3Dd(x, y1, 2));
    corners.add(Vector3Dd(x, y0, 2));
    polygons.add(corners);
}

/* Three walls across x, in -1, 0 and 1, each one with an opening 0.5 wide from the given y */
static Polygons walls(double first, double second, double third) {
    Polygons polygons;
    const double starts[] = {first, second, third};
    for ( int i = 0; i < 3; i++ ) {
        addWall(polygons, i - 1, -2, starts[i]);
        addWall(polygons, i - 1, starts[i] + 0.5, 2);
    }
    return polygons;
}

static BinarySpacePartitionLeafMatrix reachOf(const BinarySpacePartitionSubdivision &subdivision,
    const Polygons &polygons, bool isThroughPolygons) {
    const BinarySpacePartitionLinks links = BinarySpacePartitionLinks::ofSubdivision(subdivision, polygons);
    java::ArrayList<int> ways;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        if ( isThroughPolygons || links.getLink(i).isOpen() ) {
            ways.add(i);
        }
    }
    return BinarySpacePartitionReachability::findReachable(subdivision.getTree(), links, ways, TOLERANCE);
}

static int leafAt(const BinarySpacePartitionSubdivision &subdivision, double x) {
    return subdivision.getTree().findLeaf(Vector3Dd(x, 0, 0));
}

static double volumeOf(const Vector3Dd &a, const Vector3Dd &b, const Vector3Dd &c, const Vector3Dd &d) {
    return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(d.subtract(a));
}

/* Whether a segment goes through a triangle */
static bool crosses(const Vector3Dd &start, const Vector3Dd &end, const java::ArrayList<Vector3Dd> &triangle) {
    const Vector3Dd &a = triangle.get(0);
    const Vector3Dd &b = triangle.get(1);
    const Vector3Dd &c = triangle.get(2);
    if ( volumeOf(a, b, c, start)*volumeOf(a, b, c, end) > 0 ) {
        return false;
    }
    const double first = volumeOf(start, end, a, b);
    return first*volumeOf(start, end, b, c) >= 0 && first*volumeOf(start, end, c, a) >= 0;
}

TEST(BinarySpacePartitionReachabilityTest, given_openingsInALine_when_searched_then_allIsReached) {
    const Polygons polygons = walls(0, 0, 0);
    const Subdivision subdivision = divide(polygons);

    const BinarySpacePartitionLeafMatrix reach = reachOf(*subdivision, polygons, false);

    EXPECT_EQ(subdivision->getTree().getLeafCount(), 4);
    EXPECT_TRUE(reach.contains(leafAt(*subdivision, -1.5), leafAt(*subdivision, 1.5)));
}

/* The line through the first two openings arrives to the third wall far from its opening */
TEST(BinarySpacePartitionReachabilityTest, given_openingsOutOfLine_when_searched_then_theLastIsNotReached) {
    const Polygons polygons = walls(-1.9, 1.4, -1.9);
    const Subdivision subdivision = divide(polygons);

    const BinarySpacePartitionLeafMatrix reach = reachOf(*subdivision, polygons, false);

    const double places[] = {-1.5, -0.5, 0.5, 1.5};
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            const bool isReached = (i != 0 || j != 3) && (i != 3 || j != 0);
            EXPECT_EQ(reach.contains(leafAt(*subdivision, places[i]), leafAt(*subdivision, places[j])), isReached)
                << i << " " << j;
        }
    }
}

TEST(BinarySpacePartitionReachabilityTest, given_theWays_when_searched_then_onlyTheyAreCrossed) {
    const Polygons polygons = walls(-1.9, 1.4, -1.9);
    const Subdivision subdivision = divide(polygons);
    const BinarySpacePartitionLinks links = BinarySpacePartitionLinks::ofSubdivision(*subdivision, polygons);

    const BinarySpacePartitionLeafMatrix none = BinarySpacePartitionReachability::findReachable(
        subdivision->getTree(), links, java::ArrayList<int>(), TOLERANCE);
    const BinarySpacePartitionLeafMatrix all = reachOf(*subdivision, polygons, true);

    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            EXPECT_EQ(none.contains(i, j), i == j);
            EXPECT_TRUE(all.contains(i, j));
        }
    }
}

TEST(BinarySpacePartitionReachabilityTest, given_trianglesAtRandom_when_aSegmentIsFree_then_itsEndsReachEachOther) {
    for ( int seed = 0; seed < 10; seed++ ) {
        java::Random random(seed);
        Polygons polygons;
        for ( int i = 0; i < 5; i++ ) {
            java::ArrayList<Vector3Dd> triangle;
            for ( int j = 0; j < 3; j++ ) {
                const double x = 4*random.nextDouble() - 2;
                const double y = 4*random.nextDouble() - 2;
                triangle.add(Vector3Dd(x, y, 4*random.nextDouble() - 2));
            }
            polygons.add(triangle);
        }
        const Subdivision subdivision = divide(polygons);
        const BinarySpacePartitionLeafMatrix reach = reachOf(*subdivision, polygons, false);
        for ( int i = 0; i < 2000; i++ ) {
            double numbers[6];
            for ( int j = 0; j < 6; j++ ) {
                numbers[j] = 4*random.nextDouble() - 2;
            }
            const Vector3Dd start(numbers[0], numbers[1], numbers[2]);
            const Vector3Dd end(numbers[3], numbers[4], numbers[5]);
            bool isFree = true;
            for ( int j = 0; j < polygons.size(); j++ ) {
                isFree = isFree && !crosses(start, end, polygons.get(j));
            }
            const int first = subdivision->getTree().findLeaf(start);
            const int last = subdivision->getTree().findLeaf(end);
            ASSERT_TRUE(!isFree || reach.contains(first, last)) << seed << " " << i;
            ASSERT_EQ(reach.contains(first, last), reach.contains(last, first));
        }
    }
}
