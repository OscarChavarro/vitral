#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "../element/RayCrossingTestCollector.h"

// Polylines with a pick radius, as the VRML IndexedLineSet.

namespace {

const double TOLERANCE = 1.0e-9;

java::ArrayList<int> line(const int* indexes, int n) {
    java::ArrayList<int> result;
    for ( int i = 0; i < n; i++ ) {
        result.add(indexes[i]);
    }
    return result;
}

/// An open L along +X then +Y, a closed square at z = 5, and a single point
PolylineSet sample(double radius) {
    java::ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(0, 0, 0));
    points.add(Vector3Dd(2, 0, 0));
    points.add(Vector3Dd(2, 2, 0));
    points.add(Vector3Dd(0, 0, 5));
    points.add(Vector3Dd(1, 0, 5));
    points.add(Vector3Dd(1, 1, 5));
    points.add(Vector3Dd(0, 1, 5));
    points.add(Vector3Dd(9, 9, 9));
    const int open[3] = { 0, 1, 2 };
    const int closed[5] = { 3, 4, 5, 6, 3 };
    const int single[1] = { 7 };
    java::ArrayList<java::ArrayList<int> > polylines;
    polylines.add(line(open, 3));
    polylines.add(line(closed, 5));
    polylines.add(line(single, 1));
    return PolylineSet(points, polylines, java::ArrayList<ColorRgb>(), true, radius);
}

}

TEST(PolylineSetTest, RaysHitTheCapsulesAroundTheSegments) {
    // 1. Arrange
    PolylineSet lines = sample(0.1);
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;

    // Action
    // Down onto the middle of the first segment
    const RayFirstHitStatus status = lines.queryFirstHit(Ray::fromAffine(Vector3Dd(1, 0, 3), Vector3Dd(0, 0, -1)),
        RayCrossingQuery(0, 100), &hit, &boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_NEAR(2.9, boundary.getT(), TOLERANCE);
    EXPECT_EQ(0, boundary.getSurfaceIndex());
    EXPECT_EQ(&lines, boundary.getGeometry());
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(0, 0, 1)).length(), TOLERANCE);
    EXPECT_EQ(2 + 4 + 1, lines.getSegmentCount());

    // Past the end of a segment its half sphere is hit; beyond the radius, nothing
    RayHit end;
    EXPECT_TRUE(lines.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(2.05, -1, 0), Vector3Dd(0, 1, 0)), &end));
    EXPECT_NEAR(1 - std::sqrt(0.01 - 0.0025), end.getHitDistance(), TOLERANCE);
    EXPECT_FALSE(lines.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(1, 0.2, 3), Vector3Dd(0, 0, -1)), &end));
    // The single point is a sphere, surface index 6
    EXPECT_EQ(RayFirstHitStatus::Hit, lines.queryFirstHit(Ray::fromAffine(Vector3Dd(9, 9, 0), Vector3Dd(0, 0, 1)),
        RayCrossingQuery(0, 100), nullptr, &boundary));
    EXPECT_NEAR(8.9, boundary.getT(), TOLERANCE);
    EXPECT_EQ(6, boundary.getSurfaceIndex());
}

TEST(PolylineSetTest, CrossingsAreTheBoundariesOfTheUnion) {
    // 1. Arrange
    PolylineSet lines = sample(0.1);
    RayCrossingTestCollector crossings;
    RayHit detail(RayHit::DETAIL_NORMAL, false);

    // Action
    // Along the first segment: inside the capsules of segments 0 and 1, joined
    const RayCrossingSupport support = lines.emitRayCrossings(Ray::fromAffine(Vector3Dd(-1, 0, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(0, 100), crossings);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, crossings.roots.size());
    EXPECT_NEAR(0.9, crossings.roots.get(0), TOLERANCE);
    EXPECT_NEAR(3.1, crossings.roots.get(1), TOLERANCE);
    EXPECT_EQ(0, crossings.surfaceIndices.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, lines.querySurfaceDetail(Ray::fromAffine(Vector3Dd(-1, 0, 0), Vector3Dd(1, 0, 0)),
        RayBoundary(3.1, &lines, false, crossings.surfaceIndices.get(1)), &detail));
    EXPECT_NEAR(0, detail.getNormal().subtract(Vector3Dd(1, 0, 0)).length(), TOLERANCE);
}

TEST(PolylineSetTest, BoundsIncludeThePickRadius) {
    // 1. Arrange
    PolylineSet lines = sample(0.5);
    GeometryBounds bounds;

    // Action
    lines.getBounds(bounds);
    Calligraphic3DBuffer* drawing = lines.exportToCalligraphic3DBuffer();

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_NEAR(0, bounds.getMinimum().subtract(Vector3Dd(-0.5, -0.5, -0.5)).length(), TOLERANCE);
    EXPECT_NEAR(0, bounds.getMaximum().subtract(Vector3Dd(9.5, 9.5, 9.5)).length(), TOLERANCE);
    // The single point is not drawn
    EXPECT_EQ(6, drawing->getNumLines());
    delete drawing;
}

TEST(PolylineSetTest, ExportsAWireWithAShellPerPolyline) {
    // 1. Arrange
    PolylineSet lines = sample(0.1);

    // Action
    PolyhedralBoundedSolid* wire = lines.exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(nullptr, wire);
    // The topology is sound (Euler-Poincare per shell, edges with 2 halves).
    // A wire's faces go and come back along its edges: they have no area and
    // no plane, which validateIntermediate accepts only when asked to
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(wire, true));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(wire, false));
    PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(wire);
    EXPECT_EQ(0, summary.getInvalidEdgeAdjacencyCount());
    EXPECT_EQ(2 * summary.getShellCount(),
        summary.getVertexCount() - summary.getEdgeCount() + summary.getFaceCount());
    EXPECT_EQ(3, summary.getShellCount());
    EXPECT_EQ(3 + 4 + 1, summary.getVertexCount());
    EXPECT_EQ(2 + 4, summary.getEdgeCount());
    // One face per shell, and the closed square splits its own in two
    EXPECT_EQ(4, summary.getFaceCount());
    delete wire;
}

TEST(PolylineSetTest, RejectsWrongIndexesColorsAndRadius) {
    // 1. Arrange
    java::ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(0, 0, 0));
    points.add(Vector3Dd(1, 0, 0));
    const int good[2] = { 0, 1 };
    const int wrong[2] = { 0, 2 };
    java::ArrayList<java::ArrayList<int> > goodLines;
    java::ArrayList<java::ArrayList<int> > wrongLines;
    goodLines.add(line(good, 2));
    wrongLines.add(line(wrong, 2));
    java::ArrayList<ColorRgb> oneColor;
    oneColor.add(ColorRgb(1, 0, 0));

    // Action
    PolylineSet outOfRange(points, wrongLines, java::ArrayList<ColorRgb>(), true, 0.1);
    PolylineSet colorPerPoint(points, goodLines, oneColor, true, 0.1);
    PolylineSet colorPerLine(points, goodLines, oneColor, false, 0.1);
    PolylineSet noRadius(points, goodLines, java::ArrayList<ColorRgb>(), true, 0);
    GeometryBounds bounds;
    outOfRange.getBounds(bounds);
    RayHit hit;

    // Assert
    EXPECT_FALSE(outOfRange.isValid());
    EXPECT_FALSE(colorPerPoint.isValid());
    EXPECT_TRUE(colorPerLine.isValid());
    EXPECT_FALSE(noRadius.isValid());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
    EXPECT_EQ(nullptr, outOfRange.exportToPolyhedralBoundedSolid());
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, noRadius.queryFirstHit(Ray::fromAffine(Vector3Dd(0.5, 0, 1), Vector3Dd(0, 0, -1)),
        RayCrossingQuery(0, 10), &hit));
}

TEST(PolylineSetTest, FacesWithAreaStillNeedAPlaneWhenFacesWithoutAreaAreAccepted) {
    // 1. Arrange: a box, and the same box with one corner moved off its faces
    Box box(Vector3Dd(1, 1, 1));
    PolyhedralBoundedSolid* solid = box.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid* bent = box.exportToPolyhedralBoundedSolid();
    ASSERT_NE(nullptr, solid);
    ASSERT_NE(nullptr, bent);
    _PolyhedralBoundedSolidVertex* corner = bent->getVerticesList().get(0);
    corner->setPosition(corner->getPosition().add(Vector3Dd(0.25, 0.25, 0.25)));

    // Action and assert: the flag changes nothing for faces with area
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, true));
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(bent, true));
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(bent, false));
    delete solid;
    delete bent;
}

TEST(PolylineSetTest, given_aHit_when_askingItsExtraInformation_then_itIsTheSame) {
    // 1. Arrange
    const PolylineSet lines = sample(0.1);
    const Ray ray = Ray::fromAffine(Vector3Dd(1, 0.05, 3), Vector3Dd(0, 0, -1));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayHit extra(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;
    ASSERT_EQ(RayFirstHitStatus::Hit, lines.queryFirstHit(ray, RayCrossingQuery(0, 100), &hit, &boundary));

    // Action
    lines.doExtraInformation(ray, boundary.getT(), &extra);

    // Assert
    EXPECT_NEAR(0, hit.getPoint().subtract(extra.getPoint()).length(), TOLERANCE);
    EXPECT_NEAR(0, hit.getNormal().subtract(extra.getNormal()).length(), TOLERANCE);
    // On the cylinder of radius 0.1 around the x axis
    EXPECT_NEAR(0.1, Vector3Dd(0, hit.getPoint().y(), hit.getPoint().z()).length(), TOLERANCE);
}

TEST(PolylineSetTest, given_polylines_when_copied_then_theCopyIsTheSameSet) {
    // 1. Arrange
    static const double EXPECTED[6] = {-0.5, -0.5, -0.5, 9.5, 9.5, 9.5};
    const PolylineSet lines = sample(0.5);

    // Action
    Geometry* geometry = lines.copyGeometry();

    // Assert
    const PolylineSet* copy = dynamic_cast<const PolylineSet*>(geometry);
    ASSERT_NE(nullptr, copy);
    EXPECT_NE(&lines, copy);
    EXPECT_TRUE(copy->isValid());
    EXPECT_EQ(lines.getSegmentCount(), copy->getSegmentCount());
    double* minMax = copy->getMinMax();
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(EXPECTED[i], minMax[i], TOLERANCE) << i;
    }
    delete[] minMax;
    delete geometry;
}

TEST(PolylineSetTest, given_anEmptyLineOrAPointAtInfinity_when_created_then_itIsNotValid) {
    // 1. Arrange
    const int indexes[2] = {0, 1};
    java::ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(0, 0, 0));
    points.add(Vector3Dd(1, 0, 0));
    java::ArrayList<Vector3Dd> infinitePoints;
    infinitePoints.add(Vector3Dd(0, 0, 0));
    infinitePoints.add(Vector3Dd(java::Double::POSITIVE_INFINITY, 0, 0));
    java::ArrayList<java::ArrayList<int> > polylines;
    polylines.add(line(indexes, 2));
    java::ArrayList<java::ArrayList<int> > withEmptyLine;
    withEmptyLine.add(line(indexes, 2));
    withEmptyLine.add(line(indexes, 0));

    // Action
    const PolylineSet valid(points, polylines, java::ArrayList<ColorRgb>(), true, 0.1);
    const PolylineSet emptyLine(points, withEmptyLine, java::ArrayList<ColorRgb>(), true, 0.1);
    const PolylineSet infinite(infinitePoints, polylines, java::ArrayList<ColorRgb>(), true, 0.1);

    // Assert
    EXPECT_TRUE(valid.isValid());
    EXPECT_FALSE(emptyLine.isValid());
    EXPECT_FALSE(infinite.isValid());
}
