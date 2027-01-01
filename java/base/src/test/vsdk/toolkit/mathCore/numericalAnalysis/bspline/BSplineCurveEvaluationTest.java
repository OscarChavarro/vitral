package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import java.util.Arrays;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.NurbsTestDirection;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class BSplineCurveEvaluationTest
{
    private static final int DEGREE = 3;
    private static final int DIMENSION = 2;
    private static final double TOLERANCE = 1e-12;
    /** The results must not depend on what the arrays had. */
    private static final double INITIAL_RESULT = 100.0;

    /** The curve ((1 - t)^3, t^3) in [0, 1], or ((1 - t)^3, 2 t^3) / (1 + t) with its weights. */
    private static final class CubicSample
    {
        private final RangedArrayOfDoubles flatKnots =
            NurbsTestDirection.toArray(0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0);
        private final double[] poles = {1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0};
        private final double[] weights = {1.0, 4.0 / 3.0, 5.0 / 3.0, 2.0};
        private final double[] results = new double[(DEGREE + 1) * DIMENSION];
        private final double[] weightResults = new double[DEGREE + 1];

        private CubicSample()
        {
            Arrays.fill(results, INITIAL_RESULT);
            Arrays.fill(weightResults, INITIAL_RESULT);
        }

        private void evaluate(double parameter, int derivativeRequest, int extrapolationDegree)
        {
            int[] extrapolationModes = {extrapolationDegree, extrapolationDegree};
            BSplineCurveAlgorithms.evaluate(parameter, false, derivativeRequest, extrapolationModes, 0, DEGREE,
                flatKnots, DIMENSION, poles, 0, results, 0);
        }

        private void evaluateWithWeights(double parameter, int derivativeRequest, int extrapolationDegree)
        {
            int[] extrapolationModes = {extrapolationDegree, extrapolationDegree};
            BSplineCurveAlgorithms.evaluate(parameter, false, derivativeRequest, extrapolationModes, 0, DEGREE,
                flatKnots, DIMENSION, poles, 0, weights, 0, results, 0, weightResults, 0);
        }
    }

    private static void expectStart(double[] values, double... expected)
    {
        for (int index = 0; index < expected.length; index++) {
            assertThat(values[index]).as("value %d", index).isCloseTo(expected[index], within(TOLERANCE));
        }
    }

    @Test
    void ExtrapolationOfLowerDegreeIsTheTaylorExpansionAtTheEnd()
    {
        CubicSample sample = new CubicSample();
        sample.evaluate(1.5, 0, 1);
        expectStart(sample.results, 0.0, 2.5);
        sample.evaluate(-0.5, 0, 1);
        expectStart(sample.results, 2.5, 0.0);
        sample.evaluate(1.5, 1, 2);
        expectStart(sample.results, 0.0, 3.25, 0.0, 6.0);
        sample.evaluate(-0.5, 1, 2);
        expectStart(sample.results, 3.25, 0.0, -6.0, 0.0);
        sample.evaluate(1.5, 0, DEGREE);
        expectStart(sample.results, -0.125, 3.375);
    }

    @Test
    void ExtrapolationOfLowerDegreeAlsoExpandsTheWeights()
    {
        CubicSample sample = new CubicSample();
        sample.evaluateWithWeights(1.5, 0, 1);
        expectStart(sample.results, 0.0, 5.0);
        expectStart(sample.weightResults, 2.5);
        sample.evaluateWithWeights(-0.5, 1, 2);
        expectStart(sample.results, 3.25, 0.0, -6.0, 0.0);
        expectStart(sample.weightResults, 0.5, 1.0);
    }

    @Test
    void WeightsAreEvaluatedOverAnyInitialContent()
    {
        CubicSample sample = new CubicSample();
        sample.evaluateWithWeights(0.5, 2, DEGREE);
        expectStart(sample.results, 0.125, 0.25, -0.75, 1.5, 3.0, 6.0);
        expectStart(sample.weightResults, 1.5, 1.0, 0.0);
        assertThat(sample.weightResults[3]).isEqualTo(INITIAL_RESULT);
    }
}
