package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import java.util.Arrays;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import java.util.Arrays;


import static org.assertj.core.api.Assertions.assertThat;

class QuadraticSolverTest
{
    private static final Offset<Double> EPS = Offset.offset(1.0e-12);

    @ParameterizedTest
    @CsvSource({
        // a, b, c of a x^2 + b x + c and its roots
        "1, -5, 6, 3, 2",
        "-2, 10, -12, 2, 3",
        "1, 0, -4, 2, -2",
        "2, 3, 0, 0, -1.5"
    })
    void given_twoRealRoots_when_solved_then_bothAreFound(
        double a, double b, double c, double firstRoot, double secondRoot)
    {
        // 1. Arrange
        final double[] roots = new double[2];

        // Action
        final int count = QuadraticSolver.solve(new double[] {a, b, c}, roots);

        // Assert
        assertThat(count).isEqualTo(2);
        assertThat(roots[0]).isCloseTo(firstRoot, EPS);
        assertThat(roots[1]).isCloseTo(secondRoot, EPS);
    }

    @ParameterizedTest
    @CsvSource({
        // Double root, then first degree equations
        "1, -6, 9, 3",
        "4, 4, 1, -0.5",
        "0, 2, -8, 4",
        "0, -4, -2, -0.5"
    })
    void given_singleSolution_when_solved_then_itIsReportedOnce(
        double a, double b, double c, double expected)
    {
        // 1. Arrange
        final double[] roots = new double[2];

        // Action
        final int count = QuadraticSolver.solve(new double[] {a, b, c}, roots);

        // Assert
        assertThat(count).isEqualTo(1);
        assertThat(roots[0]).isCloseTo(expected, EPS);
    }

    @ParameterizedTest
    @CsvSource({"1, 0, 1", "-1, 2, -5", "0, 0, 3", "0, 0, 0"})
    void given_equationWithoutIsolatedRealRoots_when_solved_then_noneIsReported(
        double a, double b, double c)
    {
        // Action
        final int count = QuadraticSolver.solve(new double[] {a, b, c}, new double[2]);

        // Assert
        assertThat(count).isZero();
    }

    @Test
    void given_coefficientsInsideALongerArray_when_solvedWithOffset_then_onlyTheyAreRead()
    {
        // 1. Arrange
        final double[] roots = new double[2];
        final double[] coefficients = {99, 99, 1, -5, 6, 99};

        // Action
        final int count = QuadraticSolver.solve(coefficients, 2, roots);

        // Assert
        assertThat(count).isEqualTo(2);
        assertThat(roots).containsExactly(new double[] {3.0, 2.0}, EPS);
    }

    /// The discriminant is tiny, or the two terms of the numerator almost cancel
    @ParameterizedTest
    @CsvSource({
        "1.0e-11, 0, -1.0e-11, 1, -1",
        "-1.0e-11, 0, 4.0e-11, 2, -2",
        "1.0e-12, 1, -2, 2, -1.000000000002e12",
        "1, -1.0e9, 1, 1.0e-9, 1.0e9"
    })
    void given_coefficientsOfAnyScale_when_solved_then_bothRootsArePrecise(
        double a, double b, double c, double first, double second)
    {
        // 1. Arrange
        final double[] roots = new double[2];

        // Action
        final int count = QuadraticSolver.solve(new double[] {a, b, c}, roots);

        // Assert
        assertThat(count).isEqualTo(2);
        Arrays.sort(roots);
        assertThat(roots[0] / Math.min(first, second)).isCloseTo(1.0, Offset.offset(1.0e-9));
        assertThat(roots[1] / Math.max(first, second)).isCloseTo(1.0, Offset.offset(1.0e-9));
    }
}
