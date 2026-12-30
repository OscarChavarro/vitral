#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/**
Set operations on operands which need a previous repair, or are empty.
C++ counterpart of Java's `SetOpUnusualOperandsTest`.
*/
static void expectVolume(double expected, PolyhedralBoundedSolid* a, PolyhedralBoundedSolid* b, int operation)
{
    SolidPtr result(PolyhedralBoundedSolidModeler::setOp(a, b, operation, false, true, true));
    EXPECT_NEAR(expected, PolyhedralBoundedSolidVolumeOracle::solidVolume(result.get()), 1e-9);
}

TEST(SetOpUnusualOperandsTest, given_anOperandWithARepeatedVertex_when_operated_then_itIsWelded)
{
    // 1. Arrange
    // An edge without length on a corner of the first box
    SolidPtr a(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
    SolidPtr b(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125));
    _PolyhedralBoundedSolidHalfEdge* he =
        a->getPolygonsList().get(2)->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    PolyhedralBoundedSolidEulerOperators::lmev(
        a.get(), he, he, a->getMaxVertexId() + 1, he->getStartingVertex()->getPosition());
    const double common = 0.5 * 0.75 * 0.875;

    // Action / Assert
    expectVolume(common, a.get(), b.get(), PolyhedralBoundedSolidModeler::INTERSECTION);
    expectVolume(2 - common, a.get(), b.get(), PolyhedralBoundedSolidModeler::UNION);
    expectVolume(1 - common, a.get(), b.get(), PolyhedralBoundedSolidModeler::SUBTRACT);
    EXPECT_EQ(9, a->getVerticesList().size());
}

TEST(SetOpUnusualOperandsTest, given_anEmptyOperand_when_operated_then_itIsTheEmptySet)
{
    // 1. Arrange
    SolidPtr box(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 2.0, 3.0, 0.0, 0.0, 0.0));
    SolidPtr empty(new PolyhedralBoundedSolid());

    // Action / Assert
    expectVolume(6, box.get(), empty.get(), PolyhedralBoundedSolidModeler::UNION);
    expectVolume(6, empty.get(), box.get(), PolyhedralBoundedSolidModeler::UNION);
    expectVolume(0, empty.get(), empty.get(), PolyhedralBoundedSolidModeler::UNION);
    expectVolume(0, box.get(), empty.get(), PolyhedralBoundedSolidModeler::INTERSECTION);
    expectVolume(0, empty.get(), box.get(), PolyhedralBoundedSolidModeler::INTERSECTION);
    expectVolume(6, box.get(), empty.get(), PolyhedralBoundedSolidModeler::SUBTRACT);
    expectVolume(0, empty.get(), box.get(), PolyhedralBoundedSolidModeler::SUBTRACT);
}

// A square prism whose corner (1, 1) is cut by a face narrower than the
// tolerance: its two vertices are one for the operation
TEST(SetOpUnusualOperandsTest, given_anOperandWithAFaceTooNarrow_when_operated_then_itsVerticesAreWelded)
{
    // 1. Arrange
    const double cut = 1e-11;
    java::ArrayList<Vector2Dd> base;
    base.add(Vector2Dd(0, 0));
    base.add(Vector2Dd(1, 0));
    base.add(Vector2Dd(1, 1 - cut));
    base.add(Vector2Dd(1 - cut, 1));
    base.add(Vector2Dd(0, 1));
    Prism prism(base, 2);
    SolidPtr a(prism.exportToPolyhedralBoundedSolid());
    SolidPtr b(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 3.0, 9.0, 1.0, 0.5, 0.0));

    // Action
    SolidPtr result(PolyhedralBoundedSolidModeler::setOp(
        a.get(), b.get(), PolyhedralBoundedSolidModeler::INTERSECTION, false, true, true));

    // Assert
    EXPECT_EQ(10, a->getVerticesList().size());
    EXPECT_EQ(8, result->getVerticesList().size());
    EXPECT_NEAR(1, PolyhedralBoundedSolidVolumeOracle::solidVolume(result.get()), 1e-9);
}

TEST(SetOpUnusualOperandsTest, given_crossingBoxes_when_theOperationIsUnknown_then_isRejected)
{
    // 1. Arrange
    SolidPtr a(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
    SolidPtr b(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125));

    // Action / Assert
    EXPECT_THROW(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(), 99), SolidOperationFailedException);
}
