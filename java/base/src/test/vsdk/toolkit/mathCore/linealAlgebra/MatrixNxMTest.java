package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixDimensionMismatchException;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixIndexOutOfBoundsException;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixNotSquareException;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixSingularException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class MatrixNxMTest
{
    @Test
    void given_squareMatrix_when_computingDeterminantAndInverse_then_resultsAreConsistent()
    {
        // 1. Arrange
        MatrixNxM matrix = new MatrixNxM(2, 2)
            .withVal(0, 0, 4.0)
            .withVal(0, 1, 7.0)
            .withVal(1, 0, 2.0)
            .withVal(1, 1, 6.0);

        // Action
        double determinant = matrix.determinant();
        MatrixNxM inverse = matrix.inverse();
        MatrixNxM identity = matrix.multiply(inverse);

        // Assert
        assertThat(determinant).isCloseTo(10.0, org.assertj.core.data.Offset.offset(1.0e-9));
        assertThat(identity.epsilonEquals(new MatrixNxM(2, 2), 1.0e-8)).isTrue();
    }

    @ParameterizedTest
    @MethodSource("determinantCases")
    void given_knownMatrices_when_determinant_then_matchesExpected(
        MatrixNxM matrix, double expected)
    {
        // Action
        double determinant = matrix.determinant();

        // Assert
        assertThat(determinant).isCloseTo(expected, org.assertj.core.data.Offset.offset(1.0e-9));
    }

    private static Stream<Arguments> determinantCases()
    {
        MatrixNxM m1 = new MatrixNxM(1, 1).withVal(0, 0, 3.5);
        MatrixNxM m2 = new MatrixNxM(2, 2)
            .withVal(0, 0, 1.0).withVal(0, 1, 2.0)
            .withVal(1, 0, 3.0).withVal(1, 1, 4.0);
        MatrixNxM m3 = new MatrixNxM(3, 3)
            .withVal(0, 0, 6.0).withVal(0, 1, 1.0).withVal(0, 2, 1.0)
            .withVal(1, 0, 4.0).withVal(1, 1, -2.0).withVal(1, 2, 5.0)
            .withVal(2, 0, 2.0).withVal(2, 1, 8.0).withVal(2, 2, 7.0);

        return Stream.of(
            Arguments.of(m1, 3.5),
            Arguments.of(m2, -2.0),
            Arguments.of(m3, -306.0)
        );
    }

    @ParameterizedTest
    @MethodSource("exceptionCases")
    void given_invalidOperations_when_executing_then_throwsTypedExceptions(
        Runnable operation, Class<? extends Throwable> expected)
    {
        // Action / Assert
        assertThatThrownBy(operation::run).isInstanceOf(expected);
    }

    private static Stream<Arguments> exceptionCases()
    {
        MatrixNxM twoByThree = new MatrixNxM(2, 3);
        MatrixNxM twoByTwo = new MatrixNxM(2, 2);
        MatrixNxM oneByOne = new MatrixNxM(1, 1);
        MatrixNxM nonSquare = new MatrixNxM(2, 3);
        MatrixNxM singular = new MatrixNxM(2, 2)
            .withVal(0, 0, 1.0).withVal(0, 1, 2.0)
            .withVal(1, 0, 2.0).withVal(1, 1, 4.0);

        return Stream.of(
            Arguments.of((Runnable) () -> twoByThree.multiply(twoByTwo), MatrixDimensionMismatchException.class),
            Arguments.of((Runnable) () -> oneByOne.buildMinor(0, 0), MatrixDimensionMismatchException.class),
            Arguments.of((Runnable) () -> nonSquare.determinant(), MatrixNotSquareException.class),
            Arguments.of((Runnable) () -> singular.inverse(), MatrixSingularException.class),
            Arguments.of((Runnable) () -> twoByTwo.getVal(5, 0), MatrixIndexOutOfBoundsException.class),
            Arguments.of((Runnable) () -> new MatrixNxM(0, 2), MatrixDimensionMismatchException.class)
        );
    }

    @Test
    void given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        MatrixNxM a = new MatrixNxM(2, 2);
        MatrixNxM b = a.withVal(1, 0, 1.0e-7);
        MatrixNxM c = new MatrixNxM(3, 3);

        // Action
        boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
        boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);
        boolean isThirdWithinTolerance = a.epsilonEquals(c, 1.0e-6);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();
        assertThat(isThirdWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0))
            .isInstanceOf(IllegalArgumentException.class);
    }

    private static MatrixNxM matrix(double[][] values)
    {
        MatrixNxM result = new MatrixNxM(values.length, values[0].length);
        for ( int row = 0; row < values.length; row++ ) {
            for ( int column = 0; column < values[0].length; column++ ) {
                result = result.withVal(row, column, values[row][column]);
            }
        }
        return result;
    }

    @Test
    void given_rectangularMatrix_when_transposed_then_rowsBecomeColumns()
    {
        // 1. Arrange
        final MatrixNxM original = matrix(new double[][] {{1, 2, 3}, {4, 5, 6}});

        // Action
        final MatrixNxM transposed = original.transpose();

        // Assert
        assertThat(transposed).isEqualTo(matrix(new double[][] {{1, 4}, {2, 5}, {3, 6}}));
        assertThat(transposed.transpose()).isEqualTo(original);
    }

    @Test
    void given_squareMatrix_when_cofactors_then_theyMatchHandComputationAndTheLaplaceExpansion()
    {
        // 1. Arrange
        final MatrixNxM original = matrix(new double[][] {{2, 0, 1}, {1, 3, 2}, {1, 1, 1}});
        final MatrixNxM expected = matrix(new double[][] {{1, 1, -2}, {1, 1, -2}, {-3, -3, 6}});

        // Action
        final MatrixNxM cofactors = original.cofactors();
        final MatrixNxM product = original.multiply(cofactors.transpose());

        // Assert
        // The determinant is zero: M * adj(M) = det(M) * I vanishes
        assertThat(cofactors.epsilonEquals(expected)).isTrue();
        assertThat(product.epsilonEquals(new MatrixNxM(3, 3).multiply(0.0))).isTrue();
        assertThat(original.determinant()).isEqualTo(0.0);
    }

    @Test
    void given_matrix_when_buildMinor_then_chosenRowAndColumnAreRemoved()
    {
        // 1. Arrange
        final MatrixNxM original =
            matrix(new double[][] {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}});

        // Action
        final MatrixNxM minor = original.buildMinor(1, 2);

        // Assert
        assertThat(minor).isEqualTo(matrix(new double[][] {{1, 2, 4}, {9, 10, 12}}));
    }

    @ParameterizedTest
    @CsvSource({"2, 1", "1, 2", "1, 1"})
    void given_matrixWithASingleRowOrColumn_when_buildMinor_then_itIsRejected(int rows, int columns)
    {
        // 1. Arrange
        final MatrixNxM original = new MatrixNxM(rows, columns);

        // Action / Assert
        assertThatThrownBy(() -> original.buildMinor(0, 0))
            .isInstanceOf(MatrixDimensionMismatchException.class);
    }

    @ParameterizedTest
    @CsvSource({"-1, 0", "2, 0", "0, -1", "0, 3"})
    void given_positionOutsideTheMatrix_when_used_then_itIsRejected(int row, int column)
    {
        // 1. Arrange
        final MatrixNxM original = new MatrixNxM(2, 3);

        // Action / Assert
        assertThatThrownBy(() -> original.getVal(row, column))
            .isInstanceOf(MatrixIndexOutOfBoundsException.class);
        assertThatThrownBy(() -> original.withVal(row, column, 1.0))
            .isInstanceOf(MatrixIndexOutOfBoundsException.class);
        assertThatThrownBy(() -> original.buildMinor(row, column))
            .isInstanceOf(MatrixIndexOutOfBoundsException.class);
    }

    @ParameterizedTest
    @CsvSource({"0, 2", "2, 0", "-1, 2", "2, -1"})
    void given_nonPositiveSize_when_constructed_then_itIsRejected(int rows, int columns)
    {
        // Action / Assert
        assertThatThrownBy(() -> new MatrixNxM(rows, columns))
            .isInstanceOf(MatrixDimensionMismatchException.class);
    }

    @Test
    void given_matrix_when_copiedAndCompared_then_sizeAndEveryElementCount()
    {
        // 1. Arrange
        final MatrixNxM original = matrix(new double[][] {{1, 2, 3}, {4, 5, 6}});

        // Action
        final MatrixNxM copy = MatrixNxM.copyOf(original);

        // Assert
        assertThat(copy).isEqualTo(original).hasSameHashCodeAs(original).isNotSameAs(original);
        assertThat(original)
            .isEqualTo(original)
            .isNotEqualTo(original.withVal(1, 2, 7.0))
            .isNotEqualTo(new MatrixNxM(2, 2))
            .isNotEqualTo(new MatrixNxM(3, 3))
            .isNotEqualTo(null);
        assertThat(original.epsilonEquals(copy)).isTrue();
        assertThat(original.epsilonEquals(null)).isFalse();
        assertThat(new MatrixNxM(2, 3).epsilonEquals(new MatrixNxM(2, 2))).isFalse();
        assertThat(new MatrixNxM(2, 3).epsilonEquals(new MatrixNxM(3, 3))).isFalse();
        assertThatThrownBy(() -> new MatrixNxM(null)).isInstanceOf(NullPointerException.class);
    }

    @Test
    void given_matrix_when_identity_then_itIsTheNeutralElementOfTheProduct()
    {
        // 1. Arrange
        final MatrixNxM original = matrix(new double[][] {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}});

        // Action
        final MatrixNxM identity = original.identity();

        // Assert
        assertThat(original.multiply(identity)).isEqualTo(original);
        assertThat(identity.multiply(original)).isEqualTo(original);
    }

    @Test
    void given_matrix_when_written_then_thereIsALinePerRow()
    {
        // 1. Arrange
        final MatrixNxM matrix = new MatrixNxM(2, 3).withVal(0, 1, 2.5).withVal(1, 2, -1.0);

        // Action
        final String text = matrix.toString();

        // Assert
        assertThat(text).isEqualTo("\n------------------------------\n  - Matrix of 2 rows by 3 columns\n"
            + "1.00 2.50 0.00 \n0.00 1.00 -1.00 \n------------------------------\n");
    }

    @Test
    void given_largeMatrix_when_written_then_theTextIsComplete()
    {
        // 1. Arrange
        final MatrixNxM matrix = new MatrixNxM(80, 80);

        // Action
        final String text = matrix.toString();

        // Assert: 80 lines of 80 values of 5 characters, and the 3 lines around them
        assertThat(text).endsWith("------------------------------\n");
        assertThat(text).hasSize(80 * (80 * 5 + 1) + 1 + 2 * 31 + 36);
    }

    @Test
    void given_equalMatrices_when_hashed_then_theyHaveTheSameCode()
    {
        // 1. Arrange
        final MatrixNxM first = new MatrixNxM(2, 3).withVal(0, 1, 2.5);
        final MatrixNxM second = new MatrixNxM(2, 3).withVal(0, 1, 2.5);

        // Action / Assert
        assertThat(first.hashCode()).isEqualTo(second.hashCode());
        assertThat(first.hashCode()).isNotEqualTo(new MatrixNxM(2, 3).hashCode());
        assertThat(new MatrixNxM(2, 3).hashCode()).isNotEqualTo(new MatrixNxM(3, 2).hashCode());
    }

    @Test
    void given_valuesRowByRow_when_constructing_then_matrixHasACopyOfThem()
    {
        // Arrange
        double[] values = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};

        // Action
        MatrixNxM matrix = new MatrixNxM(2, 3, values);
        values[5] = 0.0;

        // Assert
        assertThat(matrix.getNumRows()).isEqualTo(2);
        assertThat(matrix.getNumColumns()).isEqualTo(3);
        assertThat(matrix.getVal(0, 2)).isEqualTo(3.0);
        assertThat(matrix.getVal(1, 0)).isEqualTo(4.0);
        assertThat(matrix.getVal(1, 2)).isEqualTo(6.0);
        assertThatThrownBy(() -> new MatrixNxM(2, 0, values))
            .isInstanceOf(MatrixDimensionMismatchException.class);
        assertThatThrownBy(() -> new MatrixNxM(2, 2, values))
            .isInstanceOf(MatrixDimensionMismatchException.class);
    }
}
