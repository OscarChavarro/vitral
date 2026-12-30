#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/**
Euler operators and `loopGlue` with arguments they can not use, and the
coincident loops that `maximizeFaces` glues.
C++ counterpart of Java's `PolyhedralBoundedSolidLoopOperatorsTest`.
*/

static SolidPtr createBox()
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
}

static _PolyhedralBoundedSolidLoop* outerLoop(const SolidPtr& solid, int face)
{
    return solid->getPolygonsList().get(face)->getBoundariesList().get(0);
}

static void expectBox(const SolidPtr& solid)
{
    EXPECT_EQ(8, solid->getVerticesList().size());
    EXPECT_EQ(12, solid->getEdgesList().size());
    EXPECT_EQ(6, solid->getPolygonsList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid.get()));
}

static _PolyhedralBoundedSolidFace* faceWithPlane(const SolidPtr& solid, double z, double normalZ, int skipped)
{
    int left = skipped;
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        InfinitePlane* plane = face->getContainingPlane();
        const Vector3Dd normal = plane->getNormal();
        delete plane;
        const Vector3Dd p = face->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
        if ( normal.z() * normalZ > 0.5 && std::fabs(p.z() - z) < 1.0e-9 ) {
            if ( left == 0 ) {
                return face;
            }
            left--;
        }
    }
    return nullptr;
}

// A ring with one vertex, on the given place of the face
static void addVertexRing(const SolidPtr& solid, _PolyhedralBoundedSolidFace* face, int vertexId,
    const Vector3Dd& position)
{
    const int start = outerLoop(solid, 0)->getBoundaryStartHalfEdge()->getStartingVertex()->getId();
    PolyhedralBoundedSolidEulerOperators::smev(solid.get(), face->getId(), start, vertexId, position);
    PolyhedralBoundedSolidEulerOperators::kemr(solid.get(), face->getId(), face->getId(), start, vertexId, vertexId, start);
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_loopsWhichCanNotMove_when_lringmv_then_isRejected)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    SolidPtr other = createBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidFace* face2 = solid->getPolygonsList().get(1);
    _PolyhedralBoundedSolidLoop* loop = outerLoop(solid, 0);

    // Action / Assert
    EXPECT_FALSE(PolyhedralBoundedSolidEulerOperators::lringmv(solid.get(), nullptr, face, true));
    EXPECT_FALSE(PolyhedralBoundedSolidEulerOperators::lringmv(solid.get(), loop, nullptr, true));
    EXPECT_FALSE(PolyhedralBoundedSolidEulerOperators::lringmv(
        solid.get(), loop, other->getPolygonsList().get(0), true));
    EXPECT_FALSE(PolyhedralBoundedSolidEulerOperators::lringmv(solid.get(), loop, face, false));
    EXPECT_FALSE(PolyhedralBoundedSolidEulerOperators::lringmv(solid.get(), loop, face2, false));
    expectBox(solid);
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_aRing_when_lringmv_then_itsPlaceInTheFaceChanges)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = outerLoop(solid, 0)->getBoundaryStartHalfEdge();
    const Vector3Dd center = start->getStartingVertex()->getPosition().add(
        start->next()->next()->getStartingVertex()->getPosition()).multiply(0.5);
    addVertexRing(solid, face, 100, center);
    _PolyhedralBoundedSolidLoop* outer = face->getBoundariesList().get(0);
    _PolyhedralBoundedSolidLoop* ring = face->getBoundariesList().get(1);

    // Action / Assert
    EXPECT_TRUE(PolyhedralBoundedSolidEulerOperators::lringmv(solid.get(), ring, face, false));
    EXPECT_EQ(outer, face->getBoundariesList().get(0));
    EXPECT_TRUE(PolyhedralBoundedSolidEulerOperators::lringmv(solid.get(), ring, face, true));
    EXPECT_EQ(ring, face->getBoundariesList().get(0));
    EXPECT_EQ(2, face->getBoundariesList().size());
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_aSolidWhichIsNotASkeleton_when_kvfs_then_itFails)
{
    // 1. Arrange
    SolidPtr box = createBox();
    SolidPtr edge(new PolyhedralBoundedSolid());
    PolyhedralBoundedSolidEulerOperators::mvfs(edge.get(), Vector3Dd(0, 0, 0), 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(edge.get(), 1, 1, 2, Vector3Dd(1, 0, 0));

    // Action / Assert
    EXPECT_THROW(PolyhedralBoundedSolidEulerOperators::kvfs(box.get()), VSDKFatalException);
    EXPECT_THROW(PolyhedralBoundedSolidEulerOperators::kvfs(edge.get()), VSDKFatalException);
    expectBox(box);
    EXPECT_EQ(1, edge->getEdgesList().size());
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_halfEdgesOfOtherPlaces_when_joined_then_theSolidStaysAsItWas)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidHalfEdge* first = outerLoop(solid, 0)->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidHalfEdge* other = outerLoop(solid, 1)->getBoundaryStartHalfEdge();

    // Action / Assert
    EXPECT_THROW(PolyhedralBoundedSolidEulerOperators::lmev(
        solid.get(), first, first->next(), 100, Vector3Dd(0, 0, 0)), VSDKFatalException);
    PolyhedralBoundedSolidEulerOperators::lmekr(solid.get(), first, first->next());
    PolyhedralBoundedSolidEulerOperators::lmekr(solid.get(), first, other);
    expectBox(solid);
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_halfEdgesWithoutLoopOrVertex_when_lmef_then_thereIsNoNewFace)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidLoop* loop = outerLoop(solid, 0);
    _PolyhedralBoundedSolidHalfEdge* first = loop->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidHalfEdge* opposite = first->next()->next();
    _PolyhedralBoundedSolidVertex* vertex = first->getStartingVertex();

    // Action / Assert
    first->setStartingVertex(nullptr);
    EXPECT_EQ(nullptr, PolyhedralBoundedSolidEulerOperators::lmef(solid.get(), first, opposite, 100));
    first->setStartingVertex(vertex);
    first->setParentLoop(nullptr);
    EXPECT_EQ(nullptr, PolyhedralBoundedSolidEulerOperators::lmef(solid.get(), first, opposite, 100));
    first->setParentLoop(loop);
    expectBox(solid);
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_aFaceWithARing_when_joinedAsARing_then_isRejected)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = outerLoop(solid, 0)->getBoundaryStartHalfEdge();
    addVertexRing(solid, face, 100, start->getStartingVertex()->getPosition().add(
        start->next()->next()->getStartingVertex()->getPosition()).multiply(0.5));

    // Action
    const bool joined = PolyhedralBoundedSolidEulerOperators::lkfmrh(
        solid.get(), solid->getPolygonsList().get(1), face);

    // Assert
    EXPECT_FALSE(joined);
    EXPECT_EQ(6, solid->getPolygonsList().size());
    EXPECT_EQ(2, face->getBoundariesList().size());

    // Action: the ring becomes the outer loop of a new face
    _PolyhedralBoundedSolidLoop* ring = face->getBoundariesList().get(1);
    _PolyhedralBoundedSolidFace* created =
        PolyhedralBoundedSolidEulerOperators::lmikrh(solid.get(), ring, 50);

    // Assert
    EXPECT_EQ(50, created->getId());
    EXPECT_EQ(ring, created->getBoundariesList().get(0));
    EXPECT_EQ(1, face->getBoundariesList().size());
    EXPECT_EQ(7, solid->getPolygonsList().size());
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_facesWithoutTwoLoopsThatMatch_when_glued_then_theSolidStaysAsItWas)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    SolidPtr withRing = createBox();
    _PolyhedralBoundedSolidFace* face = withRing->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = outerLoop(withRing, 0)->getBoundaryStartHalfEdge();
    addVertexRing(withRing, face, 100, start->getStartingVertex()->getPosition().add(
        start->next()->next()->getStartingVertex()->getPosition()).multiply(0.5));
    _PolyhedralBoundedSolidFace* none = nullptr;

    // Action
    PolyhedralBoundedSolidTopologyEditing::loopGlue(solid.get(), 999);
    PolyhedralBoundedSolidTopologyEditing::loopGlue(solid.get(), none);
    PolyhedralBoundedSolidTopologyEditing::loopGlue(solid.get(), solid->getPolygonsList().get(0)->getId());
    PolyhedralBoundedSolidTopologyEditing::loopGlue(withRing.get(), face);

    // Assert
    expectBox(solid);
    EXPECT_EQ(2, face->getBoundariesList().size());
    EXPECT_EQ(9, withRing->getVerticesList().size());
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_ringsOfOneVertex_when_glued_then_theyAreRemoved)
{
    // 1. Arrange
    // Two rings on the same place, a ring on a corner, and the same one as the first loop
    SolidPtr twoRings = createBox();
    _PolyhedralBoundedSolidFace* face1 = twoRings->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = outerLoop(twoRings, 0)->getBoundaryStartHalfEdge();
    const Vector3Dd center = start->getStartingVertex()->getPosition().add(
        start->next()->next()->getStartingVertex()->getPosition()).multiply(0.5);
    addVertexRing(twoRings, face1, 100, center);
    addVertexRing(twoRings, face1, 101, center);
    SolidPtr corner = createBox();
    _PolyhedralBoundedSolidFace* face2 = corner->getPolygonsList().get(0);
    addVertexRing(corner, face2, 100, start->getStartingVertex()->getPosition());
    SolidPtr cornerFirst = createBox();
    _PolyhedralBoundedSolidFace* face3 = cornerFirst->getPolygonsList().get(0);
    addVertexRing(cornerFirst, face3, 100, start->getStartingVertex()->getPosition());
    PolyhedralBoundedSolidEulerOperators::lringmv(
        cornerFirst.get(), face3->getBoundariesList().get(1), face3, true);

    // Action
    PolyhedralBoundedSolidTopologyEditing::loopGlue(twoRings.get(), face1);
    PolyhedralBoundedSolidTopologyEditing::loopGlue(corner.get(), face2);
    PolyhedralBoundedSolidTopologyEditing::loopGlue(cornerFirst.get(), face3);

    // Assert
    EXPECT_EQ(1, face1->getBoundariesList().size());
    EXPECT_EQ(4, face1->getBoundariesList().get(0)->getHalfEdgesList().size());
    EXPECT_EQ(1, face2->getBoundariesList().size());
    EXPECT_EQ(4, face2->getBoundariesList().get(0)->getHalfEdgesList().size());
    EXPECT_EQ(1, face3->getBoundariesList().size());
    EXPECT_EQ(4, face3->getBoundariesList().get(0)->getHalfEdgesList().size());
}

TEST(PolyhedralBoundedSolidLoopOperatorsTest, given_aColumnThroughAFace_when_maximized_then_theColumnIsAShellOfItsOwn)
{
    // 1. Arrange
    // The upper face of a box has two coincident rings (a box above and one
    // below), and there is a third box over the same place
    SolidPtr solid = createBox();
    SolidPtr below(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.25));
    SolidPtr above(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 1.0, 0.0, 0.0, 1.0));
    SolidPtr third(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75));
    solid->merge(below.get());
    solid->merge(above.get());
    solid->merge(third.get());
    _PolyhedralBoundedSolidFace* top = faceWithPlane(solid, 0.5, 1.0, 0);
    PolyhedralBoundedSolidEulerOperators::lkfmrh(solid.get(), top, faceWithPlane(solid, 0.5, 1.0, 1));
    PolyhedralBoundedSolidEulerOperators::lkfmrh(solid.get(), top, faceWithPlane(solid, 0.5, -1.0, 0));
    ASSERT_EQ(3, top->getBoundariesList().size());

    // Action
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(solid.get());

    // Assert: the third box is over the first one, whose upper face is now its ring
    const PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(solid.get());
    EXPECT_EQ(24, solid->getVerticesList().size());
    EXPECT_EQ(36, solid->getEdgesList().size());
    EXPECT_EQ(17, solid->getPolygonsList().size());
    EXPECT_EQ(2, summary.getShellCount());
    EXPECT_EQ(4, summary.getAdjustedEulerCharacteristic());
    EXPECT_TRUE(_PolyhedralBoundedSolidTopologicalValidator::validateTopologicalIntegrity(solid.get()));
}
