// C++ port of Java's SetOpReentrancyTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"

typedef PolyhedralBoundedSolidVolumeOracle Oracle;
typedef PolyhedralBoundedSolidModeler Modeler;

/**
CROSS_PAIR A - B: the two pieces left of A touch along an edge, so the
result is rejected as non-manifold, by decision, after generate,
classify, connect and finish have all run. (This test used three
defects in turn as its failing boolean, a rotated non-convex pair, one
with coplanar bottoms and one inside the tolerance band; plan-stage11
fixed each of them. A rejection by decision does not go away.)
*/
static void
failingBoolean()
{
    ArrayList<PolyhedralBoundedSolid*> pair =
        CsgSampleCorpusFixtures::createPair(CROSS_PAIR);

    EXPECT_THROW(Modeler::setOp(pair.get(0), pair.get(1), Modeler::SUBTRACT),
        NonManifoldBooleanResultException);
    PolyhedralBoundedSolidTestFixtures::dispose(pair);
}

/** A rotated box pair, answered by the normal pipeline. */
static PolyhedralBoundedSolid*
unrelatedUnion()
{
    PolyhedralBoundedSolid* a = Oracle::OrientedBox(2, 2, 1,
        Oracle::translation(0, 0, 0)).toSolid();
    PolyhedralBoundedSolid* b = Oracle::OrientedBox(1, 1, 1,
        Oracle::translation(1.0, 0.1, 0.2)
            .multiply(Oracle::rotation(0.5, 0, 0, 1))).toSolid();
    PolyhedralBoundedSolid* result = Modeler::setOp(a, b, Modeler::UNION);

    delete a;
    delete b;
    return result;
}

TEST(SetOpReentrancyTest, given_failedBoolean_when_unrelatedBooleanFollows_then_sameResult)
{
    // 1. Arrange
    PolyhedralBoundedSolid* reference = unrelatedUnion();
    String expected =
        PolyhedralBoundedSolidTopologySummary::from(reference).toString();
    double expectedVolume = Oracle::solidVolume(reference);

    // Action
    failingBoolean();
    PolyhedralBoundedSolid* after = unrelatedUnion();

    const double volume = Oracle::solidVolume(after);

    // Assert
    EXPECT_TRUE(PolyhedralBoundedSolidTopologySummary::from(after)
        .toString().equals(expected));
<<<<<<< Updated upstream:turboc/base/src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpReentrancyTest.cpp
    EXPECT_NEAR(expectedVolume, volume, 1.0e-9);
=======
    EXPECT_NEAR(expectedVolume, Oracle::solidVolume(after), 1.0e-9);
>>>>>>> Stashed changes:turboc/base/src/test/set_op_reentrancy_tests.cpp
    delete reference;
    delete after;
}

VITRAL_TEST_MAIN()
