package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

import java.util.function.IntUnaryOperator;

/** Evaluation of the value of a polynomial with coefficients of any number of dimensions. */
public class PolynomialEvaluation
{
    public static double multiplyAdd(double multiplicand, double multiplier, double addend)
    {
        return multiplicand * multiplier + addend;
    }

    /**
     * Horner evaluation with highest-order coefficient rows first.
     * Each row contains at least dimension elements, and so does the result.
     * The result must not overwrite coefficient rows that are still needed.
     *
     * @param coefficientPosition for each step, the position in coefficients of the first element of its row
     */
    public static void evaluatePolynomialValue(int degree, int dimension, double parameter, double[] coefficients,
        IntUnaryOperator coefficientPosition, double[] result, int resultOffset)
    {
        int firstCoefficients = coefficientPosition.applyAsInt(0);
        for (int coordinate = 0; coordinate < dimension; ++coordinate) {
            result[resultOffset + coordinate] = coefficients[firstCoefficients + coordinate];
        }
        for (int step = 1; step <= degree; ++step) {
            int stepCoefficients = coefficientPosition.applyAsInt(step);
            for (int coordinate = 0; coordinate < dimension; ++coordinate) {
                result[resultOffset + coordinate] = multiplyAdd(result[resultOffset + coordinate], parameter,
                    coefficients[stepCoefficients + coordinate]);
            }
        }
    }
}
