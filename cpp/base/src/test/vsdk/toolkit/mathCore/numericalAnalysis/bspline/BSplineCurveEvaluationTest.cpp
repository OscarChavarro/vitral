#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"

#include <gtest/gtest.h>

namespace
{
constexpr int    DEGREE         = 3;
constexpr int    DIMENSION      = 2;
constexpr double TOLERANCE      = 1e-12;
constexpr double INITIAL_RESULT = 100.; // the results must not depend on what the arrays had

/** The curve ((1 - t)^3, t^3) in [0, 1], or ((1 - t)^3, 2 t^3) / (1 + t) with its weights. */
class CubicSample
{
public:
  CubicSample()
      : flatKnots(1, 2 * (DEGREE + 1))
  {
    for (int index = flatKnots.getLower(); index <= flatKnots.getUpper(); ++index)
    {
      flatKnots(index) = index <= DEGREE + 1 ? 0. : 1.;
    }
    for (double& value : results)
    {
      value = INITIAL_RESULT;
    }
    for (double& value : weightResults)
    {
      value = INITIAL_RESULT;
    }
  }

  void evaluate(const double parameter, const int derivativeRequest, const int extrapolationDegree)
  {
    int extrapolationModes[2] = {extrapolationDegree, extrapolationDegree};
    BSplineCurveAlgorithms::evaluate(
      parameter, false, derivativeRequest, extrapolationModes[0], DEGREE, flatKnots, DIMENSION, poles[0], results[0]);
  }

  void evaluateWithWeights(const double parameter, const int derivativeRequest, const int extrapolationDegree)
  {
    int extrapolationModes[2] = {extrapolationDegree, extrapolationDegree};
    BSplineCurveAlgorithms::evaluate(parameter, false, derivativeRequest, extrapolationModes[0], DEGREE, flatKnots,
      DIMENSION, poles[0], weights[0], results[0], weightResults[0]);
  }

  double getResult(const int derivative, const int coordinate) const { return results[derivative * DIMENSION + coordinate]; }

  double getWeightResult(const int derivative) const { return weightResults[derivative]; }

private:
  RangedArray<double> flatKnots;
  double              poles[(DEGREE + 1) * DIMENSION] = {1., 0., 0., 0., 0., 0., 0., 1.};
  double              weights[DEGREE + 1]             = {1., 4. / 3., 5. / 3., 2.};
  double              results[(DEGREE + 1) * DIMENSION];
  double              weightResults[DEGREE + 1];
};
} // namespace

TEST(BSplineCurveEvaluationTest, ExtrapolationOfLowerDegreeIsTheTaylorExpansionAtTheEnd)
{
  CubicSample sample;
  sample.evaluate(1.5, 0, 1);
  EXPECT_NEAR(sample.getResult(0, 0), 0., TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 2.5, TOLERANCE);
  sample.evaluate(-0.5, 0, 1);
  EXPECT_NEAR(sample.getResult(0, 0), 2.5, TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 0., TOLERANCE);

  sample.evaluate(1.5, 1, 2);
  EXPECT_NEAR(sample.getResult(0, 0), 0., TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 3.25, TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 0), 0., TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 1), 6., TOLERANCE);
  sample.evaluate(-0.5, 1, 2);
  EXPECT_NEAR(sample.getResult(0, 0), 3.25, TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 0., TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 0), -6., TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 1), 0., TOLERANCE);

  sample.evaluate(1.5, 0, DEGREE);
  EXPECT_NEAR(sample.getResult(0, 0), -0.125, TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 3.375, TOLERANCE);
}

TEST(BSplineCurveEvaluationTest, ExtrapolationOfLowerDegreeAlsoExpandsTheWeights)
{
  CubicSample sample;
  sample.evaluateWithWeights(1.5, 0, 1);
  EXPECT_NEAR(sample.getResult(0, 0), 0., TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 5., TOLERANCE);
  EXPECT_NEAR(sample.getWeightResult(0), 2.5, TOLERANCE);

  sample.evaluateWithWeights(-0.5, 1, 2);
  EXPECT_NEAR(sample.getResult(0, 0), 3.25, TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 0., TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 0), -6., TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 1), 0., TOLERANCE);
  EXPECT_NEAR(sample.getWeightResult(0), 0.5, TOLERANCE);
  EXPECT_NEAR(sample.getWeightResult(1), 1., TOLERANCE);
}

TEST(BSplineCurveEvaluationTest, WeightsAreEvaluatedOverAnyInitialContent)
{
  CubicSample sample;
  sample.evaluateWithWeights(0.5, 2, DEGREE);
  EXPECT_NEAR(sample.getResult(0, 0), 0.125, TOLERANCE);
  EXPECT_NEAR(sample.getResult(0, 1), 0.25, TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 0), -0.75, TOLERANCE);
  EXPECT_NEAR(sample.getResult(1, 1), 1.5, TOLERANCE);
  EXPECT_NEAR(sample.getResult(2, 0), 3., TOLERANCE);
  EXPECT_NEAR(sample.getResult(2, 1), 6., TOLERANCE);
  EXPECT_NEAR(sample.getWeightResult(0), 1.5, TOLERANCE);
  EXPECT_NEAR(sample.getWeightResult(1), 1., TOLERANCE);
  EXPECT_NEAR(sample.getWeightResult(2), 0., TOLERANCE);
  EXPECT_EQ(sample.getWeightResult(3), INITIAL_RESULT);
}
