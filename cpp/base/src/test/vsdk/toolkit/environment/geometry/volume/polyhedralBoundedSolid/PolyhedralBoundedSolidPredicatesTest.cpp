#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/*
Exercises `PolyhedralBoundedSolid::doContainmentTest`, as the
`doContainmentTest` tests of Java's `PolyhedralBoundedSolidPredicatesTest`.
*/
namespace {

/**
As `PolyhedralBoundedSolidTestFixtures.createBoxSolid` of the Java tests.
*/
PolyhedralBoundedSolid* createBoxSolid(double sx, double sy, double sz,
                                       double tx, double ty, double tz)
{
    Box box(Vector3Dd(sx, sy, sz));
    PolyhedralBoundedSolid* solid = box.exportToPolyhedralBoundedSolid();
    Matrix4x4d translation;
    translation = translation.translation(tx, ty, tz);
    PolyhedralBoundedSolidModeler::applyTransformation(solid, translation);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
    return solid;
}

}

TEST(PolyhedralBoundedSolidPredicatesTest, BoxSolidContainmentTestDistinguishesFaces) {
    // 1. Arrange
    // Unit box centered at (2, 0, 0)
    PolyhedralBoundedSolid* solid = createBoxSolid(1, 1, 1, 2, 0, 0);
    double tolerance = 0.01;

    // Action
    const int containment1 = solid->doContainmentTest(Vector3Dd(2, 0, 0), tolerance);
    const int containment2 = solid->doContainmentTest(Vector3Dd(2.5, 0.1, -0.2), tolerance);
    const int containment3 = solid->doContainmentTest(Vector3Dd(2, 0, 0.505), tolerance);
    const int containment4 = solid->doContainmentTest(Vector3Dd(2, 0, 0.6), tolerance);
    const int containment5 = solid->doContainmentTest(Vector3Dd(0, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(containment1, Geometry::INSIDE);
    EXPECT_EQ(containment2, Geometry::LIMIT);
    EXPECT_EQ(containment3, Geometry::LIMIT);
    EXPECT_EQ(containment4, Geometry::OUTSIDE);
    EXPECT_EQ(containment5, Geometry::OUTSIDE);
    delete solid;
}

TEST(PolyhedralBoundedSolidPredicatesTest, PointInTheNotchOfANonConvexSolidIsOutside) {
    // 1. Arrange
    // Profile of [MANT1986].4 in the XZ plane, extruded along Y
    // from y = 0.4 to y = 0; its top has a notch between x = 0.37 and
    // x = 0.60 down to z = 0.30
    PolyhedralBoundedSolid* solid =
        SimpleTestGeometryLibrary::createTestObjectMANT1986_1();
    double tolerance = 0.001;

    // Action
    const int containment1 = solid->doContainmentTest(Vector3Dd(0.48, 0.2, 0.40), tolerance);
    const int containment2 = solid->doContainmentTest(Vector3Dd(0.48, 0.2, 0.20), tolerance);
    const int containment3 = solid->doContainmentTest(Vector3Dd(0.90, 0.2, 0.40), tolerance);
    const int containment4 = solid->doContainmentTest(Vector3Dd(0.48, 0.2, 0.30), tolerance);

    // Assert
    EXPECT_EQ(containment1, Geometry::OUTSIDE);
    EXPECT_EQ(containment2, Geometry::INSIDE);
    EXPECT_EQ(containment3, Geometry::INSIDE);
    EXPECT_EQ(containment4, Geometry::LIMIT);
    delete solid;
}

TEST(PolyhedralBoundedSolidPredicatesTest, isPointInside_matches12BoxGroundTruth) {
    // 1. Arrange
    // The object of APPE1967 is the union of 12 boxes: center, half size
    const double boxes[12][6] = {
        {0.5, 0.1, 0.1, 0.5, 0.1, 0.1}, {0.5, 0.9, 0.1, 0.5, 0.1, 0.1},
        {0.1, 0.5, 0.1, 0.1, 0.5, 0.1}, {0.9, 0.5, 0.1, 0.1, 0.5, 0.1},
        {0.1, 0.5, 0.1, 0.1, 0.5, 0.1}, {0.1, 0.5, 0.9, 0.1, 0.5, 0.1},
        {0.1, 0.1, 0.5, 0.1, 0.1, 0.5}, {0.1, 0.9, 0.5, 0.1, 0.1, 0.5},
        {0.3, 0.5, 0.5, 0.3, 0.1, 0.1}, {0.5, 0.5, 0.5, 0.1, 0.1, 0.5},
        {0.7, 0.5, 0.9, 0.3, 0.1, 0.1}, {0.9, 0.5, 0.9, 0.1, 0.5, 0.1}
    };
    PolyhedralBoundedSolid* solid =
        SimpleTestGeometryLibrary::createTestObjectAPPE1967_3();
    int tested = 0;

    for ( int i = 0; i < 21 * 21 * 21; i++ ) {
        const double p[3] = { i / 441 / 20.0, i / 21 % 21 / 20.0, i % 21 / 20.0 };
        bool nearBoundary = false;
        bool expected = false;
        for ( const double (&b)[6] : boxes ) {
            bool inside = true;
            for ( int axis = 0; axis < 3; axis++ ) {
                double beyond = std::fabs(p[axis] - b[axis]) - b[3 + axis];
                // Points of the surfaces are ambiguous
                nearBoundary = nearBoundary || std::fabs(beyond) < 0.01;
                inside = inside && beyond <= 0;
            }
            expected = expected || inside;
        }
        if ( nearBoundary ) {
            continue;
        }
        tested++;

        // Action
        bool inside = PolyhedralBoundedSolidPredicates::isPointInside(solid,
            Vector3Dd(p[0], p[1], p[2]));

        // Assert
        EXPECT_EQ(expected, inside) << p[0] << ", " << p[1] << ", " << p[2];
    }
    EXPECT_GT(tested, 0);
    delete solid;
}

// C++ only: Java's version of these queries throws with such a solid
TEST(PolyhedralBoundedSolidPredicatesTest, given_aFaceWithoutBoundary_when_queried_then_thereIsNoAnswer)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 1, 1, 0, 0, 0);
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = loop->getBoundaryStartHalfEdge();

    // Action
    loop->setBoundaryStartHalfEdge(nullptr);
    _PolyhedralBoundedSolidHalfEdge* between = loop->halfEdgeVertices(1, 2);
    _PolyhedralBoundedSolidHalfEdge* first = loop->firstHalfEdgeAtVertex(1);
    loop->setBoundaryStartHalfEdge(start);

    // Assert
    EXPECT_EQ(nullptr, between);
    EXPECT_EQ(nullptr, first);
    InfinitePlane storage(0, 0, 1, 0);
    EXPECT_EQ(nullptr, solid->cachedFacePlane(-1, storage));
    delete solid;
}
