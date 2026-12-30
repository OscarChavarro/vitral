#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/MatrixNxM.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/processing/LinearAlgebraEngine.h"

static const ComputeStrategy STRATEGIES[] = {NAIVE_COFACTOR_CPU, LU_CPU, GAUSS_CPU};

static MatrixNxM matrix2x2(double a, double b, double c, double d) {
    return MatrixNxM(2, 2).withVal(0, 0, a).withVal(0, 1, b).withVal(1, 0, c).withVal(1, 1, d);
}

TEST(LinearAlgebraEngineTest, InverseOfOneElementIsItsReciprocal) {
    // 1. Arrange
    const MatrixNxM four = MatrixNxM(1, 1).withVal(0, 0, 4);
    int k;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const MatrixNxM inverse = LinearAlgebraEngine::fromStrategy(STRATEGIES[k]).inverse(four);

        // Assert
        EXPECT_EQ(inverse.getVal(0, 0), 0.25);
    }
}

TEST(LinearAlgebraEngineTest, SingularMatrixHasNullDeterminantAndNoInverse) {
    // 1. Arrange
    const MatrixNxM singular = matrix2x2(1, 2, 2, 4);
    int k;

    for ( k = 0; k < 3; k++ ) {
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(STRATEGIES[k]);

        // Action
        const double determinant = engine.determinant(singular);

        // Assert
        EXPECT_EQ(determinant, 0.0);
        EXPECT_THROW(engine.inverse(singular), MatrixSingularException);
    }
}

// A small determinant or pivot does not make a matrix singular
TEST(LinearAlgebraEngineTest, DiagonalsOfAnyScaleAreNotSingular) {
    // 1. Arrange
    const MatrixNxM small = matrix2x2(1.0e-7, 0, 0, 1.0e-7);
    const MatrixNxM mixed = matrix2x2(1.0e-7, 0, 0, 1.0e7);
    int k;

    for ( k = 0; k < 3; k++ ) {
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(STRATEGIES[k]);

        // Action
        const double determinant = engine.determinant(mixed);
        const MatrixNxM smallInverse = engine.inverse(small);
        const MatrixNxM mixedInverse = engine.inverse(mixed);

        // Assert
        EXPECT_NEAR(determinant, 1.0, 1.0e-12);
        EXPECT_NEAR(smallInverse.getVal(0, 0), 1.0e7, 1.0e-6);
        EXPECT_NEAR(smallInverse.getVal(1, 1), 1.0e7, 1.0e-6);
        EXPECT_NEAR(mixedInverse.getVal(0, 0), 1.0e7, 1.0e-6);
        EXPECT_NEAR(mixedInverse.getVal(1, 1), 1.0e-7, 1.0e-18);
    }
}

// The cofactors of a singular matrix need the determinants of singular minors
TEST(LinearAlgebraEngineTest, CofactorsOfASingularMatrixExist) {
    // 1. Arrange
    const MatrixNxM diagonal = MatrixNxM(3, 3).withVal(2, 2, 0.0);

    // Action
    const MatrixNxM cofactors = diagonal.cofactors();

    // Assert
    EXPECT_EQ(cofactors.getVal(0, 0), 0.0);
    EXPECT_EQ(cofactors.getVal(2, 2), 1.0);
}

static MatrixNxM matrix(const std::vector<std::vector<double> > &values)
{
    MatrixNxM result((int)values.size(), (int)values[0].size());
    for ( size_t row = 0; row < values.size(); row++ ) {
        for ( size_t column = 0; column < values[row].size(); column++ ) {
            result = result.withVal((int)row, (int)column, values[row][column]);
        }
    }
    return result;
}

TEST(LinearAlgebraEngineTest, given_strategy_when_asked_then_itsNameIsKnown) {
    EXPECT_STREQ(NaiveCofactorCpuStrategy().id(), "naive-cofactor-cpu");
    EXPECT_STREQ(LuCpuStrategy().id(), "lu-cpu");
    EXPECT_STREQ(GaussCpuStrategy().id(), "gauss-cpu");
}

/**
A permutation needs a row exchange in each elimination step, and its
determinant is the parity of the exchanges.
*/
TEST(LinearAlgebraEngineTest, given_permutationMatrices_when_determinantAndInverse_then_parityAndTransposeAreObtained) {
    for ( const ComputeStrategy strategy : STRATEGIES ) {
        // 1. Arrange
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(strategy);
        const MatrixNxM cycleOfThree = matrix({{0, 1, 0}, {0, 0, 1}, {1, 0, 0}});
        const MatrixNxM cycleOfFour = matrix({
            {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}, {1, 0, 0, 0}});

        // Action
        const double even = engine.determinant(cycleOfThree);
        const double odd = engine.determinant(cycleOfFour);
        const MatrixNxM inverse = engine.inverse(cycleOfFour);

        // Assert
        EXPECT_NEAR(even, 1.0, 1.0e-12);
        EXPECT_NEAR(odd, -1.0, 1.0e-12);
        EXPECT_TRUE(inverse.epsilonEquals(cycleOfFour.transpose(), 1.0e-12));
    }
}

/**
The rows are in arithmetic progression, so the last one is a combination
of the others.
*/
TEST(LinearAlgebraEngineTest, given_singularMatrix_when_inverted_then_exceptionIsThrown) {
    for ( const ComputeStrategy strategy : STRATEGIES ) {
        // 1. Arrange
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(strategy);
        const MatrixNxM singular = matrix({{1, 2, 3}, {4, 5, 6}, {7, 8, 9}});

        // Action / Assert
        EXPECT_THROW(engine.inverse(singular), MatrixSingularException);
    }
}

TEST(LinearAlgebraEngineTest, given_invalidMatrix_when_used_then_itIsRejected) {
    for ( const ComputeStrategy strategy : STRATEGIES ) {
        // 1. Arrange
        const LinearAlgebraEngine engine = LinearAlgebraEngine::fromStrategy(strategy);
        const MatrixNxM rectangular(2, 3);

        // Action / Assert
        EXPECT_THROW(engine.determinant(rectangular), MatrixNotSquareException);
        EXPECT_THROW(engine.inverse(rectangular), MatrixNotSquareException);
    }
}

TEST(LinearAlgebraStrategiesConsistencyTest, given_sameMatrix_when_computingDeterminant_then_allStrategiesAgree) {
    // 1. Arrange
    const MatrixNxM original = matrix({{3.0, 2.0, -1.0}, {2.0, -2.0, 4.0}, {-1.0, 0.5, -1.0}});
    const double expected = LinearAlgebraEngine::fromStrategy(NAIVE_COFACTOR_CPU).determinant(original);

    for ( const ComputeStrategy strategy : STRATEGIES ) {
        // Action
        const double actual = LinearAlgebraEngine::fromStrategy(strategy).determinant(original);

        // Assert
        EXPECT_NEAR(actual, expected, 1.0e-9);
    }
}

TEST(LinearAlgebraStrategiesConsistencyTest, given_invertibleMatrix_when_computingInverse_then_allStrategiesProduceEquivalentResults) {
    // 1. Arrange
    const MatrixNxM original = matrix({{4.0, 7.0, 2.0}, {3.0, 6.0, 1.0}, {2.0, 5.0, 3.0}});
    const MatrixNxM expected = LinearAlgebraEngine::fromStrategy(NAIVE_COFACTOR_CPU).inverse(original);

    for ( const ComputeStrategy strategy : STRATEGIES ) {
        // Action
        const MatrixNxM actual = LinearAlgebraEngine::fromStrategy(strategy).inverse(original);

        // Assert
        EXPECT_TRUE(actual.epsilonEquals(expected, 1.0e-7));
        EXPECT_TRUE(original.multiply(actual).epsilonEquals(MatrixNxM(3, 3), 1.0e-6));
    }
}
