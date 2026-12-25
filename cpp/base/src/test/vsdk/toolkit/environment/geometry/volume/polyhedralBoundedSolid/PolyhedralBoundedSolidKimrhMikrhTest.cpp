#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/*
Covers same-shell face/loop movement operators that convert faces to
interior rings and back.

Traceability: [MANT1988] Ch. 9.2.4 global manipulations and
Ch. 11.5 high-level Euler operator family, especially the KFMRH/MFKRH
same-shell case.
C++ counterpart of Java's `PolyhedralBoundedSolidKimrhMikrhTest`.
*/
typedef PolyhedralBoundedSolidEulerOperators Euler;

static SolidPtr createUnitBox()
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
}

TEST(PolyhedralBoundedSolidKimrhMikrhTest, given_boxSolid_when_lkimrh_then_faceIsRemovedAndItsLoopBecomesInnerLoop)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    _PolyhedralBoundedSolidFace* face1 = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidFace* face2 = solid->getPolygonsList().get(1);
    _PolyhedralBoundedSolidLoop* migratedLoop = face2->boundariesList.get(0);
    _PolyhedralBoundedSolidHalfEdge* migratedHalfEdge =
        migratedLoop->boundaryStartHalfEdge;
    int faceCountBefore = solid->getPolygonsList().size();
    int face1LoopsBefore = face1->boundariesList.size();
    int face2LoopsBefore = face2->boundariesList.size();
    int removedFaceId = face2->id;

    // Action
    Euler::lkimrh(solid.get(), face1, face2);

    // Assert
    EXPECT_EQ(faceCountBefore - 1, solid->getPolygonsList().size());
    EXPECT_EQ(nullptr, solid->findFace(removedFaceId));
    EXPECT_EQ(face1LoopsBefore + face2LoopsBefore, face1->boundariesList.size());
    EXPECT_EQ(face1, migratedHalfEdge->parentLoop->parentFace);
    EXPECT_NE(migratedLoop, migratedHalfEdge->parentLoop);
    EXPECT_TRUE(face1->boundariesList.contains(migratedHalfEdge->parentLoop));
}

TEST(PolyhedralBoundedSolidKimrhMikrhTest, given_faceWithInnerLoop_when_lmikrh_then_innerLoopBecomesNewFaceOuterLoop)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    _PolyhedralBoundedSolidFace* face1 = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidFace* face2 = solid->getPolygonsList().get(1);
    Euler::lkimrh(solid.get(), face1, face2);
    // C++ note: Java promotes the former loop of the second face, which it
    // keeps alive; here that loop is retired, so its replacement is used
    _PolyhedralBoundedSolidLoop* loopToPromote =
        face1->boundariesList.get(face1->boundariesList.size() - 1);
    int facesAfterLkimrh = solid->getPolygonsList().size();
    int newFaceId = solid->getMaxFaceId() + 1;

    // Action
    _PolyhedralBoundedSolidFace* newFace = Euler::lmikrh(solid.get(),
        loopToPromote, newFaceId);

    // Assert
    ASSERT_NE(nullptr, newFace);
    EXPECT_EQ(newFaceId, newFace->id);
    EXPECT_EQ(facesAfterLkimrh + 1, solid->getPolygonsList().size());
    EXPECT_EQ(newFace, loopToPromote->parentFace);
    ASSERT_EQ(1, newFace->boundariesList.size());
    EXPECT_EQ(loopToPromote, newFace->boundariesList.get(0));
    EXPECT_FALSE(face1->boundariesList.contains(loopToPromote));
}
