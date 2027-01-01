#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/AlternateCurveEvaluation.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

#include <gtest/gtest.h>

#include <cmath>
#include <memory>

namespace
{
constexpr double PI = 3.141592653589793;

void expectNear(const Vector3Dd& expected, const Vector3Dd& value, const char* what, const double parameter)
{
  EXPECT_LE(value.distance(expected), 1e-10 * (1. + expected.length())) << what << " at " << parameter;
}

/** Circle of radius 1 in four arcs: each one is a parabola in homogeneous coordinates. */
class CircleCurve : public NurbsCurve
{
private:
  static RangedArray<Vector3Dd> getCirclePoles()
  {
    RangedArray<Vector3Dd> poles(1, 9);
    for (int index = 1; index <= 9; index++)
    {
      const double angle  = (index - 1) * PI / 4.;
      const double radius = index % 2 == 0 ? std::sqrt(2.) : 1.;
      poles(index)        = Vector3Dd(radius * std::cos(angle), radius * std::sin(angle), 0.);
    }
    poles(9) = poles(1);
    return poles;
  }

  static RangedArray<double> getCircleWeights()
  {
    RangedArray<double> weights(1, 9);
    for (int index = 1; index <= 9; index++)
    {
      weights(index) = index % 2 == 0 ? std::sqrt(0.5) : 1.;
    }
    return weights;
  }

public:
  CircleCurve()
      : NurbsCurve(getCirclePoles(), getCircleWeights(), NurbsTestDirection::toArray<double>({0., 1., 2., 3., 4.}),
                   NurbsTestDirection::toArray<int>({3, 2, 2, 2, 3}), 2)
  {
  }
};

/** Answers with a fixed value the evaluations whose number of derivatives is the given one, and only these. */
class FixedEvaluation : public AlternateCurveEvaluation
{
private:
  int answeredOrder;

public:
  bool rejectsTheCurve = false;
  int  validations     = 0;

  explicit FixedEvaluation(const int answeredOrder) : answeredOrder(answeredOrder) {}

  static Vector3Dd getFixed() { return Vector3Dd(100., 200., 300.); }

  bool tryEvaluatePoint(const double, Vector3Dd& result) override
  {
    result = getFixed();
    return answeredOrder == 0;
  }

  bool tryEvaluateUpToFirstDerivative(const double, DifferentiableCurve::ValuesUpToFirstDerivative& result) override
  {
    result.setFirstDerivative(getFixed());
    return answeredOrder == 1;
  }

  bool tryEvaluateUpToSecondDerivative(const double, DifferentiableCurve::ValuesUpToSecondDerivative& result) override
  {
    result.setSecondDerivative(getFixed());
    return answeredOrder == 2;
  }

  bool tryEvaluateUpToThirdDerivative(const double, DifferentiableCurve::ValuesUpToThirdDerivative& result) override
  {
    result.setThirdDerivative(getFixed());
    return answeredOrder == 3;
  }

  bool tryEvaluateDerivative(const double, const int, Vector3Dd& result) override
  {
    result = getFixed();
    return answeredOrder == 4;
  }

  void validate(const DifferentiableCurve*) override
  {
    validations++;
    if (rejectsTheCurve)
    {
      throw java::IllegalArgumentException("FixedEvaluation");
    }
  }
};
} // namespace

TEST(NurbsCurveEvaluationTest, PointsAndDerivativesAreTheOnesOfTheDefinition)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    for (const bool rational : {false, true})
    {
      SCOPED_TRACE(testing::Message() << "degree " << direction.degree << ", periodic " << direction.periodic << ", rational " << rational);
      const SampleNurbsCurve curve(direction, rational);
      EXPECT_EQ(curve.isRational(), rational);
      for (const double parameter : getNurbsTestParameters(curve.getKnotSequence(), direction.degree))
      {
        Vector3Dd expected[4];
        for (int order = 0; order <= 3; order++)
        {
          expected[order] = NurbsTestReference::derivative(curve, parameter, order);
        }
        expectNear(expected[0], curve.evaluatePoint(parameter), "point", parameter);

        Vector3Dd point, first, second, third;
        curve.computeUpToFirstDerivative(parameter, point, first);
        expectNear(expected[0], point, "point of D1", parameter);
        expectNear(expected[1], first, "first derivative of D1", parameter);

        curve.computeUpToSecondDerivative(parameter, point, first, second);
        expectNear(expected[0], point, "point of D2", parameter);
        expectNear(expected[1], first, "first derivative of D2", parameter);
        expectNear(expected[2], second, "second derivative of D2", parameter);

        curve.computeUpToThirdDerivative(parameter, point, first, second, third);
        expectNear(expected[0], point, "point of D3", parameter);
        expectNear(expected[1], first, "first derivative of D3", parameter);
        expectNear(expected[2], second, "second derivative of D3", parameter);
        expectNear(expected[3], third, "third derivative of D3", parameter);

        // Also the orders greater than the degree, that are not zero only in a rational curve
        for (int order = 1; order <= 5; order++)
        {
          expectNear(NurbsTestReference::derivative(curve, parameter, order), curve.evaluateDerivative(parameter, order), "derivative",
                     parameter);
        }
      }
    }
  }
}

TEST(NurbsCurveEvaluationTest, TheEndOfTheDomainBelongsToTheLastInterval)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    if (direction.periodic)
    {
      continue;
    }
    const SampleNurbsCurve            curve(direction, true);
    const double                      end    = curve.getLastParameter();
    const DifferentiableCurve::ValuesUpToThirdDerivative result = curve.evaluateUpToThirdDerivative(end);
    expectNear(NurbsTestReference::derivative(curve, end, 0), result.getPoint(), "point", end);
    expectNear(NurbsTestReference::derivative(curve, end, 1), result.getFirstDerivative(), "first derivative", end);
    expectNear(NurbsTestReference::derivative(curve, end, 2), result.getSecondDerivative(), "second derivative", end);
    expectNear(NurbsTestReference::derivative(curve, end, 3), result.getThirdDerivative(), "third derivative", end);
    expectNear(curve.getEndPoint(), result.getPoint(), "end point", end);
    expectNear(curve.getStartPoint(), curve.evaluatePoint(curve.getFirstParameter()), "start point", curve.getFirstParameter());
  }
}

TEST(NurbsCurveEvaluationTest, OutsideOfTheDomainTheEndPolynomialsContinue)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    if (direction.periodic)
    {
      continue;
    }
    const SampleNurbsCurve curve(direction, false);
    for (const double parameter : {curve.getFirstParameter() - 0.4, curve.getLastParameter() + 0.4})
    {
      const DifferentiableCurve::ValuesUpToSecondDerivative result = curve.evaluateUpToSecondDerivative(parameter);
      expectNear(NurbsTestReference::derivative(curve, parameter, 0), result.getPoint(), "point", parameter);
      expectNear(NurbsTestReference::derivative(curve, parameter, 1), result.getFirstDerivative(), "first derivative", parameter);
      expectNear(NurbsTestReference::derivative(curve, parameter, 2), result.getSecondDerivative(), "second derivative", parameter);
    }
  }
}

TEST(NurbsCurveEvaluationTest, APeriodicCurveRepeatsInEveryPeriod)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    if (!direction.periodic)
    {
      continue;
    }
    const SampleNurbsCurve curve(direction, true);
    const double           period = curve.getPeriod();
    EXPECT_EQ(period, direction.knotValues.back() - direction.knotValues.front());
    EXPECT_TRUE(curve.isClosed());
    for (const double parameter : {1.25, 2.5, 3.75})
    {
      for (const int numberOfPeriods : {-3, -1, 1, 2})
      {
        const double shifted = parameter + numberOfPeriods * period;
        double       normalized = shifted;
        curve.normalizeParameter(normalized);
        EXPECT_NEAR(normalized, parameter, 1e-14);
        const DifferentiableCurve::ValuesUpToThirdDerivative result = curve.evaluateUpToThirdDerivative(shifted);
        expectNear(NurbsTestReference::derivative(curve, parameter, 0), result.getPoint(), "point", shifted);
        expectNear(NurbsTestReference::derivative(curve, parameter, 3), result.getThirdDerivative(), "third derivative", shifted);
        expectNear(NurbsTestReference::derivative(curve, parameter, 2), curve.evaluateDerivative(shifted, 2), "derivative", shifted);
      }
    }
  }
}

TEST(NurbsCurveEvaluationTest, LocalEvaluationUsesThePolynomialOfTheInterval)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    for (const bool rational : {false, true})
    {
      SCOPED_TRACE(testing::Message() << "degree " << direction.degree << ", periodic " << direction.periodic << ", rational " << rational);
      const SampleNurbsCurve curve(direction, rational);
      for (int knotIndex = curve.getFirstUKnotIndex(); knotIndex < curve.getLastUKnotIndex(); knotIndex++)
      {
        const double start  = curve.getKnot(knotIndex);
        const double length = curve.getKnot(knotIndex + 1) - start;
        const int    span   = NurbsTestReference::findSpanOfKnot(curve.getKnotSequence(), start);
        for (const double share : {0., 0.4, 1.})
        {
          const double parameter = start + share * length;
          Vector3Dd    expected[4];
          for (int order = 0; order <= 3; order++)
          {
            expected[order] = NurbsTestReference::derivativeInSpan(curve, span, parameter, order);
          }
          Vector3Dd point, first, second, third;
          expectNear(expected[0], curve.evaluateLocalPoint(parameter, knotIndex, knotIndex + 1), "point", parameter);
          curve.computeLocalPoint(parameter, knotIndex, knotIndex + 1, point);
          expectNear(expected[0], point, "point of D0", parameter);
          curve.computeLocalUpToFirstDerivative(parameter, knotIndex, knotIndex + 1, point, first);
          expectNear(expected[0], point, "point of D1", parameter);
          expectNear(expected[1], first, "first derivative of D1", parameter);
          curve.computeLocalUpToSecondDerivative(parameter, knotIndex, knotIndex + 1, point, first, second);
          expectNear(expected[1], first, "first derivative of D2", parameter);
          expectNear(expected[2], second, "second derivative of D2", parameter);
          curve.computeLocalUpToThirdDerivative(parameter, knotIndex, knotIndex + 1, point, first, second, third);
          expectNear(expected[0], point, "point of D3", parameter);
          expectNear(expected[2], second, "second derivative of D3", parameter);
          expectNear(expected[3], third, "third derivative of D3", parameter);
          expectNear(expected[2], curve.evaluateLocalDerivative(parameter, knotIndex, knotIndex + 1, 2), "derivative", parameter);
        }
      }
    }
  }
}

TEST(NurbsCurveEvaluationTest, WrongArgumentsOfTheEvaluationThrow)
{
  const SampleNurbsCurve curve(getNurbsTestDirections()[2], false);
  Vector3Dd              point, first;
  EXPECT_THROW(curve.evaluateDerivative(0.5, 0), java::IllegalArgumentException);
  EXPECT_THROW(curve.evaluateLocalPoint(0.5, 2, 2), InvalidBSplineException);
  EXPECT_THROW(curve.computeLocalUpToFirstDerivative(0.5, 2, 2, point, first), InvalidBSplineException);
}

TEST(NurbsCurveEvaluationTest, ACircleIsExact)
{
  const CircleCurve circle;
  for (int sample = 0; sample < 40; sample++)
  {
    const double                      parameter = sample / 10.;
    const DifferentiableCurve::ValuesUpToSecondDerivative result    = circle.evaluateUpToSecondDerivative(parameter);
    const Vector3Dd                   tangent   = result.getFirstDerivative();
    EXPECT_NEAR(result.getPoint().length(), 1., 1e-15);
    EXPECT_NEAR(result.getPoint().dotProduct(tangent), 0., 1e-14);
    // The curvature of a circle of radius 1
    EXPECT_NEAR(tangent.crossProduct(result.getSecondDerivative()).z() / std::pow(tangent.length(), 3.), 1., 1e-13);
  }
  EXPECT_TRUE(circle.isClosed());
  EXPECT_FALSE(circle.isPeriodic());
}

TEST(NurbsCurveEvaluationTest, TangentContinuityLooksAtTheDirectionsAndNotOnlyAtTheKnots)
{
  CircleCurve circle;
  EXPECT_EQ(circle.getContinuity(), CONTINUITY_C0);
  EXPECT_FALSE(circle.hasContinuityOrder(1));
  EXPECT_TRUE(circle.isTangentContinuous(0., 4., 1e-10));
  circle.setPeriodic();
  EXPECT_TRUE(circle.isTangentContinuous(3.5, 4.5, 1e-10));

  // The poles 1, 2 and 3 of a polyline are not in a line
  SampleNurbsCurve polyline(getNurbsTestDirections()[0], false);
  EXPECT_FALSE(polyline.isTangentContinuous(0., 3., 1e-3));
  EXPECT_FALSE(polyline.isTangentContinuous(0.5, 1.5, 1e-3));
  EXPECT_TRUE(polyline.isTangentContinuous(1.2, 1.8, 1e-3));
  EXPECT_TRUE(polyline.isTangentContinuous(0., 3., PI));
  polyline.setPole(2, polyline.getPole(1));
  EXPECT_FALSE(polyline.isTangentContinuous(0., 3., PI)); // there is no tangent
}

TEST(NurbsCurveEvaluationTest, ThePeriodicSeamIsAlsoAKnot)
{
  // A triangle that starts at a vertex: the seam is as much a corner as the knots 1 and 2
  const NurbsTestDirection triangle{1, {0., 1., 2., 3.}, {1, 1, 1, 1}, true};
  const SampleNurbsCurve   curve(triangle, false);
  EXPECT_TRUE(curve.isTangentContinuous(0.2, 0.8, 1e-3));
  EXPECT_TRUE(curve.isTangentContinuous(3.2, 3.8, 1e-3));
  EXPECT_FALSE(curve.isTangentContinuous(2.5, 3.5, 1e-3));
  EXPECT_FALSE(curve.isTangentContinuous(-0.5, 0.5, 1e-3));
  EXPECT_FALSE(curve.isTangentContinuous(0., 0.5, 1e-3));
  EXPECT_FALSE(curve.isTangentContinuous(0.2, 9.1, 1e-3));
}

TEST(NurbsCurveEvaluationTest, KnotsDefineTheFormAndTheContinuity)
{
  struct Expected
  {
    BSplineKnotDistribution distribution;
    ContinuityOrder             continuity;
    int                         firstKnot;
    int                         lastKnot;
  };
  const Expected expected[] = {
    {KNOT_DISTRIBUTION_PIECEWISE_BEZIER, CONTINUITY_C0, 1, 4}, {KNOT_DISTRIBUTION_PIECEWISE_BEZIER, CONTINUITY_CN, 1, 2},
    {KNOT_DISTRIBUTION_NON_UNIFORM, CONTINUITY_C1, 1, 4},      {KNOT_DISTRIBUTION_UNIFORM, CONTINUITY_C2, 4, 7},
    {KNOT_DISTRIBUTION_NON_UNIFORM, CONTINUITY_C2, 1, 3},      {KNOT_DISTRIBUTION_PIECEWISE_BEZIER, CONTINUITY_CN, 1, 2},
    {KNOT_DISTRIBUTION_NON_UNIFORM, CONTINUITY_C1, 1, 4},      {KNOT_DISTRIBUTION_NON_UNIFORM, CONTINUITY_C1, 1, 4},
  };
  const std::vector<NurbsTestDirection> directions = getNurbsTestDirections();
  for (size_t index = 0; index < directions.size(); index++)
  {
    SCOPED_TRACE(testing::Message() << "direction " << index);
    const SampleNurbsCurve curve(directions[index], false);
    EXPECT_EQ(curve.getKnotDistribution(), expected[index].distribution);
    EXPECT_EQ(curve.getContinuity(), expected[index].continuity);
    EXPECT_EQ(curve.getFirstUKnotIndex(), expected[index].firstKnot);
    EXPECT_EQ(curve.getLastUKnotIndex(), expected[index].lastKnot);
    EXPECT_EQ(curve.getFirstParameter(), curve.getKnot(expected[index].firstKnot));
    EXPECT_EQ(curve.getLastParameter(), curve.getKnot(expected[index].lastKnot));
  }
}

TEST(NurbsCurveEvaluationTest, FlatKnotsOfAPeriodicCurveContinueBeforeAndAfterThePeriod)
{
  const SampleNurbsCurve curve(NurbsTestDirection{2, {0., 1., 3., 4.}, {1, 1, 1, 1}, true}, false);
  const double           expected[] = {-3., -1., 0., 1., 3., 4., 5., 7.};
  ASSERT_EQ(curve.getKnotSequence().getLength(), 8);
  for (int index = 1; index <= 8; index++)
  {
    EXPECT_EQ(curve.getKnotSequence()(index), expected[index - 1]) << index;
  }
}

TEST(NurbsCurveEvaluationTest, LocateFindsTheKnotsAroundTheParameter)
{
  const SampleNurbsCurve curve(getNurbsTestDirections()[2], false); // knots 0, 1, 2.5 and 3, multiplicities 4, 1, 2 and 4
  const auto             expectLocated = [&](const double parameter, const bool withRepetition, const int first, const int last) {
    int firstKnot = -1;
    int lastKnot  = -1;
    curve.locateUParameter(parameter, 1e-6, firstKnot, lastKnot, withRepetition);
    EXPECT_EQ(firstKnot, first) << parameter;
    EXPECT_EQ(lastKnot, last) << parameter;
  };
  expectLocated(1.7, false, 2, 3);
  expectLocated(1. + 1e-7, false, 2, 2);
  expectLocated(1. - 1e-7, false, 2, 2);
  expectLocated(-1., false, 0, 1);
  expectLocated(4., false, 4, 5);
  expectLocated(3., false, 4, 4);
  expectLocated(1.7, true, 5, 6);

  const SampleNurbsCurve periodic(getNurbsTestDirections()[6], false); // knots 0, 1, 3 and 4
  int                    firstKnot, lastKnot;
  periodic.locateUParameter(4. + 2., 1e-6, firstKnot, lastKnot);
  EXPECT_EQ(firstKnot, 2);
  EXPECT_EQ(lastKnot, 3);
}

TEST(NurbsCurveEvaluationTest, ResolutionLimitsTheDistanceBetweenPoints)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    for (const bool rational : {false, true})
    {
      SCOPED_TRACE(testing::Message() << "degree " << direction.degree << ", periodic " << direction.periodic << ", rational " << rational);
      SampleNurbsCurve curve(direction, rational);
      const double     tolerance = 0.01;
      double           parametricTolerance = 0.;
      curve.computeParametricTolerance(tolerance, parametricTolerance);
      ASSERT_GT(parametricTolerance, 0.);
      double maximumSpeed = 0.;
      for (int sample = 0; sample < 500; sample++)
      {
        const double parameter =
          curve.getFirstParameter() + (curve.getLastParameter() - curve.getFirstParameter()) * sample / 500.;
        maximumSpeed = std::fmax(maximumSpeed, curve.evaluateUpToFirstDerivative(parameter).getFirstDerivative().length());
      }
      EXPECT_LE(maximumSpeed * parametricTolerance, tolerance * (1. + 1e-12));
      // It is a bound, but not a useless one
      EXPECT_GE(maximumSpeed * parametricTolerance, tolerance * 0.02);
    }
  }
}

TEST(NurbsCurveEvaluationTest, ResolutionIsComputedAgainAfterAChange)
{
  RangedArray<Vector3Dd> poles(1, 2);
  poles(1) = Vector3Dd(0., 0., 0.);
  poles(2) = Vector3Dd(4., 0., 0.);
  NurbsCurve line(poles, NurbsTestDirection::toArray<double>({0., 1.}), NurbsTestDirection::toArray<int>({2, 2}), 1);
  double     parametricTolerance;
  line.computeParametricTolerance(1., parametricTolerance);
  EXPECT_DOUBLE_EQ(parametricTolerance, 0.25);
  line.setPole(2, Vector3Dd(8., 0., 0.));
  line.computeParametricTolerance(1., parametricTolerance);
  EXPECT_DOUBLE_EQ(parametricTolerance, 0.125);
}

TEST(NurbsCurveEvaluationTest, TheAlternateEvaluationIsAskedFirst)
{
  for (int answeredOrder = -1; answeredOrder <= 4; answeredOrder++)
  {
    SampleNurbsCurve curve(getNurbsTestDirections()[2], true);
    FixedEvaluation  alternate(answeredOrder);
    curve.setAlternateEvaluation(&alternate);
    EXPECT_EQ(alternate.validations, 1);
    EXPECT_EQ(curve.getAlternateEvaluation(), &alternate);

    const auto expectAnswer = [&](const int order, const int derivative, const Vector3Dd& value) {
      expectNear(order == answeredOrder ? FixedEvaluation::getFixed() : NurbsTestReference::derivative(curve, 0.4, derivative), value,
                 "value", 0.4);
    };
    expectAnswer(0, 0, curve.evaluatePoint(0.4));
    expectAnswer(1, 1, curve.evaluateUpToFirstDerivative(0.4).getFirstDerivative());
    expectAnswer(2, 2, curve.evaluateUpToSecondDerivative(0.4).getSecondDerivative());
    expectAnswer(3, 3, curve.evaluateUpToThirdDerivative(0.4).getThirdDerivative());
    expectAnswer(4, 2, curve.evaluateDerivative(0.4, 2));
  }
}

TEST(NurbsCurveEvaluationTest, TheAlternateEvaluationIsForgottenWithTheShape)
{
  SampleNurbsCurve curve(getNurbsTestDirections()[2], false);
  FixedEvaluation  alternate(0);
  curve.setAlternateEvaluation(&alternate);
  const std::unique_ptr<NurbsCurve> copy(curve.copy());
  EXPECT_EQ(copy->getAlternateEvaluation(), &alternate);

  curve.increaseDegree(3); // it changes nothing
  EXPECT_TRUE(curve.hasAlternateEvaluation());
  curve.setPole(1, Vector3Dd(9., 9., 9.));
  EXPECT_FALSE(curve.hasAlternateEvaluation());
  expectNear(Vector3Dd(9., 9., 9.), curve.evaluatePoint(0.), "point", 0.);
  EXPECT_TRUE(copy->hasAlternateEvaluation());

  alternate.rejectsTheCurve = true;
  EXPECT_THROW(curve.setAlternateEvaluation(&alternate), java::IllegalArgumentException);
  EXPECT_FALSE(curve.hasAlternateEvaluation());
  curve.setAlternateEvaluation(nullptr);
  EXPECT_FALSE(curve.hasAlternateEvaluation());
}
