#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/*
Regression coverage for the core B-rep editing and validation services
(Euler operators, maximal faces, vertex welding, strict validation) that the
boolean pipeline relies on. Expected values match the Java port.
*/

namespace {

PolyhedralBoundedSolid* createBox()
{
    Box box(1, 2, 3);
    return box.exportToPolyhedralBoundedSolid();
}

}

TEST(PolyhedralBoundedSolidTopologyEditingTest, MaximizeFacesRemovesInessentialEdgeAndVertex) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createBox();
    _PolyhedralBoundedSolidHalfEdge* he =
        solid->getPolygonsList().get(0)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    PolyhedralBoundedSolidEulerOperators::lmef(
        solid, he, he->next()->next(), solid->getMaxFaceId() + 1);
    _PolyhedralBoundedSolidEdge* e = solid->getEdgesList().get(0);
    Vector3Dd mid = e->getRightHalf()->getStartingVertex()->getPosition().add(
        e->getLeftHalf()->getStartingVertex()->getPosition()).multiply(0.5);
    PolyhedralBoundedSolidEulerOperators::lmev(
        solid, e->getRightHalf(), e->getLeftHalf()->next(), solid->getMaxVertexId() + 1, mid);
    ASSERT_EQ(7, solid->getPolygonsList().size());
    ASSERT_EQ(14, solid->getEdgesList().size());
    ASSERT_EQ(9, solid->getVerticesList().size());

    // Action
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(solid);
    PolyhedralBoundedSolidTopologyEditing::compactIds(solid);

    // Assert
    EXPECT_EQ(6, solid->getPolygonsList().size());
    EXPECT_EQ(12, solid->getEdgesList().size());
    EXPECT_EQ(8, solid->getVerticesList().size());
    EXPECT_EQ(8, solid->getMaxVertexId());
    EXPECT_EQ(6, solid->getMaxFaceId());

    // Action
    const bool strictlyValid = PolyhedralBoundedSolidValidationEngine::validateStrict(solid);

    // Assert
    EXPECT_TRUE(strictlyValid);
    delete solid;
}

TEST(PolyhedralBoundedSolidTopologyEditingTest, MaximizeFacesRemovesAllTheRingsWithASingleVertex) {
    // 1. Arrange
    // Three isolated vertices inside the same face
    PolyhedralBoundedSolid* solid = createBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    const int v = start->getStartingVertex()->getId();
    const Vector3Dd p0 = start->getStartingVertex()->getPosition();
    const Vector3Dd diagonal = start->next()->next()->getStartingVertex()->getPosition().subtract(p0);
    for ( int i = 1; i <= 3; i++ ) {
        PolyhedralBoundedSolidEulerOperators::smev(
            solid, face->getId(), v, 100 + i, p0.add(diagonal.multiply(0.25 * i)));
        PolyhedralBoundedSolidEulerOperators::kemr(
            solid, face->getId(), face->getId(), v, 100 + i, 100 + i, v);
    }
    ASSERT_EQ(4, face->getBoundariesList().size());
    ASSERT_EQ(11, solid->getVerticesList().size());

    // Action
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(solid);

    // Assert
    EXPECT_EQ(1, face->getBoundariesList().size());
    EXPECT_EQ(8, solid->getVerticesList().size());
    EXPECT_EQ(12, solid->getEdgesList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid));
    delete solid;
}

TEST(PolyhedralBoundedSolidTopologyEditingTest, WeldCollapsesZeroLengthStrut) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createBox();
    _PolyhedralBoundedSolidHalfEdge* he =
        solid->getPolygonsList().get(2)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    PolyhedralBoundedSolidEulerOperators::lmev(
        solid, he, he, solid->getMaxVertexId() + 1, he->getStartingVertex()->getPosition());
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid);
    java::String msg;

    // Action
    const bool validNoCoincidentVertices = PolyhedralBoundedSolidGeometricValidator::validateNoCoincidentVertices(
        solid, context, &msg);
    const int weldedVertices = PolyhedralBoundedSolidTopologyEditing::weldCoincidentVertices(
        solid, context);

    // Assert
    EXPECT_FALSE(validNoCoincidentVertices);
    EXPECT_EQ(1, weldedVertices);
    EXPECT_EQ(8, solid->getVerticesList().size());

    // Action
    const bool intermediatelyValid =
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);

    // Assert
    EXPECT_TRUE(intermediatelyValid);
    delete solid;
}

TEST(PolyhedralBoundedSolidTopologyEditingTest, RevertedFixtureKeepsStrictValidity) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid =
        SimpleTestGeometryLibrary::createTestObjectMANT1986_1();

    // Action
    solid->revert();
    const bool strictlyValid = PolyhedralBoundedSolidValidationEngine::validateStrict(solid);

    // Assert
    EXPECT_TRUE(strictlyValid);
    delete solid;
}

TEST(PolyhedralBoundedSolidTopologyEditingTest, MefLooksUpBothFaces) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* he1 =
        face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidHalfEdge* he2 = he1->next()->next();
    int v1 = he1->getStartingVertex()->getId();
    int v2 = he1->next()->getStartingVertex()->getId();
    int v3 = he2->getStartingVertex()->getId();
    int v4 = he2->next()->getStartingVertex()->getId();

    // Action
    // As Java, `v1 -> v2` is searched in face `f1`, so an unknown `f1` fails
    const bool faceMade1 = PolyhedralBoundedSolidEulerOperators::mef(
        solid, 99, face->getId(), v1, v2, v3, v4, 7);

    // Assert
    EXPECT_FALSE(faceMade1);
    EXPECT_EQ(6, solid->getPolygonsList().size());

    // Action
    const bool faceMade2 = PolyhedralBoundedSolidEulerOperators::mef(
        solid, face->getId(), face->getId(), v1, v2, v3, v4, 7);

    // Assert
    EXPECT_TRUE(faceMade2);
    EXPECT_EQ(7, solid->getPolygonsList().size());
    delete solid;
}

TEST(PolyhedralBoundedSolidTopologyEditingTest, BoxIdentityPreflight) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox();
    PolyhedralBoundedSolid* b = createBox();
    PolyhedralBoundedSolid* c =
        SimpleTestGeometryLibrary::createTestObjectMANT1986_1();

    // Action
    const bool identical1 =
        PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(a, b, 1e-6);
    const bool identical2 =
        PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(a, c, 1e-6);

    // Assert
    EXPECT_TRUE(identical1);
    EXPECT_FALSE(identical2);
    delete a;
    delete b;
    delete c;
}

TEST(PolyhedralBoundedSolidTopologyEditingTest, RayStartingOnSurfaceKeepsNegativeZeroT) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createBox();
    RayHit hit;

    // Action
    const bool intersects = solid->doIntersectionFirstHit(
        Ray(Vector3Dd(0.5, 1, 1.5), Vector3Dd(1, 0, 0)), &hit);

    // Assert
    ASSERT_TRUE(intersects);
    // As Java, the -0.0 distance survives `Ray::withT`
    EXPECT_TRUE(std::signbit(hit.getRay()->getT()));
    delete solid;
}
