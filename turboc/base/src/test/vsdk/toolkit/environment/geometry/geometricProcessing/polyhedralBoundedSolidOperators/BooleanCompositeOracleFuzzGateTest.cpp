// C++ port of Java's BooleanCompositeOracleFuzzGateTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCompositeOracleFuzz.h"
#include "java/util/ArrayList.txx"

typedef BooleanCompositeOracleFuzz Fuzz;

/**
Ratchet: raise only. In general position a non-manifold rejection
counts as a failure, and a wrong volume fails the test whatever the
ratchet says. Every family is complete.
*/
static int
minimumOk(Fuzz::Family family)
{
    static const int MINIMUM_OK[Fuzz::FAMILY_COUNT] = {
        72,   // NON_CONVEX_AXIS_ALIGNED
        72,   // NON_CONVEX_ROTATED
        72,   // NON_CONVEX_ROTATED_SCALE_1E_MINUS_3
        72,   // NON_CONVEX_ROTATED_SCALE_1E_PLUS_3
        36,   // CHAINS
        72 }; // NON_CONVEX_COPLANAR_BOTTOMS
    return MINIMUM_OK[(int)family];
}

/** Runs the family and prints its outcome */
static Fuzz::FamilySummary
runAndPrintFamily(Fuzz::Family family)
{
    Fuzz::FamilySummary summary = Fuzz::runFamily(family);
    long i;

    printf("%s: %d / %d correct %s\n", Fuzz::familyName(family),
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
TEST(BooleanCompositeOracleFuzzGateTest, NON_CONVEX_AXIS_ALIGNED)
{
    // 1. Arrange
    const Fuzz::Family family = Fuzz::NON_CONVEX_AXIS_ALIGNED;

    // Action
    const Fuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // solids returned with a wrong volume in the family (a silent error,
    // whatever the ratchet says)
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME]);
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanCompositeOracleFuzzGateTest, NON_CONVEX_ROTATED)
{
    // 1. Arrange
    const Fuzz::Family family = Fuzz::NON_CONVEX_ROTATED;

    // Action
    const Fuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // solids returned with a wrong volume in the family (a silent error,
    // whatever the ratchet says)
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME]);
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanCompositeOracleFuzzGateTest, NON_CONVEX_ROTATED_SCALE_1E_MINUS_3)
{
    // 1. Arrange
    const Fuzz::Family family = Fuzz::NON_CONVEX_ROTATED_SCALE_1E_MINUS_3;

    // Action
    const Fuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // solids returned with a wrong volume in the family (a silent error,
    // whatever the ratchet says)
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME]);
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanCompositeOracleFuzzGateTest, NON_CONVEX_ROTATED_SCALE_1E_PLUS_3)
{
    // 1. Arrange
    const Fuzz::Family family = Fuzz::NON_CONVEX_ROTATED_SCALE_1E_PLUS_3;

    // Action
    const Fuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // solids returned with a wrong volume in the family (a silent error,
    // whatever the ratchet says)
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME]);
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanCompositeOracleFuzzGateTest, CHAINS)
{
    // 1. Arrange
    const Fuzz::Family family = Fuzz::CHAINS;

    // Action
    const Fuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // solids returned with a wrong volume in the family (a silent error,
    // whatever the ratchet says)
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME]);
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

TEST(BooleanCompositeOracleFuzzGateTest, NON_CONVEX_COPLANAR_BOTTOMS)
{
    // 1. Arrange
    const Fuzz::Family family = Fuzz::NON_CONVEX_COPLANAR_BOTTOMS;

    // Action
    const Fuzz::FamilySummary summary = runAndPrintFamily(family);

    // Assert
    // solids returned with a wrong volume in the family (a silent error,
    // whatever the ratchet says)
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME]);
    // correct results in the family must not regress below the ratchet
    EXPECT_GE(summary.correct, minimumOk(family));
}

VITRAL_TEST_MAIN()
