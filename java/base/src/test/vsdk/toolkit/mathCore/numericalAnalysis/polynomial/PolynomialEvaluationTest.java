package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class PolynomialEvaluationTest
{
    @Test
    void BinomialCoefficientsAreTheTriangleOfPascal()
    {
        int maximumDegree = PolynomialAlgorithms.MAXIMUM_DEGREE;
        for (int total = 0; total <= maximumDegree; total++) {
            assertThat(PolynomialAlgorithms.getBinomialCoefficient(total, 0)).isEqualTo(1.0);
            assertThat(PolynomialAlgorithms.getBinomialCoefficient(total, total)).isEqualTo(1.0);
            for (int chosen = 1; chosen < total; chosen++) {
                assertThat(PolynomialAlgorithms.getBinomialCoefficient(total, chosen))
                    .as("C(" + total + ", " + chosen + ")")
                    .isEqualTo(PolynomialAlgorithms.getBinomialCoefficient(total - 1,
                    chosen - 1) + PolynomialAlgorithms.getBinomialCoefficient(total - 1, chosen));
            }
        }
    }

    // The evaluation has a version for each number of dimensions up to 15, and a general one
    @Test
    void EveryNumberOfDimensionsGivesTheSameValues()
    {
        int degree = 3;
        double parameter = 0.75;
        for (int dimension = 1; dimension <= 40; dimension++) {
            double[] coefficients = new double[4 * 40];
            for (int index = 0; index < 4 * dimension; index++) {
                coefficients[index] = (index * 7 + 3) % 11 - 5;
            }
            double[] results = new double[3 * 40];
            PolynomialAlgorithms.evaluatePolynomial(parameter, 2, degree, dimension, coefficients, 0, results, 0);
            double[] firstResults = new double[2 * 40];
            PolynomialAlgorithms.evaluatePolynomial(parameter, 1, degree, dimension, coefficients, 0, firstResults, 0);
            double[] values = new double[40];
            PolynomialAlgorithms.evaluatePolynomialWithoutDerivatives(
                parameter, degree, dimension, degree * dimension, coefficients, 0, values, 0);
            for (int component = 0; component < dimension; component++) {
                double constantTerm = coefficients[component];
                double linearTerm = coefficients[dimension + component];
                double quadraticTerm = coefficients[2 * dimension + component];
                double cubicTerm = coefficients[3 * dimension + component];
                double value =
                    ((cubicTerm * parameter + quadraticTerm) * parameter + linearTerm) * parameter + constantTerm;
                double firstDerivative = (3.0 * cubicTerm * parameter + 2.0 * quadraticTerm) * parameter + linearTerm;
                double secondDerivative = 6.0 * cubicTerm * parameter + 2.0 * quadraticTerm;
                assertThat(values[component]).isEqualTo(value);
                assertThat(firstResults[component]).isEqualTo(value);
                assertThat(firstResults[dimension + component]).isEqualTo(firstDerivative);
                assertThat(results[component]).isEqualTo(value);
                assertThat(results[dimension + component]).isEqualTo(firstDerivative);
                assertThat(results[2 * dimension + component]).isEqualTo(secondDerivative);
            }
        }
    }
}
