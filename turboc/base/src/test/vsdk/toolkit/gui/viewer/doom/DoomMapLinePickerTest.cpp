#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"

/*
C++ counterpart of Java's `DoomMapLinePickerTest`: the line 0 from (0, 0) to
(100, 0) and the line 1 from (100, 0) to (100, 60), from 0 to 128, and a floor
with the corners (0, 0), (100, 0), (100, 60) and (0, 60), in a plan view where
a map unit is a pixel and (0, 0) is the pixel (200, 100).
*/
static DoomMapVertexColumn column(long index, long x, long y)
{
    ArrayList<long> heights;
    heights.add(0);
    heights.add(128);
    return DoomMapVertexColumn(index, Vector2Di(x, y), heights);
}

static DoomMapLinePicker picker(long surfaceKind)
{
    ArrayList<DoomMapLineFrame> frames;
    frames.add(DoomMapLineFrame(0, column(0, 0, 0), column(1, 100, 0)));
    frames.add(DoomMapLineFrame(1, column(1, 100, 0), column(2, 100, 60)));
    ArrayList<Vector3Dd> vertices;
    vertices.add(Vector3Dd(0, 0, 0));
    vertices.add(Vector3Dd(100, 0, 0));
    vertices.add(Vector3Dd(100, 60, 0));
    vertices.add(Vector3Dd(0, 60, 0));
    DoomMapLinePicker made(frames);
    made.addSurface(DoomSurface(surfaceKind, String(), 0, vertices, ArrayList<Vector2Dd>()));
    return made;
}

static void placePlanCamera(Camera* camera)
{
    const double half = 100.0 * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
}

TEST(DoomMapLinePickerTest, given_pointerNearALineOfTheMap_when_picked_then_itsIndex)
{
    // Arrange
    Camera camera;
    DoomMapLinePick bottom;
    DoomMapLinePick right;
    placePlanCamera(&camera);

    // Action
    const BOOLEAN bottomPicked = picker(DoomSurface::FLOOR).pick(&camera, 270.0, 107.0, &bottom);
    const BOOLEAN rightPicked = picker(DoomSurface::FLOOR).pick(&camera, 305.0, 70.0, &right);

    // Assert
    EXPECT_TRUE(bottomPicked);
    EXPECT_EQ(bottom.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(bottom.getLine(), 0);
    EXPECT_NEAR(bottom.getPosition().x(), 70.0, 1.0e-6);
    EXPECT_NEAR(bottom.getPosition().y(), 0.0, 1.0e-6);
    EXPECT_TRUE(bottom.getNote().isEmpty());
    EXPECT_TRUE(rightPicked);
    EXPECT_EQ(right.getLine(), 1);
}

TEST(DoomMapLinePickerTest, given_pointerBeyondAnEnd_when_picked_then_onlyInsideTheRoundEnd)
{
    // Arrange
    Camera camera;
    DoomMapLinePick pick;
    placePlanCamera(&camera);

    // Action / Assert
    EXPECT_TRUE(picker(DoomSurface::WALL).pick(&camera, 192.0, 106.0, &pick));
    EXPECT_EQ(pick.getLine(), 0);
    EXPECT_FALSE(picker(DoomSurface::WALL).pick(&camera, 190.0, 109.0, &pick));
}

TEST(DoomMapLinePickerTest, given_edgeThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex)
{
    // Arrange
    Camera camera;
    DoomMapLinePick side;
    DoomMapLinePick diagonal;
    placePlanCamera(&camera);

    // Action: the upper side of the floor, and the middle of its diagonal from (0, 0)
    const BOOLEAN sidePicked = picker(DoomSurface::FLOOR).pick(&camera, 230.0, 38.0, &side);
    const BOOLEAN diagonalPicked = picker(DoomSurface::FLOOR).pick(&camera, 250.0, 70.0, &diagonal);

    // Assert
    EXPECT_TRUE(sidePicked);
    EXPECT_EQ(side.getKind(), DoomMapLinePick::BSP_EDGE);
    EXPECT_EQ(side.getLine(), -1);
    EXPECT_STREQ(side.getNote().c_str(), "BSP only, not in lineDefs[]");
    EXPECT_TRUE(diagonalPicked);
    EXPECT_EQ(diagonal.getKind(), DoomMapLinePick::TRIANGULATION_EDGE);
    EXPECT_STREQ(diagonal.getNote().c_str(), "Triangulation only, not in lineDefs[]");
}

TEST(DoomMapLinePickerTest, given_edgeAsNearAsALineOfTheMap_when_picked_then_theLineOfTheMap)
{
    // Arrange
    Camera camera;
    DoomMapLinePick corner;
    DoomMapLinePick diagonal;
    placePlanCamera(&camera);

    // Action: beside the corner where the line 0 and the diagonal start, and near the corner, on the diagonal
    const BOOLEAN cornerPicked = picker(DoomSurface::FLOOR).pick(&camera, 199.0, 100.0, &corner);
    const BOOLEAN diagonalPicked = picker(DoomSurface::FLOOR).pick(&camera, 208.0, 95.2, &diagonal);

    // Assert
    EXPECT_TRUE(cornerPicked);
    EXPECT_EQ(corner.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(corner.getLine(), 0);
    EXPECT_TRUE(diagonalPicked);
    EXPECT_EQ(diagonal.getKind(), DoomMapLinePick::MAP_LINE);
    EXPECT_EQ(diagonal.getLine(), 0);
}

TEST(DoomMapLinePickerTest, given_perspective_when_picked_then_theRadiusInPixelsAtTheDepthOfTheLine)
{
    // Arrange: 100 units up and down at the distance 100, so a map unit is a pixel at the height 128
    Camera camera;
    DoomMapLinePick pick;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(0, 0, 228));
    camera.setUpDirect(Vector3Dd(0, 1, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.setFov(90.0);

    // Action / Assert
    EXPECT_TRUE(picker(DoomSurface::WALL).pick(&camera, 270.0, 111.0, &pick));
    EXPECT_EQ(pick.getLine(), 0);
    EXPECT_FALSE(picker(DoomSurface::WALL).pick(&camera, 270.0, 113.0, &pick));
}

TEST(DoomMapLinePickerTest, given_linesBehindThePerspectiveCamera_when_picked_then_null)
{
    // Arrange
    Camera camera;
    DoomMapLinePick pick;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(0, 0, 228));
    camera.setUpDirect(Vector3Dd(0, 1, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 500));

    // Action / Assert
    EXPECT_FALSE(picker(DoomSurface::WALL).pick(&camera, 200.0, 100.0, &pick));
}

VITRAL_TEST_MAIN()
