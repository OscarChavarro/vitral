#include <gtest/gtest.h>

#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/camera/CameraNvidiaOrbitController.h"

/**
The orbit of the viewer of the NVIDIA demos of 2003. The target of these tests
is at (0, 100, 0), and the camera starts at a distance of 1000, on +z.
*/

namespace {

const double EPSILON = 1.0e-9;

MouseEvent mouse(int x, int y, int modifiers)
{
    MouseEvent event;
    event.setX(x);
    event.setY(y);
    event.setModifiers(modifiers);
    return event;
}

void assertVector(const Vector3Dd& actual, double x, double y, double z)
{
    EXPECT_NEAR(actual.x(), x, EPSILON);
    EXPECT_NEAR(actual.y(), y, EPSILON);
    EXPECT_NEAR(actual.z(), z, EPSILON);
}

} // namespace

TEST(CameraNvidiaOrbitControllerTest, given_aTarget_when_constructed_then_looksAtItAlongMinusZ)
{
    Camera camera;
    CameraNvidiaOrbitController controller(&camera, Vector3Dd(0, 100, 0), 1000);

    assertVector(camera.getPosition(), 0, 100, 1000);
    assertVector(camera.getFront(), 0, 0, -1);
    assertVector(camera.getUp(), 0, 1, 0);
    assertVector(camera.getLeft(), -1, 0, 0);
    assertVector(camera.getFocusedPosition(), 0, 100, 0);
}

TEST(CameraNvidiaOrbitControllerTest, given_anAngle_when_placingACamera_then_pitchGoesBeforeYaw)
{
    // 1. Arrange
    Camera camera;
    double yaw = 0.7;
    double pitch = -0.4;

    // Action
    CameraNvidiaOrbitController::placeCamera(&camera, Vector3Dd(1, 2, 3), yaw, pitch);

    // Assert: the matrix of the view is Rx(-pitch) Ry(-yaw) T(-position)
    Matrix4x4d expected = Matrix4x4d().axisRotation(-pitch, 1, 0, 0)
        .multiply(Matrix4x4d().axisRotation(-yaw, 0, 1, 0))
        .multiply(Matrix4x4d().translation(-1, -2, -3));
    Matrix4x4d actual = camera.calculateTransformationMatrix();
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            EXPECT_NEAR(actual.get(i, j), expected.get(i, j), EPSILON) << i << ", " << j;
        }
    }
}

TEST(CameraNvidiaOrbitControllerTest, given_aDrag_when_rotating_then_orbitsAndStopsAtThePole)
{
    // 1. Arrange
    Camera camera;
    CameraNvidiaOrbitController controller(&camera, Vector3Dd(0, 100, 0), 1000);

    // Action, Assert
    controller.rotate(-0.5, 0);
    assertVector(camera.getPosition(), 1000, 100, 0);
    controller.rotate(0, 5);
    EXPECT_NEAR(controller.getPitch(), -1.55, EPSILON);
    EXPECT_NEAR(camera.getPosition().y(), 100 + 1000 * std::sin(1.55), EPSILON);
    assertVector(camera.getFocusedPosition(), 0, 100, 0);
}

TEST(CameraNvidiaOrbitControllerTest, given_aDrag_when_approaching_then_staysBetweenTheLimits)
{
    Camera camera;
    CameraNvidiaOrbitController controller(&camera, Vector3Dd(0, 100, 0), 1000);

    controller.approach(0.1);
    EXPECT_NEAR(controller.getDistance(), 1000 * std::exp(0.2), EPSILON);
    controller.approach(-100);
    assertVector(camera.getPosition(), 0, 100, 60);
    controller.approach(100);
    assertVector(camera.getPosition(), 0, 100, 3000);
    controller.setDistanceLimits(1, 10);
    controller.approach(0);
    assertVector(camera.getPosition(), 0, 100, 10);
}

TEST(CameraNvidiaOrbitControllerTest, given_aDrag_when_sliding_then_theSceneGoesWithThePointerUntilARestart)
{
    // 1. Arrange
    Camera camera;
    camera.setFov(90);
    CameraNvidiaOrbitController controller(&camera, Vector3Dd(0, 100, 0), 1000);

    // Action, Assert
    controller.slide(0.5, 0.25, 2);
    assertVector(controller.getTarget(), -2000, 600, 0);
    assertVector(camera.getPosition(), -2000, 600, 1000);
    controller.rotate(0.3, 0.1);
    controller.restart();
    assertVector(camera.getPosition(), 0, 100, 1000);
    assertVector(camera.getFront(), 0, 0, -1);
}

TEST(CameraNvidiaOrbitControllerTest, given_theThreeButtons_when_dragging_then_partsOfTheViewport)
{
    // 1. Arrange
    Camera camera;
    camera.setFov(90);
    camera.updateViewportResize(400, 200);
    CameraNvidiaOrbitController controller(&camera, Vector3Dd(0, 100, 0), 1000);

    // Action, Assert
    EXPECT_FALSE(controller.processMousePressedEvent(mouse(10, 20, 0)));
    EXPECT_FALSE(controller.processMouseDraggedEvent(mouse(20, 20, 0)));
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouse(120, 20, MouseEvent::BUTTON1_DOWN_MASK)));
    EXPECT_NEAR(controller.getYaw(), -java::Math::PI / 4, EPSILON);
    controller.restart();
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouse(120, 40, MouseEvent::BUTTON3_DOWN_MASK)));
    EXPECT_NEAR(controller.getDistance(), 1000 * std::exp(0.2), EPSILON);
    controller.restart();
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouse(160, 60, MouseEvent::BUTTON2_DOWN_MASK)));
    assertVector(controller.getTarget(), -400, 300, 0);
    EXPECT_FALSE(controller.processKeyPressedEvent(KeyEvent()));
    EXPECT_FALSE(controller.processMouseWheelEvent(MouseEvent()));
}

TEST(CameraNvidiaOrbitControllerTest, given_anotherCamera_when_set_then_goesToTheSamePlace)
{
    Camera first;
    Camera second;
    CameraNvidiaOrbitController controller(&first, Vector3Dd(0, 100, 0), 1000);

    controller.setCamera(&second);

    EXPECT_EQ(controller.getCamera(), &second);
    assertVector(second.getPosition(), 0, 100, 1000);
}
