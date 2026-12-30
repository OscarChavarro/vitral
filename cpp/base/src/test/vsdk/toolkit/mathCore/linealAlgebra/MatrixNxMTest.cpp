#include <string>
#include <memory>
#include <vector>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Runnable.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/MatrixNxM.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"

TEST(MatrixNxMTest, DeterminantInverse) {
    // 1. Arrange
    MatrixNxM m = MatrixNxM(2,2).withVal(0,0,4).withVal(0,1,7).withVal(1,0,2).withVal(1,1,6);

    // Action
    const double determinant = m.determinant();
    const MatrixNxM product = m.multiply(m.inverse());

    // Assert
    EXPECT_NEAR(determinant, 10.0, 1e-9);
    EXPECT_TRUE(product.epsilonEquals(MatrixNxM(2,2), 1e-8));
}

TEST(MatrixNxMTest, Exceptions) {
    // Action / Assert
    EXPECT_THROW(MatrixNxM(0,2), MatrixDimensionMismatchException);
    EXPECT_THROW(MatrixNxM(2,3).determinant(), MatrixNotSquareException);
    EXPECT_THROW(MatrixNxM(1,1).buildMinor(0,0), MatrixDimensionMismatchException);
}

TEST(MatrixNxMTest, given_squareMatrix_when_computingDeterminantAndInverse_then_resultsAreConsistent) {
    // 1. Arrange
    MatrixNxM matrix = MatrixNxM(2, 2)
        .withVal(0, 0, 4.0)
        .withVal(0, 1, 7.0)
        .withVal(1, 0, 2.0)
        .withVal(1, 1, 6.0);

    // Action
    double determinant = matrix.determinant();
    MatrixNxM inverse = matrix.inverse();
    MatrixNxM identity = matrix.multiply(inverse);

    // Assert
    EXPECT_NEAR(determinant, 10.0, 1.0e-9);
    EXPECT_TRUE(identity.epsilonEquals(MatrixNxM(2, 2), 1.0e-8));
}

TEST(MatrixNxMTest, given_knownMatrices_when_determinant_then_matchesExpected) {
    MatrixNxM m1 = MatrixNxM(1, 1).withVal(0, 0, 3.5);
    MatrixNxM m2 = MatrixNxM(2, 2)
        .withVal(0, 0, 1.0).withVal(0, 1, 2.0)
        .withVal(1, 0, 3.0).withVal(1, 1, 4.0);
    MatrixNxM m3 = MatrixNxM(3, 3)
        .withVal(0, 0, 6.0).withVal(0, 1, 1.0).withVal(0, 2, 1.0)
        .withVal(1, 0, 4.0).withVal(1, 1, -2.0).withVal(1, 2, 5.0)
        .withVal(2, 0, 2.0).withVal(2, 1, 8.0).withVal(2, 2, 7.0);
    struct Case {
        MatrixNxM matrix;
        double expected;
    };
    const Case cases[] = {
        {m1, 3.5},
        {m2, -2.0},
        {m3, -306.0}};
    for ( const Case &testCase : cases ) {
        const MatrixNxM matrix = testCase.matrix;
        const double expected = testCase.expected;
        // Action
        double determinant = matrix.determinant();

        // Assert
        EXPECT_NEAR(determinant, expected, 1.0e-9);
    }
}

TEST(MatrixNxMTest, given_invalidOperations_when_executing_then_throwsTypedExceptions) {
    // 1. Arrange
    const MatrixNxM twoByThree(2, 3);
    const MatrixNxM twoByTwo(2, 2);
    const MatrixNxM oneByOne(1, 1);
    const MatrixNxM singular = MatrixNxM(2, 2)
        .withVal(0, 0, 1.0).withVal(0, 1, 2.0)
        .withVal(1, 0, 2.0).withVal(1, 1, 4.0);

    // Action / Assert
    EXPECT_THROW(twoByThree.multiply(twoByTwo), MatrixDimensionMismatchException);
    EXPECT_THROW(oneByOne.buildMinor(0, 0), MatrixDimensionMismatchException);
    EXPECT_THROW(twoByThree.determinant(), MatrixNotSquareException);
    EXPECT_THROW(singular.inverse(), MatrixSingularException);
    EXPECT_THROW(twoByTwo.getVal(5, 0), MatrixIndexOutOfBoundsException);
    EXPECT_THROW(MatrixNxM(0, 2), MatrixDimensionMismatchException);
}

TEST(MatrixNxMTest, given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance) {
    // 1. Arrange
    MatrixNxM a = MatrixNxM(2, 2);
    MatrixNxM b = a.withVal(1, 0, 1.0e-7);
    MatrixNxM c = MatrixNxM(3, 3);

    // Action
    bool isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
    bool isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);
    bool isThirdWithinTolerance = a.epsilonEquals(c, 1.0e-6);

    // Assert
    EXPECT_TRUE(isFirstWithinTolerance);
    EXPECT_FALSE(isSecondWithinTolerance);
    EXPECT_FALSE(isThirdWithinTolerance);

    // Action / Assert
    EXPECT_THROW(a.epsilonEquals(b, -1.0), java::IllegalArgumentException);
}

static MatrixNxM matrix(const std::vector<std::vector<double>> &values)
{
    MatrixNxM result = MatrixNxM(values.size(), values[0].size());
    for ( int row = 0; row < values.size(); row++ ) {
        for ( int column = 0; column < values[0].size(); column++ ) {
            result = result.withVal(row, column, values[row][column]);
        }
    }
    return result;
}

TEST(MatrixNxMTest, given_rectangularMatrix_when_transposed_then_rowsBecomeColumns) {
    // 1. Arrange
    const MatrixNxM original = matrix({{1, 2, 3}, {4, 5, 6}});

    // Action
    const MatrixNxM transposed = original.transpose();

    // Assert
    EXPECT_EQ(transposed, matrix({{1, 4}, {2, 5}, {3, 6}}));
    EXPECT_EQ(transposed.transpose(), original);
}

TEST(MatrixNxMTest, given_squareMatrix_when_cofactors_then_theyMatchHandComputationAndTheLaplaceExpansion) {
    // 1. Arrange
    const MatrixNxM original = matrix({{2, 0, 1}, {1, 3, 2}, {1, 1, 1}});
    const MatrixNxM expected = matrix({{1, 1, -2}, {1, 1, -2}, {-3, -3, 6}});

    // Action
    const MatrixNxM cofactors = original.cofactors();
    const MatrixNxM product = original.multiply(cofactors.transpose());

    // Assert
    // The determinant is zero: M * adj(M) = det(M) * I vanishes
    EXPECT_TRUE(cofactors.epsilonEquals(expected));
    EXPECT_TRUE(product.epsilonEquals(MatrixNxM(3, 3).multiply(0.0)));
    EXPECT_EQ(original.determinant(), 0.0);
}

TEST(MatrixNxMTest, given_matrix_when_buildMinor_then_chosenRowAndColumnAreRemoved) {
    // 1. Arrange
    MatrixNxM original =
        matrix({{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}});

    // Action
    const MatrixNxM minor = original.buildMinor(1, 2);

    // Assert
    EXPECT_EQ(minor, matrix({{1, 2, 4}, {9, 10, 12}}));
}

TEST(MatrixNxMTest, given_matrixWithASingleRowOrColumn_when_buildMinor_then_itIsRejected) {
    struct Case {
        int rows;
        int columns;
    };
    const Case cases[] = {
        {2, 1},
        {1, 2},
        {1, 1}};
    for ( const Case &testCase : cases ) {
        const int rows = testCase.rows;
        const int columns = testCase.columns;
        // 1. Arrange
        MatrixNxM original = MatrixNxM(rows, columns);

        // Action / Assert
        EXPECT_THROW(original.buildMinor(0, 0), MatrixDimensionMismatchException);
    }
}

TEST(MatrixNxMTest, given_positionOutsideTheMatrix_when_used_then_itIsRejected) {
    struct Case {
        int row;
        int column;
    };
    const Case cases[] = {
        {-1, 0},
        {2, 0},
        {0, -1},
        {0, 3}};
    for ( const Case &testCase : cases ) {
        const int row = testCase.row;
        const int column = testCase.column;
        // 1. Arrange
        MatrixNxM original = MatrixNxM(2, 3);

        // Action / Assert
        EXPECT_THROW(original.getVal(row, column), MatrixIndexOutOfBoundsException);
        EXPECT_THROW(original.withVal(row, column, 1.0), MatrixIndexOutOfBoundsException);
        EXPECT_THROW(original.buildMinor(row, column), MatrixIndexOutOfBoundsException);
    }
}

TEST(MatrixNxMTest, given_nonPositiveSize_when_constructed_then_itIsRejected) {
    struct Case {
        int rows;
        int columns;
    };
    const Case cases[] = {
        {0, 2},
        {2, 0},
        {-1, 2},
        {2, -1}};
    for ( const Case &testCase : cases ) {
        const int rows = testCase.rows;
        const int columns = testCase.columns;
        // Action / Assert
        EXPECT_THROW(MatrixNxM(rows, columns), MatrixDimensionMismatchException);
    }
}

TEST(MatrixNxMTest, given_matrix_when_copiedAndCompared_then_sizeAndEveryElementCount) {
    // 1. Arrange
    const MatrixNxM original = matrix({{1, 2, 3}, {4, 5, 6}});

    // Action
    const MatrixNxM copy = MatrixNxM::copyOf(original);

    // Assert
    EXPECT_EQ(copy, original);
    EXPECT_EQ(original, original);
    EXPECT_FALSE(original == original.withVal(1, 2, 7.0));
    EXPECT_FALSE(original == MatrixNxM(2, 2));
    EXPECT_FALSE(original == MatrixNxM(3, 3));
    EXPECT_TRUE(original.epsilonEquals(copy));
    EXPECT_FALSE(MatrixNxM(2, 3).epsilonEquals(MatrixNxM(2, 2)));
    EXPECT_FALSE(MatrixNxM(2, 3).epsilonEquals(MatrixNxM(3, 3)));
}

TEST(MatrixNxMTest, given_matrix_when_identity_then_itIsTheNeutralElementOfTheProduct) {
    // 1. Arrange
    const MatrixNxM original = matrix({{1, 2, 3}, {4, 5, 6}, {7, 8, 9}});

    // Action
    const MatrixNxM identity = original.identity();

    // Assert
    EXPECT_EQ(original.multiply(identity), original);
    EXPECT_EQ(identity.multiply(original), original);
}

TEST(MatrixNxMTest, given_matrix_when_written_then_thereIsALinePerRow) {
    // 1. Arrange
    const MatrixNxM matrix = MatrixNxM(2, 3).withVal(0, 1, 2.5).withVal(1, 2, -1.0);

    // Action
    const std::unique_ptr<java::String> text(matrix.toString());

    // Assert
    EXPECT_STREQ("\n------------------------------\n  - Matrix of 2 rows by 3 columns\n"
        "1.00 2.50 0.00 \n0.00 1.00 -1.00 \n------------------------------\n", text->c_str());
}

TEST(MatrixNxMTest, given_largeMatrix_when_written_then_theTextIsComplete) {
    // 1. Arrange
    const MatrixNxM matrix(80, 80);
    const std::string end("------------------------------\n");

    // Action
    const std::unique_ptr<java::String> written(matrix.toString());
    const std::string text(written->c_str());

    // Assert: 80 lines of 80 values of 5 characters, and the 3 lines around them
    ASSERT_GT(text.size(), end.size());
    EXPECT_EQ(end, text.substr(text.size() - end.size()));
    EXPECT_EQ(80 * (80 * 5 + 1) + 1 + 2 * 31 + 36, static_cast<int>(text.size()));
}

TEST(MatrixNxMTest, given_equalMatrices_when_hashed_then_theyHaveTheSameCode) {
    // 1. Arrange
    const MatrixNxM first = MatrixNxM(2, 3).withVal(0, 1, 2.5);
    const MatrixNxM second = MatrixNxM(2, 3).withVal(0, 1, 2.5);

    // Action / Assert
    EXPECT_EQ(first.hashCode(), second.hashCode());
    EXPECT_NE(first.hashCode(), MatrixNxM(2, 3).hashCode());
    EXPECT_NE(MatrixNxM(2, 3).hashCode(), MatrixNxM(3, 2).hashCode());
}

TEST(MatrixNxMTest, given_valuesRowByRow_when_constructing_then_matrixHasACopyOfThem) {
    // Arrange
    double values[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};

    // Action
    MatrixNxM matrix(2, 3, values);
    values[5] = 0.0;

    // Assert
    EXPECT_EQ(matrix.getNumRows(), 2);
    EXPECT_EQ(matrix.getNumColumns(), 3);
    EXPECT_EQ(matrix.getVal(0, 2), 3.0);
    EXPECT_EQ(matrix.getVal(1, 0), 4.0);
    EXPECT_EQ(matrix.getVal(1, 2), 6.0);
    EXPECT_THROW(MatrixNxM(2, 0, values), MatrixDimensionMismatchException);
}

TEST(MatrixNxMTest, given_matrix_when_moved_then_valuesAreHandedOver) {
    // Arrange
    const double values[] = {1.0, 2.0, 3.0, 4.0};
    MatrixNxM source(2, 2, values);
    MatrixNxM target(3, 1);

    // Action
    MatrixNxM moved(static_cast<MatrixNxM&&>(source));
    target = static_cast<MatrixNxM&&>(moved);
    source = target;

    // Assert
    EXPECT_TRUE(target == MatrixNxM(2, 2, values));
    EXPECT_TRUE(source == target);
    EXPECT_EQ(moved.getNumRows(), 0);
}
