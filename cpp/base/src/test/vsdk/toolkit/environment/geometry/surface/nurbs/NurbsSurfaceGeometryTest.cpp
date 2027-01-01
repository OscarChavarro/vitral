#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/BoundedSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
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

TEST(NurbsSurfaceGeometryTest, TheBoxContainsTheSurface)
{
  for (const NurbsTestDirection& uDirection : getNurbsTestDirections())
  {
    for (const NurbsTestDirection& vDirection : getNurbsTestDirections())
    {
      const SampleNurbsSurface surface(uDirection, vDirection, true, true);
      GeometryBounds bounds;
      static_cast<const Geometry&>(surface).getBounds(bounds);
      ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
      double uFirst, uLast, vFirst, vLast;
      surface.computeBounds(uFirst, uLast, vFirst, vLast);
      for (int uStep = 0; uStep <= 20; uStep++)
      {
        for (int vStep = 0; vStep <= 20; vStep++)
        {
          expectInside(
              surface.evaluatePoint(uFirst + (uLast - uFirst) * uStep / 20., vFirst + (vLast - vFirst) * vStep / 20.), bounds);
        }
      }
    }
  }
}

TEST(NurbsSurfaceGeometryTest, TheBoxIsTheOneOfThePoles)
{
  SampleNurbsSurface surface({2, {0., 1., 3.}, {3, 1, 3}, false}, {1, {0., 1.}, {2, 2}, false}, true, true);
  surface.setPole(1, 1, Vector3Dd(-10., 20., -30.));
  const std::unique_ptr<double[]> minMax(surface.getMinMax());
  EXPECT_EQ(minMax[0], -10.);
  EXPECT_EQ(minMax[4], 20.);
  EXPECT_EQ(minMax[2], -30.);

  GeometryBounds bounds;
  surface.getBounds(bounds);
  EXPECT_EQ(bounds.getMinimum().y(), minMax[1]);
  EXPECT_EQ(bounds.getMaximum().x(), minMax[3]);
  EXPECT_EQ(bounds.getMaximum().z(), minMax[5]);

  surface.setPole(1, 1, Vector3Dd(std::numeric_limits<double>::infinity(), 0., 0.));
  surface.getBounds(bounds);
  EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Indeterminate);
}

TEST(NurbsSurfaceGeometryTest, TheCopyIsIndependent)
{
  SampleNurbsSurface surface({2, {0., 1., 3.}, {3, 1, 3}, false}, {1, {0., 1.}, {2, 2}, false}, true, true);
  const Vector3Dd point = surface.evaluatePoint(0.5, 0.5);
  const std::unique_ptr<Geometry> geometry(surface.copyGeometry());
  surface.setPole(1, 1, Vector3Dd(100., 100., 100.));

  const NurbsSurface* copyRef = dynamic_cast<const NurbsSurface*>(geometry.get());
  ASSERT_NE(copyRef, nullptr);
  const Vector3Dd pointOfCopy = copyRef->evaluatePoint(0.5, 0.5);
  EXPECT_EQ(pointOfCopy.x(), point.x());
  EXPECT_EQ(pointOfCopy.y(), point.y());
  EXPECT_EQ(pointOfCopy.z(), point.z());
}

TEST(NurbsSurfaceGeometryTest, ItCanBeDeletedFromEachBase)
{
  const SampleNurbsSurface surface({2, {0., 1., 3.}, {3, 1, 3}, false}, {1, {0., 1.}, {2, 2}, false}, true, true);
  const std::unique_ptr<Geometry> geometry(surface.copy());
  const std::unique_ptr<BoundedSurface> bounded(surface.copy());
  EXPECT_NE(dynamic_cast<const BoundedSurface*>(geometry.get()), nullptr);
  EXPECT_NE(dynamic_cast<const Geometry*>(bounded.get()), nullptr);
}

TEST(NurbsSurfaceGeometryTest, RaysDoNotFindIt)
{
  const SampleNurbsSurface surface({2, {0., 1., 3.}, {3, 1, 3}, false}, {1, {0., 1.}, {2, 2}, false}, true, true);
  RayHit hit;
  EXPECT_FALSE(surface.doIntersectionFirstHit(Ray(Vector3Dd(0., 0., 10.), Vector3Dd(0., 0., -1.)), &hit));
}
