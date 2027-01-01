#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#include <gtest/gtest.h>

namespace
{
//! Knots 0, 1, 2...: the ends have full multiplicity if the direction is not periodic.
struct Direction
{
  int  degree;
  int  spans;
  bool periodic;

  int getNumberOfPoles() const { return periodic ? spans : spans + degree; }

  RangedArray<double> getKnots() const
  {
    RangedArray<double> knots(1, spans + 1);
    for (int knotIndex = 1; knotIndex <= spans + 1; knotIndex++)
    {
      knots(knotIndex) = knotIndex - 1;
    }
    return knots;
  }

  RangedArray<int> getMultiplicities() const
  {
    RangedArray<int> multiplicities = RangedArray<int>::filled(1, spans + 1, 1);
    if (!periodic)
    {
      multiplicities(1) = multiplicities(spans + 1) = degree + 1;
    }
    return multiplicities;
  }
};

RangedArray2D<Vector3Dd> polesOf(const int rows, const int columns)
{
  RangedArray2D<Vector3Dd> poles(1, rows, 1, columns);
  for (int row = 1; row <= rows; row++)
  {
    for (int column = 1; column <= columns; column++)
    {
      poles(row, column) = Vector3Dd(row, column, (row * row + 2 * column) % 5);
    }
  }
  return poles;
}

RangedArray2D<double> weightsOf(const int rows, const int columns)
{
  RangedArray2D<double> weights(1, rows, 1, columns);
  for (int row = 1; row <= rows; row++)
  {
    for (int column = 1; column <= columns; column++)
    {
      weights(row, column) = 1. + 0.25 * ((row + 2 * column) % 4);
    }
  }
  return weights;
}

//! Rational surface with the poles of polesOf. It is a class because a surface is not copied, so a function does not return it.
class SampleSurface : public NurbsSurface
{
public:
  SampleSurface(const Direction& uDirection, const Direction& vDirection)
      : NurbsSurface(polesOf(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
                     weightsOf(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
                     uDirection.getKnots(), vDirection.getKnots(), uDirection.getMultiplicities(), vDirection.getMultiplicities(),
                     uDirection.degree, vDirection.degree, uDirection.periodic, vDirection.periodic)
  {
  }
};

void expectSameShape(const NurbsSurface& expected, const NurbsSurface& surface)
{
  double uFirstParameter, uLastParameter, vFirstParameter, vLastParameter;
  expected.computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
  for (int uSample = 0; uSample <= 12; uSample++)
  {
    for (int vSample = 0; vSample <= 12; vSample++)
    {
      const double uParameter = uFirstParameter + (uLastParameter - uFirstParameter) * uSample / 12.;
      const double vParameter = vFirstParameter + (vLastParameter - vFirstParameter) * vSample / 12.;
      EXPECT_LE(surface.evaluatePoint(uParameter, vParameter).distance(expected.evaluatePoint(uParameter, vParameter)), 1e-9) << "u " << uParameter << ", v " << vParameter;
    }
  }
}
} // namespace

TEST(NurbsSurfaceModificationTest, MovePointWithoutInfluenceOfThePolesChangesNothing)
{
  SampleSurface surface({2, 4, false}, {3, 3, false});
  int          moved[4] = {-1, -1, -1, -1};
  // The poles 5 and 6 of u have no influence at 0.5; the ones of v have it
  surface.movePoint(0.5, 0.5, Vector3Dd(9., 9., 9.), 5, 6, 1, 6, moved[0], moved[1], moved[2], moved[3]);
  for (const int index : moved)
  {
    EXPECT_EQ(index, 0);
  }
  surface.movePoint(3.5, 0.5, Vector3Dd(9., 9., 9.), 1, 6, 5, 6, moved[0], moved[1], moved[2], moved[3]);
  for (const int index : moved)
  {
    EXPECT_EQ(index, 0);
  }
  expectSameShape(SampleSurface({2, 4, false}, {3, 3, false}), surface);
}

TEST(NurbsSurfaceModificationTest, MovePointReachesTheTargetInEverySpan)
{
  const Direction directions[] = {{2, 4, false}, {2, 6, true}, {3, 4, true}, {3, 3, true}, {1, 2, true}};
  const Vector3Dd target(-3., 8., 2.);
  for (const Direction& uDirection : directions)
  {
    for (const Direction& vDirection : directions)
    {
      for (int uSpan = uDirection.periodic ? -1 : 0; uSpan < uDirection.spans + (uDirection.periodic ? 1 : 0); uSpan++)
      {
        for (int vSpan = vDirection.periodic ? -1 : 0; vSpan < vDirection.spans + (vDirection.periodic ? 1 : 0); vSpan++)
        {
          SampleSurface surface(uDirection, vDirection);
          int          moved[4] = {0, 0, 0, 0};
          surface.movePoint(uSpan + 0.3, vSpan + 0.6, target, 1, uDirection.getNumberOfPoles(), 1, vDirection.getNumberOfPoles(), moved[0], moved[1],
                            moved[2], moved[3]);
          for (const int index : moved)
          {
            EXPECT_GE(index, 1);
          }
          EXPECT_LE(surface.evaluatePoint(uSpan + 0.3, vSpan + 0.6).distance(target), 1e-9)
            << "degrees " << uDirection.degree << ", " << vDirection.degree << ", span " << uSpan << ", " << vSpan;
        }
      }
    }
  }
}

TEST(NurbsSurfaceModificationTest, IncreaseDegreeWithoutFullMultiplicityAtTheEndsKeepsTheShape)
{
  RangedArray<double> knots(1, 7);
  for (int knotIndex = 1; knotIndex <= 7; knotIndex++)
  {
    knots(knotIndex) = knotIndex * knotIndex;
  }
  const RangedArray<int> multiplicities = RangedArray<int>::filled(1, 7, 1);
  const NurbsSurface original(polesOf(4, 5), knots, knots, multiplicities, multiplicities, 2, 1);
  NurbsSurface       surface(polesOf(4, 5), knots, knots, multiplicities, multiplicities, 2, 1);
  surface.increaseDegree(4, 2);
  EXPECT_EQ(surface.getUDegree(), 4);
  EXPECT_EQ(surface.getVDegree(), 2);
  expectSameShape(original, surface);
}

TEST(NurbsSurfaceModificationTest, APeriodicDirectionNeedsKnotsForItsDegree)
{
  EXPECT_NO_THROW(SampleSurface({3, 3, true}, {2, 2, false}));
  EXPECT_THROW(SampleSurface({3, 2, true}, {2, 2, false}), InvalidBSplineException);
  EXPECT_THROW(SampleSurface({2, 2, false}, {5, 1, true}), InvalidBSplineException);

  SampleSurface surface({3, 3, true}, {2, 2, false});
  EXPECT_FALSE(surface.removeUKnot(2, 0, 1e10));
  EXPECT_EQ(surface.getNumberOfUPoles(), 3);
}

TEST(NurbsSurfaceModificationTest, SegmentThatStartsAtTheEndIsRejected)
{
  const SampleSurface original({2, 3, false}, {3, 2, false});
  SampleSurface       surface({2, 3, false}, {3, 2, false});
  EXPECT_THROW(surface.segment(3., 3., 0., 1.), InvalidNurbsSegmentException);
  EXPECT_THROW(surface.segment(0., 1., 2. - 1e-10, 2.), InvalidNurbsSegmentException);
  EXPECT_EQ(surface.getNumberOfUKnots(), 4);
  EXPECT_EQ(surface.getNumberOfVKnots(), 3);
  expectSameShape(original, surface);
}

TEST(NurbsSurfaceModificationTest, SegmentShorterThanTheToleranceHasPoles)
{
  for (const bool periodic : {false, true})
  {
    SampleSurface surface({3, 5, periodic}, {2, 2, false});
    surface.segment(2. - 9e-9, 2. - 1e-9, 0., 1.);
    EXPECT_EQ(surface.getNumberOfUKnots(), 2);
    EXPECT_EQ(surface.getNumberOfUPoles(), 4);
    EXPECT_EQ(surface.getNumberOfVPoles(), 3);
  }
}

TEST(NurbsSurfaceModificationTest, CheckAndSegmentKeepsADirectionThatIsNotCut)
{
  // The start of the period is a little before its first knot, that is at the end of the previous period
  const SampleSurface original({3, 5, true}, {2, 3, false});
  SampleSurface       surface({3, 5, true}, {2, 3, false});
  surface.checkAndSegment(-1e-10, 5., 1., 2.);
  EXPECT_TRUE(surface.isUPeriodic());
  EXPECT_EQ(surface.getNumberOfUKnots(), 6);
  EXPECT_EQ(surface.getNumberOfUPoles(), 5);
  EXPECT_EQ(surface.getNumberOfVKnots(), 2);
  for (const double uParameter : {0.2, 2.5, 4.9})
  {
    EXPECT_LE(surface.evaluatePoint(uParameter, 1.4).distance(original.evaluatePoint(uParameter, 1.4)), 1e-9);
  }
}

TEST(NurbsSurfaceModificationTest, CheckAndSegmentKeepsADirectionWithoutFullMultiplicityAtItsEnds)
{
  RangedArray<double> uKnots(1, 5);
  for (int knotIndex = 1; knotIndex <= 5; knotIndex++)
  {
    uKnots(knotIndex) = knotIndex - 1;
  }
  const Direction    vDirection{2, 3, false};
  const NurbsSurface original(polesOf(3, 5), uKnots, vDirection.getKnots(), RangedArray<int>::filled(1, 5, 1),
                              vDirection.getMultiplicities(), 1, 2);
  NurbsSurface       surface(polesOf(3, 5), uKnots, vDirection.getKnots(), RangedArray<int>::filled(1, 5, 1),
                             vDirection.getMultiplicities(), 1, 2);
  surface.checkAndSegment(0., 4., 1., 2.);
  EXPECT_EQ(surface.getNumberOfUPoles(), 3);
  EXPECT_EQ(surface.getNumberOfVPoles(), 3);
  for (const double uParameter : {1., 1.5, 2.8})
  {
    EXPECT_LE(surface.evaluatePoint(uParameter, 1.4).distance(original.evaluatePoint(uParameter, 1.4)), 1e-9);
  }
}
