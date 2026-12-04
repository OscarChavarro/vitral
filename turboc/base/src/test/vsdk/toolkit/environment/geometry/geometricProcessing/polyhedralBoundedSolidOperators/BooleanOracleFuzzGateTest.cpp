// C++ port of Java's BooleanOracleFuzzGateTest (@Tag("slow"))
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanOracleFuzz.h"
#include "java/util/ArrayList.txx"

/**
Ratchet: raise only. Stage A (2026-11-16) measured 48/41/38/38/304/16;
the B-01 ring fix (Stage C) raised the three rotated families to 48 and
the coplanar family to 18. Stage D (vertex/face neighbourhood, witness
containment, face-contact union) raised coplanar to 48 and the grid to
306. The 14 grid unions touching only along an edge (B-04) are now
rejected as non-manifold, which counts as correct: grid 320.
*/
static int
minimumOk(BooleanOracleFuzz::Family family)
{
    static const int MINIMUM_OK[BooleanOracleFuzz::FAMILY_COUNT] = {
        48,   // AXIS_ALIGNED_GENERAL_POSITION
        48,   // B_ROTATED_ABOUT_Z
        48,   // B_ROTATED_ABOUT_RANDOM_AXIS
        48,   // RANDOM_AXIS_TRANSLATED_TO_1000
        320,  // INTEGER_GRID
        48 }; // COPLANAR_TOP_BOTTOM_ROTATED_45
    return MINIMUM_OK[(int)family];
}

/** Runs the family and prints its outcome */
static BooleanOracleFuzz::FamilySummary
runAndPrintFamily(BooleanOracleFuzz::Family family)
{
    BooleanOracleFuzz::FamilySummary summary =
        BooleanOracleFuzz::runFamily(family);
    long i;

    printf("%s: %d / %d correct %s\n", BooleanOracleFuzz::familyName(family),
        summary.correct, summary.total, summary.byOutcomeText().c_str());
    for ( i = 0; i < summary.failures.size(); i++ ) {
        printf("  %s\n", summary.failures.get(i).toString().c_str());
    }

    return summary;
}

/**
C++ port note: the Java test parameterized over the families is one case
per family.
*/
TEST(BooleanOracleFuzzGateTest, AXIS_ALIGNED_GENERAL_POSITION)
{
    VITRAL_SLOW_TEST();

    // 1. Arrange
    const BooleanOracleFuzz::Family family = BooleanOracleFuzz::AXIS_ALIGNED_GENERAL_POSITION;

    // Action
    const BooleanOracleFuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanOracleFuzzGateTest, B_ROTATED_ABOUT_Z)
{
    VITRAL_SLOW_TEST();

    // 1. Arrange
    const BooleanOracleFuzz::Family family = BooleanOracleFuzz::B_ROTATED_ABOUT_Z;

    // Action
    const BooleanOracleFuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanOracleFuzzGateTest, B_ROTATED_ABOUT_RANDOM_AXIS)
{
    VITRAL_SLOW_TEST();

    // 1. Arrange
    const BooleanOracleFuzz::Family family = BooleanOracleFuzz::B_ROTATED_ABOUT_RANDOM_AXIS;

    // Action
    const BooleanOracleFuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanOracleFuzzGateTest, RANDOM_AXIS_TRANSLATED_TO_1000)
{
    VITRAL_SLOW_TEST();

    // 1. Arrange
    const BooleanOracleFuzz::Family family = BooleanOracleFuzz::RANDOM_AXIS_TRANSLATED_TO_1000;

    // Action
    const BooleanOracleFuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanOracleFuzzGateTest, INTEGER_GRID)
{
    VITRAL_SLOW_TEST();

    // 1. Arrange
    const BooleanOracleFuzz::Family family = BooleanOracleFuzz::INTEGER_GRID;

    // Action
    const BooleanOracleFuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanOracleFuzzGateTest, COPLANAR_TOP_BOTTOM_ROTATED_45)
{
    VITRAL_SLOW_TEST();

    // 1. Arrange
    const BooleanOracleFuzz::Family family = BooleanOracleFuzz::COPLANAR_TOP_BOTTOM_ROTATED_45;

    // Action
    const BooleanOracleFuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

VITRAL_TEST_MAIN()
