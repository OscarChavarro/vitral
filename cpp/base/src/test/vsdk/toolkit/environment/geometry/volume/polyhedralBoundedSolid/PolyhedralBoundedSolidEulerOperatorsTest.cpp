#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Direct regression suite for the local and same-shell Euler operators.

Traceability: [MANT1988] Ch. 9.2 skeletal/local/global
manipulations; Ch. 11.3 low-level Euler operators, including Programs
11.5-11.8 and the inverse-operator exercises; and Ch. 11.5 high-level
wrappers over the low-level operators.
C++ counterpart of Java's `PolyhedralBoundedSolidEulerOperatorsTest`.
*/
namespace {

typedef PolyhedralBoundedSolidEulerOperators Euler;

PolyhedralBoundedSolid* createSkeletalSolid()
{
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    Euler::mvfs(solid, Vector3Dd(0.0, 0.0, 0.0), 1, 1);
    return solid;
}

PolyhedralBoundedSolid* createPlanarFaceWithBridgeToHoleSeed()
{
    PolyhedralBoundedSolid* solid = createSkeletalSolid();
    Euler::lmev(solid,
        solid->findFace(1)->getBoundariesList().get(0)->getBoundaryStartHalfEdge(),
        solid->findFace(1)->getBoundariesList().get(0)->getBoundaryStartHalfEdge(),
        2, Vector3Dd(1.0, 0.0, 0.0));
    Euler::lmev(solid, solid->findVertex(2)->getEmanatingHalfEdge(),
        solid->findVertex(2)->getEmanatingHalfEdge(), 3, Vector3Dd(1.0, 1.0, 0.0));
    Euler::lmev(solid, solid->findVertex(3)->getEmanatingHalfEdge(),
        solid->findVertex(3)->getEmanatingHalfEdge(), 4, Vector3Dd(0.0, 1.0, 0.0));
    Euler::lmef(solid, solid->findFace(1)->findHalfEdge(4),
        solid->findFace(1)->findHalfEdge(1), 2);
    Euler::lmev(solid, solid->findFace(1)->findHalfEdge(1),
        solid->findFace(1)->findHalfEdge(1), 5, Vector3Dd(0.25, 0.25, 0.0));
    return solid;
}

_PolyhedralBoundedSolidLoop* loopThrough(_PolyhedralBoundedSolidFace* face,
    int vertexId)
{
    int i;
    int j;

    for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
        for ( j = 0; j < loop->getHalfEdgesList().size(); j++ ) {
            if ( loop->getHalfEdgesList().get(j)->getStartingVertex()->getId() == vertexId ) {
                return loop;
            }
        }
    }
    return nullptr;
}

SolidPtr createThreeEdgeWire()
{
    SolidPtr solid(createSkeletalSolid());
    _PolyhedralBoundedSolidHalfEdge* he =
        solid->findFace(1)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();

    Euler::lmev(solid.get(), he, he, 2, Vector3Dd(1.0, 0.0, 0.0));
    he = solid->findVertex(2)->getEmanatingHalfEdge();
    Euler::lmev(solid.get(), he, he, 3, Vector3Dd(1.0, 1.0, 0.0));
    he = solid->findVertex(3)->getEmanatingHalfEdge();
    Euler::lmev(solid.get(), he, he, 4, Vector3Dd(0.0, 1.0, 0.0));
    return solid;
}

SolidPtr createUnitBox()
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
}

struct HalfEdgePair {
    _PolyhedralBoundedSolidHalfEdge* first;
    _PolyhedralBoundedSolidHalfEdge* second;
};

/** Two half-edges of the outer loops that leave the same vertex. */
HalfEdgePair firstDistinctHalfEdgesStartingAtSameVertex(
    PolyhedralBoundedSolid* solid)
{
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* startA = solid->getPolygonsList()
            .get(i)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge* a = startA;
        do {
            for ( int j = i; j < solid->getPolygonsList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge* startB =
                    solid->getPolygonsList().get(j)->getBoundariesList().get(0)
                        ->getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge* b = startB;
                do {
                    if ( a != b && a->getStartingVertex() == b->getStartingVertex() ) {
                        return HalfEdgePair{ a, b };
                    }
                    b = b->next();
                } while ( b != startB );
            }
            a = a->next();
        } while ( a != startA );
    }
    throw java::IllegalStateException("Expected at least one split vertex.");
}

struct TopologicalSignature {
    int faceCount;
    int edgeCount;
    int vertexCount;
    java::ArrayList<int> loopsPerFace;
    java::ArrayList<int> loopHalfEdgeCounts;

    explicit TopologicalSignature(PolyhedralBoundedSolid* solid)
        : faceCount(solid->getPolygonsList().size()),
          edgeCount(solid->getEdgesList().size()),
          vertexCount(solid->getVerticesList().size())
    {
        for ( int i = 0; i < faceCount; i++ ) {
            _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
            loopsPerFace.add(face->getBoundariesList().size());
            for ( int j = 0; j < face->getBoundariesList().size(); j++ ) {
                loopHalfEdgeCounts.add(
                    face->getBoundariesList().get(j)->getHalfEdgesList().size());
            }
        }
        loopsPerFace.sort(nullptr);
        loopHalfEdgeCounts.sort(nullptr);
    }

    bool operator==(const TopologicalSignature& other) const
    {
        return faceCount == other.faceCount && edgeCount == other.edgeCount &&
            vertexCount == other.vertexCount &&
            loopsPerFace.equals(other.loopsPerFace) &&
            loopHalfEdgeCounts.equals(other.loopHalfEdgeCounts);
    }
};

void expectIntermediateValid(const SolidPtr& solid)
{
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid.get(), false));
}

}

/*
lmekr removes the loop of its second half-edge. When that loop is the outer
loop of the face (the first half-edge is on a ring), the merged loop is the
outer boundary and must come first. It used to stay in the place of the
ring, so that in a face with another ring that other ring was taken for the
outer loop. The connect stage of the set operations does exactly this when
a face is crossed by several chords that pass through vertices inside the
face (plan-stage11 Phase F): every later decision about where a pending
ring belongs was then taken against the wrong loop.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsTest, FaceWithTwoRingsLmekrMergesTheOuterLoopIntoARingMergedLoopIsTheOuterLoop) {
    // 1. Arrange
    // A square face with two strut rings, {5,6} and {7,8}.
    PolyhedralBoundedSolid* solid = createPlanarFaceWithBridgeToHoleSeed();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    Euler::lmev(solid, solid->findVertex(5)->getEmanatingHalfEdge(),
        solid->findVertex(5)->getEmanatingHalfEdge(), 6,
        Vector3Dd(0.4, 0.3, 0.0));
    Euler::lkemr(solid, face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));
    Euler::lmev(solid, face->findHalfEdge(3), face->findHalfEdge(3), 7,
        Vector3Dd(0.75, 0.75, 0.0));
    Euler::lmev(solid, solid->findVertex(7)->getEmanatingHalfEdge(),
        solid->findVertex(7)->getEmanatingHalfEdge(), 8,
        Vector3Dd(0.6, 0.7, 0.0));
    Euler::lkemr(solid, face->findHalfEdge(3, 7), face->findHalfEdge(7, 3));
    ASSERT_EQ(3, face->getBoundariesList().size());
    _PolyhedralBoundedSolidLoop* outer = face->getBoundariesList().get(0);
    _PolyhedralBoundedSolidLoop* firstRing = loopThrough(face, 5);
    _PolyhedralBoundedSolidLoop* secondRing = loopThrough(face, 7);
    EXPECT_NE(outer, firstRing);
    EXPECT_NE(secondRing, firstRing);

    // Action
    // The ring half-edge first, the outer half-edge second.
    Euler::lmekr(solid, firstRing->getBoundaryStartHalfEdge(),
        outer->getBoundaryStartHalfEdge());

    // Assert
    ASSERT_EQ(2, face->getBoundariesList().size());
    EXPECT_EQ(firstRing, face->getBoundariesList().get(0));
    EXPECT_EQ(secondRing, face->getBoundariesList().get(1));
    EXPECT_EQ(face->getBoundariesList().get(0), loopThrough(face, 1));
    EXPECT_EQ(face->getBoundariesList().get(0), loopThrough(face, 3));
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid, false));
    delete solid;
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_emptySolid_when_mvfs_then_createsSkeletalHalfEdgeStructure)
{
    // 1. Arrange
    PolyhedralBoundedSolid solid;

    // Action
    Euler::mvfs(&solid, Vector3Dd(1.0, 2.0, 3.0), 7, 11);

    // Assert
    ASSERT_EQ(1, solid.getPolygonsList().size());
    ASSERT_EQ(1, solid.getVerticesList().size());
    EXPECT_EQ(0, solid.getEdgesList().size());
    EXPECT_EQ(7, solid.getMaxVertexId());
    EXPECT_EQ(11, solid.getMaxFaceId());
    _PolyhedralBoundedSolidFace* face = solid.getPolygonsList().get(0);
    _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(0);
    _PolyhedralBoundedSolidHalfEdge* halfEdge = loop->getBoundaryStartHalfEdge();
    EXPECT_EQ(&solid, face->getParentSolid());
    EXPECT_EQ(face, loop->getParentFace());
    EXPECT_EQ(1, loop->getHalfEdgesList().size());
    EXPECT_EQ(nullptr, halfEdge->getParentEdge());
    EXPECT_EQ(loop, halfEdge->getParentLoop());
    EXPECT_EQ(solid.getVerticesList().get(0), halfEdge->getStartingVertex());
    EXPECT_EQ(halfEdge, halfEdge->next());
    EXPECT_EQ(halfEdge, halfEdge->previous());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_skeletalSolid_when_lmevReceivesSameHalfEdge_then_createsStrut)
{
    // 1. Arrange
    SolidPtr solid(createSkeletalSolid());
    _PolyhedralBoundedSolidHalfEdge* seed =
        solid->findFace(1)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();

    // Action
    Euler::lmev(solid.get(), seed, seed, 2, Vector3Dd(1.0, 0.0, 0.0));

    // Assert
    EXPECT_EQ(1, solid->getPolygonsList().size());
    ASSERT_EQ(1, solid->getEdgesList().size());
    EXPECT_EQ(2, solid->getVerticesList().size());
    EXPECT_EQ(2, solid->findFace(1)->getBoundariesList().get(0)->getHalfEdgesList().size());
    _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(0);
    ASSERT_NE(nullptr, edge->getLeftHalf());
    ASSERT_NE(nullptr, edge->getRightHalf());
    EXPECT_EQ(edge->getLeftHalf()->getParentLoop(), edge->getRightHalf()->getParentLoop());
    EXPECT_EQ(edge->getRightHalf(), edge->getLeftHalf()->mirrorHalfEdge());
    EXPECT_EQ(edge->getLeftHalf(), edge->getRightHalf()->mirrorHalfEdge());
    EXPECT_EQ(2, edge->getRightHalf()->getStartingVertex()->getId());
    EXPECT_EQ(1, edge->getLeftHalf()->getStartingVertex()->getId());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_strut_when_lkevKillsItsEdge_then_returnsToSkeletalState)
{
    // 1. Arrange
    SolidPtr solid(createSkeletalSolid());
    _PolyhedralBoundedSolidHalfEdge* seed =
        solid->findFace(1)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    Euler::lmev(solid.get(), seed, seed, 2, Vector3Dd(1.0, 0.0, 0.0));
    _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(0);

    // Action
    Euler::lkev(solid.get(), edge->getRightHalf(), edge->getLeftHalf());

    // Assert
    EXPECT_EQ(0, solid->getEdgesList().size());
    EXPECT_EQ(1, solid->getVerticesList().size());
    EXPECT_EQ(1, solid->getPolygonsList().size());
    _PolyhedralBoundedSolidLoop* loop = solid->findFace(1)->getBoundariesList().get(0);
    EXPECT_EQ(1, loop->getHalfEdgesList().size());
    EXPECT_EQ(nullptr, loop->getBoundaryStartHalfEdge()->getParentEdge());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_boxVertexNeighborhood_when_lmevSplitsVertex_then_addsOneEdgeAndOneVertex)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    HalfEdgePair pair = firstDistinctHalfEdgesStartingAtSameVertex(solid.get());
    int faceCount = solid->getPolygonsList().size();
    int edgeCount = solid->getEdgesList().size();
    int vertexCount = solid->getVerticesList().size();
    int newVertexId = solid->getMaxVertexId() + 1;

    // Action
    Euler::lmev(solid.get(), pair.first, pair.second, newVertexId,
        pair.first->getStartingVertex()->getPosition());

    // Assert
    EXPECT_EQ(faceCount, solid->getPolygonsList().size());
    EXPECT_EQ(edgeCount + 1, solid->getEdgesList().size());
    EXPECT_EQ(vertexCount + 1, solid->getVerticesList().size());
    EXPECT_NE(nullptr, solid->findVertex(newVertexId));
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_openWire_when_lmefClosesLoop_then_addsOneEdgeAndOneFace)
{
    // 1. Arrange
    SolidPtr solid = createThreeEdgeWire();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    int edgeCount = solid->getEdgesList().size();
    int vertexCount = solid->getVerticesList().size();

    // Action
    _PolyhedralBoundedSolidFace* newFace = Euler::lmef(solid.get(),
        face->findHalfEdge(4), face->findHalfEdge(1), 2);

    // Assert
    ASSERT_NE(nullptr, newFace);
    EXPECT_EQ(2, solid->getPolygonsList().size());
    EXPECT_EQ(edgeCount + 1, solid->getEdgesList().size());
    EXPECT_EQ(vertexCount, solid->getVerticesList().size());
    ASSERT_EQ(1, newFace->getBoundariesList().size());
    EXPECT_GE(newFace->getBoundariesList().get(0)->getHalfEdgesList().size(), 1);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_lmefResult_when_lkefKillsCreatedEdge_then_mergesFaces)
{
    // 1. Arrange
    SolidPtr solid = createThreeEdgeWire();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    _PolyhedralBoundedSolidFace* newFace = Euler::lmef(solid.get(),
        face->findHalfEdge(4), face->findHalfEdge(1), 2);
    _PolyhedralBoundedSolidEdge* edgeToKill =
        newFace->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getParentEdge();
    int edgeCount = solid->getEdgesList().size();

    // Action
    Euler::lkef(solid.get(), edgeToKill->getRightHalf(), edgeToKill->getLeftHalf());

    // Assert
    EXPECT_EQ(1, solid->getPolygonsList().size());
    EXPECT_EQ(edgeCount - 1, solid->getEdgesList().size());
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_faceWithBridgeEdge_when_lkemrKillsEdge_then_createsRing)
{
    // 1. Arrange
    SolidPtr solid(createPlanarFaceWithBridgeToHoleSeed());
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    int edgeCount = solid->getEdgesList().size();
    int loopCount = face->getBoundariesList().size();

    // Action
    Euler::lkemr(solid.get(), face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));

    // Assert
    EXPECT_EQ(edgeCount - 1, solid->getEdgesList().size());
    EXPECT_EQ(loopCount + 1, face->getBoundariesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_lkemrResult_when_lmekrConnectsLoops_then_restoresSingleLoop)
{
    // 1. Arrange
    SolidPtr solid(createPlanarFaceWithBridgeToHoleSeed());
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    Euler::lkemr(solid.get(), face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));
    int edgeCount = solid->getEdgesList().size();
    ASSERT_EQ(2, face->getBoundariesList().size());

    // Action
    Euler::lmekr(solid.get(), face->getBoundariesList().get(0)->getBoundaryStartHalfEdge(),
        face->getBoundariesList().get(1)->getBoundaryStartHalfEdge());

    // Assert
    EXPECT_EQ(edgeCount + 1, solid->getEdgesList().size());
    EXPECT_EQ(1, face->getBoundariesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_faceWithRing_when_lringmvReordersOuterLoop_then_keepsSameFace)
{
    // 1. Arrange
    SolidPtr solid(createPlanarFaceWithBridgeToHoleSeed());
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    Euler::lkemr(solid.get(), face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));
    _PolyhedralBoundedSolidLoop* ring = face->getBoundariesList().get(1);

    // Action
    bool movedToOuter = Euler::lringmv(solid.get(), ring, face, true);
    bool ringBecameOuter = face->getBoundariesList().get(0) == ring;
    bool movedBackToInner = Euler::lringmv(solid.get(), ring, face, false);

    // Assert
    EXPECT_TRUE(movedToOuter);
    EXPECT_TRUE(ringBecameOuter);
    EXPECT_TRUE(movedBackToInner);
    EXPECT_NE(ring, face->getBoundariesList().get(0));
    EXPECT_EQ(face, ring->getParentFace());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_faceWithRing_when_lringmvMovesLoopToAnotherFace_then_updatesOwnership)
{
    // 1. Arrange
    SolidPtr solid(createPlanarFaceWithBridgeToHoleSeed());
    _PolyhedralBoundedSolidFace* sourceFace = solid->findFace(1);
    _PolyhedralBoundedSolidFace* targetFace = solid->findFace(2);
    Euler::lkemr(solid.get(), sourceFace->findHalfEdge(1, 5),
        sourceFace->findHalfEdge(5, 1));
    _PolyhedralBoundedSolidLoop* ring = sourceFace->getBoundariesList().get(1);
    int sourceLoopCount = sourceFace->getBoundariesList().size();
    int targetLoopCount = targetFace->getBoundariesList().size();

    // Action
    bool result = Euler::lringmv(solid.get(), ring, targetFace, false);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(sourceLoopCount - 1, sourceFace->getBoundariesList().size());
    EXPECT_EQ(targetLoopCount + 1, targetFace->getBoundariesList().size());
    EXPECT_EQ(targetFace, ring->getParentFace());
    EXPECT_NE(ring, targetFace->getBoundariesList().get(0));
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_skeletalSolid_when_kvfs_then_clearsSolid)
{
    // 1. Arrange
    SolidPtr solid(createSkeletalSolid());

    // Action
    Euler::kvfs(solid.get());

    // Assert
    EXPECT_EQ(0, solid->getPolygonsList().size());
    EXPECT_EQ(0, solid->getEdgesList().size());
    EXPECT_EQ(0, solid->getVerticesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_skeletalSolid_when_smev_then_delegatesToRobustLmev)
{
    // 1. Arrange
    SolidPtr solid(createSkeletalSolid());

    // Action
    bool result = Euler::smev(solid.get(), 1, 1, 2, Vector3Dd(1.0, 0.0, 0.0));

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(1, solid->getPolygonsList().size());
    EXPECT_EQ(1, solid->getEdgesList().size());
    EXPECT_EQ(2, solid->getVerticesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_boxVertexNeighborhood_when_mev_then_splitsVertex)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    HalfEdgePair pair = firstDistinctHalfEdgesStartingAtSameVertex(solid.get());
    int vertexCount = solid->getVerticesList().size();
    int edgeCount = solid->getEdgesList().size();
    int newVertexId = solid->getMaxVertexId() + 1;

    // Action
    bool result = Euler::mev(solid.get(),
        pair.first->getParentLoop()->getParentFace()->getId(),
        pair.second->getParentLoop()->getParentFace()->getId(),
        pair.first->getStartingVertex()->getId(),
        pair.first->next()->getStartingVertex()->getId(),
        pair.second->next()->getStartingVertex()->getId(),
        newVertexId,
        pair.first->getStartingVertex()->getPosition());

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(vertexCount + 1, solid->getVerticesList().size());
    EXPECT_EQ(edgeCount + 1, solid->getEdgesList().size());
    EXPECT_NE(nullptr, solid->findVertex(newVertexId));
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_openWire_when_smef_then_closesLoop)
{
    // 1. Arrange
    SolidPtr solid = createThreeEdgeWire();

    // Action
    bool result = Euler::smef(solid.get(), 1, 4, 1, 2);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(2, solid->getPolygonsList().size());
    EXPECT_EQ(4, solid->getEdgesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_openWire_when_mef_then_closesLoop)
{
    // 1. Arrange
    SolidPtr solid = createThreeEdgeWire();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    _PolyhedralBoundedSolidHalfEdge* he1 = face->findHalfEdge(4);
    _PolyhedralBoundedSolidHalfEdge* he2 = face->findHalfEdge(1);

    // Action
    bool result = Euler::mef(solid.get(), 1, 1,
        he1->getStartingVertex()->getId(), he1->next()->getStartingVertex()->getId(),
        he2->getStartingVertex()->getId(), he2->next()->getStartingVertex()->getId(), 2);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(2, solid->getPolygonsList().size());
    EXPECT_EQ(4, solid->getEdgesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_faceWithBridgeEdge_when_kemr_then_createsRing)
{
    // 1. Arrange
    SolidPtr solid(createPlanarFaceWithBridgeToHoleSeed());
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    int loopCount = face->getBoundariesList().size();

    // Action
    bool result = Euler::kemr(solid.get(), 1, 1, 1, 5, 5, 1);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(loopCount + 1, face->getBoundariesList().size());
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_twoFaces_when_kfmrh_then_secondFaceBecomesInnerLoop)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    _PolyhedralBoundedSolidFace* face1 = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidFace* face2 = solid->getPolygonsList().get(1);
    int faceCount = solid->getPolygonsList().size();
    // C++ note: the retired second face does not keep its loops
    int loopCount = face1->getBoundariesList().size() + face2->getBoundariesList().size();

    // Action
    bool result = Euler::kfmrh(solid.get(), face1->getId(), face2->getId());

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(faceCount - 1, solid->getPolygonsList().size());
    EXPECT_EQ(loopCount, face1->getBoundariesList().size());
    EXPECT_EQ(nullptr, solid->findFace(face2->getId()));
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_boxNeighborhood_when_lmevThenLkev_then_restoresTopologicalIdentity)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    TopologicalSignature before(solid.get());
    HalfEdgePair pair = firstDistinctHalfEdgesStartingAtSameVertex(solid.get());
    int newVertexId = solid->getMaxVertexId() + 1;

    // Action
    Euler::lmev(solid.get(), pair.first, pair.second, newVertexId,
        pair.first->getStartingVertex()->getPosition());
    _PolyhedralBoundedSolidHalfEdge* newVertexHalfEdge =
        solid->findVertex(newVertexId)->getEmanatingHalfEdge();
    Euler::lkev(solid.get(), newVertexHalfEdge, newVertexHalfEdge->mirrorHalfEdge());

    // Assert
    EXPECT_TRUE(TopologicalSignature(solid.get()) == before);
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_openWire_when_lmefThenLkef_then_restoresTopologicalIdentity)
{
    // 1. Arrange
    SolidPtr solid = createThreeEdgeWire();
    TopologicalSignature before(solid.get());
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);

    // Action
    _PolyhedralBoundedSolidFace* newFace = Euler::lmef(solid.get(),
        face->findHalfEdge(4), face->findHalfEdge(1), 2);
    _PolyhedralBoundedSolidEdge* edgeToKill =
        newFace->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getParentEdge();
    Euler::lkef(solid.get(), edgeToKill->getRightHalf(), edgeToKill->getLeftHalf());

    // Assert
    EXPECT_TRUE(TopologicalSignature(solid.get()) == before);
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_faceWithBridge_when_lkemrThenLmekr_then_restoresTopologicalIdentity)
{
    // 1. Arrange
    SolidPtr solid(createPlanarFaceWithBridgeToHoleSeed());
    TopologicalSignature before(solid.get());
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);

    // Action
    Euler::lkemr(solid.get(), face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));
    Euler::lmekr(solid.get(), face->getBoundariesList().get(0)->getBoundaryStartHalfEdge(),
        face->getBoundariesList().get(1)->getBoundaryStartHalfEdge());

    // Assert
    EXPECT_TRUE(TopologicalSignature(solid.get()) == before);
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_twoFaces_when_lkfmrhThenLmfkrh_then_restoresTopologicalIdentity)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    TopologicalSignature before(solid.get());
    _PolyhedralBoundedSolidFace* face1 = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidFace* face2 = solid->getPolygonsList().get(1);
    int newFaceId = solid->getMaxFaceId() + 1;

    // Action
    Euler::lkfmrh(solid.get(), face1, face2);
    Euler::lmfkrh(solid.get(),
        face1->getBoundariesList().get(face1->getBoundariesList().size() - 1), newFaceId);

    // Assert
    EXPECT_TRUE(TopologicalSignature(solid.get()) == before);
    expectIntermediateValid(solid);
}

TEST(PolyhedralBoundedSolidEulerOperatorsTest, given_skeletalSolid_when_twoStrutsThenLmef_then_createsTriangularLaminaTopology)
{
    // 1. Arrange
    SolidPtr solid(createSkeletalSolid());
    _PolyhedralBoundedSolidHalfEdge* seed =
        solid->findFace(1)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();

    // Action
    Euler::lmev(solid.get(), seed, seed, 2, Vector3Dd(1.0, 0.0, 0.0));
    Euler::lmev(solid.get(), solid->findVertex(2)->getEmanatingHalfEdge(),
        solid->findVertex(2)->getEmanatingHalfEdge(), 3, Vector3Dd(0.0, 1.0, 0.0));
    Euler::lmef(solid.get(), solid->findFace(1)->findHalfEdge(3),
        solid->findFace(1)->findHalfEdge(1), 2);

    // Assert
    TopologicalSignature signature(solid.get());
    EXPECT_EQ(2, signature.faceCount);
    EXPECT_EQ(3, signature.edgeCount);
    EXPECT_EQ(3, signature.vertexCount);
    ASSERT_EQ(2, signature.loopHalfEdgeCounts.size());
    EXPECT_EQ(3, signature.loopHalfEdgeCounts.get(0));
    EXPECT_EQ(3, signature.loopHalfEdgeCounts.get(1));
    expectIntermediateValid(solid);
}
