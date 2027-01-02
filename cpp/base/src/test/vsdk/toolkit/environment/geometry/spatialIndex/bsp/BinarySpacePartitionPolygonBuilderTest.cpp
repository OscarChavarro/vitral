#include <initializer_list>
#include <memory>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionValidator.h"

/* `BinarySpacePartitionPolygonBuilder`, `BinarySpacePartitionSubdivision` and `BinarySpacePartitionValidator` */

typedef java::ArrayList<java::ArrayList<Vector3Dd>> Polygons;
typedef std::unique_ptr<BinarySpacePartitionSubdivision> Subdivision;

static const double TOLERANCE = 1e-6;
static const double WEIGHT = BinarySpacePartitionPolygonBuilder::DEFAULT_SPLIT_WEIGHT;

static java::ArrayList<Vector3Dd> polygon(std::initializer_list<Vector3Dd> corners) {
    java::ArrayList<Vector3Dd> result;
    for ( const Vector3Dd &corner : corners ) {
        result.add(corner);
    }
    return result;
}

static AxisAlignedBoundingBox domain(double halfSide) {
    return AxisAlignedBoundingBox(Vector3Dd(-halfSide, -halfSide, -halfSide), Vector3Dd(halfSide, halfSide, halfSide));
}

/* The six faces of a box */
static void addBox(Polygons &polygons, const Vector3Dd &low, const Vector3Dd &high) {
    const Vector3Dd ends[2] = {low, high};
    const int corners[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for ( int axis = 0; axis < 3; axis++ ) {
        for ( int side = 0; side < 2; side++ ) {
            java::ArrayList<Vector3Dd> face;
            for ( const int *corner : corners ) {
                double point[3];
                point[axis] = ends[side].component(axis);
                point[(axis + 1) % 3] = ends[corner[0]].component((axis + 1) % 3);
                point[(axis + 2) % 3] = ends[corner[1]].component((axis + 2) % 3);
                face.add(Vector3Dd(point[0], point[1], point[2]));
            }
            polygons.add(face);
        }
    }
}

static Subdivision build(const Polygons &polygons, const AxisAlignedBoundingBox &box) {
    return Subdivision(BinarySpacePartitionPolygonBuilder::build(polygons, box, TOLERANCE, WEIGHT));
}

static Subdivision buildValid(const Polygons &polygons, const AxisAlignedBoundingBox &box) {
    Subdivision result = build(polygons, box);
    const java::ArrayList<java::String> problems = BinarySpacePartitionValidator::validate(*result, polygons);
    EXPECT_TRUE(problems.isEmpty()) << problems.get(0).c_str();
    return result;
}

static void expectPolygons(const java::ArrayList<int> &found, int count) {
    ASSERT_EQ(found.size(), count);
    for ( int i = 0; i < count; i++ ) {
        EXPECT_EQ(found.get(i), i);
    }
}

TEST(BinarySpacePartitionPolygonBuilderTest, given_noPolygons_when_built_then_theDomainIsTheOnlyCell) {
    const Subdivision result = buildValid(Polygons(), domain(2));

    EXPECT_EQ(result->getTree().getNodeCount(), 0);
    EXPECT_EQ(result->getTree().getLeafCount(), 1);
    EXPECT_EQ(result->getDepth(), 0);
    EXPECT_NEAR(result->makeCell(0).getVolume(), 64, 1e-9);
}

/* The model Box of [FUNK1998] */
TEST(BinarySpacePartitionPolygonBuilderTest,
    given_theFacesOfABox_when_built_then_hasSevenCells_andTheInnerOneHasAllTheFaces) {
    Polygons polygons;
    addBox(polygons, Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));

    const Subdivision result = buildValid(polygons, domain(2));

    EXPECT_EQ(result->getTree().getLeafCount(), 7);
    EXPECT_EQ(result->getTree().getPlaneCount(), 6);
    const int inner = result->getTree().findLeaf(Vector3Dd());
    expectPolygons(result->getPolygonsOf(inner), 6);
    EXPECT_NEAR(result->makeCell(inner).getVolume(), 8, 1e-9);
}

TEST(BinarySpacePartitionPolygonBuilderTest, given_twoPolygonsInOnePlane_when_built_then_onePlaneDividesBoth) {
    Polygons polygons;
    polygons.add(polygon({Vector3Dd(-1, -1, 0), Vector3Dd(-0.5, -1, 0), Vector3Dd(-1, 1, 0)}));
    // It looks to the other side
    polygons.add(polygon({Vector3Dd(0.5, -1, 0), Vector3Dd(1, 1, 0), Vector3Dd(1, -1, 0)}));

    const Subdivision result = buildValid(polygons, domain(2));

    EXPECT_EQ(result->getTree().getPlaneCount(), 1);
    EXPECT_EQ(result->getTree().getLeafCount(), 2);
    EXPECT_EQ(result->getPlaneIndexOf(0), result->getPlaneIndexOf(1));
    expectPolygons(result->getPolygonsOf(0), 2);
    expectPolygons(result->getPolygonsOf(1), 2);
}

TEST(BinarySpacePartitionPolygonBuilderTest, given_polygonsThatCross_when_built_then_noneCrossesACell) {
    Polygons polygons;
    polygons.add(polygon({Vector3Dd(-1, -1, 0), Vector3Dd(1, -1, 0), Vector3Dd(1, 1, 0), Vector3Dd(-1, 1, 0)}));
    polygons.add(polygon({Vector3Dd(0, -1, -1), Vector3Dd(0, 1, -1), Vector3Dd(0, 1, 1), Vector3Dd(0, -1, 1)}));

    EXPECT_EQ(buildValid(polygons, domain(2))->getTree().getLeafCount(), 4);
}

TEST(BinarySpacePartitionPolygonBuilderTest,
    given_aPolygonInASideOfTheDomain_when_built_then_itDoesNotDivide_andIsOfItsCell) {
    Polygons polygons;
    polygons.add(polygon({Vector3Dd(-1, -1, 2), Vector3Dd(1, -1, 2), Vector3Dd(0, 1, 2)}));

    const Subdivision result = build(polygons, domain(2));

    EXPECT_EQ(result->getTree().getLeafCount(), 1);
    expectPolygons(result->getPolygonsOf(0), 1);
}

TEST(BinarySpacePartitionPolygonBuilderTest,
    given_trianglesAtRandom_when_built_then_theValidatorPasses_andTheTreeIsAlwaysTheSame) {
    for ( int seed = 0; seed < 20; seed++ ) {
        java::Random random(seed);
        Polygons polygons;
        for ( int i = 0; i < 12; i++ ) {
            java::ArrayList<Vector3Dd> corners;
            for ( int j = 0; j < 3; j++ ) {
                const double x = 2*random.nextDouble() - 1;
                const double y = 2*random.nextDouble() - 1;
                const double z = 2*random.nextDouble() - 1;
                corners.add(Vector3Dd(x, y, z));
            }
            polygons.add(corners);
        }
        const Subdivision first = buildValid(polygons, domain(1.5));
        const Subdivision second = build(polygons, domain(1.5));
        const BinarySpacePartitionTree &tree = first->getTree();
        const BinarySpacePartitionTree &again = second->getTree();
        ASSERT_EQ(tree.getLeafCount(), again.getLeafCount());
        for ( int i = 0; i < tree.getNodeCount(); i++ ) {
            const BinarySpacePartitionElement node = BinarySpacePartitionElement::ofNode(i);
            EXPECT_EQ(tree.getPlaneIndexOf(node), again.getPlaneIndexOf(node));
        }
    }
}

TEST(BinarySpacePartitionPolygonBuilderTest, given_wrongInput_when_built_then_isRefused) {
    const java::ArrayList<Vector3Dd> wrong[] = {
        // A line, a bent one, and one that goes out of the domain
        polygon({Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0.5, 0, 0)}),
        polygon({Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0.5), Vector3Dd(0, 1, 0)}),
        polygon({Vector3Dd(0, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(0, 1, 0)})
    };
    for ( const java::ArrayList<Vector3Dd> &each : wrong ) {
        Polygons polygons;
        polygons.add(each);
        EXPECT_THROW(build(polygons, domain(2)), java::IllegalArgumentException);
    }
    EXPECT_THROW(BinarySpacePartitionPolygonBuilder::build(Polygons(), domain(2), 0, WEIGHT),
        java::IllegalArgumentException);
    EXPECT_THROW(build(Polygons(), domain(1e-7)), java::IllegalArgumentException);
}

TEST(BinarySpacePartitionPolygonBuilderTest, given_aTreeOfOtherPolygons_when_validated_then_hasProblems) {
    Polygons polygons;
    addBox(polygons, Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
    const Subdivision result = build(polygons, domain(2));
    Polygons others = polygons;
    others.set(0, polygon({Vector3Dd(0, -1, -1), Vector3Dd(0, 1, -1), Vector3Dd(0, 1, 1)}));

    const java::ArrayList<java::String> problems = BinarySpacePartitionValidator::validate(*result, others);

    EXPECT_FALSE(problems.isEmpty());
    for ( long i = 0; i < problems.size(); i++ ) {
        EXPECT_TRUE(problems.get(i).contains("polygon 0")) << problems.get(i).c_str();
    }
}
