#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Euler operators with arguments which they can not use: the high level ones
// return false, and the solid stays as it was.
typedef PolyhedralBoundedSolidEulerOperators Operators;

static const int NONE = 999;

static _PolyhedralBoundedSolidHalfEdge *firstHalfEdge(PolyhedralBoundedSolid *solid, int face) {
    return solid->getPolygonsList().get(face)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
}

static void expectUnchangedBox(PolyhedralBoundedSolid *solid) {
    EXPECT_EQ(8, (int)solid->getVerticesList().size());
    EXPECT_EQ(12, (int)solid->getEdgesList().size());
    EXPECT_EQ(6, (int)solid->getPolygonsList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, EdgesOfTwoFacesAreRejected) {
    // 1. Arrange
    Box box(1, 2, 3);
    PolyhedralBoundedSolid *solid = box.exportToPolyhedralBoundedSolid();
    _PolyhedralBoundedSolidHalfEdge *first = firstHalfEdge(solid, 0);
    _PolyhedralBoundedSolidHalfEdge *other = firstHalfEdge(solid, 1);
    const int face1 = solid->getPolygonsList().get(0)->getId();
    const int face2 = solid->getPolygonsList().get(1)->getId();
    const int a = first->getStartingVertex()->getId(), b = first->next()->getStartingVertex()->getId();
    const int c = other->getStartingVertex()->getId(), d = other->next()->getStartingVertex()->getId();

    // Action
    const bool split = Operators::mef(solid, face1, face2, a, b, c, d, 100);
    const bool ring = Operators::kemr(solid, face1, face2, a, b, c, d);
    const bool merged = Operators::kfmrh(solid, face1, face1);

    // Assert
    EXPECT_FALSE(split);
    EXPECT_FALSE(ring);
    EXPECT_FALSE(merged);
    expectUnchangedBox(solid);
    delete solid;
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, UnknownFacesAndVerticesAreRejected) {
    // 1. Arrange
    Box box(1, 2, 3);
    PolyhedralBoundedSolid *solid = box.exportToPolyhedralBoundedSolid();
    _PolyhedralBoundedSolidHalfEdge *first = firstHalfEdge(solid, 0);
    const int face = solid->getPolygonsList().get(0)->getId();
    const int a = first->getStartingVertex()->getId(), b = first->next()->getStartingVertex()->getId();

    // Action / Assert
    EXPECT_FALSE(Operators::smev(solid, NONE, a, 100, Vector3Dd(0, 0, 0)));
    EXPECT_FALSE(Operators::smev(solid, face, NONE, 100, Vector3Dd(0, 0, 0)));
    EXPECT_FALSE(Operators::smef(solid, NONE, a, b, 100));
    EXPECT_FALSE(Operators::smef(solid, face, a, NONE, 100));
    EXPECT_FALSE(Operators::mef(solid, face, NONE, a, b, a, b, 100));
    EXPECT_FALSE(Operators::mef(solid, face, face, a, NONE, a, b, 100));
    EXPECT_FALSE(Operators::kemr(solid, NONE, face, a, b, b, a));
    EXPECT_FALSE(Operators::kfmrh(solid, face, NONE));
    expectUnchangedBox(solid);
    delete solid;
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, AValidSplitIsAccepted) {
    // 1. Arrange
    Box box(1, 2, 3);
    PolyhedralBoundedSolid *solid = box.exportToPolyhedralBoundedSolid();
    _PolyhedralBoundedSolidHalfEdge *first = firstHalfEdge(solid, 0);
    const int face = solid->getPolygonsList().get(0)->getId();

    // Action
    const bool split = Operators::smef(solid, face, first->getStartingVertex()->getId(),
        first->next()->next()->getStartingVertex()->getId(), 100);

    // Assert
    EXPECT_TRUE(split);
    EXPECT_EQ(7, (int)solid->getPolygonsList().size());
    delete solid;
}

// The cases of Java's `PolyhedralBoundedSolidEulerOperatorsRejectionTest` which
// the tests above do not cover, with its names.
namespace {

const Vector3Dd POINT(0, 0, 0);

struct RejectionBox {
    SolidPtr solid;
    _PolyhedralBoundedSolidHalfEdge *first;
    _PolyhedralBoundedSolidHalfEdge *other;
    // start1-end1 is an edge of the first face, and start2-end2 of the second one
    int face1, face2, start1, end1, start2, end2;

    RejectionBox()
        : solid(Box(1, 2, 3).exportToPolyhedralBoundedSolid()),
          first(firstHalfEdge(solid.get(), 0)),
          other(firstHalfEdge(solid.get(), 1)),
          face1(solid->getPolygonsList().get(0)->getId()),
          face2(solid->getPolygonsList().get(1)->getId()),
          start1(first->getStartingVertex()->getId()),
          end1(first->next()->getStartingVertex()->getId()),
          start2(other->getStartingVertex()->getId()),
          end2(other->next()->getStartingVertex()->getId())
    {
    }

    void expectUnchanged() {
        expectUnchangedBox(solid.get());
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid.get()));
    }
};

}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, given_unknownFacesOrVertices_when_mev_then_isRejected) {
    // 1. Arrange
    RejectionBox b;
    PolyhedralBoundedSolid *solid = b.solid.get();

    // Action / Assert
    EXPECT_FALSE(Operators::smev(solid, NONE, b.start1, 100, POINT));
    EXPECT_FALSE(Operators::smev(solid, b.face1, NONE, 100, POINT));
    EXPECT_FALSE(Operators::mev(solid, NONE, b.face2, b.start1, b.end1, b.end2, 100, POINT));
    EXPECT_FALSE(Operators::mev(solid, b.face1, NONE, b.start1, b.end1, b.end2, 100, POINT));
    EXPECT_FALSE(Operators::mev(solid, b.face1, b.face2, b.start1, NONE, b.end2, 100, POINT));
    EXPECT_FALSE(Operators::mev(solid, b.face1, b.face2, b.start1, b.end1, NONE, 100, POINT));
    b.expectUnchanged();
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, given_unknownFacesOrVertices_when_mef_then_isRejected) {
    // 1. Arrange
    RejectionBox b;
    PolyhedralBoundedSolid *solid = b.solid.get();

    // Action / Assert
    EXPECT_FALSE(Operators::smef(solid, NONE, b.start1, b.end1, 100));
    EXPECT_FALSE(Operators::smef(solid, b.face1, NONE, b.end1, 100));
    EXPECT_FALSE(Operators::smef(solid, b.face1, b.start1, NONE, 100));
    EXPECT_FALSE(Operators::mef(solid, NONE, b.face2, b.start1, b.end1, b.start2, b.end2, 100));
    EXPECT_FALSE(Operators::mef(solid, b.face1, NONE, b.start1, b.end1, b.start2, b.end2, 100));
    EXPECT_FALSE(Operators::mef(solid, b.face1, b.face2, b.start1, NONE, b.start2, b.end2, 100));
    EXPECT_FALSE(Operators::mef(solid, b.face1, b.face2, b.start1, b.end1, b.start2, NONE, 100));
    b.expectUnchanged();
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, given_anEdgeBetweenTwoFacesOrUnknownOnes_when_kemr_then_isRejected) {
    // 1. Arrange
    RejectionBox b;
    PolyhedralBoundedSolid *solid = b.solid.get();

    // Action / Assert
    EXPECT_FALSE(Operators::kemr(solid, b.face1, b.face2, b.start1, b.end1, b.start2, b.end2));
    EXPECT_FALSE(Operators::kemr(solid, b.face1, b.face1, b.start1, b.end1, b.start1, b.end1));
    EXPECT_FALSE(Operators::kemr(solid, NONE, b.face2, b.start1, b.end1, b.start2, b.end2));
    EXPECT_FALSE(Operators::kemr(solid, b.face1, NONE, b.start1, b.end1, b.start2, b.end2));
    EXPECT_FALSE(Operators::kemr(solid, b.face1, b.face2, b.start1, NONE, b.start2, b.end2));
    EXPECT_FALSE(Operators::kemr(solid, b.face1, b.face2, b.start1, b.end1, b.start2, NONE));
    EXPECT_FALSE(Operators::lkemr(solid, nullptr, b.first));
    b.expectUnchanged();
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, given_theSameFaceOrUnknownOnes_when_kfmrh_then_isRejected) {
    // 1. Arrange
    RejectionBox b;
    PolyhedralBoundedSolid *solid = b.solid.get();
    SolidPtr foreign(Box(1, 1, 1).exportToPolyhedralBoundedSolid());

    // Action / Assert
    EXPECT_FALSE(Operators::kfmrh(solid, b.face1, b.face1));
    EXPECT_FALSE(Operators::kfmrh(solid, NONE, b.face1));
    EXPECT_FALSE(Operators::kfmrh(solid, b.face1, NONE));
    EXPECT_FALSE(Operators::lkfmrh(solid, solid->getPolygonsList().get(0),
        foreign->getPolygonsList().get(0)));
    b.expectUnchanged();
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, given_unusableHalfEdges_when_theLowLevelOperatorsAreCalled_then_theSolidIsUnchanged) {
    // 1. Arrange
    RejectionBox b;
    PolyhedralBoundedSolid *solid = b.solid.get();

    // Action
    Operators::lmev(solid, nullptr, b.first, 100, POINT);
    Operators::lkev(solid, nullptr, b.first);
    Operators::lkev(solid, b.first, b.other);
    Operators::lkev(solid, b.first, b.first);
    _PolyhedralBoundedSolidFace *created = Operators::lmef(solid, nullptr, b.first, 100);
    _PolyhedralBoundedSolidFace *created2 = Operators::lmef(solid, b.first, nullptr, 100);

    // Assert
    EXPECT_EQ(nullptr, created);
    EXPECT_EQ(nullptr, created2);
    b.expectUnchanged();
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, given_halfEdgesOfOneFaceOrOfTwoEdges_when_lkef_then_itFailsWithoutChanges) {
    // 1. Arrange
    RejectionBox b;

    // Action / Assert
    EXPECT_THROW(Operators::lkef(b.solid.get(), b.first, b.first), VSDKFatalException);
    EXPECT_THROW(Operators::lkef(b.solid.get(), b.first, b.other), VSDKFatalException);
    b.expectUnchanged();
}
