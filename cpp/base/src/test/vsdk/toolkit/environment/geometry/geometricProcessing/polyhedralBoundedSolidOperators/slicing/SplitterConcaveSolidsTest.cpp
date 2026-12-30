#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/**
Splits of solids with a hole and with several arms: the section has nested
loops, or one side has several pieces ([MANT1988] Ch. 14, section 14.8).
C++ counterpart of Java's `SplitterConcaveSolidsTest`.
*/
static void release(java::ArrayList<PolyhedralBoundedSolid*>& solids)
{
    for ( int i = 0; i < solids.size(); i++ ) {
        delete solids.get(i);
    }
}

// The pieces are valid, as many as expected, with the volume expected
static void expectPieces(const java::ArrayList<PolyhedralBoundedSolid*>& pieces, int count, double volume)
{
    double total = 0;
    EXPECT_EQ(count, pieces.size());
    for ( int i = 0; i < pieces.size(); i++ ) {
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(pieces.get(i)));
        total += PolyhedralBoundedSolidVolumeOracle::solidVolume(pieces.get(i));
    }
    EXPECT_NEAR(volume, total, 1e-9);
}

static void expectSplit(PolyhedralBoundedSolid* solid, const InfinitePlane& plane, int countAbove,
    double fractionAbove, int countBelow)
{
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> above;
    java::ArrayList<PolyhedralBoundedSolid*> below;
    const double volume = PolyhedralBoundedSolidVolumeOracle::solidVolume(solid);

    // Action
    PolyhedralBoundedSolidModeler::split(solid, plane, above, below);

    // Assert
    expectPieces(above, countAbove, volume * fractionAbove);
    expectPieces(below, countBelow, volume * (1 - fractionAbove));
    release(above);
    release(below);
}

// A U: a base of 6 x 1 with two arms of 1 x 2
static Prism createU()
{
    java::ArrayList<Vector2Dd> base;
    base.add(Vector2Dd(0, 0));
    base.add(Vector2Dd(6, 0));
    base.add(Vector2Dd(6, 3));
    base.add(Vector2Dd(5, 3));
    base.add(Vector2Dd(5, 1));
    base.add(Vector2Dd(1, 1));
    base.add(Vector2Dd(1, 3));
    base.add(Vector2Dd(0, 3));
    return Prism(base, 2);
}

TEST(SplitterConcaveSolidsTest, given_aTube_when_splitAcrossItsAxis_then_eachPartIsATube)
{
    Tube tube(0.5, 1, 2);
    SolidPtr solid(tube.exportToPolyhedralBoundedSolid());

    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0.5)), 1, 0.75, 1);
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0, 0, -1), Vector3Dd(0, 0, 0.5)), 1, 0.25, 1);
}

TEST(SplitterConcaveSolidsTest, given_aTube_when_splitAlongItsAxis_then_theHalvesAreEqual)
{
    Tube tube(0.5, 1, 2);
    SolidPtr solid(tube.exportToPolyhedralBoundedSolid());

    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0.3, 0.7, 0).normalized(), Vector3Dd(0, 0, 0)), 1, 0.5, 1);
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 0)), 1, 0.5, 1);
}

TEST(SplitterConcaveSolidsTest, given_aU_when_itsArmsAreCut_then_theyAreShellsOfOneSolid)
{
    Prism prism = createU();
    SolidPtr solid(prism.exportToPolyhedralBoundedSolid());

    // The area of the U is 10, and each unit of an arm has 1
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0, 1, 0), Vector3Dd(0, 2, 0)), 1, 0.2, 1);
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0, -1, 0), Vector3Dd(0, 2, 0)), 1, 0.8, 1);
    // Along the inner side of the base
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(0, 1, 0), Vector3Dd(0, 1, 0)), 1, 0.4, 1);
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0)), 1, 0.7, 1);
    expectSplit(solid.get(), InfinitePlane(Vector3Dd(1, 0, 0), Vector3Dd(3, 0, 0)), 1, 0.5, 1);
}

TEST(SplitterConcaveSolidsTest, given_aSolidOfTwoShells_when_bothAreCut_then_theyStayTogetherOnEachSide)
{
    SolidPtr low(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 1, 1, 0, 0, 0));
    SolidPtr high(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 1, 1, 3, 0, 0.25));
    SolidPtr both(PolyhedralBoundedSolidModeler::setOp(low.get(), high.get(), PolyhedralBoundedSolidModeler::UNION));

    // Over the plane there are 0.4 of the first box and 0.65 of the second
    expectSplit(both.get(), InfinitePlane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, 0.1)), 1, 0.525, 1);
}

TEST(SplitterConcaveSolidsTest, given_aSector_when_described_then_theTextHasItsClassificationAndSituation)
{
    // 1. Arrange
    Tube tube(0.5, 1, 2);
    SolidPtr solid(tube.exportToPolyhedralBoundedSolid());
    _PolyhedralBoundedSolidSplitterSectorClassification sector;
    sector.setSector(solid->getPolygonsList().get(0)->getBoundariesList().get(0)->getBoundaryStartHalfEdge());

    // Action / Assert
    sector.setClassification(_PolyhedralBoundedSolidSectorClassification::ABOVE);
    sector.setSituation(_PolyhedralBoundedSolidSectorClassification::COPLANAR_FACE);
    sector.setWide(false);
    EXPECT_TRUE(sector.toString().contains(" ABOVE<COPLANAR_FACE>}"));
    sector.setClassification(_PolyhedralBoundedSolidSectorClassification::BELOW);
    sector.setSituation(_PolyhedralBoundedSolidSectorClassification::INPLANE_EDGE);
    EXPECT_TRUE(sector.toString().contains(" BELOW<INPLANE_EDGE>}"));
    sector.setClassification(_PolyhedralBoundedSolidSectorClassification::ON);
    sector.setSituation(_PolyhedralBoundedSolidSectorClassification::CROSSING_EDGE);
    sector.setWide(true);
    EXPECT_TRUE(sector.toString().contains(" ON (W) <CROSSING_EDGE>}"));
    sector.setClassification(99);
    sector.setSituation(_PolyhedralBoundedSolidSectorClassification::UNDEFINED);
    sector.setWide(false);
    EXPECT_TRUE(sector.toString().contains("<INVALID!><UNDEFINED>}"));
}
