#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/NurbsRevolutionSamples.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/SurfaceGridSampler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <memory>

namespace
{
double diagonalOf(const NurbsSurface& surface)
{
  const std::unique_ptr<double[]> box(surface.getMinMax());
  return Vector3Dd(box[3] - box[0], box[4] - box[1], box[5] - box[2]).length();
}

/** Distance from a point to the surface, or a little more: the closest one that the method of Gauss-Newton finds. */
double distanceTo(const NurbsSurface& surface, const Vector3Dd& point, double u, double v)
{
  double uFirst, uLast, vFirst, vLast;
  surface.computeBounds(uFirst, uLast, vFirst, vLast);
  double best = surface.evaluatePoint(u, v).distance(point);
  for (int step = 0; step < 6; step++)
  {
    Vector3Dd onSurface, alongU, alongV;
    surface.computeUpToFirstDerivative(u, v, onSurface, alongU, alongV);
    const Vector3Dd toPoint     = point.subtract(onSurface);
    const double    uu          = alongU.dotProduct(alongU);
    const double    uv          = alongU.dotProduct(alongV);
    const double    vv          = alongV.dotProduct(alongV);
    const double    determinant = uu * vv - uv * uv;
    best = std::min(best, toPoint.length());
    if (!(determinant > 1e-12 * uu * vv))
    {
      break;
    }
    const double uRight = alongU.dotProduct(toPoint);
    const double vRight = alongV.dotProduct(toPoint);
    u = std::min(uLast, std::max(uFirst, u + (uRight * vv - vRight * uv) / determinant));
    v = std::min(vLast, std::max(vFirst, v + (vRight * uu - uRight * uv) / determinant));
  }
  return best;
}

/** Largest distance to the surface from points of the triangles of a grid. */
double deflectionOf(const NurbsSurface& surface, const NurbsSurfaceGrid& grid)
{
  double worst = 0.;
  for (int i = 0; i + 1 < grid.getUCount(); i++)
  {
    for (int j = 0; j + 1 < grid.getVCount(); j++)
    {
      for (int half = 0; half < 2; half++)
      {
        const int       iThird = half == 0 ? i + 1 : i;
        const int       jThird = half == 0 ? j : j + 1;
        const Vector3Dd a      = grid.getPoint(i, j);
        const Vector3Dd b      = grid.getPoint(i + 1, j + 1);
        const Vector3Dd c      = grid.getPoint(iThird, jThird);
        const double    barycentric[4][3] = {{1 / 3., 1 / 3., 1 / 3.}, {.5, .5, 0}, {.5, 0, .5}, {0, .5, .5}};
        for (const double* k : barycentric)
        {
          const Vector3Dd point = a.multiply(k[0]).add(b.multiply(k[1])).add(c.multiply(k[2]));
          const double u = k[0] * grid.getUParameter(i) + k[1] * grid.getUParameter(i + 1) + k[2] * grid.getUParameter(iThird);
          const double v = k[0] * grid.getVParameter(j) + k[1] * grid.getVParameter(j + 1) + k[2] * grid.getVParameter(jThird);
          worst = std::max(worst, distanceTo(surface, point, u, v));
        }
      }
    }
  }
  return worst;
}

void expectStrictlyValid(PolyhedralBoundedSolid* solid)
{
  java::String message;
  EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid, &message)) << message.c_str();
}
} // namespace

TEST(NurbsSurfaceGridTest, TheTrianglesAreAsCloseAsAsked)
{
  const std::unique_ptr<NurbsSurface> surfaces[] = {NurbsRevolutionSamples::createSphere(2.), NurbsRevolutionSamples::createTorus(3., 1.),
                                   NurbsRevolutionSamples::createOpenCylinder(1., 4.), NurbsRevolutionSamples::createWaves()};
  for (const std::unique_ptr<NurbsSurface>& sample : surfaces)
  {
    const NurbsSurface& surface = *sample;
    const NurbsSurfaceGrid grid(surface);
    const double limit = NurbsSurfaceGrid::RELATIVE_DEFLECTION * diagonalOf(surface);
    EXPECT_LE(deflectionOf(surface, grid), 1.05 * limit) << grid.getUCount() << " x " << grid.getVCount();
    EXPECT_LT(grid.getUCount() * grid.getVCount(), 6000);
  }
}

TEST(NurbsSurfaceGridTest, TheNormalsAreTheOnesOfASphere)
{
  const std::unique_ptr<NurbsSurface> sphere = NurbsRevolutionSamples::createSphere(2.);
  const NurbsSurfaceGrid grid(*sphere);
  for (int i = 0; i < grid.getUCount(); i++)
  {
    for (int j = 0; j < grid.getVCount(); j++)
    {
      EXPECT_GT(std::abs(grid.getNormal(i, j).dotProduct(grid.getPoint(i, j)) / 2.), 0.99999);
    }
  }
}

TEST(NurbsSurfaceGridTest, AFlatCornerNeedsNoMoreLines)
{
  // Degree 1, so it has a corner in each knot and planes between them
  RangedArray2D<Vector3Dd> poles(1, 3, 1, 2);
  for (int j = 1; j <= 2; j++)
  {
    poles.setValue(1, j, Vector3Dd(0, j, 0));
    poles.setValue(2, j, Vector3Dd(1, j, 1));
    poles.setValue(3, j, Vector3Dd(2, j, 0));
  }
  const NurbsTestDirection u = {1, {0., 0.3, 1.}, {2, 1, 2}, false};
  const NurbsTestDirection v = {1, {0., 1.}, {2, 2}, false};
  const NurbsSurface roof(poles, u.getKnots(), v.getKnots(), u.getMultiplicities(), v.getMultiplicities(), 1, 1);
  const NurbsSurfaceGrid grid(roof);
  ASSERT_EQ(grid.getUCount(), 3);
  EXPECT_EQ(grid.getVCount(), 2);
  EXPECT_EQ(grid.getUParameter(1), 0.3);
}

TEST(NurbsSurfaceGridTest, AnAlmostCollapsedSurfaceKeepsItsLines)
{
  const NurbsTestDirection u = {2, {0., 1.}, {3, 3}, false};
  const NurbsTestDirection v = {1, {0., 1.}, {2, 2}, false};
  for (const double width : {1e-6, 1e-13})
  {
    RangedArray2D<Vector3Dd> poles(1, 3, 1, 2);
    for (int j = 1; j <= 2; j++)
    {
      poles.setValue(1, j, Vector3Dd(0, (j - 1) * width, 0));
      poles.setValue(2, j, Vector3Dd(1, (j - 1) * width, 1));
      poles.setValue(3, j, Vector3Dd(2, (j - 1) * width, 0));
    }
    const NurbsSurface sliver(poles, u.getKnots(), v.getKnots(), u.getMultiplicities(), v.getMultiplicities(), 2, 1);
    const NurbsSurfaceGrid grid(sliver);
    EXPECT_GE(grid.getUCount(), 2) << width;
    EXPECT_GE(grid.getVCount(), 2) << width;
    EXPECT_EQ(grid.getUParameter(grid.getUCount() - 1), 1.) << width;
  }
}

TEST(NurbsSurfaceGridTest, TheDeflectionsMustBePositive)
{
  const std::unique_ptr<NurbsSurface> wavesOwner = NurbsRevolutionSamples::createWaves();
  const NurbsSurface& waves = *wavesOwner;
  EXPECT_THROW(NurbsSurfaceGrid(waves, 0., 0.1), java::IllegalArgumentException);
  EXPECT_THROW(NurbsSurfaceGrid(waves, 0.1, std::nan("")), java::IllegalArgumentException);
}

TEST(NurbsSurfaceGridTest, ASphereAndATorusAreSolids)
{
  const std::unique_ptr<NurbsSurface> sphereOwner = NurbsRevolutionSamples::createSphere(1.);
  const NurbsSurface& sphere = *sphereOwner;
  const std::unique_ptr<PolyhedralBoundedSolid> ball(sphere.exportToPolyhedralBoundedSolid());
  ASSERT_NE(ball, nullptr);
  expectStrictlyValid(ball.get());
  // V - E + F = 2 - 2 * genus
  EXPECT_EQ(ball->getVerticesList().size() - ball->getEdgesList().size() + ball->getPolygonsList().size(), 2);

  const std::unique_ptr<NurbsSurface> torusOwner = NurbsRevolutionSamples::createTorus(3., 1.);
  const NurbsSurface& torus = *torusOwner;
  const std::unique_ptr<PolyhedralBoundedSolid> ring(torus.exportToPolyhedralBoundedSolid());
  ASSERT_NE(ring, nullptr);
  expectStrictlyValid(ring.get());
  EXPECT_EQ(ring->getVerticesList().size() - ring->getEdgesList().size() + ring->getPolygonsList().size(), 0);
}

TEST(NurbsSurfaceGridTest, TheFacesOfASolidLookOutWhateverTheParameters)
{
  for (const bool reversed : {false, true})
  {
    const std::unique_ptr<NurbsSurface> sphereOwner = NurbsRevolutionSamples::createSphere(1.);
    NurbsSurface& sphere = *sphereOwner;
    if (reversed)
    {
      sphere.reverseU();
    }
    const std::unique_ptr<PolyhedralBoundedSolid> ball(sphere.exportToPolyhedralBoundedSolid());
    ASSERT_NE(ball, nullptr);
    Camera camera;
    camera.setPosition(Vector3Dd(5., 0., 0.));
    camera.setFocusedPositionDirect(Vector3Dd(0., 0., 0.));
    camera.updateVectors();
    long visible = 0;
    for (long f = 0; f < ball->getPolygonsList().size(); f++)
    {
      visible += HiddenLineRenderer::isFaceVisibleFromCamera(ball->getPolygonsList().get(f), &camera) > 0 ? 1 : 0;
    }
    // From a distance of 5 radius, 40% of a sphere is visible
    EXPECT_NEAR(double(visible) / ball->getPolygonsList().size(), 0.4, 0.1) << reversed;
  }
}

TEST(NurbsSurfaceGridTest, AnOpenSurfaceIsALaminaOfTwoSheets)
{
  const std::unique_ptr<NurbsSurface> wavesOwner = NurbsRevolutionSamples::createWaves();
  const NurbsSurface& waves = *wavesOwner;
  const NurbsSurfaceGrid grid(waves);
  const std::unique_ptr<PolyhedralBoundedSolid> lamina(grid.createPolyhedralBoundedSolid());
  ASSERT_NE(lamina, nullptr);
  EXPECT_EQ(lamina->getPolygonsList().size(), 2L * 2L * (grid.getUCount() - 1) * (grid.getVCount() - 1));

  const std::unique_ptr<PolyhedralBoundedSolid> tube(
    NurbsRevolutionSamples::createOpenCylinder(1., 4.)->exportToPolyhedralBoundedSolid());
  ASSERT_NE(tube, nullptr);
  EXPECT_EQ(tube->getVerticesList().size() - tube->getEdgesList().size() + tube->getPolygonsList().size(), 0);
}

TEST(NurbsSurfaceGridTest, AppelDrawsTheSolidAndTheLamina)
{
  for (const bool closed : {true, false})
  {
    const std::unique_ptr<NurbsSurface> surfaceOwner = closed ? NurbsRevolutionSamples::createSphere(1.) : NurbsRevolutionSamples::createWaves();
    const NurbsSurface& surface = *surfaceOwner;
    SimpleBody body;
    body.setGeometry(surface.exportToPolyhedralBoundedSolid(0.5, 0.02));
    ASSERT_NE(body.getGeometry(), nullptr);
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Camera camera;
    camera.setPosition(closed ? Vector3Dd(4., 3., 2.) : Vector3Dd(3., -2., 2.));
    camera.setFocusedPositionDirect(closed ? Vector3Dd(0., 0., 0.) : Vector3Dd(.5, .5, 0.));
    camera.updateVectors();
    camera.updateViewportResize(640, 480);
    Calligraphic2DBuffer contours, visible, hidden;
    HiddenLineRenderer::executeAppelAlgorithm(bodies, &camera, &contours, &visible, &hidden);
    EXPECT_GT(contours.getNumLines(), 0) << closed;
    EXPECT_GT(visible.getNumLines(), 0) << closed;
    if (closed)
    {
      EXPECT_GT(hidden.getNumLines(), visible.getNumLines() / 2);
    }
  }
}

TEST(NurbsSurfaceGridTest, TheLinesAreTheOnesOfTheGrid)
{
  const std::unique_ptr<NurbsSurface> wavesOwner = NurbsRevolutionSamples::createWaves();
  NurbsSurface& waves = *wavesOwner;
  const NurbsSurfaceGrid grid(waves);
  const std::unique_ptr<Calligraphic3DBuffer> lines(GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(&waves));
  ASSERT_NE(lines, nullptr);
  const int u = grid.getUCount();
  const int v = grid.getVCount();
  EXPECT_EQ(lines->getNumLines(), (u - 1) * v + u * (v - 1));
}

TEST(NurbsSurfaceGridTest, TheMeshKeyChangesWithTheSurface)
{
  const std::unique_ptr<NurbsSurface> wavesOwner = NurbsRevolutionSamples::createWaves();
  NurbsSurface& waves = *wavesOwner;
  const java::String key = GeometryTessellator::meshKey(&waves);
  EXPECT_FALSE(key.isEmpty());
  EXPECT_TRUE(key.equals(GeometryTessellator::meshKey(&waves)));
  waves.setPole(3, 3, Vector3Dd(0.3, 0.3, 0.7));
  EXPECT_FALSE(key.equals(GeometryTessellator::meshKey(&waves)));
  const std::unique_ptr<TriangleArrayBuilder::TriangleArrays> arrays(GeometryTessellator::tessellate(&waves, true));
  ASSERT_NE(arrays, nullptr);
  EXPECT_NE(dynamic_cast<Surface*>(&waves), nullptr);
}
