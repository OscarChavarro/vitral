#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Set operations on the pairs of solids with many simultaneous contacts of
`BooleanContactPairs`, compared with their exact volume.

Traceability: [MANT1988] Ch. 15 (set operations), Sec. 13.3 (volume as
integral property).
C++ counterpart of Java's `BooleanContactPairsOracleTest`.
*/
typedef PolyhedralBoundedSolidVolumeOracle Oracle;

/** Bound of the area of the faces that nearly coincide in a pair. */
static const double CONTACT_AREA = 4;

/** C++ port note: the Java test parameterized over the pairs is a loop. */
TEST(BooleanContactPairsOracleTest, ResultIsValidAndHasTheExactVolume)
{
    int k;

    for ( k = 0; k < BooleanContactPairs::COUNT; k++ ) {
        // 1. Arrange
        BooleanContactPairs::Pair pair = BooleanContactPairs::get(k);
#ifdef VSDK_WITHOUT_EXCEPTIONS
        if ( pair.insideToleranceBand ) {
            // It can need a second attempt, which is made after a failure
            continue;
        }
#endif
        PolyhedralBoundedSolid* solidA = pair.shapeA.toSolid();
        PolyhedralBoundedSolid* solidB = pair.shapeB.toSolid();
        // Faces closer than the tolerance are one face for the kernel, which
        // changes the volume by the area of the contact times the distance
        double tolerance = !pair.insideToleranceBand ? 1e-9 : CONTACT_AREA *
            PolyhedralBoundedSolidNumericPolicy::forSolids(solidA, solidB)
                .bigEpsilon();

        // Action
        PolyhedralBoundedSolid* result = pair.apply(solidA, solidB);

        // Assert
        printf("%s\n", pair.name.c_str());
        EXPECT_NEAR(pair.shapeA.volume(), Oracle::solidVolume(solidA), 1e-9);
        EXPECT_NEAR(pair.shapeB.volume(), Oracle::solidVolume(solidB), 1e-9);
        EXPECT_NEAR(pair.expectedVolume(), Oracle::solidVolume(result),
            tolerance);
        EXPECT_TRUE(PolyhedralBoundedSolidModeler::isEmptyResult(result) ||
            PolyhedralBoundedSolidValidationEngine::validateStrict(result));
        delete result;
        delete solidA;
        delete solidB;
    }
}

VITRAL_TEST_MAIN()
