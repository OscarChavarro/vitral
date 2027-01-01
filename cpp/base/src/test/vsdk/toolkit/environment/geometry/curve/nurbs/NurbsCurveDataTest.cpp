#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/NoSuchElementException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveEvaluation.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveModification.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#include <gtest/gtest.h>

namespace
{
//! Parabola through (0, 0, 0), (1, 1, 0) and (2, 0, 0).
_NurbsCurveData parabola()
{
  RangedArray<Vector3Dd> poles(1, 3);
  poles(1) = Vector3Dd(0., 0., 0.);
  poles(2) = Vector3Dd(1., 2., 0.);
  poles(3) = Vector3Dd(2., 0., 0.);
  RangedArray<double> knots(1, 2);
  knots(1) = 0.;
  knots(2) = 1.;
  return _NurbsCurveData(poles, knots, RangedArray<int>::filled(1, 2, 3), 2, false);
}
} // namespace

TEST(NurbsCurveDataTest, NumberOfPolesIsTheOneOfTheBasis)
{
  RangedArray<double> knots(1, 2);
  knots(1) = 0.;
  knots(2) = 1.;
  const RangedArray<Vector3Dd> poles = RangedArray<Vector3Dd>::filled(1, 4, Vector3Dd(0., 0., 0.));
  EXPECT_THROW(_NurbsCurveData(poles, knots, RangedArray<int>::filled(1, 2, 3), 2, false), InvalidBSplineException);
}

TEST(NurbsCurveDataTest, WeightsMakeTheCurveRational)
{
  _NurbsCurveData data = parabola();
  EXPECT_FALSE(data.isRational());
  EXPECT_EQ(data.getWeights(), nullptr);

  data.setWeight(2, 3.);
  EXPECT_TRUE(data.isRational());
  const _NurbsCurveData copy(data);
  EXPECT_EQ(copy.getWeightsArray()(2), 3.);
  // (0.5 * 3 * 2) / (0.25 + 0.5 * 3 + 0.25)
  EXPECT_DOUBLE_EQ(_NurbsCurveEvaluation::evaluatePoint(copy, 0.5).y(), 1.5);

  data.setWeight(2, 1.);
  EXPECT_FALSE(data.isRational());
  EXPECT_EQ(data.getWeightsArray()(2), 1.);
  EXPECT_DOUBLE_EQ(_NurbsCurveEvaluation::evaluatePoint(data, 0.5).y(), 1.);
}

TEST(NurbsCurveDataTest, ModificationKeepsTheShape)
{
  _NurbsCurveData data = parabola();
  const Vector3Dd before = _NurbsCurveEvaluation::evaluatePoint(data, 0.3);
  EXPECT_FALSE(_NurbsCurveModification::increaseDegree(data, 2));
  EXPECT_TRUE(_NurbsCurveModification::increaseDegree(data, 4));
  EXPECT_TRUE(_NurbsCurveModification::insertKnots(
    data, RangedArray<double>::filled(1, 1, 0.4), RangedArray<int>::filled(1, 1, 2), 1.e-9, true));
  EXPECT_EQ(data.getNumberOfPoles(), data.getBasis().getNumberOfFunctions());
  EXPECT_LT(_NurbsCurveEvaluation::evaluatePoint(data, 0.3).distance(before), 1.e-14);
}

TEST(NurbsCurveDataTest, WrongArgumentsThrow)
{
  const NurbsCurve curve(parabola());
  EXPECT_THROW(curve.getKnot(0), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.getKnot(3), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.getMultiplicity(3), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.getPole(0), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.getPole(4), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.getWeight(4), java::IndexOutOfBoundsException);
  EXPECT_THROW(curve.getPeriod(), java::NoSuchElementException);
  EXPECT_THROW(curve.hasContinuityOrder(-1), java::IllegalArgumentException);
}
