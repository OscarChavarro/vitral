package matrixexample;

import org.junit.jupiter.api.Test;

import matrixexample.config.CommandLineOptions;
import vsdk.toolkit.mathCore.linealAlgebra.MatrixNxM;
import vsdk.toolkit.processing.linealAlgebra.LinearAlgebraEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

class MatrixExampleTest
{
    @Test
    void given_largeMatrix_when_usingNaiveCofactor_then_determinantAndInverseAreComputableAndSlowEnoughForManualProfiling()
    {
        assumeTrue(Boolean.getBoolean("matrixexample.runSlow"),
            "Enable with -Dmatrixexample.runSlow=true");

        // 1. Arrange
        CommandLineOptions options = CommandLineOptions.parse(new String[] {
            "--size", "11",
            "--seed", "1234",
            "--operation", "both",
            "--strategy", "NAIVE_COFACTOR_CPU"
        });

        LinearAlgebraEngine engine = LinearAlgebraEngine.fromStrategy(options.strategy());
        MatrixNxM matrix = MatrixExample.createDiagonallyDominantMatrix(options.size(), options.seed());

        // Action
        long detStart = System.nanoTime();
        double determinant = engine.determinant(matrix);
        long detElapsedMs = (System.nanoTime() - detStart) / 1_000_000L;

        long invStart = System.nanoTime();
        MatrixNxM inverse = engine.inverse(matrix);
        long invElapsedMs = (System.nanoTime() - invStart) / 1_000_000L;

        MatrixNxM identity = matrix.multiply(inverse);

        // Assert
        assertThat(determinant).isNotNaN();
        assertThat(inverse).isNotNull();

        // This threshold is intentionally conservative for CI variability.
        assertThat(detElapsedMs + invElapsedMs).isGreaterThanOrEqualTo(500L);
        assertThat(identity.epsilonEquals(new MatrixNxM(options.size(), options.size()), 1.0e-4)).isTrue();
    }
}
