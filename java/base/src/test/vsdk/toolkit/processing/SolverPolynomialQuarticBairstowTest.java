package vsdk.toolkit.processing;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.gui.feedback.ConsoleCapture;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The four roots are the first elements of the arrays, in any order.
*/
class SolverPolynomialQuarticBairstowTest
{
    /// Removes from `roots` the one that is equal to (real, imaginary)
    private static void expectRoot(List<double[]> roots, double real, double imaginary)
    {
        final boolean isFound = roots.removeIf(root ->
            Math.hypot(root[0] - real, root[1] - imaginary) < 1.0e-5);
        assertThat(isFound).as("root %s + %s i", real, imaginary).isTrue();
    }

    private static List<double[]> rootsOf(SolverPolynomialQuarticBairstow solver)
    {
        final List<double[]> roots = new ArrayList<double[]>();
        for ( int i = 0; i < 4; i++ ) {
            roots.add(new double[] {solver.getReal()[i], solver.getImg()[i]});
        }
        return roots;
    }

    /// Polynomial k (x^2 - s1 x + p1) (x^2 - s2 x + p2)
    private static SolverPolynomialQuarticBairstow solve(
        double k, double s1, double p1, double s2, double p2)
    {
        return new SolverPolynomialQuarticBairstow(
            k, -k * (s1 + s2), k * (p1 + p2 + s1 * s2), -k * (s1 * p2 + s2 * p1), k * p1 * p2);
    }

    @ParameterizedTest
    @CsvSource({
        "1, 1, 2, 3, 4",
        "2, -1, 1, -3, 5",
        "-1, 0.5, 1.5, -2.5, 4",
        "3, -6, -4, -2, 1"
    })
    void given_fourRealRoots_when_solved_then_theyAreFound(
        double factor, double first, double second, double third, double fourth)
    {
        // Action
        final SolverPolynomialQuarticBairstow solver = solve(
            factor, first + second, first * second, third + fourth, third * fourth);

        // Assert
        final List<double[]> roots = rootsOf(solver);
        expectRoot(roots, first, 0);
        expectRoot(roots, second, 0);
        expectRoot(roots, third, 0);
        expectRoot(roots, fourth, 0);
    }

    @Test
    void given_complexRoots_when_solved_then_conjugatePairsAreFound()
    {
        // Action
        // Roots 1 +- 2 i and -2 +- i
        final SolverPolynomialQuarticBairstow solver = solve(1, 2, 5, -4, 5);

        // Assert
        final List<double[]> roots = rootsOf(solver);
        expectRoot(roots, 1, 2);
        expectRoot(roots, 1, -2);
        expectRoot(roots, -2, 1);
        expectRoot(roots, -2, -1);
    }

    @Test
    void given_realAndComplexRoots_when_solved_then_bothKindsAreFound()
    {
        // Action
        // Roots 3, -1 and 1 +- i
        final SolverPolynomialQuarticBairstow solver = solve(1, 2, -3, 2, 2);

        // Assert
        final List<double[]> roots = rootsOf(solver);
        expectRoot(roots, 3, 0);
        expectRoot(roots, -1, 0);
        expectRoot(roots, 1, 1);
        expectRoot(roots, 1, -1);
    }

    /// Roots of x^2 - r x - s
    @ParameterizedTest
    @CsvSource({"5, -6, 3, 0, 2, 0", "2, -5, 1, 2, 1, -2", "4, -4, 2, 0, 2, 0"})
    void given_quadraticFactor_when_roots_then_bothAreStoredAtTheEnd(
        double r, double s, double firstReal, double firstImaginary,
        double secondReal, double secondImaginary)
    {
        // 1. Arrange
        final double[] real = {9, 9, 9, 9};
        final double[] imaginary = {9, 9, 9, 9};

        // Action
        new SolverPolynomialQuarticBairstow().roots(r, s, real, imaginary, 4);

        // Assert
        assertThat(real).containsExactly(new double[] {9, 9, secondReal, firstReal}, within(1.0e-12));
        assertThat(imaginary)
            .containsExactly(new double[] {9, 9, secondImaginary, firstImaginary}, within(1.0e-12));
    }

    /// (x^2 - 3 x + 2) (x - 5) = x^3 - 8 x^2 + 17 x - 10
    @Test
    void given_exactFactor_when_derivedDivision_then_quotientHasNoRemainder()
    {
        // 1. Arrange
        final double[] polynomial = {-10, 17, -8, 1};
        final double[] quotient = new double[4];
        final double[] derivative = new double[4];

        // Action
        new SolverPolynomialQuarticBairstow()
            .derivedDivision(polynomial, quotient, derivative, 3, -2, 4);

        // Assert
        // Remainder, and then the coefficients of x - 5
        assertThat(quotient).containsExactly(0, 0, -5, 1);
    }

    @Test
    void given_solver_when_rootsAreReplaced_then_theyAreReturned()
    {
        // 1. Arrange
        final SolverPolynomialQuarticBairstow solver = new SolverPolynomialQuarticBairstow();
        final double[] real = {1, 2, 3, 4};
        final double[] imaginary = {5, 6, 7, 8};
        final double[] initialReal = solver.getReal();

        // Action
        solver.setReal(real);
        solver.setImg(imaginary);

        // Assert
        assertThat(initialReal).containsExactly(0, 0, 0, 0);
        assertThat(solver.getReal()).isSameAs(real);
        assertThat(solver.getImg()).isSameAs(imaginary);
    }

    @Test
    void given_coefficients_when_printed_then_termsGoFromTheHighestDegree()
    {
        // 1. Arrange
        final SolverPolynomialQuarticBairstow solver = new SolverPolynomialQuarticBairstow();
        final double[] coefficients = {-6, 5, -2, 1};

        // Action
        final String polynomial =
            ConsoleCapture.outputOf(() -> solver.print(coefficients, 4));
        final String quotient =
            ConsoleCapture.outputOf(() -> solver.print2(coefficients, 4));

        // Assert
        assertThat(polynomial.trim()).isEqualTo("+ 1.0x3 - 2.0x2 + 5.0x1 - 6.0x0");
        assertThat(quotient.trim()).isEqualTo("+ 1.0x1 - 2.0x0 Residuo = {5.0, -6.0}");
    }

    /**
    Includes the starting points where the method does not converge and has to
    start again, as x^4 + 2 x^3 - 11 x^2 - 12 x.
    */
    @Test
    void given_smallIntegerRoots_when_solved_then_allAreFound()
    {
        for ( int a = -4; a <= 4; a++ ) {
            for ( int b = a + 1; b <= 4; b++ ) {
                for ( int c = b + 1; c <= 4; c++ ) {
                    for ( int d = c + 1; d <= 4; d++ ) {
                        // Action
                        final SolverPolynomialQuarticBairstow solver =
                            solve(1, a + b, a * b, c + d, c * d);

                        // Assert
                        final List<double[]> roots = rootsOf(solver);
                        expectRoot(roots, a, 0);
                        expectRoot(roots, b, 0);
                        expectRoot(roots, c, 0);
                        expectRoot(roots, d, 0);
                    }
                }
            }
        }
    }
}
