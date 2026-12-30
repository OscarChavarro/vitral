package vsdk.toolkit.processing.linealAlgebra;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.MatrixNxM;

import static org.assertj.core.api.Assertions.assertThat;

class GaussCpuStrategyTest
{
    @Test
    void given_matrixWithProportionalRows_when_determinant_then_itIsZero()
    {
        // 1. Arrange
        final MatrixNxM singular =
            MatrixAlgorithmsSupport.fromArray(new double[][] {{1, 2}, {2, 4}});

        // Action
        final double determinant = new GaussCpuStrategy().determinant(singular);

        // Assert
        assertThat(determinant).isEqualTo(0.0);
    }
}
