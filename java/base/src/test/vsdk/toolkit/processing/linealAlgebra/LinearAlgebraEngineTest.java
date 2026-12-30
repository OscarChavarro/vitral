package vsdk.toolkit.processing.linealAlgebra;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.EnumSource;

import vsdk.toolkit.mathCore.linealAlgebra.MatrixNxM;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixNotSquareException;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixSingularException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class LinearAlgebraEngineTest
{
    private static final class DeterminantOnly implements DeterminantStrategy
    {
        @Override
        public String id()
        {
            return "determinant-only";
        }

        @Override
        public double determinant(MatrixNxM matrix)
        {
            return 0.0;
        }
    }

    private static MatrixNxM matrix(double[][] values)
    {
        return MatrixAlgorithmsSupport.fromArray(values);
    }

    @ParameterizedTest
    @CsvSource({
        "NAIVE_COFACTOR_CPU, naive-cofactor-cpu",
        "LU_CPU, lu-cpu",
        "GAUSS_CPU, gauss-cpu",
        ", naive-cofactor-cpu"
    })
    void given_strategy_when_engineIsCreated_then_bothOperationsUseIt(
        StrategySelector.ComputeStrategy strategy, String expectedId)
    {
        // Action
        final LinearAlgebraBackend backend = LinearAlgebraEngine.fromStrategy(strategy).backend();

        // Assert
        assertThat(backend.id()).isEqualTo(expectedId);
        assertThat(backend.determinantStrategy().id()).isEqualTo(expectedId);
        assertThat(backend.inverseStrategy().id()).isEqualTo(expectedId);
    }

    @Test
    void given_incompleteBackends_when_constructed_then_theyAreRejected()
    {
        // Action / Assert
        assertThatThrownBy(() -> new LinearAlgebraEngine(null))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> new LinearAlgebraEngine.DefaultBackend("not a strategy"))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("DeterminantStrategy");
        assertThatThrownBy(() -> new LinearAlgebraEngine.DefaultBackend(new DeterminantOnly()))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("InverseStrategy");
    }

    /**
    A permutation needs a row exchange in each elimination step, and its
    determinant is the parity of the exchanges.
    */
    @ParameterizedTest
    @EnumSource(StrategySelector.ComputeStrategy.class)
    void given_permutationMatrices_when_determinantAndInverse_then_parityAndTransposeAreObtained(
        StrategySelector.ComputeStrategy strategy)
    {
        // 1. Arrange
        final LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(strategy);
        final MatrixNxM cycleOfThree = matrix(new double[][] {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}});
        final MatrixNxM cycleOfFour = matrix(new double[][] {
            {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}, {1, 0, 0, 0}});

        // Action
        final double even = engine.determinant(cycleOfThree);
        final double odd = engine.determinant(cycleOfFour);
        final MatrixNxM inverse = engine.inverse(cycleOfFour);

        // Assert
        assertThat(even).isCloseTo(1.0, Offset.offset(1.0e-12));
        assertThat(odd).isCloseTo(-1.0, Offset.offset(1.0e-12));
        assertThat(inverse.epsilonEquals(cycleOfFour.transpose(), 1.0e-12)).isTrue();
    }

    /**
    The rows are in arithmetic progression, so the last one is a combination
    of the others.
    */
    @ParameterizedTest
    @EnumSource(StrategySelector.ComputeStrategy.class)
    void given_singularMatrix_when_inverted_then_exceptionIsThrown(
        StrategySelector.ComputeStrategy strategy)
    {
        // 1. Arrange
        final LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(strategy);
        final MatrixNxM singular = matrix(new double[][] {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}});

        // Action / Assert
        assertThatThrownBy(() -> engine.inverse(singular))
            .isInstanceOf(MatrixSingularException.class);
    }

    @ParameterizedTest
    @EnumSource(StrategySelector.ComputeStrategy.class)
    void given_invalidMatrix_when_used_then_itIsRejected(StrategySelector.ComputeStrategy strategy)
    {
        // 1. Arrange
        final LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(strategy);
        final MatrixNxM rectangular = new MatrixNxM(2, 3);

        // Action / Assert
        assertThatThrownBy(() -> engine.determinant(rectangular))
            .isInstanceOf(MatrixNotSquareException.class);
        assertThatThrownBy(() -> engine.inverse(rectangular))
            .isInstanceOf(MatrixNotSquareException.class);
        assertThatThrownBy(() -> engine.determinant(null))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> engine.inverse(null))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @ParameterizedTest
    @EnumSource(StrategySelector.ComputeStrategy.class)
    void given_matrixOfOneElement_when_inverted_then_itIsItsReciprocal(
        StrategySelector.ComputeStrategy strategy)
    {
        // 1. Arrange
        final LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(strategy);

        // Action
        final MatrixNxM inverse = engine.inverse(matrix(new double[][] {{4}}));

        // Assert
        assertThat(inverse.getVal(0, 0)).isEqualTo(0.25);
    }

    @ParameterizedTest
    @EnumSource(StrategySelector.ComputeStrategy.class)
    void given_singularMatrix_when_determinant_then_itIsZero(
        StrategySelector.ComputeStrategy strategy)
    {
        // 1. Arrange
        final LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(strategy);

        // Action
        final double proportionalRows = engine.determinant(matrix(new double[][] {{1, 2}, {2, 4}}));
        final double nullMatrix = engine.determinant(new MatrixNxM(3, 3).multiply(0.0));

        // Assert
        assertThat(proportionalRows).isZero();
        assertThat(nullMatrix).isZero();
    }

    /// A small determinant or pivot does not make a matrix singular
    @ParameterizedTest
    @EnumSource(StrategySelector.ComputeStrategy.class)
    void given_diagonalsOfAnyScale_when_used_then_theyAreNotSingular(
        StrategySelector.ComputeStrategy strategy)
    {
        // 1. Arrange
        final LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(strategy);
        final MatrixNxM small = matrix(new double[][] {{1.0e-7, 0}, {0, 1.0e-7}});
        final MatrixNxM mixed = matrix(new double[][] {{1.0e-7, 0}, {0, 1.0e7}});

        // Action
        final double determinant = engine.determinant(mixed);
        final MatrixNxM smallInverse = engine.inverse(small);
        final MatrixNxM mixedInverse = engine.inverse(mixed);

        // Assert
        assertThat(determinant).isCloseTo(1.0, Offset.offset(1.0e-12));
        assertThat(smallInverse.getVal(0, 0)).isCloseTo(1.0e7, Offset.offset(1.0e-6));
        assertThat(smallInverse.getVal(1, 1)).isCloseTo(1.0e7, Offset.offset(1.0e-6));
        assertThat(mixedInverse.getVal(0, 0)).isCloseTo(1.0e7, Offset.offset(1.0e-6));
        assertThat(mixedInverse.getVal(1, 1)).isCloseTo(1.0e-7, Offset.offset(1.0e-18));
    }
}
