#include <cstdio>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCompositeOracleFuzz.h"

/*
Ratchet gate over the seeded non-convex oracle fuzz: L, U, stepped and
genus-1 operands, rotated, scaled to 10^-3 and 10^3, and chains of three
operations, checked against the exact volume of `CompositeShapeOracle`.
Every family must keep at least its recorded number of correct,
strict-valid results. Raise a minimum when more cases are answered; never lower
one.

The three rotated families replay the same configurations at three
sizes, so their counts must stay equal: a difference means a tolerance that
does not follow the model scale.

Traceability: [MANT1988] Sec. 13.3 (volume as integral property) and
Ch. 15 (set operations).
C++ counterpart of Java's `BooleanCompositeOracleFuzzGateTest`.
*/
namespace {

typedef BooleanCompositeOracleFuzz Fuzz;

/**
Ratchet: raise only. In general position a non-manifold rejection
counts as a failure, and a wrong volume fails the test whatever the
ratchet says. Every family is complete.
*/
int minimumOk(Fuzz::Family family)
{
    switch ( family ) {
        case Fuzz::NON_CONVEX_AXIS_ALIGNED: return 72;
        case Fuzz::NON_CONVEX_ROTATED: return 72;
        case Fuzz::NON_CONVEX_ROTATED_SCALE_1E_MINUS_3: return 72;
        case Fuzz::NON_CONVEX_ROTATED_SCALE_1E_PLUS_3: return 72;
        case Fuzz::CHAINS: return 36;
        case Fuzz::NON_CONVEX_COPLANAR_BOTTOMS:
        default: return 72;
    }
}

class BooleanCompositeOracleFuzzGateTest :
    public ::testing::TestWithParam<Fuzz::Family>
{
};

}

TEST_P(BooleanCompositeOracleFuzzGateTest, SeededNonConvexOperandsCorrectCountDoesNotRegress) {
    // 1. Arrange
    Fuzz::Family family = GetParam();

    // Action
    Fuzz::FamilySummary summary = Fuzz::runFamily(family);
    printf("%s: %d / %d correct %s\n", Fuzz::familyName(family),
        summary.correct, summary.total, summary.byOutcomeText().c_str());
    for ( long i = 0; i < summary.failures.size(); i++ ) {
        printf("  %s\n", summary.failures.get(i).toString().c_str());
    }

    // Assert
    EXPECT_EQ(0, summary.byOutcome[Fuzz::WRONG_VOLUME])
        << "solids returned with a wrong volume in family "
        << Fuzz::familyName(family)
        << " (a silent error, whatever the ratchet says)";
    EXPECT_GE(summary.correct, minimumOk(family))
        << "correct results in family " << Fuzz::familyName(family)
        << " must not regress below the ratchet";
}

INSTANTIATE_TEST_SUITE_P(Families, BooleanCompositeOracleFuzzGateTest,
    ::testing::ValuesIn(BooleanCompositeOracleFuzz::FAMILIES),
    [](const ::testing::TestParamInfo<BooleanCompositeOracleFuzz::Family>& info) {
        return std::string(BooleanCompositeOracleFuzz::familyName(info.param));
    });
