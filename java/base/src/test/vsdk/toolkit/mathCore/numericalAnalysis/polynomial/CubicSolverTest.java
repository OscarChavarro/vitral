package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import java.util.Arrays;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import static org.assertj.core.api.Assertions.assertThat;

class CubicSolverTest
{
    private static final Offset<Double> EPS = Offset.offset(1.0e-9);

    /**
    The coefficients are those of scale * (x - r0) (x - r1) (x - r2).
    */
    @ParameterizedTest
    @CsvSource({
        "1, 1, 2, 3",
        "1, -5, 0, 5",
        "2, 1, 2, 3",
        "-0.5, -4, -1, 7",
        "1, 1, 1, 2"
    })
    void given_threeRealRoots_when_solved_then_allAreFound(
        double scale, double r0, double r1, double r2)
    {
        // 1. Arrange
        final double[] coefficients = {
            scale, -scale * (r0 + r1 + r2), scale * (r0 * r1 + r0 * r2 + r1 * r2),
            -scale * r0 * r1 * r2};
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(coefficients, roots);
        Arrays.sort(roots);

        // Assert
        assertThat(count).isEqualTo(3);
        assertThat(roots).containsExactly(new double[] {r0, r1, r2}, Offset.offset(1.0e-7));
    }

    /**
    The coefficients are those of scale * (x - root) (x^2 + 1).
    */
    @ParameterizedTest
    @CsvSource({"1, 2", "1, -2", "3, 5", "-3, -5", "1, 0.1"})
    void given_oneRealRoot_when_solved_then_onlyItIsFound(double scale, double root)
    {
        // 1. Arrange
        final double[] coefficients = {scale, -scale * root, scale, -scale * root};
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(coefficients, roots);

        // Assert
        assertThat(count).isEqualTo(1);
        assertThat(roots[0]).isCloseTo(root, EPS);
    }

    @Test
    void given_nullLeadingCoefficient_when_solved_then_theQuadraticEquationIsSolved()
    {
        // 1. Arrange
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(new double[] {0, 1, -5, 6}, roots);

        // Assert
        assertThat(count).isEqualTo(2);
        assertThat(roots[0]).isCloseTo(3.0, EPS);
        assertThat(roots[1]).isCloseTo(2.0, EPS);
    }

    @Test
    void given_coefficientsInsideALongerArray_when_solvedWithOffset_then_onlyTheyAreRead()
    {
        // 1. Arrange
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(new double[] {99, 1, 0, 0, 27, 99}, 1, roots);

        // Assert
        assertThat(count).isEqualTo(1);
        assertThat(roots[0]).isCloseTo(-3.0, EPS);
    }

    /// The coefficients are those of (x - root)^3
    @ParameterizedTest
    @CsvSource({"0", "1", "-2.5", "0.1"})
    void given_tripleRoot_when_solved_then_everySolutionIsTheRoot(double root)
    {
        // 1. Arrange
        final double[] coefficients = {1, -3 * root, 3 * root * root, -root * root * root};
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(coefficients, roots);

        // Assert
        // A perturbation e of the coefficients moves a triple root by the cube root of e
        assertThat(count).isPositive();
        for ( int i = 0; i < count; i++ ) {
            assertThat(roots[i]).isCloseTo(root, Offset.offset(1.0e-4));
        }
    }

    /// The coefficients are those of (x - single) (x - twice)^2
    @ParameterizedTest
    @CsvSource({"-2, 3", "3, -2", "0, 1", "0.1, 0.7", "-7, 0.3"})
    void given_doubleRoot_when_solved_then_itIsNotLost(double single, double twice)
    {
        // 1. Arrange
        final double[] coefficients = {
            1, -(single + 2 * twice), twice * twice + 2 * single * twice, -single * twice * twice};
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(coefficients, roots);

        // Assert
        final double[] found = Arrays.copyOf(roots, count);
        assertThat(found).usingComparatorWithPrecision(1.0e-6).contains(single, twice);
    }

    /// With an almost null leading coefficient there is a huge root, and the
    /// other two are near the ones of the quadratic equation x^2 - 4 = 0
    @ParameterizedTest
    @CsvSource({"1e-7", "1e-10", "-1e-10", "1e-13", "-1e-30", "1e-51", "-1e-60"})
    void given_almostNullLeadingCoefficient_when_solved_then_theSmallRootsAreKept(
        double leading)
    {
        // 1. Arrange
        final double[] coefficients = {leading, 1, 0, -4};
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(coefficients, roots);

        // Assert
        final double[] found = Arrays.copyOf(roots, count);
        assertThat(count).isEqualTo(3);
        assertThat(found).usingComparatorWithPrecision(1.0e-6).contains(2.0, -2.0);
    }

    /// Like the previous one with x^2 + 4 = 0, which does not have real roots
    @ParameterizedTest
    @CsvSource({"1e-7", "1e-10", "-1e-10", "1e-13", "-1e-30", "1e-51", "-1e-60"})
    void given_almostNullLeadingCoefficient_when_solved_then_noRootsAreInvented(
        double leading)
    {
        // 1. Arrange
        final double[] coefficients = {leading, 1, 0, 4};
        final double[] roots = new double[3];

        // Action
        final int count = CubicSolver.solve(coefficients, roots);

        // Assert
        assertThat(count).isEqualTo(1);
        assertThat(roots[0] * leading).isCloseTo(-1.0, Offset.offset(1.0e-6));
    }
}
