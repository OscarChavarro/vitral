#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/NurbsRevolutionSamples.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

static double diagonalOf(const NurbsSurface& surface)
{
    /// OWN: deleted in this function.
    double* box = surface.getMinMax();
    const double result = Vector3Dd(box[3] - box[0], box[4] - box[1], box[5] - box[2]).length();
    delete[] box;
    return result;
}

// Distance from a point to the surface, or a little more: the closest one that the method of Gauss-Newton finds
static double distanceTo(const NurbsSurface& surface, const Vector3Dd& point, double u, double v)
{
    double uFirst, uLast, vFirst, vLast;
    surface.computeBounds(uFirst, uLast, vFirst, vLast);
    double best = surface.evaluatePoint(u, v).distance(point);
    for ( int step = 0; step < 6; step++ ) {
        Vector3Dd onSurface, alongU, alongV;
        surface.computeUpToFirstDerivative(u, v, onSurface, alongU, alongV);
        const Vector3Dd toPoint = point.subtract(onSurface);
        const double uu = alongU.dotProduct(alongU);
        const double uv = alongU.dotProduct(alongV);
        const double vv = alongV.dotProduct(alongV);
        const double determinant = uu * vv - uv * uv;
        best = Math::min(best, toPoint.length());
        if ( !(determinant > 1e-12 * uu * vv) ) {
            break;
        }
        const double uRight = alongU.dotProduct(toPoint);
        const double vRight = alongV.dotProduct(toPoint);
        u = Math::min(uLast, Math::max(uFirst, u + (uRight * vv - vRight * uv) / determinant));
        v = Math::min(vLast, Math::max(vFirst, v + (vRight * uu - uRight * uv) / determinant));
    }
    return best;
}

// Largest distance to the surface from points of the triangles of a grid
static double deflectionOf(const NurbsSurface& surface, const NurbsSurfaceGrid& grid)
{
    const double weights[4][3] = {{1 / 3.0, 1 / 3.0, 1 / 3.0}, {0.5, 0.5, 0}, {0.5, 0, 0.5}, {0, 0.5, 0.5}};
    double worst = 0.0;
    for ( int i = 0; i + 1 < grid.getUCount(); i++ ) {
        for ( int j = 0; j + 1 < grid.getVCount(); j++ ) {
            for ( int half = 0; half < 2; half++ ) {
                const int iThird = half == 0 ? i + 1 : i;
                const int jThird = half == 0 ? j : j + 1;
                const Vector3Dd a = grid.getPoint(i, j);
                const Vector3Dd b = grid.getPoint(i + 1, j + 1);
                const Vector3Dd c = grid.getPoint(iThird, jThird);
                for ( int w = 0; w < 4; w++ ) {
                    /// BORROW: row of `weights`; never deleted here.
                    const double* kRef = weights[w];
                    const Vector3Dd point = a.multiply(kRef[0]).add(b.multiply(kRef[1])).add(c.multiply(kRef[2]));
                    const double u = kRef[0] * grid.getUParameter(i) + kRef[1] * grid.getUParameter(i + 1) +
                        kRef[2] * grid.getUParameter(iThird);
                    const double v = kRef[0] * grid.getVParameter(j) + kRef[1] * grid.getVParameter(j + 1) +
                        kRef[2] * grid.getVParameter(jThird);
                    worst = Math::max(worst, distanceTo(surface, point, u, v));
                }
            }
        }
    }
    return worst;
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
static void expectStrictlyValid(PolyhedralBoundedSolid* solidRef)
{
    String message;
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solidRef, &message));
}

// Vertices less edges plus faces: 2 - 2 * genus for a closed solid
/// BORROW: `solidRef`: valid during the call; never deleted here.
static long characteristicOf(PolyhedralBoundedSolid* solidRef)
{
    return solidRef->getVerticesList().size() - solidRef->getEdgesList().size() + solidRef->getPolygonsList().size();
}

// The sphere, torus, open cylinder and waves of the tests
/// OWN (return): new object; the caller deletes it.
static NurbsSurface* createSample(int index)
{
    switch ( index ) {
      case 0: return NurbsRevolutionSamples::createSphere(2.0);
      case 1: return NurbsRevolutionSamples::createTorus(3.0, 1.0);
      case 2: return NurbsRevolutionSamples::createOpenCylinder(1.0, 4.0);
      default: return NurbsRevolutionSamples::createWaves();
    }
}

TEST(NurbsSurfaceGridTest, TheTrianglesAreAsCloseAsAsked) {
    for ( int s = 0; s < 4; s++ ) {
        // 1. Arrange
        /// OWN: deleted in this function.
        NurbsSurface* surface = createSample(s);

        // Action
        const NurbsSurfaceGrid grid(*surface);

        // Assert
        const double limit = NurbsSurfaceGrid::RELATIVE_DEFLECTION * diagonalOf(*surface);
        EXPECT_LE(deflectionOf(*surface, grid), 1.05 * limit);
        EXPECT_LT(grid.getUCount() * grid.getVCount(), 6000);
        delete surface;
    }
}

TEST(NurbsSurfaceGridTest, TheNormalsAreTheOnesOfASphere) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsSurface* sphere = NurbsRevolutionSamples::createSphere(2.0);

    // Action
    const NurbsSurfaceGrid grid(*sphere);

    // Assert
    for ( int i = 0; i < grid.getUCount(); i++ ) {
        for ( int j = 0; j < grid.getVCount(); j++ ) {
            EXPECT_GT(fabs(grid.getNormal(i, j).dotProduct(grid.getPoint(i, j)) / 2.0), 0.99999);
        }
    }
    delete sphere;
}

TEST(NurbsSurfaceGridTest, AFlatCornerNeedsNoMoreLines) {
    // 1. Arrange
    // Degree 1, so it has a corner in each knot and planes between them
    RangedArray2D<Vector3Dd> poles(1, 3, 1, 2);
    for ( int j = 1; j <= 2; j++ ) {
        poles.setValue(1, j, Vector3Dd(0, j, 0));
        poles.setValue(2, j, Vector3Dd(1, j, 1));
        poles.setValue(3, j, Vector3Dd(2, j, 0));
    }
    RangedArray<double> uKnots(1, 3);
    RangedArray<int> uMultiplicities(1, 3);
    RangedArray<double> vKnots(1, 2);
    RangedArray<int> vMultiplicities(1, 2);
    uKnots.setValue(1, 0.0);
    uKnots.setValue(2, 0.3);
    uKnots.setValue(3, 1.0);
    uMultiplicities.setValue(1, 2);
    uMultiplicities.setValue(2, 1);
    uMultiplicities.setValue(3, 2);
    vKnots.setValue(1, 0.0);
    vKnots.setValue(2, 1.0);
    vMultiplicities.setValue(1, 2);
    vMultiplicities.setValue(2, 2);
    const NurbsSurface roof(poles, uKnots, vKnots, uMultiplicities, vMultiplicities, 1, 1);

    // Action
    const NurbsSurfaceGrid grid(roof);

    // Assert
    ASSERT_EQ(3, grid.getUCount());
    EXPECT_EQ(2, grid.getVCount());
    EXPECT_EQ(0.3, grid.getUParameter(1));
}

// A surface that is almost a line: its longest cells are far more than the largest int times the shortest ones
TEST(NurbsSurfaceGridTest, given_anAlmostCollapsedSurface_when_dividing_then_itHasTwoLinesAtLeast) {
    // 1. Arrange
    RangedArray2D<Vector3Dd> poles(1, 3, 1, 2);
    for ( int j = 1; j <= 2; j++ ) {
        poles.setValue(1, j, Vector3Dd(0, (j - 1) * 1e-13, 0));
        poles.setValue(2, j, Vector3Dd(1, (j - 1) * 1e-13, 1));
        poles.setValue(3, j, Vector3Dd(2, (j - 1) * 1e-13, 0));
    }
    RangedArray<double> knots(1, 2);
    RangedArray<int> uMultiplicities(1, 2);
    RangedArray<int> vMultiplicities(1, 2);
    knots.setValue(1, 0.0);
    knots.setValue(2, 1.0);
    uMultiplicities.init(3);
    vMultiplicities.init(2);
    const NurbsSurface sliver(poles, knots, knots, uMultiplicities, vMultiplicities, 2, 1);

    // Action
    const NurbsSurfaceGrid grid(sliver);

    // Assert
    EXPECT_GE(grid.getUCount(), 2);
    EXPECT_GE(grid.getVCount(), 2);
    EXPECT_EQ(1.0, grid.getUParameter(grid.getUCount() - 1));
}

TEST(NurbsSurfaceGridTest, TheDeflectionsMustBePositive) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsSurface* waves = NurbsRevolutionSamples::createWaves();

    // Action / Assert
    EXPECT_THROW(NurbsSurfaceGrid(*waves, 0.0, 0.1), IllegalArgumentException);
    EXPECT_THROW(NurbsSurfaceGrid(*waves, 0.1, Cpp98Support::nan()), IllegalArgumentException);
    delete waves;
}

TEST(NurbsSurfaceGridTest, ASphereAndATorusAreSolids) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsSurface* sphere = NurbsRevolutionSamples::createSphere(1.0);
    /// OWN: deleted in this function.
    NurbsSurface* torus = NurbsRevolutionSamples::createTorus(3.0, 1.0);

    // Action
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid* ball = sphere->exportToPolyhedralBoundedSolid();
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid* ring = torus->exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(NULL, ball);
    expectStrictlyValid(ball);
    EXPECT_EQ(2, characteristicOf(ball));
    ASSERT_NE(NULL, ring);
    expectStrictlyValid(ring);
    EXPECT_EQ(0, characteristicOf(ring));
    delete ring;
    delete ball;
    delete torus;
    delete sphere;
}

TEST(NurbsSurfaceGridTest, TheFacesOfASolidLookOutWhateverTheParameters) {
    for ( int reversed = 0; reversed < 2; reversed++ ) {
        // 1. Arrange
        /// OWN: deleted in this function.
        NurbsSurface* sphere = NurbsRevolutionSamples::createSphere(1.0);
        if ( reversed ) {
            sphere->reverseU();
        }
        Camera camera;
        camera.setPosition(Vector3Dd(5, 0, 0));
        camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
        camera.updateVectors();

        // Action
        /// OWN: deleted in this function.
        PolyhedralBoundedSolid* ball = sphere->exportToPolyhedralBoundedSolid();

        // Assert
        ASSERT_NE(NULL, ball);
        long visible = 0;
        for ( long f = 0; f < ball->getPolygonsList().size(); f++ ) {
            if ( HiddenLineRenderer::isFaceVisibleFromCamera(ball->getPolygonsList().get(f), &camera) > 0 ) {
                visible++;
            }
        }
        // From a distance of 5 radius, 40% of a sphere is visible
        EXPECT_NEAR((double)visible / ball->getPolygonsList().size(), 0.4, 0.1);
        delete ball;
        delete sphere;
    }
}

TEST(NurbsSurfaceGridTest, AnOpenSurfaceIsALaminaOfTwoSheets) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsSurface* waves = NurbsRevolutionSamples::createWaves();
    /// OWN: deleted in this function.
    NurbsSurface* cylinder = NurbsRevolutionSamples::createOpenCylinder(1.0, 4.0);
    const NurbsSurfaceGrid grid(*waves);

    // Action
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid* lamina = grid.createPolyhedralBoundedSolid();
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid* tube = cylinder->exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(NULL, lamina);
    EXPECT_EQ(2L * 2L * (grid.getUCount() - 1) * (grid.getVCount() - 1), lamina->getPolygonsList().size());
    ASSERT_NE(NULL, tube);
    EXPECT_EQ(0, characteristicOf(tube));
    delete tube;
    delete lamina;
    delete cylinder;
    delete waves;
}

TEST(NurbsSurfaceGridTest, AppelDrawsTheSolidAndTheLamina) {
    for ( int closed = 0; closed < 2; closed++ ) {
        // 1. Arrange
        /// OWN: deleted in this function.
        NurbsSurface* surface = createSample(closed ? 0 : 3);
        SimpleBody body;
        body.setGeometry(surface->exportToPolyhedralBoundedSolid(0.5, 0.02));
        ASSERT_NE(NULL, body.getGeometry());
        ArrayList<SimpleBody*> bodies;
        bodies.add(&body);
        Camera camera;
        if ( closed ) {
            camera.setPosition(Vector3Dd(8, 6, 4));
            camera.setFocusedPositionDirect(Vector3Dd(0, 0, 0));
        }
        else {
            camera.setPosition(Vector3Dd(3, -2, 2));
            camera.setFocusedPositionDirect(Vector3Dd(0.5, 0.5, 0));
        }
        camera.updateVectors();
        camera.updateViewportResize(640, 480);
        Calligraphic2DBuffer contours, visible, hidden;

        // Action
        HiddenLineRenderer::executeAppelAlgorithm(bodies, &camera, &contours, &visible, &hidden);

        // Assert
        EXPECT_GT(contours.getNumLines(), 0);
        EXPECT_GT(visible.getNumLines(), 0);
        if ( closed ) {
            EXPECT_GT(hidden.getNumLines(), visible.getNumLines() / 2);
        }
        delete surface;
    }
}

TEST(NurbsSurfaceGridTest, TheLinesAreTheOnesOfTheGrid) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsSurface* waves = NurbsRevolutionSamples::createWaves();
    const NurbsSurfaceGrid grid(*waves);

    // Action
    /// OWN: deleted in this function.
    Calligraphic3DBuffer* lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(waves);

    // Assert
    ASSERT_NE(NULL, lines);
    const int u = grid.getUCount();
    const int v = grid.getVCount();
    EXPECT_EQ((u - 1) * v + u * (v - 1), lines->getNumLines());
    delete lines;
    delete waves;
}

// The values of the cpp port
TEST(NurbsSurfaceGridTest, TheSizesAreTheOnesOfTheCppPort) {
    const long expected[4][5] = {
        {65, 33, 1986, 3968, 4192},
        {65, 65, 4096, 8192, 8320},
        {65, 12, 1408, 2816, 1483},
        {65, 65, 8196, 16384, 8320}};
    for ( int s = 0; s < 4; s++ ) {
        // 1. Arrange
        /// OWN: deleted in this function.
        NurbsSurface* surface = createSample(s);

        // Action
        const NurbsSurfaceGrid grid(*surface);
        /// OWN: deleted in this function.
        PolyhedralBoundedSolid* solid = surface->exportToPolyhedralBoundedSolid();
        /// OWN: deleted in this function.
        Calligraphic3DBuffer* lines = GeometryCalligraphicExporter::exportToCalligraphic3DBuffer(surface);

        // Assert
        EXPECT_EQ(expected[s][0], grid.getUCount());
        EXPECT_EQ(expected[s][1], grid.getVCount());
        ASSERT_NE(NULL, solid);
        EXPECT_EQ(expected[s][2], solid->getVerticesList().size());
        EXPECT_EQ(expected[s][3], solid->getPolygonsList().size());
        ASSERT_NE(NULL, lines);
        EXPECT_EQ(expected[s][4], lines->getNumLines());
        delete lines;
        delete solid;
        delete surface;
    }
}

TEST(NurbsSurfaceGridTest, TheMeshKeyChangesWithTheSurface) {
    // 1. Arrange
    /// OWN: deleted in this function.
    NurbsSurface* waves = NurbsRevolutionSamples::createWaves();

    // Action
    const String key = GeometryTessellator::meshKey(waves);
    const String sameKey = GeometryTessellator::meshKey(waves);
    waves->setPole(3, 3, Vector3Dd(0.3, 0.3, 0.7));
    const String otherKey = GeometryTessellator::meshKey(waves);
    /// OWN: deleted in this function.
    TriangleArrayBuilder::TriangleArrays* arrays = GeometryTessellator::tessellate(waves, TRUE);

    // Assert
    EXPECT_FALSE(key.isEmpty());
    EXPECT_TRUE(key.equals(sameKey));
    EXPECT_FALSE(key.equals(otherKey));
    EXPECT_NE(NULL, arrays);
    EXPECT_TRUE(waves->instanceOf(Surface::CLASS));
    delete arrays;
    delete waves;
}

VITRAL_TEST_MAIN()
