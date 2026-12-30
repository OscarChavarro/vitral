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
Solids damaged on purpose: the validators tell what is wrong, the queries on
the nodes answer that there is nothing, and the repair says what it changed.
C++ counterpart of Java's `PolyhedralBoundedSolidDamagedTest`.
*/

static SolidPtr createBox()
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
}

static _PolyhedralBoundedSolidLoop* outerLoop(const SolidPtr& solid, int face)
{
    return solid->getPolygonsList().get(face)->getBoundariesList().get(0);
}

static SolidPtr createLamina(const Vector3Dd& p0, const Vector3Dd& p1, const Vector3Dd& p2)
{
    SolidPtr solid(new PolyhedralBoundedSolid());
    PolyhedralBoundedSolidEulerOperators::mvfs(solid.get(), p0, 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(solid.get(), 1, 1, 2, p1);
    PolyhedralBoundedSolidEulerOperators::smev(solid.get(), 1, 2, 3, p2);
    PolyhedralBoundedSolidEulerOperators::smef(solid.get(), 1, 3, 1, 2);
    return solid;
}

static int faceWithPlane(const SolidPtr& solid, double z, double normalZ)
{
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        InfinitePlane* plane = face->getContainingPlane();
        const Vector3Dd normal = plane->getNormal();
        delete plane;
        const Vector3Dd p = face->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();
        if ( normal.z() * normalZ > 0.5 && std::fabs(p.z() - z) < 1.0e-9 ) {
            return i;
        }
    }
    return -1;
}

TEST(PolyhedralBoundedSolidDamagedTest, given_anEdgeBetweenTwoSolids_when_validated_then_isRejected)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    SolidPtr other = createBox();
    solid->getEdgesList().get(0)->setLeftHalf(other->getEdgesList().get(0)->getLeftHalf());

    // Action
    const bool valid = _PolyhedralBoundedSolidTopologicalValidator::validateTopologicalIntegrity(solid.get());

    // Assert
    EXPECT_FALSE(valid);
}

TEST(PolyhedralBoundedSolidDamagedTest, given_aLoopWithoutStart_when_validated_then_isRejectedAndNamed)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    outerLoop(solid, 2)->setBoundaryStartHalfEdge(nullptr);
    java::String msg;

    // Action
    const bool valid = _PolyhedralBoundedSolidTopologicalValidator::validateTopologicalIntegrity(solid.get());
    const bool pointersHold = _PolyhedralBoundedSolidTopologicalValidator::validateBackPointers(solid.get(), &msg);

    // Assert
    EXPECT_FALSE(valid);
    EXPECT_FALSE(pointersHold);
    EXPECT_TRUE(msg.contains("has a loop whose start half-edge is not a member of the loop."));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_aLoopWhichDoesNotClose_when_validated_then_isRejected)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidLoop* loop = outerLoop(solid, 0);
    _PolyhedralBoundedSolidHalfEdge* start = loop->getBoundaryStartHalfEdge();
    loop->getHalfEdgesList().locateWindowAtElem(start);
    loop->getHalfEdgesList().removeElemAtWindow();

    // Action / Assert
    EXPECT_EQ(nullptr, start->next());
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(face));
    EXPECT_FALSE(_PolyhedralBoundedSolidTopologicalValidator::validateTopologicalIntegrity(solid.get()));
    EXPECT_TRUE(solid->toString().contains("(not closed loop)"));

    // The loop has its half-edge again
    loop->getHalfEdgesList().add(start);
}

TEST(PolyhedralBoundedSolidDamagedTest, given_aHalfEdgeWithAnotherParentLoop_when_backPointersChecked_then_theFaceIsNamed)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    outerLoop(solid, 0)->getHalfEdgesList().get(1)->setParentLoop(outerLoop(solid, 1));
    java::String msg;

    // Action
    const bool pointersHold = _PolyhedralBoundedSolidTopologicalValidator::validateBackPointers(solid.get(), &msg);

    // Assert
    EXPECT_FALSE(pointersHold);
    EXPECT_TRUE(msg.contains("has a half-edge whose parent loop is another loop."));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_aVertexWithAWrongHalfEdge_when_repaired_then_itsPointersHoldAgain)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    solid->getVerticesList().get(0)->setEmanatingHalfEdge(solid->getVerticesList().get(1)->getEmanatingHalfEdge());
    solid->getVerticesList().get(2)->setEmanatingHalfEdge(nullptr);
    java::String msg;

    // Action
    const bool pointersHold = _PolyhedralBoundedSolidTopologicalValidator::validateBackPointers(solid.get(), &msg);
    const PolyhedralBoundedSolidRepair::Report report =
        PolyhedralBoundedSolidRepair::remakeEmanatingHalfEdgeReferences(solid.get());
    const bool pointersHoldAfterRepair =
        _PolyhedralBoundedSolidTopologicalValidator::validateBackPointers(solid.get(), &msg);

    // Assert
    EXPECT_FALSE(pointersHold);
    EXPECT_TRUE(msg.contains("emanating half-edge starts at another vertex."));
    EXPECT_TRUE(pointersHoldAfterRepair);
    EXPECT_FALSE(report.isClean());
    EXPECT_EQ(0, report.getRemovedVertices());
    EXPECT_STREQ("Report{relinkedVertices=2, removedVertices=0}", report.toString().c_str());
}

TEST(PolyhedralBoundedSolidDamagedTest, given_repeatedAndTooLargeIds_when_checked_then_eachOneIsNamed)
{
    // 1. Arrange
    SolidPtr repeated = createBox();
    SolidPtr tooLarge = createBox();
    SolidPtr healthy = createBox();
    repeated->getPolygonsList().get(3)->setId(repeated->getPolygonsList().get(1)->getId());
    repeated->getVerticesList().get(5)->setId(repeated->getVerticesList().get(4)->getId());
    tooLarge->setMaxFaceId(5);
    tooLarge->setMaxVertexId(7);
    java::String msg;

    // Action
    const bool repeatedUnique =
        PolyhedralBoundedSolidGeometricValidator::validateUniqueFaceAndVertexIds(repeated.get(), &msg);
    const bool tooLargeUnique =
        PolyhedralBoundedSolidGeometricValidator::validateUniqueFaceAndVertexIds(tooLarge.get(), &msg);
    const bool operands =
        PolyhedralBoundedSolidValidationEngine::validateBooleanInputs(healthy.get(), repeated.get(), &msg);

    // Assert
    EXPECT_FALSE(repeatedUnique);
    EXPECT_FALSE(tooLargeUnique);
    EXPECT_FALSE(operands);
    EXPECT_TRUE(msg.contains("duplicate face id=2"));
    EXPECT_TRUE(msg.contains("duplicate vertex id=5"));
    EXPECT_TRUE(msg.contains("face id 6 exceeds maxFaceId=5"));
    EXPECT_TRUE(msg.contains("vertex id 8 exceeds maxVertexId=7"));
    EXPECT_TRUE(msg.contains("solidB has ID violations"));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_aSecondOperandWithABrokenEdge_when_validated_then_itIsNamed)
{
    // 1. Arrange
    SolidPtr healthy = createBox();
    SolidPtr broken = createBox();
    broken->getEdgesList().get(0)->setLeftHalf(nullptr);
    java::String msg;

    // Action
    const bool operands =
        PolyhedralBoundedSolidValidationEngine::validateBooleanInputs(healthy.get(), broken.get(), &msg);

    // Assert
    EXPECT_FALSE(operands);
    EXPECT_TRUE(msg.contains("solidB failed validateIntermediate"));
    EXPECT_FALSE(msg.contains("solidA"));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_differentSolids_when_compared_then_areNotIdentical)
{
    // 1. Arrange
    SolidPtr box = createBox();
    SolidPtr sameBox = createBox();
    SolidPtr largerBox(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 2.0, 0.0, 0.0, 0.0));
    SolidPtr splitBox = createBox();
    _PolyhedralBoundedSolidHalfEdge* start = outerLoop(splitBox, 0)->getBoundaryStartHalfEdge();
    PolyhedralBoundedSolidEulerOperators::smef(splitBox.get(), splitBox->getPolygonsList().get(0)->getId(),
        start->getStartingVertex()->getId(), start->next()->next()->getStartingVertex()->getId(), 7);

    // Action / Assert
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
        box.get(), sameBox.get(), 1.0e-9));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
        box.get(), nullptr, 1.0e-9));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
        box.get(), largerBox.get(), 1.0e-9));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
        box.get(), splitBox.get(), 1.0e-9));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_boxesWhichTouchWithoutSharingEdges_when_facesChecked_then_theIntersectionIsImproper)
{
    // 1. Arrange
    // A small box on the middle of a face, before and after the large one, and
    // two bars which cross with a face of each one on the same plane
    SolidPtr largeThenSmall = createBox();
    SolidPtr small1(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75));
    largeThenSmall->merge(small1.get());
    SolidPtr smallThenLarge(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75));
    SolidPtr large = createBox();
    smallThenLarge->merge(large.get());
    SolidPtr bars(PolyhedralBoundedSolidTestFixtures::createBoxSolid(3.0, 0.5, 1.0, 0.0, 0.0, 0.0));
    SolidPtr secondBar(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 3.0, 1.0, 0.0, 0.0, 1.0));
    bars->merge(secondBar.get());
    SolidPtr apart = createBox();
    SolidPtr farAway(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 4.0, 0.0, 0.0));
    apart->merge(farAway.get());
    java::String msg;

    // Action / Assert
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(apart.get(), &msg));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
        largeThenSmall.get(), &msg));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(
        smallThenLarge.get(), &msg));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateFaceIntersectionsStrict(bars.get(), &msg));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_aRingWhichCrossesTheOuterLoop_when_loopsChecked_then_isRejected)
{
    // 1. Arrange
    // A small box over the edge of the upper face, and one inside it
    SolidPtr crossing = createBox();
    SolidPtr onTheEdge(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 0.5, 0.5, 0.0, 0.75));
    crossing->merge(onTheEdge.get());
    SolidPtr inside = createBox();
    SolidPtr onTheMiddle(PolyhedralBoundedSolidTestFixtures::createBoxSolid(0.5, 0.5, 0.5, 0.0, 0.0, 0.75));
    inside->merge(onTheMiddle.get());
    java::String msg;

    // Action
    PolyhedralBoundedSolidEulerOperators::lkfmrh(crossing.get(),
        crossing->getPolygonsList().get(faceWithPlane(crossing, 0.5, 1.0)),
        crossing->getPolygonsList().get(faceWithPlane(crossing, 0.5, -1.0)));
    PolyhedralBoundedSolidEulerOperators::lkfmrh(inside.get(),
        inside->getPolygonsList().get(faceWithPlane(inside, 0.5, 1.0)),
        inside->getPolygonsList().get(faceWithPlane(inside, 0.5, -1.0)));

    // Assert
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(inside.get(), &msg));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(crossing.get(), &msg));
    EXPECT_TRUE(msg.contains("has intersecting loops."));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_laminae_when_validated_then_onlyTheOneWithAreaIsAccepted)
{
    // 1. Arrange
    SolidPtr triangle = createLamina(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    SolidPtr sliver = createLamina(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1.0e-14, 0));
    SolidPtr line = createLamina(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(2, 0, 0));
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::fromScale(1.0);
    java::String msg;

    // Action / Assert
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateNoCollapsedLaminae(
        triangle.get(), context, &msg));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateNoCollapsedLaminae(
        sliver.get(), context, &msg));
    EXPECT_TRUE(msg.contains("is collapsed: area"));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateLoopsStrict(line.get(), &msg));
    EXPECT_TRUE(msg.contains("has no containing plane for strict checks."));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_faces_when_theirOrientationsAreCompared_then_onlyTheOpposedOnesAreRejected)
{
    // 1. Arrange
    // The normals of the two sides of a lamina are opposite
    SolidPtr box = createBox();
    SolidPtr lamina = createLamina(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    PolyhedralBoundedSolid empty;
    java::String msg;

    // Action / Assert
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(box.get(), &msg));
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(&empty, &msg));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateConsistentFaceOrientations(
        lamina.get(), &msg));
    EXPECT_TRUE(msg.contains("is opposed to all 3 neighbours (worst cos=-1.000)"));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_pointsOnOnePlane_when_checked_then_onlyRepeatedPointsAreRejected)
{
    // 1. Arrange
    SolidPtr box = createBox();
    java::ArrayList<Vector3Dd> square;
    square.add(Vector3Dd(0, 0, 1));
    square.add(Vector3Dd(1, 0, 1));
    square.add(Vector3Dd(1, 1, 1));
    square.add(Vector3Dd(0, 1, 1));
    java::ArrayList<Vector3Dd> repeated;
    repeated.add(Vector3Dd(0, 0, 1));
    repeated.add(Vector3Dd(0, 0, 1));
    repeated.add(Vector3Dd(0, 0, 1));
    java::String msg;

    // Action / Assert
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(square));
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateFacePointsAreCoplanar(repeated));
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(box.get(), &msg));

    // Action
    outerLoop(box, 0)->getBoundaryStartHalfEdge()->getStartingVertex()->setPosition(Vector3Dd(3, 5, 7));

    // Assert
    EXPECT_FALSE(PolyhedralBoundedSolidGeometricValidator::validateAllFacesPlanarityAndPlanes(box.get(), &msg));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_nodes_when_described_then_theTextNamesTheirNeighbours)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(0);
    _PolyhedralBoundedSolidHalfEdge* right = edge->getRightHalf();
    _PolyhedralBoundedSolidHalfEdge* left = edge->getLeftHalf();
    const java::String start = java::String::valueOf(right->getStartingVertex()->getId());
    const java::String end = java::String::valueOf(left->getStartingVertex()->getId());
    const java::String rightText = java::String("HalfEdge id ") + java::String::valueOf(right->getId()) +
        ". From vertex [" + start + "] to vertex [" + end + "]. Parent face [" +
        java::String::valueOf(right->getParentLoop()->getParentFace()->getId()) + "]. ";
    const java::String next = java::String(". Next halfedge: ") + java::String::valueOf(right->next()->getId()) + ".";
    const java::String edgeName = java::String("Parent edge ") + java::String::valueOf(edge->getId()) + " ";

    // Action / Assert
    EXPECT_EQ(right->getStartingVertex()->getId(), edge->getStartingVertexId());
    EXPECT_EQ(left->getStartingVertex()->getId(), edge->getEndingVertexId());
    EXPECT_STREQ((rightText + edgeName + "(right)" + next).c_str(), right->toString().c_str());
    EXPECT_TRUE(left->toString().contains(edgeName + "(left)"));
    EXPECT_STREQ((java::String("Loop, parent face ") +
        java::String::valueOf(right->getParentLoop()->getParentFace()->getId())).c_str(),
        right->getParentLoop()->toString().c_str());

    // Action
    edge->setRightHalf(nullptr);
    const java::String inconsistent = right->toString();
    right->setParentEdge(nullptr);
    const java::String withoutEdge = right->toString();
    right->getStartingVertex()->setEmanatingHalfEdge(nullptr);

    // Assert
    EXPECT_STREQ((rightText + edgeName + "(INCONSISTENT!)" + next).c_str(), inconsistent.c_str());
    EXPECT_STREQ((rightText + "<without parent edge>" + next).c_str(), withoutEdge.c_str());
    EXPECT_TRUE(right->getStartingVertex()->toString().contains("No associated half-edge."));
    EXPECT_EQ(-1, edge->getStartingVertexId());
    EXPECT_TRUE(edge->toString().contains(" / Half2: null. "));
    edge->setLeftHalf(nullptr);
    EXPECT_EQ(-1, edge->getEndingVertexId());
    EXPECT_TRUE(edge->toString().contains("Half1: null. "));
}

TEST(PolyhedralBoundedSolidDamagedTest, given_nodesWhichAreMissing_when_asked_then_thereIsNoAnswer)
{
    // 1. Arrange
    SolidPtr solid = createBox();
    _PolyhedralBoundedSolidLoop* loop = outerLoop(solid, 1);

    // Action
    loop->setBoundaryStartHalfEdge(nullptr);

    // Assert
    EXPECT_EQ(nullptr, solid->findVertex(999));
    EXPECT_EQ(nullptr, solid->findFace(999));
    EXPECT_TRUE(solid->toString().contains("<Loop without starting half-edge!>"));
}
