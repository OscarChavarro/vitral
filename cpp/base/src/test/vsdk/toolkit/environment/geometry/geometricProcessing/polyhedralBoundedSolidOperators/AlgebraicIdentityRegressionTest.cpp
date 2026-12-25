#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Regression guard for the algebraic identities of set-operations
([MANT1988] Ch. 15.1):
- Idempotence: A u A = A, A n A = A, A - A is empty.
- Absorption: A u (A n B) = A, A n (A u B) = A.
- Determinism of swapped-operand difference: running A - B twice on
  equivalent inputs returns equivalent topologies. MANT1988_15_2_LIMIT is not
  there: its difference is not a manifold and is rejected
  (PolyhedralBoundedSolidSetOperatorTest).
C++ counterpart of Java's `AlgebraicIdentityRegressionTest`.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidTestFixtures Fixtures;

SolidPair createPair(const java::String& corpusKey)
{
    if ( corpusKey.equals("MANT1986_2") ) {
        return SolidPair(Fixtures::createMant1986_2Pair());
    }
    if ( corpusKey.equals("MANT1988_15_2_LIMIT") ) {
        return SolidPair(Fixtures::createMant1988_15_2Pair(0));
    }
    if ( corpusKey.equals("MANT1988_6_13") ) {
        return SolidPair(Fixtures::createMant1988_6_13Pair());
    }
    throw java::IllegalArgumentException("Unsupported corpus");
}

SolidPtr createSolid(const java::String& corpusKey, int solidIndex)
{
    SolidPair pair = createPair(corpusKey);
    return std::move(solidIndex == 0 ? pair.first : pair.second);
}

SolidPtr setOp(const SolidPtr& a, const SolidPtr& b, int op)
{
    return SolidPtr(Modeler::setOp(a.get(), b.get(), op, false));
}

void expectSameBoundingBox(const SolidPtr& solid, const SolidPtr& baseline)
{
    std::unique_ptr<double[]> actual(solid->getMinMax());
    std::unique_ptr<double[]> expected(baseline->getMinMax());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(expected[i], actual[i], 1.0e-6) << "bound " << i;
    }
}

void expectIntermediateValid(const SolidPtr& solid)
{
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid.get(), false));
}

void expectSameSizes(const SolidPtr& first, const SolidPtr& second)
{
    EXPECT_EQ(first->getPolygonsList().size(), second->getPolygonsList().size());
    EXPECT_EQ(first->getEdgesList().size(), second->getEdgesList().size());
    EXPECT_EQ(first->getVerticesList().size(), second->getVerticesList().size());
}

void checkIdempotence(const java::String& corpusKey, int solidIndex)
{
    SCOPED_TRACE((corpusKey + " " + java::String::valueOf(solidIndex)).c_str());

    // 1. Arrange
    SolidPtr baseline = createSolid(corpusKey, solidIndex);
    SolidPtr left = createSolid(corpusKey, solidIndex);
    SolidPtr right = createSolid(corpusKey, solidIndex);

    // Action
    SolidPtr unionResult = setOp(left, right, Modeler::UNION);
    SolidPtr intersection = setOp(left, right, Modeler::INTERSECTION);
    SolidPtr difference = setOp(left, right, Modeler::SUBTRACT);

    // Assert
    expectIntermediateValid(unionResult);
    expectIntermediateValid(intersection);
    expectIntermediateValid(difference);
    expectSameBoundingBox(unionResult, baseline);
    expectSameBoundingBox(intersection, baseline);
    EXPECT_EQ(0, difference->getPolygonsList().size());
    EXPECT_EQ(0, difference->getEdgesList().size());
    EXPECT_EQ(0, difference->getVerticesList().size());
}

}

TEST(AlgebraicIdentityRegressionTest, given_cleanFixture_when_idempotentOperations_then_identitiesHold)
{
    for ( int i = 0; i < 2; i++ ) {
        checkIdempotence("MANT1986_2", i);
        checkIdempotence("MANT1988_15_2_LIMIT", i);
        checkIdempotence("MANT1988_6_13", i);
    }
}

TEST(AlgebraicIdentityRegressionTest, given_cleanFixturePair_when_differenceComputedTwice_then_determinism)
{
    const char* const corpus[] = { "MANT1986_2", "MANT1988_6_13" };
    for ( const char* key : corpus ) {
        SCOPED_TRACE(key);

        // 1. Arrange
        SolidPair pairA = createPair(key);
        SolidPair pairB = createPair(key);
        SolidPair pairC = createPair(key);
        SolidPair pairD = createPair(key);

        // Action
        SolidPtr abFirst = pairA.setOp(Modeler::SUBTRACT, true, false);
        SolidPtr abSecond = pairB.setOp(Modeler::SUBTRACT, true, false);
        SolidPtr baFirst = pairC.swappedSetOp(Modeler::SUBTRACT, true, false);
        SolidPtr baSecond = pairD.swappedSetOp(Modeler::SUBTRACT, true, false);

        // Assert
        expectSameSizes(abFirst, abSecond);
        expectSameSizes(baFirst, baSecond);
    }
}

TEST(AlgebraicIdentityRegressionTest, given_cleanFixturePair_when_absorptionIdentities_then_identitiesHold)
{
    // 1. Arrange
    SolidPair pair = createPair("MANT1986_2");
    SolidPtr baseline = createSolid("MANT1986_2", 0);

    // Action
    SolidPtr aIntersectionB = pair.setOp(Modeler::INTERSECTION);
    SolidPtr firstAbsorption = setOp(createSolid("MANT1986_2", 0),
        aIntersectionB, Modeler::UNION);
    SolidPtr aUnionB = pair.setOp(Modeler::UNION);
    SolidPtr secondAbsorption = setOp(createSolid("MANT1986_2", 0), aUnionB,
        Modeler::INTERSECTION);

    // Assert
    expectIntermediateValid(firstAbsorption);
    expectIntermediateValid(secondAbsorption);
    expectSameBoundingBox(firstAbsorption, baseline);
    expectSameBoundingBox(secondAbsorption, baseline);
}
