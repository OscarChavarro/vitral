package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import java.util.Arrays;
import java.util.Random;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class PolynomialSolverTest
{
    private static final double SOLVER_EPSILON = 1.0e-10;
    private static final Offset<Double> TOLERANCE = Offset.offset(1.0e-7);

    /**
    Coefficients, from the highest power, of scale * (x - roots[0]) ...
    */
    private static double[] polynomial(double scale, double... roots)
    {
        double[] product = {scale};
        for ( double root : roots ) {
            final double[] next = new double[product.length + 1];
            for ( int i = 0; i < product.length; i++ ) {
                next[i] += product[i];
                next[i + 1] -= root * product[i];
            }
            product = next;
        }
        return product;
    }

    private static double[] solve(double[] coefficients, double minimum, double epsilon)
    {
        final double[] roots = new double[PolynomialSolver.MAX_ORDER];
        final PolynomialSolver solver =
            new PolynomialSolver(coefficients.length - 1, coefficients);
        return Arrays.copyOf(roots, solver.solve(roots, minimum, epsilon));
    }

    @ParameterizedTest
    @ValueSource(ints = {2, 3, 4, 5, 6, 7})
    void given_separatedPositiveRoots_when_solved_then_allAreFoundInIncreasingOrder(int order)
    {
        // 1. Arrange
        final Random random = new Random(20261204L + order);

        for ( int sample = 0; sample < 100; sample++ ) {
            final double[] expected = new double[order];
            double root = 0.0;
            for ( int i = 0; i < order; i++ ) {
                root += 1.0 + random.nextDouble();
                expected[i] = root;
            }
            final double[] coefficients = polynomial(sample % 2 == 0 ? 1.0 : -3.0, expected);

            // Action
            final double[] roots = solve(coefficients, 0.0, SOLVER_EPSILON);

            // Assert
            assertThat(roots).as(Arrays.toString(expected)).containsExactly(expected, TOLERANCE);
        }
    }

    @Test
    void given_negativeAndComplexRoots_when_solved_then_onlyThePositiveOnesAreVisible()
    {
        // Action
        final double[] mixed = solve(polynomial(1.0, -4.0, -1.0, 2.0, 5.0), 0.0, SOLVER_EPSILON);
        final double[] negative = solve(polynomial(1.0, -3.0, -2.0, -1.0), 0.0, SOLVER_EPSILON);
        final double[] complex = solve(new double[] {1, 0, 5, 0, 4}, 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(mixed).containsExactly(new double[] {2.0, 5.0}, TOLERANCE);
        assertThat(negative).isEmpty();
        assertThat(complex).isEmpty();
    }

    @Test
    void given_minimumValue_when_solved_then_smallerRootsAreSkipped()
    {
        // 1. Arrange
        final double[] coefficients = polynomial(1.0, 1.0, 4.0, 6.0);

        // Action
        final double[] afterFirst = solve(coefficients, 3.0, SOLVER_EPSILON);
        final double[] afterAll = solve(coefficients, 7.0, SOLVER_EPSILON);

        // Assert
        assertThat(afterFirst).containsExactly(new double[] {4.0, 6.0}, TOLERANCE);
        assertThat(afterAll).isEmpty();
    }

    @Test
    void given_rootAtTheMinimumValue_when_solved_then_itIsReported()
    {
        // Action
        final double[] roots = solve(polynomial(1.0, 1.0, 5.0), 1.0, SOLVER_EPSILON);

        // Assert
        assertThat(roots).containsExactly(new double[] {1.0, 5.0}, TOLERANCE);
    }

    @Test
    void given_linearPolynomial_when_solved_then_itsRootIsFound()
    {
        // Action
        final double[] roots = solve(new double[] {4.0, -8.0}, 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(roots).containsExactly(new double[] {2.0}, TOLERANCE);
    }

    /**
    Bisection can not separate roots closer than the resolution of its
    fifty steps from 1e7: the same value is reported for both.
    */
    @Test
    void given_almostDoubleRoot_when_solved_then_itIsReportedTwice()
    {
        // Action
        final double[] roots =
            solve(polynomial(1.0, 1.0, 1.0 + 1.0e-11, 4.0), 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(roots).containsExactly(new double[] {1.0, 1.0, 4.0}, TOLERANCE);
    }

    /**
    A huge scale keeps the value of the polynomial far from zero near the
    roots, which are then closed in by the width of the interval.
    */
    @ParameterizedTest
    @CsvSource({"1.0e14", "-1.0e14"})
    void given_steepPolynomial_when_solved_then_rootsAreFound(double scale)
    {
        // Action
        final double[] roots = solve(polynomial(scale, 1.0, 2.0, 3.0), 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(roots).containsExactly(new double[] {1.0, 2.0, 3.0}, TOLERANCE);
    }

    @Test
    void given_rootSmallerThanTheTolerance_when_solved_then_itIsFoundWithinIt()
    {
        // Action
        final double[] roots = solve(polynomial(1.0, 1.0e-9, 5.0), 0.0, 1.0e-6);

        // Assert
        assertThat(roots).containsExactly(new double[] {0.0, 5.0}, Offset.offset(1.0e-6));
    }

    @Test
    void given_coefficientsInsideALongerArray_when_constructedWithOffset_then_onlyTheyAreRead()
    {
        // 1. Arrange
        final double[] roots = new double[PolynomialSolver.MAX_ORDER];
        final PolynomialSolver solver =
            new PolynomialSolver(2, new double[] {99, 99, 1, -7, 10, 99}, 2);

        // Action
        final int count = solver.solve(roots, 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(count).isEqualTo(2);
        assertThat(roots[0]).isCloseTo(2.0, TOLERANCE);
        assertThat(roots[1]).isCloseTo(5.0, TOLERANCE);
    }

    /**
    Fifty halvings of [0, 1e7] end in an interval of about 9e-9, wider than
    the one that contains the two smallest roots.
    */
    @Test
    void given_rootsCloserThanTheLastBisection_when_solved_then_theirIntervalIsReported()
    {
        // Action
        final double[] roots = solve(polynomial(1.0, 1.0e-9, 2.0e-9, 4.0), 0.0, 1.0e-6);

        // Assert
        assertThat(roots).containsExactly(new double[] {0.0, 0.0, 4.0}, Offset.offset(1.0e-6));
    }

    /// The only visible root used to be reported as the middle of the search interval
    @Test
    void given_onlyOneVisibleRoot_when_solved_then_itIsNotTheMiddleOfTheInterval()
    {
        // Action
        final double[] roots = solve(new double[] {1, -9, -9, -9}, 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(roots).hasSize(1);
        final double x = roots[0];
        assertThat(x).isBetween(9.0, 11.0);
        assertThat(((x - 9) * x - 9) * x - 9).isCloseTo(0.0, Offset.offset(1.0e-6));
    }

    /**
    A cubic polynomial of negative constant term and positive leading one has
    an odd number of positive roots, all of them under the bound of Cauchy.
    */
    @Test
    void given_smallIntegerCubics_when_solved_then_everyRootAnnulsThePolynomial()
    {
        for ( int a = -5; a <= 5; a++ ) {
            for ( int b = -5; b <= 5; b++ ) {
                for ( int c = 1; c <= 5; c++ ) {
                    // Action
                    final double[] roots = solve(new double[] {1, a, b, -c}, 0.0, SOLVER_EPSILON);

                    // Assert
                    assertThat(roots).as("x^3 + %d x^2 + %d x - %d", a, b, c).isNotEmpty();
                    for ( double x : roots ) {
                        assertThat(x).isBetween(0.0, 6.0);
                        assertThat(((x + a) * x + b) * x - c)
                            .as("x^3 + %d x^2 + %d x - %d", a, b, c)
                            .isCloseTo(0.0, Offset.offset(1.0e-5));
                    }
                }
            }
        }
    }

    /**
    When the degree falls two or more steps between two terms of the Sturm
    sequence, the sign of the remainder has to be kept.
    */
    @ParameterizedTest
    @CsvSource({"1.0e12, 1.0", "1.0e3, 0.9990039781390381", "-1.0, 1.2207440846057596"})
    void given_quarticWithoutInnerTerms_when_solved_then_itsPositiveRootIsFound(
        double linear, double expected)
    {
        // 1. Arrange
        final double constant = linear > 0 ? -linear : -1.0;

        // Action
        final double[] roots = solve(
            new double[] {1, 0, 0, linear, constant}, 0.0, SOLVER_EPSILON);

        // Assert
        assertThat(roots).containsExactly(new double[] {expected}, TOLERANCE);
    }
}
