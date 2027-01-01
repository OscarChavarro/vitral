#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/CurveSampler.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <memory>

namespace
{
/** Half of a circle of radius 1. */
std::unique_ptr<NurbsCurve> createHalfCircle()
{
  const double xs[5] = {1, 1, 0, -1, -1};
  const double ys[5] = {0, 1, 1, 1, 0};
  RangedArray<Vector3Dd> poles(1, 5);
  RangedArray<double>    weights(1, 5);
  for (int i = 0; i < 5; i++)
  {
    poles(i + 1)   = Vector3Dd(xs[i], ys[i], 0);
    weights(i + 1) = i % 2 == 1 ? std::sqrt(0.5) : 1.;
  }
  const NurbsTestDirection direction = {2, {0., 1., 2.}, {3, 2, 3}, false};
  return std::unique_ptr<NurbsCurve>(
    new NurbsCurve(poles, weights, direction.getKnots(), direction.getMultiplicities(), 2));
}
} // namespace

TEST(CurveSamplerTest, TheSegmentsFollowACircle)
{
  const std::unique_ptr<NurbsCurve> circle = createHalfCircle();
  for (const double deflection : {1e-2, 1e-3, 1e-4})
  {
    CurveSampler sampler(*circle, 1., deflection);
    sampler.divide(0., 2., java::ArrayList<double>());
    const java::ArrayList<Vector3Dd>& points = sampler.getPoints();
    ASSERT_GT(points.size(), 2);
    EXPECT_EQ(sampler.getParameters().get(0), 0.);
    EXPECT_EQ(sampler.getParameters().get(points.size() - 1), 2.);
    for (long i = 0; i + 1 < points.size(); i++)
    {
      EXPECT_LT(sampler.getParameters().get(i), sampler.getParameters().get(i + 1));
      EXPECT_LE(1. - points.get(i).add(points.get(i + 1)).multiply(0.5).length(), 1.01 * deflection);
    }
    EXPECT_LT(points.size(), 3. / std::sqrt(deflection));
  }
}

TEST(CurveSamplerTest, TheAngleDividesWhenTheDistanceDoesNot)
{
  const std::unique_ptr<NurbsCurve> circle = createHalfCircle();
  CurveSampler sampler(*circle, 0.1, 10.);
  sampler.divide(0., 2., java::ArrayList<double>());
  const java::ArrayList<Vector3Dd>& points = sampler.getPoints();
  for (long i = 0; i + 1 < points.size(); i++)
  {
    EXPECT_LE(std::acos(std::min(1., points.get(i).dotProduct(points.get(i + 1)))), 0.11);
  }
}

TEST(CurveSamplerTest, APolylineHasOnlyItsCorners)
{
  SampleNurbsCurve polyline({1, {0., 1., 2., 3.}, {2, 1, 1, 2}, false}, false);
  const std::unique_ptr<Calligraphic3DBuffer> lines(polyline.exportToCalligraphic3DBuffer());
  ASSERT_EQ(lines->getNumLines(), 3);
  Vector3Dd start, end;
  lines->get3DLine(1, start, end);
  EXPECT_EQ(start.distance(polyline.getPole(2)), 0.);
  EXPECT_EQ(end.distance(polyline.getPole(3)), 0.);
}

TEST(CurveSamplerTest, AllTheCurvesGiveAContinuousLine)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    SampleNurbsCurve curve(direction, true);
    Curve* base = &curve;
    const std::unique_ptr<Calligraphic3DBuffer> lines(GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(base));
    ASSERT_NE(lines, nullptr);
    ASSERT_GT(lines->getNumLines(), 0);
    Vector3Dd start, end, next, last;
    lines->get3DLine(0, start, end);
    EXPECT_LT(start.distance(curve.evaluatePoint(curve.getFirstParameter())), 1e-12);
    for (int i = 1; i < lines->getNumLines(); i++)
    {
      lines->get3DLine(i, next, last);
      EXPECT_EQ(next.distance(end), 0.);
      end = last;
    }
    EXPECT_LT(end.distance(curve.evaluatePoint(curve.getLastParameter())), 1e-12);
    EXPECT_LT(lines->getNumLines(), 400);
  }
}
