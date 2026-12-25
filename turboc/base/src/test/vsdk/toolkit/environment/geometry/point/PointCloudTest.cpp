#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include <math.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "../element/RayCrossingTestCollector.h"

// Points with a pick radius, as the VRML PointSet.

const double TOLERANCE = 1.0e-9;

static ArrayList<Vector3Dd> threePoints() {
    ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(0, 0, 0));
    points.add(Vector3Dd(0, 0, 0.15));
    points.add(Vector3Dd(4, 0, 0));
    return points;
}


TEST(PointCloudTest, RaysHitTheSpheresAroundThePoints) {
    // 1. Arrange
    PointCloud cloud(threePoints(), ArrayList<ColorRgb>(), 0.1);
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;
    RayCrossingTestCollector crossings;

    // Action
    const RayFirstHitStatus::Value status = cloud.queryFirstHit(Ray::fromAffine(Vector3Dd(4, 0, -3), Vector3Dd(0, 0, 1)),
        RayCrossingQuery(0, 100), &hit, &boundary);
    // Through the first two points, whose spheres overlap
    cloud.emitRayCrossings(Ray::fromAffine(Vector3Dd(0, 0, -1), Vector3Dd(0, 0, 1)), RayCrossingQuery(0, 100), crossings);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_NEAR(2.9, boundary.getT(), TOLERANCE);
    EXPECT_EQ(2, boundary.getSurfaceIndex());
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(0, 0, -1)).length(), TOLERANCE);
    ASSERT_EQ(2, crossings.roots.size());
    EXPECT_NEAR(0.9, crossings.roots.get(0), TOLERANCE);
    EXPECT_NEAR(1.25, crossings.roots.get(1), TOLERANCE);
    EXPECT_EQ(0, crossings.surfaceIndices.get(0));
    EXPECT_EQ(1, crossings.surfaceIndices.get(1));
    RayHit miss;
    EXPECT_FALSE(cloud.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(2, 0, -1), Vector3Dd(0, 0, 1)), &miss));
}

TEST(PointCloudTest, BoundsAndBrepOfIsolatedVertices) {
    // 1. Arrange
    ArrayList<ColorRgb> colors;
    colors.add(ColorRgb(1, 0, 0));
    PointCloud cloud(threePoints(), ArrayList<ColorRgb>(), 0.5);
    PointCloud wrongColors(threePoints(), colors, 0.5);
    GeometryBounds bounds;
    GeometryBounds wrongBounds;

    // Action
    cloud.getBounds(bounds);
    wrongColors.getBounds(wrongBounds);
    PolyhedralBoundedSolid* solid = cloud.exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_NEAR(0, bounds.getMinimum().subtract(Vector3Dd(-0.5, -0.5, -0.5)).length(), TOLERANCE);
    EXPECT_NEAR(0, bounds.getMaximum().subtract(Vector3Dd(4.5, 0.5, 0.65)).length(), TOLERANCE);
    ASSERT_NE(NULL, solid);
    // One vertex, one face and no edge per shell: faces without area (see
    // PolylineSetTest)
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, TRUE));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, FALSE));
    PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(solid);
    EXPECT_EQ(3, summary.getFaceCount());
    EXPECT_EQ(3, summary.getShellCount());
    EXPECT_EQ(3, summary.getVertexCount());
    EXPECT_EQ(0, summary.getEdgeCount());
    EXPECT_FALSE(wrongColors.isValid());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, wrongBounds.getKind());
    delete solid;
}

VITRAL_TEST_MAIN()
