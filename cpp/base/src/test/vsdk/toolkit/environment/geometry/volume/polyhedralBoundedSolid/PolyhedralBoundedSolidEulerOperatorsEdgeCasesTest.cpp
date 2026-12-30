#include <algorithm>
#include <vector>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"

/*
Edge cases of the low-level Euler operators that the main operator suite
(PolyhedralBoundedSolidEulerOperatorsTest) does not reach: empty-loop special
cases, inverse round trips that are continued afterwards, and back-pointer
integrity (vertex -> emanating half-edge).

Traceability: [MANT1988] Ch. 11.2.2 (addhe/delhe special cases for the
edge-less half-edge of an empty loop), Programs 11.6-11.8, Problems 11.3 and
11.4, and the lkemr text of Section 11.3.4 ("the special cases that one or
both of the resulting loops are empty"). C++ counterpart of Java's
`PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest`.
*/
namespace {

typedef PolyhedralBoundedSolidEulerOperators Euler;

PolyhedralBoundedSolid* createSkeletalSolid()
{
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    Euler::mvfs(solid, Vector3Dd(0.0, 0.0, 0.0), 1, 1);
    return solid;
}

/**
Unit square lamina (faces 1 and 2, vertices 1..4) with a strut from vertex
1 to an interior vertex 5 inside face 1.
*/
PolyhedralBoundedSolid* createSquareLaminaWithStrut()
{
    PolyhedralBoundedSolid* solid = createSkeletalSolid();
    Euler::smev(solid, 1, 1, 2, Vector3Dd(1.0, 0.0, 0.0));
    Euler::smev(solid, 1, 2, 3, Vector3Dd(1.0, 1.0, 0.0));
    Euler::smev(solid, 1, 3, 4, Vector3Dd(0.0, 1.0, 0.0));
    Euler::lmef(solid, solid->findFace(1)->findHalfEdge(4),
        solid->findFace(1)->findHalfEdge(1), 2);
    Euler::lmev(solid, solid->findFace(1)->findHalfEdge(1),
        solid->findFace(1)->findHalfEdge(1), 5, Vector3Dd(0.25, 0.25, 0.0));
    return solid;
}

std::vector<int> loopSizes(_PolyhedralBoundedSolidFace* face)
{
    std::vector<int> sizes;
    int i;
    for ( i = 0; i < face->getBoundariesList().size(); i++ ) {
        sizes.push_back(face->getBoundariesList().get(i)->getHalfEdgesList().size());
    }
    return sizes;
}

/**
Lists every vertex whose emanating half-edge is null, does not start at the
vertex, or is no longer a member of its parent loop.
*/
java::String describeBrokenEmanatingReferences(PolyhedralBoundedSolid* solid)
{
    java::String report;
    int i;

    for ( i = 0; i < solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* vertex = solid->getVerticesList().get(i);
        _PolyhedralBoundedSolidHalfEdge* he = vertex->getEmanatingHalfEdge();

        if ( he == nullptr ) {
            report += java::String(" v") + java::String::valueOf(vertex->getId()) +
                ":null";
            continue;
        }
        if ( he->getStartingVertex() != vertex ) {
            report += java::String(" v") + java::String::valueOf(vertex->getId()) +
                ":wrongStart";
        }
        if ( he->getParentLoop() == nullptr ||
             !he->getParentLoop()->getHalfEdgesList().locateWindowAtElem(he) ) {
            report += java::String(" v") + java::String::valueOf(vertex->getId()) +
                ":notInLoop";
        }
    }
    return report;
}

}

/*
mvfs -> lmev (strut) -> lkev returns to the skeletal solid, and the next
lmev on the same vertex yields a two-half-edge loop whose next() chain
visits both half-edges.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, StrutKilledBackToSkeletonNewStrutIsAddedLoopTraversalVisitsBothHalfEdges) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createSkeletalSolid();
    _PolyhedralBoundedSolidLoop* loop =
        solid->findFace(1)->getBoundariesList().get(0);

    // Action
    Euler::smev(solid, 1, 1, 2, Vector3Dd(1.0, 0.0, 0.0));
    _PolyhedralBoundedSolidHalfEdge* back = loop->halfEdgeVertices(2, 1);
    Euler::lkev(solid, back, back->mirrorHalfEdge());
    Euler::smev(solid, 1, 1, 3, Vector3Dd(0.0, 1.0, 0.0));

    // Assert
    ASSERT_EQ(2, loop->getHalfEdgesList().size());
    _PolyhedralBoundedSolidHalfEdge* first = loop->getHalfEdgesList().get(0);
    _PolyhedralBoundedSolidHalfEdge* second = loop->getHalfEdgesList().get(1);
    EXPECT_EQ(second, first->next());
    EXPECT_EQ(first, second->next());
    EXPECT_EQ(second, first->previous());
    EXPECT_EQ(first, second->previous());
    delete solid;
}

/*
The lkemr documentation (after [MANT1988] Sec. 11.3.4) says the arguments
can be swapped to choose which component stays as the outer loop. With
the arguments swapped so that the outer component collapses to a single
vertex, the operator leaves an empty (edge-less) loop.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, StrutInsideFaceLkemrArgumentsAreSwappedOuterLoopBecomesLoneVertex) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createSquareLaminaWithStrut();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    int edgeCount = solid->getEdgesList().size();

    // Action / Assert
    EXPECT_NO_THROW(Euler::lkemr(solid, face->findHalfEdge(5, 1),
        face->findHalfEdge(1, 5)));

    // Assert
    EXPECT_EQ(edgeCount - 1, solid->getEdgesList().size());
    EXPECT_EQ(2, face->getBoundariesList().size());

    // Action
    std::vector<int> sizes = loopSizes(face);
    std::sort(sizes.begin(), sizes.end());

    // Assert
    EXPECT_EQ(std::vector<int>({1, 4}), sizes);
    delete solid;
}

/*
lkemr -> lmekr is an identity on the vertex back-pointers, also for the
vertex of a single-vertex ring. With a null emanating half-edge there, any
later pass that treats "null emanating half-edge" as "orphan vertex" (e.g.
`remakeEmanatingHalfedgesReferences`) would delete a live vertex.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, LoneVertexRingLmekrReconnectsItEveryVertexHasALiveEmanatingHalfEdge) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createSquareLaminaWithStrut();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);

    // Action
    Euler::lkemr(solid, face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));
    Euler::lmekr(solid,
        face->getBoundariesList().get(0)->halfEdgeVertices(1, 2),
        face->getBoundariesList().get(1)->getBoundaryStartHalfEdge());

    // Assert
    EXPECT_EQ(1, face->getBoundariesList().size());

    // Action
    const java::String brokenReferences = describeBrokenEmanatingReferences(solid);

    // Assert
    EXPECT_STREQ("", brokenReferences.c_str());
    delete solid;
}

/*
lmef(he, he) creates a "circular" face with one edge (Program 11.7): one
new half-edge goes to the loop of the new face and the other to the old
loop.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, SameHalfEdgeTwiceLmefNewFaceOwnsASingleSelfLoopEdge) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createSquareLaminaWithStrut();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    _PolyhedralBoundedSolidHalfEdge* he = face->findHalfEdge(2);
    int oldLoopSize = face->getBoundariesList().get(0)->getHalfEdgesList().size();

    // Action
    _PolyhedralBoundedSolidFace* newFace = Euler::lmef(solid, he, he, 9);

    // Assert
    ASSERT_NE(nullptr, newFace);
    _PolyhedralBoundedSolidLoop* newLoop = newFace->getBoundariesList().get(0);
    EXPECT_EQ(1, newLoop->getHalfEdgesList().size());
    EXPECT_EQ(newLoop, newLoop->getBoundaryStartHalfEdge()->getParentLoop());
    EXPECT_EQ(oldLoopSize + 1,
        face->getBoundariesList().get(0)->getHalfEdgesList().size());
    delete solid;
}

/*
After lkev removes a strut from a box face, the surviving vertex has an
emanating half-edge that is a member of its loop.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, BoxWithStrutLkevRemovesStrutEveryVertexHasALiveEmanatingHalfEdge) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = PolyhedralBoundedSolidTestFixtures
        ::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* he =
        face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    int baseVertexId = he->getStartingVertex()->getId();

    // Action
    Euler::lmev(solid, he, he, 99, Vector3Dd(0.0, 0.0, -0.5));
    const java::String brokenReferences1 = describeBrokenEmanatingReferences(solid);
    Euler::lkev(solid, face->findHalfEdge(99, baseVertexId),
        face->findHalfEdge(baseVertexId, 99));

    // Assert
    EXPECT_STREQ("", brokenReferences1.c_str());
    EXPECT_EQ(8, solid->getVerticesList().size());
    EXPECT_EQ(12, solid->getEdgesList().size());

    // Action
    const java::String brokenReferences2 = describeBrokenEmanatingReferences(solid);

    // Assert
    EXPECT_STREQ("", brokenReferences2.c_str());
    delete solid;
}

/*
lmef checks its precondition he1.parentLoop == he2.parentLoop ([MANT1988]
Sec. 11.3.3). Half-edges from two different faces are rejected. A rejected
call must leave the solid untouched.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, HalfEdgesFromDifferentLoopsLmefOperationIsRejectedWithoutSideEffects) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = PolyhedralBoundedSolidTestFixtures
        ::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
    _PolyhedralBoundedSolidHalfEdge* he1 = solid->getPolygonsList().get(0)
        ->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidHalfEdge* he2 = solid->getPolygonsList().get(1)
        ->getBoundariesList().get(0)->getBoundaryStartHalfEdge();

    // Action
    _PolyhedralBoundedSolidFace* newFace = Euler::lmef(solid, he1, he2, 50);

    // Assert
    EXPECT_EQ(nullptr, newFace);
    EXPECT_EQ(6, solid->getPolygonsList().size());
    EXPECT_EQ(12, solid->getEdgesList().size());

    // Action
    const bool intermediatelyValid = PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid, false);

    // Assert
    EXPECT_TRUE(intermediatelyValid);
    delete solid;
}

/*
Control case: the documented default orientation of lkemr, where the ring
collapses to a single vertex.
*/
TEST(PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest, StrutInsideFaceLkemrRingIsALoneVertexWithoutEdge) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createSquareLaminaWithStrut();
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);

    // Action
    Euler::lkemr(solid, face->findHalfEdge(1, 5), face->findHalfEdge(5, 1));

    // Assert
    ASSERT_EQ(2, face->getBoundariesList().size());
    _PolyhedralBoundedSolidLoop* ring = face->getBoundariesList().get(1);
    EXPECT_EQ(1, ring->getHalfEdgesList().size());
    EXPECT_EQ(nullptr, ring->getBoundaryStartHalfEdge()->getParentEdge());
    EXPECT_EQ(5, ring->getBoundaryStartHalfEdge()->getStartingVertex()->getId());
    delete solid;
}
