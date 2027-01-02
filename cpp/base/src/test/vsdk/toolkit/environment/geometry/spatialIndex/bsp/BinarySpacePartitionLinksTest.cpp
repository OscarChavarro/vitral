#include <initializer_list>
#include <memory>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinkValidator.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"

/* `BinarySpacePartitionLinks` and `BinarySpacePartitionLinkValidator` */

typedef java::ArrayList<java::ArrayList<Vector3Dd>> Polygons;
typedef std::unique_ptr<BinarySpacePartitionSubdivision> Subdivision;

static const double TOLERANCE = 1e-6;

static java::ArrayList<Vector3Dd> polygon(std::initializer_list<Vector3Dd> corners) {
    java::ArrayList<Vector3Dd> result;
    for ( const Vector3Dd &corner : corners ) {
        result.add(corner);
    }
    return result;
}

static Polygons polygonsOf(std::initializer_list<java::ArrayList<Vector3Dd>> list) {
    Polygons result;
    for ( const java::ArrayList<Vector3Dd> &corners : list ) {
        result.add(corners);
    }
    return result;
}

/* A rectangle in the plane z = 0 */
static java::ArrayList<Vector3Dd> rectangle(double x0, double y0, double x1, double y1) {
    return polygon({Vector3Dd(x0, y0, 0), Vector3Dd(x1, y0, 0), Vector3Dd(x1, y1, 0), Vector3Dd(x0, y1, 0)});
}

/* A wall that divides the domain */
static java::ArrayList<Vector3Dd> wall(double x) {
    return polygon({Vector3Dd(x, -2, -2), Vector3Dd(x, 2, -2), Vector3Dd(x, 2, 2), Vector3Dd(x, -2, 2)});
}

/* The six faces of the cube from -1 to 1 */
static Polygons cube() {
    return polygonsOf({
        polygon({Vector3Dd(-1, -1, -1), Vector3Dd(1, -1, -1), Vector3Dd(1, 1, -1), Vector3Dd(-1, 1, -1)}),
        polygon({Vector3Dd(-1, -1, 1), Vector3Dd(1, -1, 1), Vector3Dd(1, 1, 1), Vector3Dd(-1, 1, 1)}),
        polygon({Vector3Dd(-1, -1, -1), Vector3Dd(1, -1, -1), Vector3Dd(1, -1, 1), Vector3Dd(-1, -1, 1)}),
        polygon({Vector3Dd(-1, 1, -1), Vector3Dd(1, 1, -1), Vector3Dd(1, 1, 1), Vector3Dd(-1, 1, 1)}),
        polygon({Vector3Dd(-1, -1, -1), Vector3Dd(-1, 1, -1), Vector3Dd(-1, 1, 1), Vector3Dd(-1, -1, 1)}),
        polygon({Vector3Dd(1, -1, -1), Vector3Dd(1, 1, -1), Vector3Dd(1, 1, 1), Vector3Dd(1, -1, 1)})});
}

static Subdivision divide(const Polygons &polygons) {
    return Subdivision(BinarySpacePartitionPolygonBuilder::build(polygons,
        AxisAlignedBoundingBox(Vector3Dd(-2, -2, -2), Vector3Dd(2, 2, 2)), TOLERANCE,
        BinarySpacePartitionPolygonBuilder::DEFAULT_SPLIT_WEIGHT));
}

static BinarySpacePartitionLinks linkValid(const Polygons &polygons) {
    const Subdivision subdivision = divide(polygons);
    const BinarySpacePartitionLinks links = BinarySpacePartitionLinks::ofSubdivision(*subdivision, polygons);
    const java::ArrayList<java::String> problems =
        BinarySpacePartitionLinkValidator::validate(*subdivision, links, polygons);
    EXPECT_TRUE(problems.isEmpty()) << problems.get(0).c_str();
    return links;
}

static double areaOf(const BinarySpacePartitionLinks &links, std::initializer_list<int> polygons) {
    double area = 0;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const java::ArrayList<int> &found = links.getLink(i).getPolygons();
        bool isEqual = found.size() == (long)polygons.size();
        for ( long j = 0; isEqual && j < found.size(); j++ ) {
            isEqual = found.get(j) == polygons.begin()[j];
        }
        area += isEqual ? _ConvexPolygon::areaOf(links.getLink(i).getCorners()) : 0;
    }
    return area;
}

/* The model Box of [FUNK1998] */
TEST(BinarySpacePartitionLinksTest, given_theFacesOfABox_when_linked_then_hasTheEighteenLinksOfThePaper) {
    const BinarySpacePartitionLinks links = linkValid(cube());

    EXPECT_EQ(links.getLinkCount(), 18);
    EXPECT_EQ(links.getOpenLinkCount(), 12);
    const int inner = divide(cube())->getTree().findLeaf(Vector3Dd());
    ASSERT_EQ(links.getLinksOf(inner).size(), 6);
    for ( int i = 0; i < 6; i++ ) {
        const int link = links.getLinksOf(inner).get(i);
        EXPECT_FALSE(links.getLink(link).isOpen());
        EXPECT_TRUE(links.getLinksOf(links.getLink(link).getOtherLeaf(inner)).contains(link));
    }
}

TEST(BinarySpacePartitionLinksTest, given_aPolygonInTheMiddle_when_linked_then_theRestIsOpen) {
    const BinarySpacePartitionLinks links = linkValid(polygonsOf({rectangle(-1, -1, 1, 1)}));

    EXPECT_EQ(links.getLinkCount(), 5);
    EXPECT_NEAR(areaOf(links, {0}), 4, 1e-9);
    EXPECT_NEAR(areaOf(links, {}), 12, 1e-9);
}

TEST(BinarySpacePartitionLinksTest, given_polygonsOneOverOther_when_linked_then_thePartOfBothHasBoth) {
    const BinarySpacePartitionLinks links = linkValid(polygonsOf({rectangle(-1, -1, 0.5, 1),
        polygon({Vector3Dd(0, -1, 0), Vector3Dd(0, 1, 0), Vector3Dd(1, 1, 0), Vector3Dd(1, -1, 0)}),
        rectangle(1.5, 1.5, 2, 2)}));

    EXPECT_NEAR(areaOf(links, {0}), 2, 1e-9);
    EXPECT_NEAR(areaOf(links, {1}), 1, 1e-9);
    EXPECT_NEAR(areaOf(links, {0, 1}), 1, 1e-9);
    EXPECT_NEAR(areaOf(links, {2}), 0.25, 1e-9);
}

TEST(BinarySpacePartitionLinksTest, given_aWallWithItsCell_when_linked_then_theWayGoesThroughTheWall) {
    const Polygons polygons = polygonsOf({wall(0), wall(0.1)});

    const BinarySpacePartitionLinks links = linkValid(polygons);

    const Subdivision subdivision = divide(polygons);
    const BinarySpacePartitionTree &tree = subdivision->getTree();
    const int inner = tree.findLeaf(Vector3Dd(0.05, 0, 0));
    EXPECT_EQ(links.getLinkCount(), 2);
    ASSERT_EQ(links.getLinksOf(inner).size(), 2);
    java::ArrayList<int> others;
    others.add(links.getLink(0).getOtherLeaf(inner));
    others.add(links.getLink(1).getOtherLeaf(inner));
    EXPECT_TRUE(others.contains(tree.findLeaf(Vector3Dd(-1, 0, 0))));
    EXPECT_TRUE(others.contains(tree.findLeaf(Vector3Dd(1, 0, 0))));
}

TEST(BinarySpacePartitionLinksTest, given_trianglesAtRandom_when_linked_then_theValidatorPasses) {
    for ( int seed = 0; seed < 20; seed++ ) {
        java::Random random(seed);
        Polygons polygons;
        for ( int i = 0; i < 12; i++ ) {
            double numbers[9];
            for ( int j = 0; j < 9; j++ ) {
                // Some of them in one plane, one over other
                numbers[j] = i < 4 && j % 3 == 2 ? 0 : 2*random.nextDouble() - 1;
            }
            polygons.add(polygon({Vector3Dd(numbers[0], numbers[1], numbers[2]),
                Vector3Dd(numbers[3], numbers[4], numbers[5]), Vector3Dd(numbers[6], numbers[7], numbers[8])}));
        }
        linkValid(polygons);
    }
}

TEST(BinarySpacePartitionLinksTest, given_aLeafOfSeveralNodes_when_linked_then_isRefused) {
    const AxisAlignedBoundingBox box(Vector3Dd(-2, -2, -2), Vector3Dd(2, 2, 2));
    BinarySpacePartitionTree tree;
    tree.addPlane(InfinitePlane(1, 0, 0, 0));
    tree.addPlane(InfinitePlane(0, 1, 0, 0));
    tree.addNode(0, BinarySpacePartitionElement::ofNode(1), BinarySpacePartitionElement::ofLeaf(0), box);
    tree.addNode(1, BinarySpacePartitionElement::ofLeaf(1), BinarySpacePartitionElement::ofLeaf(0), box);
    tree.addLeaf(box);
    tree.addLeaf(box);
    tree.finish();
    const Subdivision subdivision = divide(cube());

    EXPECT_THROW(BinarySpacePartitionLinks::ofTree(tree, TOLERANCE), java::IllegalArgumentException);
    EXPECT_THROW(BinarySpacePartitionLinks::ofSubdivision(*subdivision, Polygons()), java::IllegalArgumentException);
}

TEST(BinarySpacePartitionLinksTest, given_linksThatNoPolygonDivided_when_validated_then_hasProblems) {
    const Polygons polygons = polygonsOf({rectangle(-1, -1, 1, 1)});
    const Subdivision subdivision = divide(polygons);

    const java::ArrayList<java::String> problems = BinarySpacePartitionLinkValidator::validate(*subdivision,
        BinarySpacePartitionLinks::ofTree(subdivision->getTree(), TOLERANCE), polygons);

    ASSERT_EQ(problems.size(), 2);
    EXPECT_GE(problems.get(0).indexOf("polygon 0"), 0);
    EXPECT_GE(problems.get(1).indexOf("polygon 0"), 0);
}
