package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import java.util.Arrays;
import java.util.stream.Stream;

import org.assertj.core.data.Offset;
import org.assertj.core.data.Percentage;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import static org.assertj.core.api.Assertions.assertThat;

class QuarticSolverTest
{
    private static final double SOLVER_EPSILON = 1.0e-10;

    private static double[] solve(double... coefficients)
    {
        final double[] roots = new double[4];
        final int count = QuarticSolver.solve(coefficients, roots, 0.0, SOLVER_EPSILON);
        final double[] found = Arrays.copyOf(roots, count);
        Arrays.sort(found);
        return found;
    }

    private static Stream<Arguments> equations()
    {
        return Stream.of(
            // (x - 1)(x - 2)(x - 3)(x - 4)
            Arguments.of(new double[] {1, -10, 35, -50, 24}, new double[] {1, 2, 3, 4}),
            // The same multiplied by -2
            Arguments.of(new double[] {-2, 20, -70, 100, -48}, new double[] {1, 2, 3, 4}),
            // (x^2 - 1)(x^2 - 4)
            Arguments.of(new double[] {1, 0, -5, 0, 4}, new double[] {-2, -1, 1, 2}),
            // (x^2 - 1)(x^2 + 1)
            Arguments.of(new double[] {1, 0, 0, 0, -1}, new double[] {-1, 1}),
            // (x - 3)(x + 5)(x^2 + x + 1)
            Arguments.of(new double[] {1, 3, -12, -13, -15}, new double[] {-5, 3}),
            // (x^2 + 1)(x^2 + 4)
            Arguments.of(new double[] {1, 0, 5, 0, 4}, new double[] {}),
            Arguments.of(new double[] {1, 0, 0, 0, 1}, new double[] {}),
            // Degenerate degrees: (x - 1)(x - 2)(x - 3), (x - 2)(x - 3), 2x - 8, 5
            Arguments.of(new double[] {0, 1, -6, 11, -6}, new double[] {1, 2, 3}),
            Arguments.of(new double[] {0, 0, 1, -5, 6}, new double[] {2, 3}),
            Arguments.of(new double[] {0, 0, 0, 2, -8}, new double[] {4}),
            Arguments.of(new double[] {0, 0, 0, 0, 5}, new double[] {}),
            Arguments.of(new double[] {0, 0, 0, 0, 0}, new double[] {}));
    }

    @ParameterizedTest
    @MethodSource("equations")
    void given_equationWithKnownRoots_when_solved_then_exactlyTheRealOnesAreFound(
        double[] coefficients, double[] expected)
    {
        // Action
        final double[] roots = solve(coefficients);

        // Assert
        assertThat(roots).containsExactly(expected, Offset.offset(1.0e-7));
    }

    /**
    Coefficients whose ratio is over 1e11 are sent to another solver: the
    cubic or the quadratic one when the leading terms vanish, Sturm sequences
    otherwise.
    */
    @Test
    void given_coefficientsOfVeryDifferentSize_when_solved_then_rootsAreStillFound()
    {
        // Action
        // x^3 = -1e12, x^2 = 1e12 and (x - 1)(x - 2)(x - 3) with a tiny x^4 term
        final double[] cubic = solve(0, 1, 0, 0, 1.0e12);
        final double[] quadratic = solve(0, 0, -1, 0, 1.0e12);
        final double[] quartic = solve(1.0e-15, 1, -6, 11, -6);

        // Assert
        assertThat(cubic).hasSize(1);
        assertThat(cubic[0]).isCloseTo(-1.0e4, Percentage.withPercentage(1.0e-9));
        assertThat(quadratic).hasSize(2);
        assertThat(quadratic[0]).isCloseTo(-1.0e6, Percentage.withPercentage(1.0e-9));
        assertThat(quadratic[1]).isCloseTo(1.0e6, Percentage.withPercentage(1.0e-9));
        assertThat(quartic).containsExactly(new double[] {1, 2, 3}, Offset.offset(1.0e-9));
    }

    @Test
    void given_nullConstantTerm_when_solved_then_zeroIsAlsoARoot()
    {
        // Action
        // x (x - 1)(x - 2)(x - 3)
        final double[] roots = solve(1, -6, 11, -6, 0);

        // Assert
        assertThat(roots).containsExactly(new double[] {0, 1, 2, 3}, Offset.offset(1.0e-7));
    }

    /// A large coefficient is as difficult with a sign as with the other
    @Test
    void given_hugeNegativeCoefficient_when_solved_then_theSmallRootIsPositive()
    {
        // Action
        // x^4 - 1e12 x + 1
        final double[] roots = solve(1, 0, 0, -1.0e12, 1);

        // Assert
        assertThat(roots).hasSize(2);
        assertThat(roots[0]).isCloseTo(0.0, Offset.offset(1.0e-9)).isNotNegative();
        assertThat(roots[1]).isCloseTo(1.0e4, Offset.offset(1.0e-4));
    }

    private static Stream<Arguments> equationsWithRepeatedRoots()
    {
        return Stream.of(
            // (x - 1)^2 (x - 2)^2
            Arguments.of(new double[] {1, -6, 13, -12, 4}, new double[] {1, 2}),
            // (x - 1)^3 (x - 2)
            Arguments.of(new double[] {1, -5, 9, -7, 2}, new double[] {1, 2}),
            // (x + 3)^2 (x - 5)^2
            Arguments.of(new double[] {1, -4, -26, 60, 225}, new double[] {-3, 5}));
    }

    @ParameterizedTest
    @MethodSource("equationsWithRepeatedRoots")
    void given_repeatedRoots_when_solved_then_allAreFound(
        double[] coefficients, double[] expected)
    {
        // Action
        final double[] roots = solve(coefficients);

        // Assert
        assertThat(roots).usingComparatorWithPrecision(1.0e-4).contains(expected);
    }
}
