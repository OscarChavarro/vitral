#include <cstdio>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanVolumeIdentityFuzz.h"

/*
Gate over `BooleanVolumeIdentityFuzz`: prisms of N sides and star prisms
in general position, checked with the volume identities of the four
operations.

Two conditions per family:
- No silent error, ever: a returned set of results that breaks an
  identity, or an intersection outside [0, min(|A|, |B|)], fails the
  test whatever the ratchet says.
- Ratchet on the count of correct cases: raise it, never lower it.

Traceability: [MANT1988] Sec. 13.3 (volume) and Ch. 15.
C++ counterpart of Java's `BooleanVolumeIdentityFuzzGateTest`.
*/
namespace {

typedef BooleanVolumeIdentityFuzz Fuzz;

/** Every family is complete. */
int minimumOk(Fuzz::Family family)
{
    switch ( family ) {
        case Fuzz::CONVEX_PRISMS: return 16;
        case Fuzz::STAR_AND_CONVEX: return 16;
        case Fuzz::STAR_PRISMS:
        default: return 16;
    }
}

class BooleanVolumeIdentityFuzzGateTest :
    public ::testing::TestWithParam<Fuzz::Family>
{
};

}

TEST_P(BooleanVolumeIdentityFuzzGateTest, SeededPrismsFourOperationsVolumeIdentitiesHold) {
    // 1. Arrange
    Fuzz::Family family = GetParam();

    // Action
    Fuzz::Summary summary = Fuzz::runFamily(family);
    printf("%s: %d / %d %s\n", Fuzz::familyName(family), summary.correct,
        summary.total, summary.byOutcomeText().c_str());
    for ( long i = 0; i < summary.failures.size(); i++ ) {
        printf("  %s\n", summary.failures.get(i).c_str());
    }

    // Assert
    EXPECT_FALSE(summary.byOutcome.containsKey("IDENTITY") ||
        summary.byOutcome.containsKey("RANGE") ||
        summary.byOutcome.containsKey("OPERAND"))
        << "results that break a volume identity are silent errors";
    EXPECT_GE(summary.correct, minimumOk(family))
        << "correct cases in family " << Fuzz::familyName(family);
}

INSTANTIATE_TEST_SUITE_P(Families, BooleanVolumeIdentityFuzzGateTest,
    ::testing::ValuesIn(BooleanVolumeIdentityFuzz::FAMILIES),
    [](const ::testing::TestParamInfo<BooleanVolumeIdentityFuzz::Family>& info) {
        return std::string(BooleanVolumeIdentityFuzz::familyName(info.param));
    });
