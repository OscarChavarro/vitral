#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/BoundedCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#include <gtest/gtest.h>

#include <limits>
#include <memory>

namespace
{
//! The evaluation is rounded, so a point can be out of the box by less than this value.
constexpr double TOLERANCE = 1e-12;

void expectInside(const Vector3Dd& point, const GeometryBounds& bounds)
{
  EXPECT_GE(point.x(), bounds.getMinimum().x() - TOLERANCE);
  EXPECT_GE(point.y(), bounds.getMinimum().y() - TOLERANCE);
  EXPECT_GE(point.z(), bounds.getMinimum().z() - TOLERANCE);
  EXPECT_LE(point.x(), bounds.getMaximum().x() + TOLERANCE);
  EXPECT_LE(point.y(), bounds.getMaximum().y() + TOLERANCE);
  EXPECT_LE(point.z(), bounds.getMaximum().z() + TOLERANCE);
}
} // namespace

TEST(NurbsCurveGeometryTest, TheBoxContainsTheCurve)
{
  for (const NurbsTestDirection& direction : getNurbsTestDirections())
  {
    for (const bool rational : {false, true})
    {
      const SampleNurbsCurve curve(direction, rational);
      GeometryBounds bounds;
      static_cast<const Geometry&>(curve).getBounds(bounds);
      ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
      for (int step = 0; step <= 100; step++)
      {
        const double parameter =
            curve.getFirstParameter() + (curve.getLastParameter() - curve.getFirstParameter()) * step / 100.;
        expectInside(curve.evaluatePoint(parameter), bounds);
      }
    }
  }
}

TEST(NurbsCurveGeometryTest, TheBoxIsTheOneOfThePoles)
{
  SampleNurbsCurve curve({2, {0., 1., 3.}, {3, 1, 3}, false}, true);
  curve.setPole(1, Vector3Dd(-10., 20., -30.));
  const std::unique_ptr<double[]> minMax(curve.getMinMax());
  EXPECT_EQ(minMax[0], -10.);
  EXPECT_EQ(minMax[4], 20.);
  EXPECT_EQ(minMax[2], -30.);

  GeometryBounds bounds;
  curve.getBounds(bounds);
  EXPECT_EQ(bounds.getMinimum().y(), minMax[1]);
  EXPECT_EQ(bounds.getMaximum().x(), minMax[3]);
  EXPECT_EQ(bounds.getMaximum().z(), minMax[5]);

  curve.setPole(1, Vector3Dd(std::numeric_limits<double>::infinity(), 0., 0.));
  curve.getBounds(bounds);
  EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Indeterminate);
}

TEST(NurbsCurveGeometryTest, TheCopyIsIndependent)
{
  SampleNurbsCurve curve({2, {0., 1., 3.}, {3, 1, 3}, false}, true);
  const Vector3Dd point = curve.evaluatePoint(0.5);
  const std::unique_ptr<Geometry> geometry(curve.copyGeometry());
  curve.setPole(1, Vector3Dd(100., 100., 100.));

  const NurbsCurve* copyRef = dynamic_cast<const NurbsCurve*>(geometry.get());
  ASSERT_NE(copyRef, nullptr);
  const Vector3Dd pointOfCopy = copyRef->evaluatePoint(0.5);
  EXPECT_EQ(pointOfCopy.x(), point.x());
  EXPECT_EQ(pointOfCopy.y(), point.y());
  EXPECT_EQ(pointOfCopy.z(), point.z());
}

TEST(NurbsCurveGeometryTest, ItCanBeDeletedFromEachBase)
{
  const SampleNurbsCurve curve({2, {0., 1., 3.}, {3, 1, 3}, false}, true);
  const std::unique_ptr<Geometry> geometry(curve.copy());
  const std::unique_ptr<BoundedCurve> bounded(curve.copy());
  EXPECT_NE(dynamic_cast<const BoundedCurve*>(geometry.get()), nullptr);
  EXPECT_NE(dynamic_cast<const Geometry*>(bounded.get()), nullptr);
}

TEST(NurbsCurveGeometryTest, RaysDoNotFindIt)
{
  const SampleNurbsCurve curve({2, {0., 1., 3.}, {3, 1, 3}, false}, true);
  RayHit hit;
  EXPECT_FALSE(curve.doIntersectionFirstHit(Ray(Vector3Dd(0., 0., 10.), Vector3Dd(0., 0., -1.)), &hit));
}
