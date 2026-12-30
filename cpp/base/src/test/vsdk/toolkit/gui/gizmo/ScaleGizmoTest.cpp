#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/gizmo/GizmoTestSupport.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"

/**
Exercises the size, geometric model, selection groups, picking and numeric
input of the scale gizmo, independently of any rendering technology.

C++ counterpart of Java's `ScaleGizmoTest`.
*/

namespace {

const double EPS = 1.0e-6;

double distanceToPlane(const ScaleGizmo& gizmo, const Vector3Dd& point, int axis);

/// The vertices of `ScaleGizmo::buildBandQuad`, as the Java array
std::vector<Vector3Dd> bandQuad(const ScaleGizmo& gizmo, int group)
{
    Vector3Dd quad[4];

    gizmo.buildBandQuad(group, quad);
    return std::vector<Vector3Dd>(quad, quad + 4);
}

/// The axes of `ScaleGizmo::bandAxes`, as the Java array
std::vector<int> bandAxesOf(int group)
{
    int axes[2];

    ScaleGizmo::bandAxes(group, axes);
    return std::vector<int>(axes, axes + 2);
}

Camera createCamera()
{
    Camera camera;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, -6, 4));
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

Ray rayThrough(Camera& camera, const Vector3Dd& point)
{
    Vector3Dd pixel = projectToPixel(camera, point);

    return CameraRaySampler(camera).generateRay((int)java::Math::round(pixel.x()), (int)java::Math::round(pixel.y()));
}

/**
@return true if the point is over the line of the axis (that is, its
components over the other two axes of the frame are zero)
*/
bool isOverAxis(ScaleGizmo& gizmo, const Vector3Dd& point, int axis)
{
    for ( int other = 0; other < 3; other++ ) {
        if ( other != axis && java::Math::abs(distanceToPlane(gizmo, point, other)) > EPS ) {
            return false;
        }
    }
    return true;
}

/**
@return the component of the point, relative to the origin of the gizmo,
along the given axis: its distance to the plane of the other two axes
*/
double distanceToPlane(const ScaleGizmo& gizmo, const Vector3Dd& point, int axis)
{
    return point.subtract(gizmo.getPosition()).dotProduct(gizmo.getAxisDirection(axis));
}

/**
@return the center of the trapezoidal band of the group, a point well
inside it
*/
Vector3Dd bandCenter(ScaleGizmo& gizmo, int group)
{
    std::vector<Vector3Dd> quad = bandQuad(gizmo, group);

    return quad[0].add(quad[1]).add(quad[2]).add(quad[3]).multiply(0.25);
}

/**
@return a ray that reaches the given point of the plane of the group
perpendicularly to it, so no handle of another plane can be in between
*/
Ray rayOntoPlaneOf(ScaleGizmo& gizmo, int group, const Vector3Dd& target)
{
    std::vector<int> axes = bandAxesOf(group);
    Vector3Dd normal = gizmo.getAxisDirection(3 - axes[0] - axes[1]);

    return Ray(target.add(normal.multiply(10)), normal.multiply(-1));
}

} // namespace

//= Size ================================================================

TEST(ScaleGizmoTest, given_legacyResolution_when_applyScale_then_keepsDesignedSize)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);

    // Action
    ViewportElementScaler scaler = createScaler(1024, 768);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 100);
}

TEST(ScaleGizmoTest, given_highResolution_when_applyScale_then_sizeAndContourWidthAreDoubled)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);

    // Action
    ViewportElementScaler scaler = createScaler(2560, 1600);
    gizmo.applyScale(&scaler);

    // Assert
    EXPECT_EQ(gizmo.getApparentSizeInPixels(), 200);
    EXPECT_NEAR(gizmo.getLineWidth(), 2*ScaleGizmo::DEFAULT_LINE_WIDTH, EPS);
}

TEST(ScaleGizmoTest, given_invalidValues_when_set_then_areIgnored)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);

    // Action
    gizmo.setBaseApparentSizeInPixels(0);
    gizmo.setBaseApparentSizeInPixels(-5);
    gizmo.setLineWidth(0);
    gizmo.setLineWidth(-1);

    // Assert
    EXPECT_EQ(gizmo.getBaseApparentSizeInPixels(),
        static_cast<int>(ScaleGizmo::DEFAULT_APPARENT_SIZE_IN_PIXELS));
    EXPECT_NEAR(gizmo.getLineWidth(), ScaleGizmo::DEFAULT_LINE_WIDTH, EPS);
}

//= Geometry =============================================================

TEST(ScaleGizmoTest, given_gizmo_when_elementsAsked_then_thereAreSixOfThem)
{
    // Action
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Assert
    // 3 cylinders and 3 cubes (the flat handles are
    // polygons, not instanced primitives)
    ASSERT_EQ((long)gizmo.getElements().size(), 6);
    for ( SimpleBody* element : toVector(gizmo.getElements()) ) {
        EXPECT_NE(element->getGeometry(), nullptr);
    }
}

TEST(ScaleGizmoTest, given_gizmo_when_tipPositionsAsked_then_theyFormAnEquilateralTriangle)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    Vector3Dd t0 = gizmo.getTipPosition(0);
    Vector3Dd t1 = gizmo.getTipPosition(1);
    Vector3Dd t2 = gizmo.getTipPosition(2);

    // Assert
    double d01 = Vector3Dd::distance(t0, t1);
    double d12 = Vector3Dd::distance(t1, t2);
    double d20 = Vector3Dd::distance(t2, t0);

    EXPECT_NEAR(d01, d12, EPS);
    EXPECT_NEAR(d12, d20, EPS);
    EXPECT_GT(d01, 0);
}

TEST(ScaleGizmoTest, given_gizmo_when_uniformTrianglesBuilt_then_theyShareTheOriginAndLieInThePlanes)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    Vector3Dd origin = gizmo.getPosition();

    // Action
    std::vector<Vector3Dd> triangles = toVector(gizmo.buildUniformTriangles());

    // Assert
    // One triangle per plane, all of them with a vertex at the
    // origin of the frame and the other two over the axes of their plane
    ASSERT_EQ((long)triangles.size(), 9);
    for ( int i = 0; i < ScaleGizmo::BAND_GROUPS_COUNT; i++ ) {
        int group = ScaleGizmo::BAND_GROUPS[i];
        std::vector<int> axes = bandAxesOf(group);
        int missingAxis = 3 - axes[0] - axes[1];

        EXPECT_TRUE(triangles[3*i].equals(origin));
        EXPECT_TRUE(isOverAxis(gizmo, triangles[3*i + 1], axes[0]));
        EXPECT_TRUE(isOverAxis(gizmo, triangles[3*i + 2], axes[1]));
        for ( int v = 0; v < 3; v++ ) {
            EXPECT_NEAR(distanceToPlane(gizmo, triangles[3*i + v], missingAxis), 0.0, EPS);
        }
    }
}

TEST(ScaleGizmoTest, given_gizmo_when_bandsBuilt_then_theyAreTrapezoidsConfinedToTheirPlane)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    for ( int group : ScaleGizmo::BAND_GROUPS ) {
        std::vector<int> axes = bandAxesOf(group);
        int missingAxis = 3 - axes[0] - axes[1];

        // Action
        std::vector<Vector3Dd> quad = bandQuad(gizmo, group);

        // Assert
        // 4 corners, two over each axis of the plane, and none of
        // them outside it
        ASSERT_EQ((long)quad.size(), 4);
        EXPECT_TRUE(isOverAxis(gizmo, quad[0], axes[0]));
        EXPECT_TRUE(isOverAxis(gizmo, quad[1], axes[0]));
        EXPECT_TRUE(isOverAxis(gizmo, quad[2], axes[1]));
        EXPECT_TRUE(isOverAxis(gizmo, quad[3], axes[1]));
        for ( const Vector3Dd& corner : quad ) {
            EXPECT_NEAR(distanceToPlane(gizmo, corner, missingAxis), 0.0, EPS);
        }

        // The parallel sides have different lengths (it is a trapezoid,
        // not a rectangle), and the inner one is the shorter
        double innerSide = Vector3Dd::distance(quad[0], quad[2]);
        double outerSide = Vector3Dd::distance(quad[1], quad[3]);

        EXPECT_LT(innerSide, outerSide);
    }
}

TEST(ScaleGizmoTest, given_gizmo_when_uniformAndBandsBuilt_then_theyAreFlushAtTheInnerEdge)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    std::vector<Vector3Dd> triangles = toVector(gizmo.buildUniformTriangles());

    for ( int i = 0; i < ScaleGizmo::BAND_GROUPS_COUNT; i++ ) {
        // 1. Arrange
        int group = ScaleGizmo::BAND_GROUPS[i];

        // Action
        std::vector<Vector3Dd> quad = bandQuad(gizmo, group);

        // Assert
        // The outer vertices of the uniform triangle of the
        // plane are the inner corners of its band, so they share that edge
        EXPECT_NEAR(Vector3Dd::distance(triangles[3*i + 1], quad[0]), 0.0, EPS);
        EXPECT_NEAR(Vector3Dd::distance(triangles[3*i + 2], quad[2]), 0.0, EPS);
    }
}

TEST(ScaleGizmoTest, given_gizmo_when_proportionsMeasured_then_theyFollowTheReferenceGizmo)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    Vector3Dd origin = gizmo.getPosition();
    double axisLength = Vector3Dd::distance(origin, gizmo.axisPoint(0, 1.0));
    std::vector<Vector3Dd> quad = bandQuad(gizmo, ScaleGizmo::XY_GROUP);

    // Action
    double innerReach = Vector3Dd::distance(origin, quad[0])/axisLength;
    double outerReach = Vector3Dd::distance(origin, quad[1])/axisLength;
    double tipReach = Vector3Dd::distance(origin, gizmo.getTipPosition(0))/axisLength;

    // Assert
    // The bands sit around the middle of the axes, which go on
    // well beyond them up to the cube of the tip
    EXPECT_GE(innerReach, 0.45);
    EXPECT_LE(innerReach, 0.60);
    EXPECT_GE(outerReach, 0.65);
    EXPECT_LE(outerReach, 0.80);
    EXPECT_GT(tipReach, outerReach);
    EXPECT_GE(tipReach, 0.9);
    EXPECT_LE(tipReach, 1.0);
}

TEST(ScaleGizmoTest, given_noSelection_when_contourBuilt_then_eachEdgeIsSplitInItsAxisColors)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    // Two edges (inner and outer) per plane, each one in two halves
    java::ArrayList<ScaleGizmo::ContourSegment> segments = gizmo.buildContourSegments();

    // Assert
    ASSERT_EQ((long)segments.size(), 2*2*ScaleGizmo::BAND_GROUPS_COUNT);
    for ( int i = 0; i < ScaleGizmo::BAND_GROUPS_COUNT; i++ ) {
        std::vector<int> axes = bandAxesOf(ScaleGizmo::BAND_GROUPS[i]);

        // The two halves of the inner edge meet at its middle point, and
        // each one has the color of the axis it ends at
        ScaleGizmo::ContourSegment first = segments.get(4*i);
        ScaleGizmo::ContourSegment second = segments.get(4*i + 1);

        EXPECT_TRUE(first.end().equals(second.start()));
        EXPECT_TRUE(sameColor(first.color(), gizmo.getAxisDisplayColor(axes[0])));
        EXPECT_TRUE(sameColor(second.color(), gizmo.getAxisDisplayColor(axes[1])));
        EXPECT_FALSE(sameColor(first.color(), InputGizmo::HIGHLIGHT_COLOR));
    }
}

TEST(ScaleGizmoTest, given_selectedBand_when_contourBuilt_then_onlyItsEdgesAreYellow)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setPersistentSelection(ScaleGizmo::YZ_GROUP);

    // Action
    java::ArrayList<ScaleGizmo::ContourSegment> segments = gizmo.buildContourSegments();
    int yellow = 0;

    for ( const ScaleGizmo::ContourSegment& segment : toVector(segments) ) {
        if ( sameColor(segment.color(), InputGizmo::HIGHLIGHT_COLOR) ) {
            yellow++;
        }
    }

    // Assert
    // The four halves of the two edges of the YZ band
    EXPECT_EQ(yellow, 4);
}

TEST(ScaleGizmoTest, given_selectedUniformHandle_when_contourBuilt_then_theThreeInnerEdgesAreYellow)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setPersistentSelection(ScaleGizmo::UNIFORM_GROUP);

    // Action
    java::ArrayList<ScaleGizmo::ContourSegment> segments = gizmo.buildContourSegments();
    int yellow = 0;

    for ( const ScaleGizmo::ContourSegment& segment : toVector(segments) ) {
        if ( sameColor(segment.color(), InputGizmo::HIGHLIGHT_COLOR) ) {
            yellow++;
        }
    }

    // Assert
    // The two halves of the inner edge of each of the 3 planes
    // (which the uniform handle is flush with), and no outer edge
    EXPECT_EQ(yellow, 6);
}

//= Selection groups ======================================================

TEST(ScaleGizmoTest, given_axisGroups_when_axisMembershipAsked_then_onlyTheirOwnAxisIsIncluded)
{
    // Action
    bool isFirstAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::X_AXIS_GROUP, 0);
    bool isSecondAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::X_AXIS_GROUP, 1);
    bool isThirdAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::X_AXIS_GROUP, 2);

    // Assert
    EXPECT_TRUE(isFirstAxisIncluded);
    EXPECT_FALSE(isSecondAxisIncluded);
    EXPECT_FALSE(isThirdAxisIncluded);
}

TEST(ScaleGizmoTest, given_twoAxisGroups_when_axisMembershipAsked_then_bothOfTheirAxesAreIncluded)
{
    // Action
    bool isFirstAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::XY_GROUP, 0);
    bool isSecondAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::XY_GROUP, 1);
    bool isThirdAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::XY_GROUP, 2);
    bool isFourthAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::YZ_GROUP, 1);
    bool isFifthAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::YZ_GROUP, 2);
    bool isSixthAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::YZ_GROUP, 0);
    bool isSeventhAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::XZ_GROUP, 0);
    bool isEighthAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::XZ_GROUP, 2);
    bool isNinthAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::XZ_GROUP, 1);

    // Assert
    EXPECT_TRUE(isFirstAxisIncluded);
    EXPECT_TRUE(isSecondAxisIncluded);
    EXPECT_FALSE(isThirdAxisIncluded);
    EXPECT_TRUE(isFourthAxisIncluded);
    EXPECT_TRUE(isFifthAxisIncluded);
    EXPECT_FALSE(isSixthAxisIncluded);
    EXPECT_TRUE(isSeventhAxisIncluded);
    EXPECT_TRUE(isEighthAxisIncluded);
    EXPECT_FALSE(isNinthAxisIncluded);
}

TEST(ScaleGizmoTest, given_uniformGroup_when_axisMembershipAsked_then_everyAxisIsIncluded)
{
    for ( int axis = 0; axis < 3; axis++ ) {
        // Action
        bool isAxisIncluded = ScaleGizmo::groupIncludesAxis(ScaleGizmo::UNIFORM_GROUP, axis);

        // Assert
        EXPECT_TRUE(isAxisIncluded);
    }
}

TEST(ScaleGizmoTest, given_selection_when_axisHighlightAsked_then_matchesGroupMembership)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    gizmo.setPersistentSelection(ScaleGizmo::XY_GROUP);

    // Assert
    EXPECT_TRUE(gizmo.isAxisHighlighted(0));
    EXPECT_TRUE(gizmo.isAxisHighlighted(1));
    EXPECT_FALSE(gizmo.isAxisHighlighted(2));
    EXPECT_TRUE(gizmo.isBandHighlighted(ScaleGizmo::XY_GROUP));
    EXPECT_FALSE(gizmo.isBandHighlighted(ScaleGizmo::YZ_GROUP));
    EXPECT_FALSE(gizmo.isUniformHighlighted());
}

TEST(ScaleGizmoTest, given_uniformSelection_when_axisHighlightAsked_then_everyAxisIsHighlighted)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    gizmo.setPersistentSelection(ScaleGizmo::UNIFORM_GROUP);

    // Assert
    EXPECT_TRUE(gizmo.isAxisHighlighted(0));
    EXPECT_TRUE(gizmo.isAxisHighlighted(1));
    EXPECT_TRUE(gizmo.isAxisHighlighted(2));
    EXPECT_TRUE(gizmo.isUniformHighlighted());
}

TEST(ScaleGizmoTest, given_volatileSelection_when_currentSelectionAsked_then_itTakesPriority)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setPersistentSelection(ScaleGizmo::X_AXIS_GROUP);

    // Action
    gizmo.setVolatileSelection(ScaleGizmo::Z_AXIS_GROUP);

    // Assert
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(ScaleGizmo::Z_AXIS_GROUP));

    // Action
    // With no volatile selection, the persistent one applies again
    gizmo.setVolatileSelection(ScaleGizmo::NULL_GROUP);

    // Assert
    EXPECT_EQ(gizmo.getCurrentSelection(), static_cast<int>(ScaleGizmo::X_AXIS_GROUP));
}

//= Picking ===============================================================

TEST(ScaleGizmoTest, given_rayThroughAnAxisTip_when_picked_then_selectsItsAxisGroup)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    Ray ray = rayThrough(camera, gizmo.getTipPosition(0));
    int selection = gizmo.pickElement(ray);

    // Assert
    EXPECT_EQ(selection, static_cast<int>(ScaleGizmo::X_AXIS_GROUP));
}

TEST(ScaleGizmoTest, given_rayThroughEachBand_when_picked_then_selectsItsTwoAxisGroup)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    for ( int group : ScaleGizmo::BAND_GROUPS ) {
        // Action
        // Perpendicular to the plane of the band, so no other
        // handle can be in between
        Ray ray = rayOntoPlaneOf(gizmo, group, bandCenter(gizmo, group));
        int selection = gizmo.pickElement(ray);

        // Assert
        EXPECT_EQ(selection, group);
    }
}

TEST(ScaleGizmoTest, given_rayThroughEachUniformTriangle_when_picked_then_selectsTheUniformGroup)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    std::vector<Vector3Dd> triangles = toVector(gizmo.buildUniformTriangles());

    for ( int i = 0; i + 2 < (int)triangles.size(); i += 3 ) {
        // The centroid of the triangle, not a vertex shared with the
        // other two (an unrealistic click, and a degenerate case for
        // ray-triangle intersection)
        Vector3Dd centroid = triangles[i].add(triangles[i + 1])
            .add(triangles[i + 2]).multiply(1.0/3.0);

        // Action
        // Perpendicular to the plane of the triangle
        Ray ray = rayOntoPlaneOf(gizmo, ScaleGizmo::BAND_GROUPS[i/3], centroid);
        int selection = gizmo.pickElement(ray);

        // Assert
        EXPECT_EQ(selection, static_cast<int>(ScaleGizmo::UNIFORM_GROUP));
    }
}

TEST(ScaleGizmoTest, given_rayThroughEmptySpace_when_picked_then_selectsNothing)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    // Action
    // A corner of the viewport, away from the gizmo near the origin
    Ray ray = CameraRaySampler(camera).generateRay(5, 5);
    int selection = gizmo.pickElement(ray);

    // Assert
    EXPECT_EQ(selection, static_cast<int>(ScaleGizmo::NULL_GROUP));
}

//= Numeric input =========================================================

TEST(ScaleGizmoTest, given_scaleFactors_when_inputGizmoAsked_then_showsThem)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());

    gizmo.setScale(Vector3Dd(2, 0.5, 1.25));

    // Action
    InputGizmo& inputGizmo = *gizmo.getInputGizmo();

    // Assert
    EXPECT_NEAR(inputGizmo.getValue(0), 2.0, EPS);
    EXPECT_NEAR(inputGizmo.getValue(1), 0.5, EPS);
    EXPECT_NEAR(inputGizmo.getValue(2), 1.25, EPS);
}

TEST(ScaleGizmoTest, given_digitsTyped_when_enterPressed_then_scaleFactorIsUpdated)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    KeyEvent digit;
    KeyEvent enter;

    digit.setUnicodeId('3');
    enter.setKeycode(KeyEvent::KEY_ENTER);

    // Action
    gizmo.processKeyPressedEvent(digit);
    bool changed = gizmo.processKeyPressedEvent(enter);

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getScale().x(), 3.0, EPS);
    EXPECT_NEAR(gizmo.getScale().y(), 1.0, EPS);
    EXPECT_NEAR(gizmo.getScale().z(), 1.0, EPS);
}

TEST(ScaleGizmoTest, given_letterKeys_when_pressed_then_scaleSingleAxis)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    KeyEvent upperX;

    upperX.setUnicodeId('X');

    // Action
    bool changed = gizmo.processKeyPressedEvent(upperX);

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getScale().x(), 1.1, EPS);
    EXPECT_NEAR(gizmo.getScale().y(), 1.0, EPS);
    EXPECT_NEAR(gizmo.getScale().z(), 1.0, EPS);
}

TEST(ScaleGizmoTest, given_arrowKeys_when_pressedWithoutModifiers_then_theInputGizmoStepsInstead)
{
    // 1. Arrange
    // Arrow keys are consumed by the input gizmo (selected box:
    // the X scale factor), not the old uniform scaling fallback
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    KeyEvent up;

    up.setKeycode(KeyEvent::KEY_UP);

    // Action
    bool changed = gizmo.processKeyPressedEvent(up);

    // Assert
    // UP is the level 2 step of InputGizmoValueChangeRules::forScale()
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getScale().x(), 1.1, EPS);
    EXPECT_NEAR(gizmo.getScale().y(), 1.0, EPS);
}

TEST(ScaleGizmoTest, given_arrowKeyWithControl_when_pressed_then_scalesEveryAxisUniformly)
{
    // 1. Arrange
    Camera camera = createCamera();
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    KeyEvent up;

    up.setKeycode(KeyEvent::KEY_UP);
    up.setModifierMask(KeyEvent::MASK_CTRL);

    // Action
    bool changed = gizmo.processKeyPressedEvent(up);

    // Assert
    EXPECT_TRUE(changed);
    EXPECT_NEAR(gizmo.getScale().x(), 1.1, EPS);
    EXPECT_NEAR(gizmo.getScale().y(), 1.1, EPS);
    EXPECT_NEAR(gizmo.getScale().z(), 1.1, EPS);
}
