#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryDistanceStatus.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SceneSolid.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

// C++ port of Java's `SceneSolidTest`.
namespace {

const Vector3Dd ORIGIN(0, 0, 0);

Ray downwardRay()
{
    return Ray::fromAffine(Vector3Dd(0, 0, 10), Vector3Dd(0, 0, -1));
}

/** The box [8, 12] x [-1, 1] x [-1, 1]. */
void placeBox(SimpleBody& body)
{
    body.setGeometry(new Box(2, 2, 2));
    body.setScale(Vector3Dd(2, 1, 1));
    body.setPosition(Vector3Dd(10, 0, 0));
}

GeometryBounds box(double x, double half)
{
    GeometryBounds bounds;
    EXPECT_TRUE(bounds.setFinite(Vector3Dd(x - half, -half, -half),
        Vector3Dd(x + half, half, half)));
    return bounds;
}

}

TEST(SceneSolidTest, given_aName_when_set_then_isReturnedAndChangesTheVersion)
{
    // 1. Arrange
    SimpleBody body;
    java::String initial = body.getName();
    long long before = body.getModificationVersion();

    // Action
    body.setName("lamp");

    // Assert
    EXPECT_STREQ("", initial.c_str());
    EXPECT_STREQ("lamp", body.getName().c_str());
    EXPECT_EQ(before + 1, body.getModificationVersion());
}

TEST(SceneSolidTest, given_aPlacedSolid_when_aWorldBoxIsClassified_then_onlyCertainAnswersAreGiven)
{
    // 1. Arrange
    SimpleBody body;
    placeBox(body);

    // Action
    GeometryContainment inside = body.classifyWorldBoxCertified(box(11, 0.5));
    GeometryContainment outside = body.classifyWorldBoxCertified(box(0, 0.5));
    GeometryContainment crossing = body.classifyWorldBoxCertified(box(12, 0.5));

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, inside);
    EXPECT_EQ(GeometryContainment::Outside, outside);
    EXPECT_EQ(GeometryContainment::Indeterminate, crossing);
}

TEST(SceneSolidTest, given_anInvertedSolid_when_aBoxOrPointIsClassified_then_theSidesAreExchanged)
{
    // 1. Arrange
    SimpleBody body;
    placeBox(body);
    const Geometry& geometry = *body.getGeometry();
    Matrix4x4d forward = body.getAffinePlacement();
    Matrix4x4d inverse = forward.inverse();

    // Action
    GeometryContainment boxInHole = SceneSolid::classifyPlacedBoxCertified(
        geometry, true, inverse, box(11, 0.5));
    GeometryContainment boxAway = SceneSolid::classifyPlacedBoxCertified(
        geometry, true, inverse, box(0, 0.5));
    GeometryContainment pointInHole = SceneSolid::classifyPlacedPointCertified(
        geometry, true, forward, inverse, Vector3Dd(11, 0, 0), 0.1);
    GeometryContainment pointAway = SceneSolid::classifyPlacedPointCertified(
        geometry, true, forward, inverse, ORIGIN, 0.1);
    GeometryContainment pointOnTheSide = SceneSolid::classifyPlacedPointCertified(
        geometry, true, forward, inverse, Vector3Dd(12, 0, 0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside, boxInHole);
    EXPECT_EQ(GeometryContainment::Inside, boxAway);
    EXPECT_EQ(GeometryContainment::Outside, pointInHole);
    EXPECT_EQ(GeometryContainment::Inside, pointAway);
    EXPECT_EQ(GeometryContainment::Boundary, pointOnTheSide);
}

TEST(SceneSolidTest, given_boxesThatAreNotFinite_when_classified_then_thereIsNoAnswer)
{
    // 1. Arrange
    SimpleBody body;
    placeBox(body);
    GeometryBounds unsupported;
    GeometryBounds empty;
    empty.setEmpty();
    GeometryBounds unbounded;
    unbounded.setUnbounded();

    // Action
    GeometryContainment fromUnsupported = body.classifyWorldBoxCertified(unsupported);
    GeometryContainment fromEmpty = body.classifyWorldBoxCertified(empty);
    GeometryContainment fromUnbounded = body.classifyWorldBoxCertified(unbounded);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported, fromUnsupported);
    EXPECT_EQ(GeometryContainment::Indeterminate, fromEmpty);
    EXPECT_EQ(GeometryContainment::Indeterminate, fromUnbounded);
}

TEST(SceneSolidTest, given_aBodyWithoutGeometry_when_queried_then_nothingIsSupported)
{
    // 1. Arrange
    SimpleBody empty;
    GeometryBounds bounds;
    GeometryBounds solidBounds;
    RayCrossingTestCollector crossings;
    RaySolidClassification classification;

    // Action
    empty.getWorldBounds(bounds);
    empty.getSolidWorldBounds(solidBounds);
    GeometryContainment point = empty.classifyPoint(ORIGIN, 0);
    GeometryContainment certified = empty.classifyPointCertified(ORIGIN, 0);
    GeometryContainment ofBox = empty.classifyWorldBoxCertified(box(0, 1));
    RayCrossingSupport support =
        empty.emitRayCrossings(downwardRay(), RayCrossingQuery(0, 20), crossings);
    RaySolidQueryStatus status =
        empty.classifyRay(downwardRay(), RayCrossingQuery(0, 20), classification);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Empty, bounds.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, solidBounds.getKind());
    EXPECT_EQ(GeometryContainment::Unsupported, point);
    EXPECT_EQ(GeometryContainment::Unsupported, certified);
    EXPECT_EQ(GeometryContainment::Unsupported, ofBox);
    EXPECT_EQ(RayCrossingSupport::Unsupported, support);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, status);
    EXPECT_EQ(nullptr, empty.getSolidEquivalenceGeometry());
}

TEST(SceneSolidTest, given_wrongPlacements_when_queried_then_everyQueryReportsThem)
{
    // 1. Arrange
    // Scales whose placement is Invalid and Indeterminate
    const double scales[] = { 0, 1e-20 };
    const GeometryContainment containment[] = {
        GeometryContainment::InvalidInput, GeometryContainment::Indeterminate };
    const GeometryDistanceStatus distance[] = {
        GeometryDistanceStatus::InvalidInput, GeometryDistanceStatus::Indeterminate };
    const RayCrossingSupport support[] = {
        RayCrossingSupport::InvalidInput, RayCrossingSupport::Indeterminate };
    const RaySolidQueryStatus status[] = {
        RaySolidQueryStatus::InvalidInput, RaySolidQueryStatus::Indeterminate };

    for ( int i = 0; i < 2; i++ ) {
        SCOPED_TRACE(scales[i]);
        SimpleBody body;
        body.setGeometry(new Sphere(1));
        body.setScale(Vector3Dd(scales[i], 1, 1));
        double lower = -5;
        double upper = -6;
        GeometryContainment side = GeometryContainment::Boundary;
        RayCrossingTestCollector collector;
        RaySolidClassification classification;

        // Action
        GeometryContainment point = body.classifyPoint(ORIGIN, 0);
        GeometryContainment certified = body.classifyPoint(ORIGIN, 0.1);
        GeometryContainment ofBox = body.classifyWorldBoxCertified(box(0, 1));
        GeometryDistanceStatus estimated =
            body.estimateBoundaryDistance(ORIGIN, lower, upper);
        GeometryDistanceStatus enclosed = body.encloseBoundaryDistance(ORIGIN,
            Vector3Dd(1, 0, 0), side, lower, upper);
        GeometryDistanceStatus minimum =
            body.encloseMinimumBoundaryDistance(ORIGIN, 0.1, side, lower, upper);
        RayCrossingSupport crossings = body.emitRayCrossings(downwardRay(),
            RayCrossingQuery(0, 20), collector);
        RaySolidQueryStatus ray = body.classifyRay(downwardRay(),
            RayCrossingQuery(0, 20), classification);

        // Assert
        EXPECT_EQ(containment[i], point);
        EXPECT_EQ(containment[i], certified);
        EXPECT_EQ(containment[i], ofBox);
        EXPECT_EQ(distance[i], estimated);
        EXPECT_EQ(distance[i], enclosed);
        EXPECT_EQ(distance[i], minimum);
        EXPECT_EQ(support[i], crossings);
        EXPECT_EQ(status[i], ray);
        // The outputs are unchanged on failure
        EXPECT_EQ(-5, lower);
        EXPECT_EQ(-6, upper);
        EXPECT_EQ(GeometryContainment::Boundary, side);
    }
}

TEST(SceneSolidTest, given_inputsThatAreNotFinite_when_classified_then_areInvalid)
{
    // 1. Arrange
    SimpleBody body;
    placeBox(body);
    const double nan = java::Double::NaN;
    const double infinite = java::Double::POSITIVE_INFINITY;
    double distanceValue = 0;
    double error = 0;

    for ( const Vector3Dd& point : { Vector3Dd(nan, 0, 0),
              Vector3Dd(0, infinite, 0), Vector3Dd(0, 0, nan) } ) {
        RaySolidClassification classification;

        // Action
        GeometryContainment classified = body.classifyPoint(point, 0);
        GeometryContainment certified = body.classifyPointCertified(point, 0);
        GeometryDistanceStatus distance =
            body.estimateBoundaryDistance(point, distanceValue, error);
        RaySolidQueryStatus fromOrigin = body.classifyRay(
            Ray::fromAffine(point, Vector3Dd(0, 0, 1)), RayCrossingQuery(0, 20),
            classification);
        RaySolidQueryStatus towards = body.classifyRay(
            Ray::fromAffine(ORIGIN, point), RayCrossingQuery(0, 20), classification);

        // Assert
        EXPECT_EQ(GeometryContainment::InvalidInput, classified);
        EXPECT_EQ(GeometryContainment::InvalidInput, certified);
        EXPECT_EQ(GeometryDistanceStatus::InvalidInput, distance);
        EXPECT_EQ(RaySolidQueryStatus::InvalidInput, fromOrigin);
        EXPECT_EQ(RaySolidQueryStatus::InvalidInput, towards);
    }
    for ( double tolerance : { -1.0, nan, infinite } ) {
        // Action / Assert
        EXPECT_EQ(GeometryContainment::InvalidInput, body.classifyPoint(ORIGIN, tolerance));
        EXPECT_EQ(GeometryContainment::InvalidInput,
            body.classifyPointCertified(ORIGIN, tolerance));
    }
}

TEST(SceneSolidTest, given_aSurface_when_queriedAsASolid_then_hasBoundsButNoInterior)
{
    // 1. Arrange
    InfinitePlane surface(0, 0, 1, 0);
    SimpleBody plane;
    plane.setGeometryReference(&surface);
    GeometryBounds solidBounds;
    double distanceValue = 0;
    double error = 0;

    // Action
    plane.getSolidWorldBounds(solidBounds);
    GeometryDistanceStatus distance =
        plane.estimateBoundaryDistance(ORIGIN, distanceValue, error);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, solidBounds.getKind());
    // Only the distance to placed spheres is available
    EXPECT_EQ(GeometryDistanceStatus::Unsupported, distance);
}

TEST(SceneSolidTest, given_aPlacedSphere_when_itsBoundaryDistanceIsEnclosed_then_containsTheExactOne)
{
    // 1. Arrange
    SimpleBody body;
    body.setGeometry(new Sphere(1));
    body.setScale(Vector3Dd(2, 2, 2));
    body.setPosition(Vector3Dd(1, 0, 0));
    GeometryContainment side = GeometryContainment::Unsupported;
    double lower = 0;
    double upper = 0;
    double estimated = 0;
    double error = 0;

    // Action
    GeometryDistanceStatus status = body.encloseMinimumBoundaryDistance(
        Vector3Dd(6, 0, 0), 1e-3, side, lower, upper);
    GeometryDistanceStatus estimatedStatus =
        body.estimateBoundaryDistance(Vector3Dd(6, 0, 0), estimated, error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::Valid, status);
    EXPECT_EQ(GeometryContainment::Outside, side);
    EXPECT_LE(lower, 3);
    EXPECT_GE(upper, 3);
    EXPECT_LE(upper - lower, 1e-3);
    EXPECT_EQ(GeometryDistanceStatus::Valid, estimatedStatus);
    EXPECT_NEAR(3, estimated, 1e-9);
}
