#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/NoSuchElementException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

#include <gtest/gtest.h>

#include <memory>

namespace
{
constexpr double TOLERANCE = 1e-9;

/** Both curves have the same points in an interval of the parameters. */
void expectSameShape(const NurbsCurve& expected, const NurbsCurve& curve, const double first, const double last)
{
  double greatestDistance = 0.;
  double farthest         = first;
  for (int sample = 0; sample <= 40; sample++)
  {
    const double parameter = first + (last - first) * sample / 40.;
    const double distance  = curve.evaluatePoint(parameter).distance(expected.evaluatePoint(parameter));
    if (!(distance <= greatestDistance))
    {
      greatestDistance = distance;
      farthest         = parameter;
    }
  }
  EXPECT_LE(greatestDistance, TOLERANCE) << "at " << farthest;
}

void expectSameShape(const NurbsCurve& expected, const NurbsCurve& curve)
{
  EXPECT_NEAR(curve.getFirstParameter(), expected.getFirstParameter(), 1e-14);
  EXPECT_NEAR(curve.getLastParameter(), expected.getLastParameter(), 1e-14);
  expectSameShape(expected, curve, expected.getFirstParameter(), expected.getLastParameter());
}

/** Calls a function with each direction, with weights and without them. */
template <class FunctionType>
void forEachSample(FunctionType function)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    for (const bool rational : {false, true})
    {
      SCOPED_TRACE(testing::Message() << "degree " << direction.degree << ", periodic " << direction.periodic << ", rational " << rational);
      function(direction, rational);
    }
  }
}

const NurbsTestDirection CUBIC{3, {0., 1., 2., 3., 4.}, {4, 1, 1, 1, 4}, false};
const NurbsTestDirection PERIODIC_CUBIC{3, {0., 1., 2., 3., 4., 5.}, {1, 1, 1, 1, 1, 1}, true};
} // namespace

TEST(NurbsCurveModificationTest, IncreaseDegreeKeepsTheShapeAndTheContinuity)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    for (const int step : {1, 3})
    {
      SampleNurbsCurve curve(direction, rational);
      curve.increaseDegree(direction.degree + step);
      EXPECT_EQ(curve.getDegree(), direction.degree + step);
      EXPECT_EQ(curve.isRational(), rational);
      EXPECT_EQ(curve.isPeriodic(), direction.periodic);
      expectSameShape(original, curve);
      const int maximumOrder = original.getContinuity() == CONTINUITY_CN ? 0 : direction.degree;
      for (int order = 0; order <= maximumOrder; order++)
      {
        EXPECT_EQ(curve.hasContinuityOrder(order), original.hasContinuityOrder(order)) << order;
      }
    }
  });
}

TEST(NurbsCurveModificationTest, IncreaseDegreeOfAPeriodicCurveWithSymmetricKnots)
{
  for (const std::vector<int>& multiplicities :
       {std::vector<int>{1, 1, 1, 1, 1}, std::vector<int>{2, 1, 1, 1, 2}, std::vector<int>{1, 2, 1, 2, 1}, std::vector<int>{2, 2, 2, 2, 2}})
  {
    const NurbsTestDirection direction{2, {0., 1., 2., 3., 4.}, multiplicities, true};
    const SampleNurbsCurve   original(direction, true);
    SampleNurbsCurve         curve(direction, true);
    curve.increaseDegree(4);
    EXPECT_TRUE(curve.isPeriodic());
    EXPECT_EQ(curve.getMultiplicity(2), multiplicities[1] + 2);
    expectSameShape(original, curve);
  }
}

TEST(NurbsCurveModificationTest, IncreaseDegreeOfAPeriodicCurveWithAsymmetricKnots)
{
  for (const std::vector<int>& multiplicities : {std::vector<int>{2, 1, 1, 2, 2}, std::vector<int>{2, 2, 1, 1, 2}})
  {
    const NurbsTestDirection direction{2, {0., 1., 2., 3., 4.}, multiplicities, true};
    const SampleNurbsCurve   original(direction, false);
    SampleNurbsCurve         curve(direction, false);
    curve.increaseDegree(3);
    expectSameShape(original, curve);
  }
}

TEST(NurbsCurveModificationTest, MultiplicitiesOfKnotsOutOfTheDomainAreRejected)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    SampleNurbsCurve       curve(direction, rational);
    const int              first = curve.getFirstUKnotIndex();
    const int              last  = curve.getLastUKnotIndex();
    for (const int index : {-1, 0, first - 1, last + 1, last + 20})
    {
      EXPECT_THROW(curve.increaseMultiplicity(index, 2), java::IndexOutOfBoundsException);
      EXPECT_THROW(curve.incrementMultiplicity(index, index, 1), java::IndexOutOfBoundsException);
    }
    EXPECT_THROW(curve.increaseMultiplicity(first, last + 1, 2), java::IndexOutOfBoundsException);
    EXPECT_THROW(curve.incrementMultiplicity(first - 1, last, 1), java::IndexOutOfBoundsException);
    EXPECT_EQ(curve.getNumberOfPoles(), original.getNumberOfPoles());
    expectSameShape(original, curve);
  });
}

TEST(NurbsCurveModificationTest, IncreaseDegreeHasLimits)
{
  const SampleNurbsCurve original(CUBIC, true);
  SampleNurbsCurve       curve(CUBIC, true);
  EXPECT_THROW(curve.increaseDegree(2), InvalidBSplineException);
  EXPECT_THROW(curve.increaseDegree(NurbsCurve::getMaximumDegree() + 1), InvalidBSplineException);
  EXPECT_EQ(curve.getDegree(), 3);
  curve.increaseDegree(NurbsCurve::getMaximumDegree());
  EXPECT_EQ(curve.getDegree(), 25);
  expectSameShape(original, curve);
}

TEST(NurbsCurveModificationTest, InsertedKnotsKeepTheShape)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    SampleNurbsCurve       curve(direction, rational);
    const double           first  = curve.getFirstParameter();
    const double           length = curve.getLastParameter() - first;
    curve.insertKnot(first + 0.37 * length);
    curve.insertKnot(first + 0.81 * length, direction.degree);
    EXPECT_EQ(curve.getNumberOfPoles(), original.getNumberOfPoles() + 1 + direction.degree);
    EXPECT_EQ(curve.getNumberOfKnots(), original.getNumberOfKnots() + 2);
    expectSameShape(original, curve);
  });
}

TEST(NurbsCurveModificationTest, MultiplicitiesAreAddedOrReached)
{
  SampleNurbsCurve curve(CUBIC, false);
  const auto       insertAt2 = [&](const int multiplicity, const bool addMultiplicities) {
    curve.insertKnots(NurbsTestDirection::toArray<double>({2.}), NurbsTestDirection::toArray<int>({multiplicity}), 0., addMultiplicities);
    return curve.getMultiplicity(3);
  };
  EXPECT_EQ(insertAt2(1, false), 1);
  EXPECT_EQ(insertAt2(0, true), 1);
  EXPECT_EQ(insertAt2(1, true), 2);
  EXPECT_EQ(insertAt2(2, false), 2);
  EXPECT_EQ(insertAt2(9, true), 3); // the degree is the limit

  curve.increaseMultiplicity(2, 2);
  EXPECT_EQ(curve.getMultiplicity(2), 2);
  curve.increaseMultiplicity(2, 1);
  EXPECT_EQ(curve.getMultiplicity(2), 2);
  curve.incrementMultiplicity(2, 4, 1);
  EXPECT_EQ(curve.getMultiplicity(2), 3);
  EXPECT_EQ(curve.getMultiplicity(3), 3);
  EXPECT_EQ(curve.getMultiplicity(4), 2);
  curve.increaseMultiplicity(2, 4, 3);
  EXPECT_EQ(curve.getKnotDistribution(), KNOT_DISTRIBUTION_PIECEWISE_BEZIER);
  expectSameShape(SampleNurbsCurve(CUBIC, false), curve);
  // The joins of the arcs of Bezier are poles
  EXPECT_LE(curve.getPole(4).distance(curve.evaluatePoint(1.)), TOLERANCE);
  EXPECT_LE(curve.getPole(7).distance(curve.evaluatePoint(2.)), TOLERANCE);

  EXPECT_THROW(curve.insertKnot(-1.), InvalidBSplineException);
  EXPECT_THROW(curve.insertKnot(4.5), InvalidBSplineException);
}

TEST(NurbsCurveModificationTest, RemoveKnotUndoesAnInsertion)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    SampleNurbsCurve       curve(direction, rational);
    const double           parameter = curve.getFirstParameter() + 0.37 * (curve.getLastParameter() - curve.getFirstParameter());
    curve.insertKnot(parameter, direction.degree);
    int knotIndex = 1;
    while (curve.getKnot(knotIndex) != parameter)
    {
      knotIndex++;
    }
    EXPECT_TRUE(curve.removeKnot(knotIndex, direction.degree, 0.)); // nothing to do
    if (direction.degree > 1)
    {
      EXPECT_TRUE(curve.removeKnot(knotIndex, 1, TOLERANCE));
      EXPECT_EQ(curve.getMultiplicity(knotIndex), 1);
      expectSameShape(original, curve);
    }
    EXPECT_TRUE(curve.removeKnot(knotIndex, 0, TOLERANCE));
    EXPECT_EQ(curve.getNumberOfKnots(), original.getNumberOfKnots());
    ASSERT_EQ(curve.getNumberOfPoles(), original.getNumberOfPoles());
    for (int poleIndex = 1; poleIndex <= original.getNumberOfPoles(); poleIndex++)
    {
      EXPECT_LE(curve.getPole(poleIndex).distance(original.getPole(poleIndex)), TOLERANCE) << "pole " << poleIndex;
      EXPECT_NEAR(curve.getWeight(poleIndex), original.getWeight(poleIndex), TOLERANCE) << "weight " << poleIndex;
    }
  });
}

TEST(NurbsCurveModificationTest, RemoveKnotOnlyChangesTheShapeWithinTheTolerance)
{
  SampleNurbsCurve curve(CUBIC, false);
  EXPECT_FALSE(curve.removeKnot(3, 0, 1e-3));
  EXPECT_EQ(curve.getNumberOfKnots(), 5);
  expectSameShape(SampleNurbsCurve(CUBIC, false), curve);

  EXPECT_TRUE(curve.removeKnot(3, 0, 100.));
  EXPECT_EQ(curve.getNumberOfKnots(), 4);
  EXPECT_EQ(curve.getNumberOfPoles(), 6);

  EXPECT_THROW(curve.removeKnot(1, 0, 100.), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.removeKnot(4, 0, 100.), java::IndexOutOfBoundsException);
  EXPECT_TRUE(curve.removeKnot(2, -1, 100.));
  EXPECT_EQ(curve.getNumberOfKnots(), 4);
}

TEST(NurbsCurveModificationTest, ReverseGoesThroughTheSamePoints)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    SampleNurbsCurve       curve(direction, rational);
    curve.reverse();
    EXPECT_NEAR(curve.getFirstParameter(), original.getFirstParameter(), 1e-14);
    EXPECT_NEAR(curve.getLastParameter(), original.getLastParameter(), 1e-14);
    for (const double parameter : getNurbsTestParameters(original.getKnotSequence(), direction.degree))
    {
      EXPECT_LE(curve.evaluatePoint(original.getReversedParameter(parameter)).distance(original.evaluatePoint(parameter)), TOLERANCE)
        << parameter;
    }
    curve.reverse();
    expectSameShape(original, curve);
  });
}

TEST(NurbsCurveModificationTest, SegmentKeepsTheShapeOfTheInterval)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    const double           first    = original.getFirstParameter();
    const double           length   = original.getLastParameter() - first;
    const double           ends[][2] = {{0.2, 0.7}, {0., 0.5}, {0.5, 1.}, {0., 1.}, {0.41, 0.43}};
    for (const double* const interval : ends)
    {
      SampleNurbsCurve curve(direction, rational);
      const double     start = first + interval[0] * length;
      const double     end   = first + interval[1] * length;
      SCOPED_TRACE(testing::Message() << "from " << start << " to " << end);
      curve.segment(start, end);
      EXPECT_FALSE(curve.isPeriodic());
      EXPECT_NEAR(curve.getFirstParameter(), start, 1e-14);
      EXPECT_NEAR(curve.getLastParameter(), end, 1e-14);
      EXPECT_EQ(curve.getMultiplicity(1), direction.degree + 1);
      EXPECT_EQ(curve.getMultiplicity(curve.getNumberOfKnots()), direction.degree + 1);
      expectSameShape(original, curve, start, end);
      EXPECT_LE(curve.getPole(1).distance(original.evaluatePoint(start)), TOLERANCE);
    }
  });
}

TEST(NurbsCurveModificationTest, SegmentOfAPeriodicCurveCanCrossTheSeam)
{
  for (const bool rational : {false, true})
  {
    const SampleNurbsCurve original(PERIODIC_CUBIC, rational);
    for (const double start : {3.5, 4., -1.5, 8.5, 5.})
    {
      SCOPED_TRACE(testing::Message() << "start " << start);
      SampleNurbsCurve curve(PERIODIC_CUBIC, rational);
      curve.segment(start, start + 3.);
      EXPECT_NEAR(curve.getFirstParameter(), start, 1e-14);
      EXPECT_NEAR(curve.getLastParameter(), start + 3., 1e-14);
      expectSameShape(original, curve, start, start + 3.);
    }
    SampleNurbsCurve whole(PERIODIC_CUBIC, rational);
    whole.segment(1.5, 6.5);
    expectSameShape(original, whole, 1.5, 6.5);
  }
  SampleNurbsCurve curve(PERIODIC_CUBIC, false);
  EXPECT_THROW(curve.segment(0., 5.1), InvalidNurbsSegmentException);
  EXPECT_THROW(curve.segment(2., 1.), InvalidNurbsSegmentException);
  expectSameShape(SampleNurbsCurve(PERIODIC_CUBIC, false), curve);

  SampleNurbsCurve open(CUBIC, false);
  EXPECT_THROW(open.segment(4., 4.), InvalidNurbsSegmentException);
}

TEST(NurbsCurveModificationTest, KnotsChangeTheParameterAndNotTheImageOfTheEnds)
{
  SampleNurbsCurve       curve(CUBIC, true);
  const SampleNurbsCurve original(CUBIC, true);
  // An affine change of all the knots is a change of the parameter
  curve.setKnots(NurbsTestDirection::toArray<double>({10., 12., 14., 16., 18.}));
  for (const double parameter : {0., 0.7, 2.2, 4.})
  {
    EXPECT_LE(curve.evaluatePoint(10. + 2. * parameter).distance(original.evaluatePoint(parameter)), TOLERANCE);
  }
  curve.setKnot(2, 13.);
  EXPECT_EQ(curve.getKnot(2), 13.);
  EXPECT_EQ(curve.getKnotSequence()(5), 13.);
  curve.setKnot(2, 11., 3);
  EXPECT_EQ(curve.getKnot(2), 11.);
  EXPECT_EQ(curve.getMultiplicity(2), 3);
  EXPECT_LE(curve.getStartPoint().distance(original.getStartPoint()), TOLERANCE);

  EXPECT_THROW(curve.setKnot(2, 14.), InvalidBSplineException);
  EXPECT_THROW(curve.setKnot(2, 10.), InvalidBSplineException);
  EXPECT_THROW(curve.setKnot(0, 1.), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setKnot(6, 20.), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setKnots(NurbsTestDirection::toArray<double>({0., 2., 1., 3., 4.})), InvalidBSplineException);
  EXPECT_THROW(curve.setKnots(NurbsTestDirection::toArray<double>({0., 1., 2.})), InvalidBSplineException);
  EXPECT_EQ(curve.getKnot(1), 10.);
}

TEST(NurbsCurveModificationTest, APeriodicCurveCanBeOpenedAndClosedAgain)
{
  for (const bool rational : {false, true})
  {
    const SampleNurbsCurve original(PERIODIC_CUBIC, rational);
    SampleNurbsCurve       curve(PERIODIC_CUBIC, rational);
    curve.setNotPeriodic();
    EXPECT_FALSE(curve.isPeriodic());
    EXPECT_THROW(curve.getPeriod(), java::NoSuchElementException);
    EXPECT_LE(curve.getStartPoint().distance(curve.getEndPoint()), TOLERANCE);
    expectSameShape(original, curve);
    curve.setNotPeriodic();
    expectSameShape(original, curve);

    curve.setPeriodic();
    EXPECT_TRUE(curve.isPeriodic());
    EXPECT_EQ(curve.getNumberOfPoles(), original.getNumberOfPoles());
    expectSameShape(original, curve);
  }
}

TEST(NurbsCurveModificationTest, OriginMovesToAnotherKnot)
{
  for (const bool rational : {false, true})
  {
    const SampleNurbsCurve original(PERIODIC_CUBIC, rational);
    for (int knotIndex = 1; knotIndex <= 6; knotIndex++)
    {
      SampleNurbsCurve curve(PERIODIC_CUBIC, rational);
      curve.setOrigin(knotIndex);
      EXPECT_EQ(curve.getFirstParameter(), knotIndex - 1.);
      EXPECT_EQ(curve.getPeriod(), 5.);
      EXPECT_EQ(curve.getNumberOfPoles(), original.getNumberOfPoles());
      expectSameShape(original, curve, 0., 10.);
    }
  }
  SampleNurbsCurve curve(PERIODIC_CUBIC, false);
  EXPECT_THROW(curve.setOrigin(0), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setOrigin(7), java::IndexOutOfBoundsException);
  SampleNurbsCurve open(CUBIC, false);
  EXPECT_THROW(open.setOrigin(2), java::NoSuchElementException);
  EXPECT_THROW(open.setOrigin(1., 1e-9), java::NoSuchElementException);
}

TEST(NurbsCurveModificationTest, OriginAtAParameterInsertsAKnotIfItIsNeeded)
{
  for (const bool rational : {false, true})
  {
    const SampleNurbsCurve original(PERIODIC_CUBIC, rational);
    for (const double parameter : {0., 2., 2.3, 2.8, 7.3, -1.6, 11., 5.})
    {
      SCOPED_TRACE(testing::Message() << "origin " << parameter);
      SampleNurbsCurve curve(PERIODIC_CUBIC, rational);
      curve.setOrigin(parameter, 1e-9);
      EXPECT_TRUE(curve.isPeriodic());
      // The origin can be also the end of the period, that is the same point
      EXPECT_LE(curve.evaluatePoint(curve.getFirstParameter()).distance(original.evaluatePoint(parameter)), TOLERANCE);
      EXPECT_NEAR(curve.getPeriod(), 5., 1e-14);
      expectSameShape(original, curve, 0., 10.);
      EXPECT_EQ(curve.getNumberOfPoles(), parameter == static_cast<int>(parameter) ? 5 : 6);
    }
  }
}

TEST(NurbsCurveModificationTest, PolesAndWeightsChangeTogetherOrAlone)
{
  SampleNurbsCurve curve(CUBIC, false);
  curve.setPole(3, Vector3Dd(1., 2., 3.), 4.);
  EXPECT_EQ(curve.getPole(3).z(), 3.);
  EXPECT_EQ(curve.getWeight(3), 4.);
  EXPECT_EQ(curve.getWeight(2), 1.);
  EXPECT_TRUE(curve.isRational());
  EXPECT_LE(curve.evaluatePoint(1.3).distance(NurbsTestReference::derivative(curve, 1.3, 0)), TOLERANCE);
  curve.setWeight(3, 1.);
  EXPECT_FALSE(curve.isRational());

  EXPECT_THROW(curve.setPole(0, Vector3Dd(0., 0., 0.)), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setPole(8, Vector3Dd(0., 0., 0.)), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setWeight(0, 2.), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setWeight(8, 2.), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.setWeight(2, 0.), InvalidBSplineException);
  EXPECT_THROW(curve.setWeight(2, -1.), InvalidBSplineException);
  EXPECT_FALSE(curve.isRational());
}

TEST(NurbsCurveModificationTest, ConstructorsRejectWrongWeights)
{
  const SampleNurbsCurve sample(CUBIC, false);
  const auto             build = [&](const RangedArray<double>& weights, const bool checkRational) {
    return NurbsCurve(sample.getPoles(), weights, CUBIC.getKnots(), CUBIC.getMultiplicities(), 3, false, checkRational).isRational();
  };
  RangedArray<double> weights = RangedArray<double>::filled(1, 7, 2.);
  EXPECT_FALSE(build(weights, true)); // equal weights are the same as none
  EXPECT_TRUE(build(weights, false));
  EXPECT_THROW(build(RangedArray<double>::filled(1, 6, 2.), true), InvalidBSplineException);
  weights(4) = 0.;
  EXPECT_THROW(build(weights, true), InvalidBSplineException);
}

TEST(NurbsCurveModificationTest, MovePointReachesTheTargetWithTheAllowedPoles)
{
  const Vector3Dd target(-3., 8., 2.);
  forEachSample([&](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    for (const double parameter : getNurbsTestParameters(original.getKnotSequence(), direction.degree))
    {
      SampleNurbsCurve curve(direction, rational);
      int              first = -1;
      int              last  = -1;
      curve.movePoint(parameter, target, 1, curve.getNumberOfPoles(), first, last);
      EXPECT_LE(curve.evaluatePoint(parameter).distance(target), TOLERANCE) << parameter;
      for (int poleIndex = 1; poleIndex <= curve.getNumberOfPoles(); poleIndex++)
      {
        const bool isMovable = first <= last ? poleIndex >= first && poleIndex <= last : poleIndex >= first || poleIndex <= last;
        if (!isMovable)
        {
          EXPECT_EQ(curve.getPole(poleIndex).distance(original.getPole(poleIndex)), 0.) << parameter << ", pole " << poleIndex;
        }
      }
    }
  });
}

TEST(NurbsCurveModificationTest, MovePointRespectsTheRangeOfPoles)
{
  const SampleNurbsCurve original(CUBIC, true);
  SampleNurbsCurve       curve(CUBIC, true);
  const Vector3Dd        target(-3., 8., 2.);
  int                    first, last;
  curve.movePoint(0.5, target, 6, 7, first, last); // they have no influence at 0.5
  EXPECT_EQ(first, 0);
  EXPECT_EQ(last, 0);
  expectSameShape(original, curve);

  curve.movePoint(0.5, target, 2, 3, first, last);
  EXPECT_EQ(first, 2);
  EXPECT_EQ(last, 3);
  EXPECT_LE(curve.evaluatePoint(0.5).distance(target), TOLERANCE);
  EXPECT_EQ(curve.getPole(1).distance(original.getPole(1)), 0.);
  EXPECT_EQ(curve.getPole(4).distance(original.getPole(4)), 0.);

  EXPECT_THROW(curve.movePoint(0.5, target, 0, 3, first, last), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.movePoint(0.5, target, 1, 8, first, last), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.movePoint(0.5, target, 4, 3, first, last), java::IndexOutOfBoundsException);
}

TEST(NurbsCurveModificationTest, MovePointAndTangentKeepsTheConditionsOfTheEnds)
{
  const Vector3Dd target(4., 1., 2.);
  const Vector3Dd tangent(1., -2., 0.5);
  for (const bool rational : {false, true})
  {
    const SampleNurbsCurve original(CUBIC, rational);
    for (const int condition : {-1, 0})
    {
      for (const double parameter : {1.5, 2., 2.6})
      {
        SCOPED_TRACE(testing::Message() << "rational " << rational << ", condition " << condition << ", parameter " << parameter);
        SampleNurbsCurve curve(CUBIC, rational);
        int              errorStatus = -1;
        curve.movePointAndTangent(parameter, target, tangent, 1e-9, condition, condition, errorStatus);
        ASSERT_EQ(errorStatus, 0);
        const DifferentiableCurve::ValuesUpToFirstDerivative result = curve.evaluateUpToFirstDerivative(parameter);
        EXPECT_LE(result.getPoint().distance(target), TOLERANCE);
        EXPECT_LE(result.getFirstDerivative().distance(tangent), TOLERANCE);
        if (condition == 0)
        {
          EXPECT_LE(curve.getStartPoint().distance(original.getStartPoint()), TOLERANCE);
          EXPECT_LE(curve.getEndPoint().distance(original.getEndPoint()), TOLERANCE);
        }
      }
    }
  }
}

TEST(NurbsCurveModificationTest, MovePointAndTangentNeedsEnoughPoles)
{
  const NurbsTestDirection bezier{3, {0., 1.}, {4, 4}, false};
  const SampleNurbsCurve   original(bezier, false);
  SampleNurbsCurve         curve(bezier, false);
  int                      errorStatus = 0;
  curve.movePointAndTangent(0.5, Vector3Dd(1., 1., 1.), Vector3Dd(1., 0., 0.), 1e-9, 1, 1, errorStatus);
  EXPECT_NE(errorStatus, 0);
  expectSameShape(original, curve);
}

TEST(NurbsCurveModificationTest, TransformMovesEveryPoint)
{
  const Matrix4x4d matrix = Matrix4x4d().translation(1., -2., 3.).multiply(Matrix4x4d().scale(2., 3., -1.));
  forEachSample([&](const NurbsTestDirection& direction, const bool rational) {
    const SampleNurbsCurve original(direction, rational);
    SampleNurbsCurve       curve(direction, rational);
    curve.transform(matrix);
    for (const double parameter : getNurbsTestParameters(original.getKnotSequence(), direction.degree))
    {
      EXPECT_LE(curve.evaluatePoint(parameter).distance(matrix.multiply(original.evaluatePoint(parameter))), TOLERANCE) << parameter;
    }
  });
}

TEST(NurbsCurveModificationTest, ACopyIsEqualAndIndependent)
{
  forEachSample([](const NurbsTestDirection& direction, const bool rational) {
    SampleNurbsCurve                  curve(direction, rational);
    const std::unique_ptr<NurbsCurve> copy(curve.copy());
    EXPECT_TRUE(curve.isEqual(copy.get(), 0.));
    copy->setPole(1, curve.getPole(1).add(Vector3Dd(0., 0., 0.01)));
    EXPECT_FALSE(curve.isEqual(copy.get(), 0.001));
    EXPECT_TRUE(curve.isEqual(copy.get(), 0.1));
    copy->setWeight(1, 7.);
    EXPECT_FALSE(curve.isEqual(copy.get(), 0.1));
    EXPECT_NE(curve.getWeight(1), 7.);
  });

  SampleNurbsCurve                  curve(CUBIC, false);
  const std::unique_ptr<NurbsCurve> otherDegree(curve.copy());
  otherDegree->increaseDegree(4);
  EXPECT_FALSE(curve.isEqual(otherDegree.get(), 1e9));
  const std::unique_ptr<NurbsCurve> otherKnot(curve.copy());
  otherKnot->setKnot(3, 2.1);
  EXPECT_FALSE(curve.isEqual(otherKnot.get(), 1e-3));
}
