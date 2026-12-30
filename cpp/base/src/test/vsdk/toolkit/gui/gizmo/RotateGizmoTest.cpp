#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <vector>

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"

/**
Exercises the size, ring geometry, Torus based model, selection and numeric
input of the rotate gizmo, independently of any rendering technology.

C++ counterpart of Java's `RotateGizmoTest`.
*/

namespace {

const double EPS = 1.0e-6;

/// The angles of `RotateGizmo::extractAnglesInDegrees`, as the Java array
std::vector<double> anglesInDegrees(const Matrix4x4d& rotation)
{
    double angles[3];

    RotateGizmo::extractAnglesInDegrees(rotation, angles);
    return std::vector<double>(angles, angles + 3);
}

/// The strips of `RotateGizmo::buildRingStrips`, as the Java list of arrays
std::vector<std::vector<Vector3Dd> > ringStrips(const RotateGizmo& gizmo, int ring)
{
    std::vector<std::vector<Vector3Dd> > result;

    for ( const java::ArrayList<Vector3Dd>& strip : toVector(gizmo.buildRingStrips(ring)) ) {
        result.push_back(toVector(strip));
    }
    return result;
}

Camera createCamera(double distanceFactor)
{
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, -6, 4).multiply(distanceFactor));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

ViewportElementScaler createScaler(int width, int height)
{
    ViewportElementScaler scaler;

    scaler.setScreenResolution(width, height);
    return scaler;
}

/**
@return a point of the ring of the gizmo (in its frame, seen from its
camera), at the given angle around its axis
*/
Vector3Dd pointOnRing(RotateGizmo& gizmo, int ring, double degrees)
{
    const Vector3Dd axes[] = {
        Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1)
    };
    Vector3Dd u = axes[(ring + 1) % 3];
    Vector3Dd v = axes[(ring + 2) % 3];
    double angle = java::Math::toRadians(degrees);

    return gizmo.getPosition().add(
        u.multiply(java::Math::cos(angle) * gizmo.getRingRadius()).add(
        v.multiply(java::Math::sin(angle) * gizmo.getRingRadius())));
}

Ray rayThrough(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd pixel = projectToPixel(camera, point);

    return CameraRaySampler(camera).generateRay((int)java::Math::round(pixel.x()), (int)java::Math::round(pixel.y()));
}

/**
@return points along the center line of a ring of a gizmo in the identity
frame: rings 0 to 2 turn around the axes, ring 3 is the camera ring
*/
std::vector<Vector3Dd> ringPoints(RotateGizmo& gizmo, int ring)
{
    const Vector3Dd axes[] = {
        Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1)
    };
    double radius = ring < 3 ? gizmo.getRingRadius() : gizmo.getCameraRingRadius();
    Vector3Dd u = (ring < 3 ? axes[(ring + 1) % 3] : gizmo.getCameraPlaneRightDirection())
        .multiply(radius);
    Vector3Dd v = (ring < 3 ? axes[(ring + 2) % 3] : gizmo.getCameraPlaneUpDirection())
        .multiply(radius);
    const int samples = 4000;
    std::vector<Vector3Dd> points;

    for ( int i = 0; i < samples; i++ ) {
        double angle = 2 * java::Math::PI * i / samples;

        points.push_back(u.multiply(java::Math::cos(angle)).add(v.multiply(java::Math::sin(angle))));
    }
    return points;
}

double distanceFromRayToPoint(const Ray& ray, const Vector3Dd& point)
{
    Vector3Dd direction = ray.getDirection().normalized();
    Vector3Dd w = point.subtract(ray.getOrigin());

    return w.subtract(direction.multiply(w.dotProduct(direction))).length();
}

/**
Independent oracle for picking: the point of a ring (see `ringPoints`)
that is nearest to a ray.
*/
Vector3Dd nearestRingPoint(const Ray& ray, const std::vector<Vector3Dd>& points)
{
    double best = java::Double::MAX_VALUE;
    Vector3Dd bestPoint = points[0];

    for ( const Vector3Dd& point : points ) {
        double distance = distanceFromRayToPoint(ray, point);

        if ( distance < best ) {
            best = distance;
            bestPoint = point;
        }
    }
    return bestPoint;
}

/**
Independent oracle for the visibility clipping: whether a point (assumed
on the sphere that contains the rings, centered at the origin) faces the
camera, the same way `RotateGizmo.isPointOnVisibleHemisphere` defines it.
*/
double visibilityMetric(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd normal = point.normalized();
    Vector3Dd viewDirection = camera.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ?
        camera.getFront() : point.subtract(camera.getPosition()).normalized();

    return normal.dotProduct(viewDirection);
}

} // namespace

//= Size and width ====================================================

TEST(RotateGizmoTest, given_legacyResolution_when_applyScale_then_keepsDesignedSizeAndWidths)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    // Action
    ViewportElementScaler scaler = createScaler(1024, 768);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 100);
    for ( int ring = 0; ring < 3; ring++ ) {
        EXPECT_NEAR(gizmo.getRingLineWidth(ring), RotateGizmo::DEFAULT_LINE_WIDTH, EPS);
    }
}

TEST(RotateGizmoTest, given_highResolution_when_applyScale_then_sizeAndWidthsAreDoubled)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    // Action
    gizmo.setBaseRingLineWidth(1, 3.0);
    ViewportElementScaler scaler = createScaler(2560, 1600);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 200);
    EXPECT_NEAR(gizmo.getRingLineWidth(0), 2*RotateGizmo::DEFAULT_LINE_WIDTH, EPS);
    EXPECT_NEAR(gizmo.getRingLineWidth(1), 6.0, EPS);
    EXPECT_NEAR(gizmo.getRingLineWidth(2), 2*RotateGizmo::DEFAULT_LINE_WIDTH, EPS);
}

TEST(RotateGizmoTest, given_userChosenBaseSize_when_applyScaleRepeatedly_then_baseSizeIsKept)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    ViewportElementScaler scaler = createScaler(2560, 1600);

    // Action
    gizmo.setBaseApparentSizeInPixels(150);
    gizmo.applyScale(&scaler);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getBaseApparentSizeInPixels(), 150);
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 300);
}

TEST(RotateGizmoTest, given_invalidValues_when_set_then_areIgnored)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    // Action
    gizmo.setRingLineWidth(0, 0);
    gizmo.setRingLineWidth(0, -1);
    gizmo.setBaseRingLineWidth(0, 0);
    gizmo.setBaseApparentSizeInPixels(0);

    // Assert
    EXPECT_NEAR(gizmo.getRingLineWidth(0), RotateGizmo::DEFAULT_LINE_WIDTH, EPS);
    EXPECT_NEAR(gizmo.getBaseRingLineWidth(0), RotateGizmo::DEFAULT_LINE_WIDTH, EPS);
    EXPECT_EQ(gizmo.getBaseApparentSizeInPixels(), 100);
}

TEST(RotateGizmoTest, given_invalidRing_when_asked_then_isRejected)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    // Action / Assert
    EXPECT_THROW(gizmo.getRingLineWidth(3), java::IllegalArgumentException);
}

TEST(RotateGizmoTest, given_farAndNearCameras_when_transformationSet_then_ringsKeepTheirApparentSizeInPixels)
{
    for ( double distanceFactor : std::initializer_list<double>{0.5, 1, 20} ) {
        // 1. Arrange
        Camera camera = createCamera(distanceFactor);
        RotateGizmo gizmo(&camera);
        gizmo.setTransformationMatrix(Matrix4x4d());

        // Action
        // Pixel distance from the center to a point of a ring
        Vector3Dd center = projectToPixel(camera, gizmo.getPosition());
        Vector3Dd onRing = projectToPixel(camera, Vector3Dd(gizmo.getRingRadius(), 0, 0)
            .add(gizmo.getPosition()));

        // Assert
        // The world radius is about 0.8 times the apparent size,
        // whatever the distance (perspective distorts it a little)
        EXPECT_GE(Vector3Dd::distance(center, onRing), 50.0);
        EXPECT_LE(Vector3Dd::distance(center, onRing), 110.0);
    }
}

//= Torus based model =================================================

TEST(RotateGizmoTest, given_gizmo_when_transformationSet_then_ringsAreToriOfTheGizmoRadiusAroundTheirAxes)
{
    // 1. Arrange
    Matrix4x4d frame = RotateGizmo::createRotationFromAnglesInDegrees(30, 20, 10)
        .withTranslation(Vector3Dd(1, 2, 3));
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    // Action
    gizmo.setTransformationMatrix(frame);

    // Assert
    for ( int ring = 0; ring < 3; ring++ ) {
        Torus* torus = gizmo.getRingModel(ring);
        Vector3Dd axisOfTorus = gizmo.getRingInstance(ring)->getRotation()
            .multiply(Vector3Dd(0, 0, 1));

        EXPECT_NEAR(torus->getMajorRadius(), gizmo.getRingRadius(), EPS);
        EXPECT_GT(torus->getMinorRadius(), 0.0);
        EXPECT_LT(torus->getMinorRadius(), torus->getMajorRadius());
        EXPECT_LT(Vector3Dd::distance(axisOfTorus, gizmo.getAxisDirection(ring)), EPS);
        EXPECT_LT(Vector3Dd::distance(gizmo.getRingInstance(ring)->getPosition(), Vector3Dd(1, 2, 3)),
            EPS);
    }
    // Axes of the rings are the axes of the frame
    EXPECT_LT(Vector3Dd::distance(gizmo.getAxisDirection(0), frame.withoutTranslation().multiply(Vector3Dd(1, 0, 0))),
        EPS);
}

TEST(RotateGizmoTest, given_thickRing_when_transformationSet_then_tubeCoversItsWidth)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    gizmo.setRingLineWidth(1, 60);
    gizmo.updateGeometryState();

    // Assert
    EXPECT_GE(gizmo.getRingModel(1)->getMinorRadius(),
        gizmo.getRingLineWidthInWorldUnits(1) / 2 - EPS);
    EXPECT_GT(gizmo.getRingModel(1)->getMinorRadius(), gizmo.getRingModel(0)->getMinorRadius());
}

TEST(RotateGizmoTest, given_gridOfRays_when_picked_then_agreesWithTheDistanceToTheRings)
{
    // 1. Arrange
    int checked = 0;
    int hits = 0;

    for ( double distanceFactor : std::initializer_list<double>{0.5, 1, 40} ) {
        Camera camera = createCamera(distanceFactor);
        RotateGizmo gizmo(&camera);
        gizmo.setTransformationMatrix(Matrix4x4d());
        double tube = gizmo.getRingModel(0)->getMinorRadius();
        double cameraTube = gizmo.getCameraRingModel()->getMinorRadius();
        const std::vector<Vector3Dd> rings[] = {
            ringPoints(gizmo, 0), ringPoints(gizmo, 1), ringPoints(gizmo, 2), ringPoints(gizmo, 3)
        };

        for ( int y = 50; y < 350; y += 15 ) {
            for ( int x = 50; x < 350; x += 15 ) {
                Ray ray = CameraRaySampler(camera).generateRay(x, y);
                bool surelyHit[4] = {false, false, false, false};
                bool anyHit = false;
                bool ambiguous = false;

                for ( int ring = 0; ring < 3; ring++ ) {
                    Vector3Dd nearest = nearestRingPoint(ray, rings[ring]);
                    double distance = distanceFromRayToPoint(ray, nearest);
                    double metric = visibilityMetric(camera, nearest);

                    // Rays grazing a tube, or whose nearest point of the
                    // ring is close to the visible/hidden silhouette, may
                    // go either way (the picking uses the actual ray hit,
                    // this oracle the nearest point of the ring's centerline)
                    ambiguous |= distance > 0.9 * tube && distance < 1.1 * tube;
                    ambiguous |= java::Math::abs(metric) < 0.25;
                    surelyHit[ring] = distance <= 0.9 * tube && metric < 0;
                    anyHit |= surelyHit[ring];
                }

                if ( ambiguous ) {
                    continue;
                }

                double cameraDistance = distanceFromRayToPoint(ray, nearestRingPoint(ray, rings[3]));

                ambiguous = cameraDistance > 0.9 * cameraTube && cameraDistance < 1.1 * cameraTube;
                surelyHit[3] = cameraDistance <= 0.9 * cameraTube;
                anyHit |= surelyHit[3];
                if ( ambiguous ) {
                    continue;
                }

                // Action
                int picked = gizmo.pickRing(ray);

                // Assert
                std::string description = "pixel (" + std::to_string(x) + ", " +
                    std::to_string(y) + "), distance factor " + std::to_string(distanceFactor);

                checked++;
                if ( anyHit ) {
                    hits++;
                    EXPECT_NE(picked, static_cast<int>(RotateGizmo::NULL_GROUP)) << description;
                    EXPECT_TRUE(surelyHit[picked - 1]) << description;
                }
                else {
                    EXPECT_EQ(picked, static_cast<int>(RotateGizmo::NULL_GROUP)) << description;
                }
            }
        }
    }
    // The grid really has both rays that hit rings and rays that miss them
    EXPECT_GT(checked, 400);
    EXPECT_GT(hits, 50);
    EXPECT_GT(checked - hits, 300);
}

TEST(RotateGizmoTest, given_raysToVisiblePointsOfEachRing_when_picked_then_aRingIsAlwaysFound)
{
    for ( double distanceFactor : std::initializer_list<double>{0.5, 1, 6, 40} ) {
        Camera camera = createCamera(distanceFactor);
        RotateGizmo gizmo(&camera);
        gizmo.setTransformationMatrix(Matrix4x4d());

        for ( int ring = 0; ring < 3; ring++ ) {
            for ( double degrees = 5; degrees < 360; degrees += 15 ) {
                // 1. Arrange
                Vector3Dd point = pointOnRing(gizmo, ring, degrees);

                // The far half of a ring is deliberately not pickable
                if ( !gizmo.isPointOnVisibleHemisphere(point) ) {
                    continue;
                }

                Ray ray = rayThrough(camera, point);

                // Action
                int picked = gizmo.pickRing(ray);

                // Assert
                // The ring pointed at, or another one in front of it
                EXPECT_NE(picked,
                    static_cast<int>(RotateGizmo::NULL_GROUP)) << "ring " << ring << " at " << degrees << " degrees, distance factor " << distanceFactor;
                if ( picked != RotateGizmo::CAMERA_RING_GROUP ) {
                    EXPECT_LE(distanceFromRayToPoint(ray, nearestRingPoint(ray, ringPoints(gizmo, picked - 1))),
                        gizmo.getRingModel(picked - 1)->getMinorRadius());
                }
            }
        }
    }
}

TEST(RotateGizmoTest, given_rayFarFromRings_when_picked_then_nothingIsFound)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    int ring = gizmo.pickRing(CameraRaySampler(camera).generateRay(2, 2));

    // Assert
    EXPECT_EQ(ring, static_cast<int>(RotateGizmo::NULL_GROUP));
}

TEST(RotateGizmoTest, given_rotatedGizmoAndPosition_when_picked_then_ringsFollowTheFrame)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(
        RotateGizmo::createRotationFromAnglesInDegrees(40, 25, -15)
            .withTranslation(Vector3Dd(0.5, -0.5, 0)));

    // Points of the ring, built from the axes of the frame
    Matrix4x4d rotation = gizmo.getTransformationMatrix().withoutTranslation();
    Vector3Dd u = rotation.multiply(Vector3Dd(0, 0, 1));
    Vector3Dd v = rotation.multiply(Vector3Dd(1, 0, 0));
    Vector3Dd point = gizmo.getPosition().add(u.multiply(java::Math::cos(1.0) * gizmo.getRingRadius()))
        .add(v.multiply(java::Math::sin(1.0) * gizmo.getRingRadius()));

    // Action
    int gizmoRing = gizmo.pickRing(rayThrough(camera, point));

    // Assert
    EXPECT_EQ(gizmoRing, static_cast<int>(RotateGizmo::Y_RING_GROUP));
}

//= Strips of quads ===================================================

TEST(RotateGizmoTest, given_gizmo_when_buildingRingStrips_then_onlyTheVisibleHalfIsAribbonAroundTheRing)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    for ( int ring = 0; ring < 3; ring++ ) {
        // Action
        std::vector<std::vector<Vector3Dd> > arcs = ringStrips(gizmo, ring);

        // Assert
        // At least one arc, and not the whole ring (it is clipped)
        EXPECT_GT((long)arcs.size(), 0);
        int totalPairs = 0;

        for ( const std::vector<Vector3Dd>& strip : arcs ) {
            EXPECT_EQ((int)strip.size() % 2, 0);
            totalPairs += (int)strip.size() / 2;
            for ( int i = 0; i < (int)strip.size(); i += 2 ) {
                Vector3Dd middle = strip[i].add(strip[i + 1]).multiply(0.5);
                Vector3Dd fromCenter = middle.subtract(gizmo.getPosition());

                EXPECT_NEAR(fromCenter.length(), gizmo.getRingRadius(), 1.0e-3);
                EXPECT_NEAR(fromCenter.dotProduct(gizmo.getAxisDirection(ring)), 0.0, EPS);
            }
        }
        EXPECT_LT(totalPairs, RotateGizmo::RING_SEGMENTS + 1);
        EXPECT_GT(totalPairs, RotateGizmo::RING_SEGMENTS / 4);
    }
}

TEST(RotateGizmoTest, given_ringWidthsInPixels_when_buildingStrips_then_widthsAreDifferentAndMatchPixels)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setRingLineWidth(0, 2);
    gizmo.setRingLineWidth(1, 8);
    gizmo.setRingLineWidth(2, 4);
    gizmo.updateGeometryState();

    // Action
    // The width of the ribbon is the same all around a ring, so any
    // vertex pair (of the first visible arc) is a valid sample of it
    double widthsInWorld[3];
    double widthsInPixels[3];

    for ( int ring = 0; ring < 3; ring++ ) {
        std::vector<Vector3Dd> strip = ringStrips(gizmo, ring)[0];
        Vector3Dd a = strip[0];
        Vector3Dd b = strip[1];
        Vector3Dd middle = a.add(b).multiply(0.5);
        Vector3Dd pixelA = projectToPixel(camera, a);
        Vector3Dd pixelB = projectToPixel(camera, b);

        widthsInWorld[ring] = Vector3Dd::distance(a, b);
        widthsInPixels[ring] = Vector3Dd::distance(pixelA, pixelB);
        // (checks that the middle can be projected)
        projectToPixel(camera, middle);
    }

    // Assert
    for ( int ring = 0; ring < 3; ring++ ) {
        EXPECT_NEAR(widthsInWorld[ring], gizmo.getRingLineWidthInWorldUnits(ring), EPS);
    }
    // 8 px ring is four times wider than the 2 px one
    EXPECT_NEAR(widthsInWorld[1] / widthsInWorld[0], 4.0, EPS);
    EXPECT_NEAR(widthsInWorld[2] / widthsInWorld[0], 2.0, EPS);
    // ... and it looks as wide as asked (perspective distorts it a little)
    EXPECT_GE(widthsInPixels[1], 5.0);
    EXPECT_LE(widthsInPixels[1], 11.0);
    EXPECT_GE(widthsInPixels[0], 1.0);
    EXPECT_LE(widthsInPixels[0], 3.0);
}

TEST(RotateGizmoTest, given_orthogonalCamera_when_buildingRingStrips_then_ribbonFacesTheCamera)
{
    // 1. Arrange
    Camera camera = createCamera(1);

    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.updateVectors();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    std::vector<std::vector<Vector3Dd> > arcs = ringStrips(gizmo, 2);

    // Assert
    // The width direction is never the direction of view
    for ( const std::vector<Vector3Dd>& strip : arcs ) {
        for ( int i = 0; i < (int)strip.size(); i += 2 ) {
            Vector3Dd across = strip[i].subtract(strip[i + 1]);

            EXPECT_GT(across.length(), 0.0);
            EXPECT_LT(java::Math::abs(across.normalized().dotProduct(camera.getFront().normalized())),
                1.0 - 1.0e-3);
        }
    }
}

TEST(RotateGizmoTest, given_cameraLookingAlongAxis_when_buildingRingStrips_then_isNotDegenerate)
{
    // 1. Arrange
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(0, 0, 10));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    // Ring around the axis the camera looks along (seen face on, so
    // it is not clipped), and one seen edge-on (clipped, but not degenerate)
    std::vector<std::vector<Vector3Dd> > faceOn = ringStrips(gizmo, 2);
    std::vector<std::vector<Vector3Dd> > edgeOn = ringStrips(gizmo, 0);

    // Assert
    ASSERT_EQ((long)faceOn.size(), 1);
    ASSERT_EQ((long)faceOn[0].size(), 2 * (RotateGizmo::RING_SEGMENTS + 1));
    for ( const std::vector<std::vector<Vector3Dd> >& arcs : {faceOn, edgeOn} ) {
        for ( const std::vector<Vector3Dd>& strip : arcs ) {
            for ( const Vector3Dd& v : strip ) {
                EXPECT_FALSE(java::Double::isNaN(v.x()) || java::Double::isNaN(v.y()) || java::Double::isNaN(v.z()));
            }
        }
    }
}

//= Camera ring ========================================================

TEST(RotateGizmoTest, given_gizmo_when_buildingCameraRingStrip_then_isAWholeRibbonFacingTheCamera)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    std::vector<Vector3Dd> strip = toVector(gizmo.buildCameraRingStrip());

    // Assert
    // Whole (not clipped), at the camera ring radius, around the
    // camera axis, further out than the axis rings
    ASSERT_EQ((long)strip.size(), 2 * (RotateGizmo::RING_SEGMENTS + 1));
    EXPECT_GT(gizmo.getCameraRingRadius(), gizmo.getRingRadius());
    for ( int i = 0; i < (int)strip.size(); i += 2 ) {
        Vector3Dd middle = strip[i].add(strip[i + 1]).multiply(0.5);
        Vector3Dd fromCenter = middle.subtract(gizmo.getPosition());

        EXPECT_NEAR(fromCenter.length(), gizmo.getCameraRingRadius(), 1.0e-3);
        EXPECT_NEAR(fromCenter.dotProduct(gizmo.getCameraAxisDirection()), 0.0, EPS);
    }
}

TEST(RotateGizmoTest, given_noSelection_when_askingCameraRingColor_then_isGray)
{
    // Action
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Assert
    EXPECT_NEAR(gizmo.getCameraRingColor().r(), gizmo.getCameraRingColor().g(), EPS);
    EXPECT_NEAR(gizmo.getCameraRingColor().g(), gizmo.getCameraRingColor().b(), EPS);

    // Action
    // ... chosen: yellow
    gizmo.setPersistentSelection(RotateGizmo::CAMERA_RING_GROUP);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getCameraRingColor(), ColorRgb(1, 1, 0)));
}

TEST(RotateGizmoTest, given_pointsOfTheCameraRing_when_picked_then_theCameraRingIsFound)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    for ( double degrees = 5; degrees < 360; degrees += 15 ) {
        Vector3Dd u = gizmo.getCameraPlaneRightDirection();
        Vector3Dd v = gizmo.getCameraPlaneUpDirection();
        double angle = java::Math::toRadians(degrees);
        Vector3Dd point = gizmo.getPosition()
            .add(u.multiply(java::Math::cos(angle) * gizmo.getCameraRingRadius()))
            .add(v.multiply(java::Math::sin(angle) * gizmo.getCameraRingRadius()));

        // Action
        int gizmoRing = gizmo.pickRing(rayThrough(camera, point));

        // Assert
        // Every point of the camera ring is pickable, as
        // it always faces the camera and is never clipped
        EXPECT_EQ(gizmoRing,
            static_cast<int>(RotateGizmo::CAMERA_RING_GROUP)) << "degrees " << degrees;
    }
}

//= Selection and colors ==============================================

TEST(RotateGizmoTest, given_noSelection_when_askingColors_then_ringsHaveTheirRgbColors)
{
    // Action
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Assert
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(RotateGizmo::NULL_GROUP));
    EXPECT_GT(gizmo.getRingColor(0).r(), gizmo.getRingColor(0).g());
    EXPECT_GT(gizmo.getRingColor(1).g(), gizmo.getRingColor(1).r());
    EXPECT_GT(gizmo.getRingColor(2).b(), gizmo.getRingColor(2).r());
}

TEST(RotateGizmoTest, given_hoverOrChosenRing_when_askingColors_then_thatRingIsYellow)
{
    // 1. Arrange
    ColorRgb yellow(1, 1, 0);

    // Action
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Cursor over the Y ring
    gizmo.setVolatileSelection(RotateGizmo::Y_RING_GROUP);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getRingColor(1), yellow));
    EXPECT_FALSE(sameColor(gizmo.getRingColor(0), yellow));
    EXPECT_FALSE(sameColor(gizmo.getRingColor(2), yellow));

    // Action
    // ... the cursor leaves: goes back to RGB
    gizmo.setVolatileSelection(RotateGizmo::NULL_GROUP);

    // Assert
    EXPECT_FALSE(sameColor(gizmo.getRingColor(1), yellow));

    // Action
    // ... but a chosen ring stays yellow
    gizmo.setPersistentSelection(RotateGizmo::Z_RING_GROUP);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getRingColor(2), yellow));

    // Action
    // ... and the cursor over another one takes over while it is there
    gizmo.setVolatileSelection(RotateGizmo::X_RING_GROUP);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getRingColor(0), yellow));
    EXPECT_FALSE(sameColor(gizmo.getRingColor(2), yellow));
}

//= Numeric input =====================================================

TEST(RotateGizmoTest, given_orientation_when_inputGizmoAsked_then_showsDegreesWithTwoDecimals)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    gizmo.setTransformationMatrix(
        RotateGizmo::createRotationFromAnglesInDegrees(30.5, -20.25, 10));

    // Action
    InputGizmo& input = *gizmo.getInputGizmo();

    // Assert
    // 3 axis angles plus the (always 0) relative camera field
    EXPECT_EQ(input.getNumberOfFields(), 4);
    EXPECT_EQ(input.getDecimals(), 2);
    EXPECT_STREQ(input.getDisplayText(0).c_str(), "30.50");
    EXPECT_STREQ(input.getDisplayText(1).c_str(), "-20.25");
    EXPECT_STREQ(input.getDisplayText(2).c_str(), "10.00");
    EXPECT_STREQ(input.getDisplayText(3).c_str(), "0.00");
    EXPECT_STREQ(input.getReferenceText().c_str(), "-000.00");
}

TEST(RotateGizmoTest, given_highlightedRing_when_inputGizmoAsked_then_itsFieldIsHighlighted)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setVolatileSelection(RotateGizmo::Z_RING_GROUP);

    // Action
    InputGizmo& input = *gizmo.getInputGizmo();

    // Assert
    EXPECT_FALSE(input.isFieldHighlighted(0));
    EXPECT_FALSE(input.isFieldHighlighted(1));
    EXPECT_TRUE(input.isFieldHighlighted(2));
    EXPECT_TRUE(sameColor(input.getFieldColor(0), gizmo.getRingColor(0)));
}

TEST(RotateGizmoTest, given_angles_when_convertedToRotationAndBack_then_areTheSame)
{
    // 1. Arrange
    const double cases[][3] = {
        {0, 0, 0}, {45, 0, 0}, {0, 45, 0}, {0, 0, 45}, {30, 20, 10},
        {-170, 60, 170}, {120, -80, -100}, {10, 89.5, 20}
    };

    for ( const double (&angles)[3] : cases ) {
        // Action
        Matrix4x4d rotation = RotateGizmo::createRotationFromAnglesInDegrees(
            angles[0], angles[1], angles[2]);
        std::vector<double> back = anglesInDegrees(rotation);

        // Assert
        EXPECT_NEAR(back[0], angles[0], 1.0e-6);
        EXPECT_NEAR(back[1], angles[1], 1.0e-6);
        EXPECT_NEAR(back[2], angles[2], 1.0e-6);
    }
}

TEST(RotateGizmoTest, given_gimbalLock_when_anglesExtracted_then_theyGiveTheSameOrientation)
{
    // 1. Arrange
    const double cases[][3] = {{25, 90, 40}, {-70, -90, 15}};

    for ( const double (&angles)[3] : cases ) {
        Matrix4x4d rotation = RotateGizmo::createRotationFromAnglesInDegrees(
            angles[0], angles[1], angles[2]);

        // Action
        std::vector<double> back = anglesInDegrees(rotation);
        Matrix4x4d rebuilt = RotateGizmo::createRotationFromAnglesInDegrees(
            back[0], back[1], back[2]);

        // Assert
        EXPECT_TRUE(rebuilt.epsilonEquals(rotation, 1.0e-9));
    }
}

TEST(RotateGizmoTest, given_angleMoreThanHalfTurn_when_anglesExtracted_then_equivalentOrientationIsGiven)
{
    // 1. Arrange
    Matrix4x4d rotation = RotateGizmo::createRotationFromAnglesInDegrees(200, 0, 0);

    // Action
    std::vector<double> back = anglesInDegrees(rotation);

    // Assert
    EXPECT_NEAR(back[0], -160.0, 1.0e-6);
    EXPECT_TRUE(RotateGizmo::createRotationFromAnglesInDegrees(back[0], back[1], back[2]).epsilonEquals(rotation, 1.0e-9));
}

//= Rotation arc ======================================================

TEST(RotateGizmoTest, given_noArc_when_asked_then_thereIsNothingToShow)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    std::vector<Vector3Dd> arcFan = toVector(gizmo.buildArcFan());

    // Assert
    Vector3Dd label;
    EXPECT_FALSE(gizmo.isArcVisible());
    EXPECT_EQ(gizmo.getArcRing(), -1);
    EXPECT_EQ((long)arcFan.size(), 0);
    EXPECT_FALSE(gizmo.getArcLabelPosition(&label));
}

TEST(RotateGizmoTest, given_arc_when_fanBuilt_then_isASectorOfTheRingRadiusAroundTheCenter)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);

    gizmo.setTransformationMatrix(Matrix4x4d().withTranslation(Vector3Dd(1, 2, 3)));
    Vector3Dd u(0, 0, 1);
    Vector3Dd v(1, 0, 0);

    // Action
    // An arc of 60 degrees around the Y axis, that starts at 30
    gizmo.setArc(1, u, v, java::Math::toRadians(30), java::Math::toRadians(60));
    std::vector<Vector3Dd> fan = toVector(gizmo.buildArcFan());

    // Assert
    EXPECT_TRUE(gizmo.isArcVisible());
    EXPECT_EQ((int)fan.size(), 2 + 20);
    EXPECT_LT(Vector3Dd::distance(fan[0], Vector3Dd(1, 2, 3)), EPS);
    for ( int i = 1; i < (int)fan.size(); i++ ) {
        Vector3Dd fromCenter = fan[i].subtract(fan[0]);

        EXPECT_NEAR(fromCenter.length(), gizmo.getRingRadius(), EPS);
        EXPECT_NEAR(fromCenter.y(), 0.0, EPS);
    }
    Vector3Dd first = fan[1].subtract(fan[0]);
    Vector3Dd last = fan[(int)fan.size() - 1].subtract(fan[0]);
    double firstAngle = java::Math::toDegrees(std::atan2(first.dotProduct(v), first.dotProduct(u)));
    double lastAngle = java::Math::toDegrees(std::atan2(last.dotProduct(v), last.dotProduct(u)));

    EXPECT_NEAR(firstAngle, 30.0, 1.0e-6);
    EXPECT_NEAR(lastAngle, 90.0, 1.0e-6);
}

TEST(RotateGizmoTest, given_arcOfMoreThanATurn_when_fanBuilt_then_isAWholeDisc)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setArc(2, Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), 0, java::Math::toRadians(1000));

    // Action
    std::vector<Vector3Dd> fan = toVector(gizmo.buildArcFan());

    // Assert
    EXPECT_EQ((int)fan.size(), 2 + 120);
    EXPECT_LT(Vector3Dd::distance(fan[1], fan[(int)fan.size() - 1]), EPS);
    EXPECT_NEAR(gizmo.getArcSweepInDegrees(), 1000.0, 1.0e-6);
}

TEST(RotateGizmoTest, given_arcWithNoAngle_when_fanBuilt_then_thereIsNothingToDraw)
{
    // Action
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setArc(0, Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), 1.0, 0.0);

    // Assert
    EXPECT_TRUE(gizmo.isArcVisible());

    // Action
    std::vector<Vector3Dd> arcFan = toVector(gizmo.buildArcFan());

    // Assert
    EXPECT_EQ((long)arcFan.size(), 0);
}

TEST(RotateGizmoTest, given_highlightedRing_when_arcColorAsked_then_isTheColorOfTheAxisNotYellow)
{
    // Action
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setVolatileSelection(RotateGizmo::Y_RING_GROUP);
    gizmo.setArc(1, Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 0), 0, 1.0);

    // Assert
    EXPECT_TRUE(sameColor(gizmo.getRingColor(1), ColorRgb(1, 1, 0)));
    EXPECT_FALSE(sameColor(gizmo.getArcColor(), ColorRgb(1, 1, 0)));
    EXPECT_GT(gizmo.getArcColor().g(), gizmo.getArcColor().r());
}

TEST(RotateGizmoTest, given_arc_when_labelPositionAsked_then_isJustOutsideTheRingAtTheMiddleOfTheArc)
{
    // 1. Arrange
    Camera camera = createCamera(1);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setArc(2, Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), 0, java::Math::toRadians(90));

    // Action
    Vector3Dd label;
    bool hasLabel = gizmo.getArcLabelPosition(&label);

    // Assert
    // 45 degrees, farther than the ring
    ASSERT_TRUE(hasLabel);
    EXPECT_NEAR(label.x(), label.y(), EPS);
    EXPECT_GT(label.length(), gizmo.getRingRadius());
    EXPECT_NEAR(label.z(), 0.0, EPS);

    // Action
    gizmo.clearArc();

    // Assert
    EXPECT_FALSE(gizmo.getArcLabelPosition(&label));
}
