#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/mathCore/numerics/ContinuityOrder.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"

#include <gtest/gtest.h>

namespace
{
//! Cubic, with the knots 0, 1 and 3; the one of the middle is double.
BSplineBasis cubicBasis()
{
  RangedArray<double> knots(1, 3);
  knots(1) = 0.;
  knots(2) = 1.;
  knots(3) = 3.;
  RangedArray<int> multiplicities(1, 3);
  multiplicities(1) = 4;
  multiplicities(2) = 2;
  multiplicities(3) = 4;
  return BSplineBasis(knots, multiplicities, 3, false);
}

//! Quadratic and periodic, with the knots 0, 1, 2 and 4.
BSplineBasis periodicBasis()
{
  RangedArray<double> knots(1, 4);
  knots(1) = 0.;
  knots(2) = 1.;
  knots(3) = 2.;
  knots(4) = 4.;
  RangedArray<int> multiplicities(1, 4);
  multiplicities(1) = 1;
  multiplicities(2) = 2;
  multiplicities(3) = 1;
  multiplicities(4) = 1;
  return BSplineBasis(knots, multiplicities, 2, true);
}
} // namespace

TEST(BSplineBasisTest, DerivedData)
{
  const BSplineBasis basis = cubicBasis();
  EXPECT_EQ(basis.getNumberOfFunctions(), 6);
  EXPECT_EQ(basis.getFlatKnots().getLength(), 10);
  EXPECT_EQ(basis.getFirstParameter(), 0.);
  EXPECT_EQ(basis.getLastParameter(), 3.);
  EXPECT_EQ(basis.getContinuity(), CONTINUITY_C1);
  EXPECT_TRUE(basis.hasContinuityOrder(1));
  EXPECT_FALSE(basis.hasContinuityOrder(2));
}

TEST(BSplineBasisTest, RejectsInvalidData)
{
  RangedArray<double> knots(1, 2);
  knots(1) = 1.;
  knots(2) = 1.;
  const RangedArray<int> multiplicities = RangedArray<int>::filled(1, 2, 2);
  EXPECT_THROW(BSplineBasis(knots, multiplicities, 1, false), InvalidBSplineException);
  knots(2) = 2.;
  EXPECT_THROW(BSplineBasis(knots, multiplicities, 0, false), InvalidBSplineException);
  EXPECT_THROW(BSplineBasis(knots, RangedArray<int>::filled(1, 3, 2), 1, false), InvalidBSplineException);
  EXPECT_NO_THROW(BSplineBasis(knots, multiplicities, 1, false));
}

TEST(BSplineBasisTest, LocatesKnotsAroundAParameter)
{
  const BSplineBasis basis = cubicBasis();
  int firstIndex = 0;
  int lastIndex = 0;
  basis.locate(2., 1.e-9, firstIndex, lastIndex, false);
  EXPECT_EQ(firstIndex, 2);
  EXPECT_EQ(lastIndex, 3);
  basis.locate(1., 1.e-9, firstIndex, lastIndex, false);
  EXPECT_EQ(firstIndex, 2);
  EXPECT_EQ(lastIndex, 2);
  basis.locate(2., 1.e-9, firstIndex, lastIndex, true);
  EXPECT_EQ(firstIndex, 6);
  EXPECT_EQ(lastIndex, 7);
  basis.locate(-1., 1.e-9, firstIndex, lastIndex, false);
  EXPECT_EQ(firstIndex, 0);
  EXPECT_EQ(lastIndex, 1);
}

TEST(BSplineBasisTest, PeriodicParameterAndOrigin)
{
  BSplineBasis basis = periodicBasis();
  EXPECT_EQ(basis.getNumberOfFunctions(), 4);
  double parameter = 9.;
  basis.normalizeParameter(parameter);
  EXPECT_EQ(parameter, 1.);
  parameter = -1.;
  basis.normalizeParameter(parameter);
  EXPECT_EQ(parameter, 3.);

  EXPECT_EQ(basis.moveOrigin(3), 4);
  EXPECT_EQ(basis.getFirstParameter(), 2.);
  EXPECT_EQ(basis.getLastParameter(), 6.);
  EXPECT_EQ(basis.getKnots()(3), 5.);
  EXPECT_EQ(basis.getMultiplicities()(3), 2);
}

TEST(BSplineBasisTest, ChangesOfKnots)
{
  BSplineBasis basis = cubicBasis();
  EXPECT_FALSE(basis.setKnot(2, 1.));
  EXPECT_TRUE(basis.setKnot(2, 2.5));
  EXPECT_THROW(basis.setKnot(2, 3.), InvalidBSplineException);
  basis.translate(1.);
  EXPECT_EQ(basis.getFirstParameter(), 1.);
  EXPECT_EQ(basis.getKnots()(2), 3.5);
  basis.reverse();
  EXPECT_EQ(basis.getFirstParameter(), 1.);
  EXPECT_EQ(basis.getKnots()(2), 1.5);
}
