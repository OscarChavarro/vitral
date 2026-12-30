package vsdk.toolkit.processing.linealAlgebra;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.MethodSource;
import org.junit.jupiter.params.provider.NullSource;

import vsdk.toolkit.mathCore.linealAlgebra.MatrixNxM;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixDimensionMismatchException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class MatrixAlgorithmsSupportTest
{
    @Test
    void given_rectangularArray_when_convertedToMatrixAndBack_then_valuesAreKept()
    {
        // 1. Arrange
        final double[][] values = {{1, 2, 3}, {4, 5, 6}};

        // Action
        final MatrixNxM matrix = MatrixAlgorithmsSupport.fromArray(values);
        final double[][] restored = MatrixAlgorithmsSupport.toArray(matrix);

        // Assert
        assertThat(matrix.getNumRows()).isEqualTo(2);
        assertThat(matrix.getNumColumns()).isEqualTo(3);
        assertThat(restored).isDeepEqualTo(values);
    }

    @ParameterizedTest
    @NullSource
    @MethodSource("malformedArrays")
    void given_malformedArray_when_converted_then_itIsRejected(double[][] values)
    {
        // Action / Assert
        assertThatThrownBy(() -> MatrixAlgorithmsSupport.fromArray(values))
            .isInstanceOf(MatrixDimensionMismatchException.class);
    }

    private static Stream<Object> malformedArrays()
    {
        return Stream.of(
            new double[][] {},
            new double[][] {null},
            new double[][] {{}},
            new double[][] {{1, 2}, null},
            new double[][] {{1, 2}, {3}});
    }
}
