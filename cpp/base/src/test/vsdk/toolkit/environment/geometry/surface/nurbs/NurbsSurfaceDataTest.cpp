#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/NoSuchElementException.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveData.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/_NurbsCurveEvaluation.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceEvaluation.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceModification.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#include <gtest/gtest.h>

namespace
{
//! Quadratic in u, linear in v, with the pole (2, 2) higher than the others.
_NurbsSurfaceData patch()
{
  RangedArray2D<Vector3Dd> poles(1, 3, 1, 2);
  for (int row = 1; row <= 3; row++)
  {
    for (int column = 1; column <= 2; column++)
    {
      poles(row, column) = Vector3Dd(row, column, row == 2 && column == 2 ? 2. : 0.);
    }
  }
  RangedArray<double> knots(1, 2);
  knots(1) = 0.;
  knots(2) = 1.;
  return _NurbsSurfaceData(poles, knots, knots, RangedArray<int>::filled(1, 2, 3), RangedArray<int>::filled(1, 2, 2), 2, 1,
    false, false);
}
} // namespace

TEST(NurbsSurfaceDataTest, WeightsMakeEachDirectionRational)
{
  _NurbsSurfaceData data = patch();
  EXPECT_FALSE(data.isRational());
  data.setWeightLine(true, 2, RangedArray<double>::filled(1, 2, 3.));
  EXPECT_FALSE(data.isURational());
  EXPECT_TRUE(data.isVRational());
  data.exchangeUV();
  EXPECT_TRUE(data.isURational());
  EXPECT_FALSE(data.isVRational());
  EXPECT_EQ(data.getUBasis().getDegree(), 1);
  EXPECT_EQ(data.getWeightsArray()(1, 2), 3.);
}

TEST(NurbsSurfaceDataTest, IsoCurvesAreInTheSurface)
{
  const _NurbsSurfaceData data = patch();
  const Vector3Dd point = _NurbsSurfaceEvaluation::evaluatePoint(data, 0.25, 0.5);
  const _NurbsCurveData curveAtU = _NurbsSurfaceEvaluation::extractIsoparametricCurve(data, true, 0.25, true);
  const _NurbsCurveData curveAtV = _NurbsSurfaceEvaluation::extractIsoparametricCurve(data, false, 0.5, true);
  EXPECT_LT(_NurbsCurveEvaluation::evaluatePoint(curveAtU, 0.5).distance(point), 1.e-15);
  EXPECT_LT(_NurbsCurveEvaluation::evaluatePoint(curveAtV, 0.25).distance(point), 1.e-15);
}

TEST(NurbsSurfaceDataTest, SegmentKeepsTheShape)
{
  _NurbsSurfaceData data = patch();
  const Vector3Dd before = _NurbsSurfaceEvaluation::evaluatePoint(data, 0.3, 0.6);
  _NurbsSurfaceModification::segment(data, _NurbsSurfaceModification::Interval(0.2, 0.5, 1.e-9, true),
    _NurbsSurfaceModification::Interval(0.5, 0.9, 1.e-9, true));
  EXPECT_EQ(data.getUBasis().getFirstParameter(), 0.2);
  EXPECT_EQ(data.getVBasis().getLastParameter(), 0.9);
  EXPECT_EQ(data.getNumberOfUPoles(), 3);
  EXPECT_LT(_NurbsSurfaceEvaluation::evaluatePoint(data, 0.3, 0.6).distance(before), 1.e-15);
}

TEST(NurbsSurfaceDataTest, WrongArgumentsThrow)
{
  const RangedArray2D<Vector3Dd> poles(1, 3, 1, 2);
  RangedArray<double> knots(1, 2);
  knots(1) = 0.;
  knots(2) = 1.;
  const NurbsSurface surface(
    poles, knots, knots, RangedArray<int>::filled(1, 2, 3), RangedArray<int>::filled(1, 2, 2), 2, 1);
  EXPECT_THROW(surface.getUKnot(0), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.getVMultiplicity(3), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.getPole(4, 1), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.getPole(1, 0), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.getUPeriod(), java::NoSuchElementException);
  EXPECT_THROW(surface.getVPeriod(), java::NoSuchElementException);
}
