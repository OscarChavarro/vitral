#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `DoomMapLinePainterTest`: a line from the vertex 17
at (-50, 0) to the vertex 18 at (50, 0) with the heights 0, 72 and 128, seen in
a view of 400 x 200 pixels.
*/
static const double EPS = 1.0e-6;

/// Every text is 40 x 20 pixels
class FixedTextMeasurer : public InputGizmo2DPainter::TextMeasurer {
  public:
    int getTextWidth(const String& /*text*/, int /*fontSize*/) const
    {
        return 40;
    }

    int getTextHeight(int /*fontSize*/) const
    {
        return 20;
    }
};

static DoomMapVertexColumn column(long index, long x)
{
    ArrayList<long> heights;
    heights.add(0);
    heights.add(72);
    heights.add(128);
    return DoomMapVertexColumn(index, Vector2Di(x, 0), heights);
}

static ArrayList<DoomMapLineFrame> frames()
{
    ArrayList<DoomMapLineFrame> made;
    made.add(DoomMapLineFrame(3, column(17, -50), column(18, 50)));
    return made;
}

/// A plan view where a map unit is a pixel
static void placePlanCamera(Camera* camera)
{
    const double half = 100.0 * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
    camera->updateVectors();
}

/// The eyes of a player at a distance of the line, looking at it
static void placeEyes(Camera* camera, double distance)
{
    camera->updateViewportResize(400, 200);
    camera->setPosition(Vector3Dd(0, -distance, 72));
    camera->setUpDirect(Vector3Dd(0, 0, 1));
    camera->setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 1000, 72));
    camera->setFov(90.0);
    camera->setNearPlaneDistance(1.0);
    camera->updateVectors();
}

TEST(DoomMapLinePainterTest, given_planView_when_framesPainted_then_aYellowQuadrilateralAtEachHeight)
{
    int i;

    // Arrange
    Gizmo3DDrawList list;
    Camera camera;
    placePlanCamera(&camera);

    // Action
    DoomMapLinePainter::paintFrames(&list, frames(), camera, TRUE);

    // Assert: the vertical lines are points from above, without quadrilaterals
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
    EXPECT_TRUE(triangles.getKind() == Gizmo3DDrawList::Kind::TRIANGLES);
    ASSERT_EQ(triangles.getNumberOfVertices(), 3 * 6);
    for ( i = 0; i < 18; i++ ) {
        EXPECT_NEAR(Math::abs(triangles.getVertex(i).x()), 50.0, EPS);
        EXPECT_NEAR(Math::abs(triangles.getVertex(i).y()), DoomMapLinePainter::EMPHASIZED_WIDTH / 2.0, EPS);
    }
    EXPECT_NEAR(triangles.getColor(0).r(), 1.0, EPS);
    EXPECT_NEAR(triangles.getColor(0).g(), 1.0, EPS);
    EXPECT_NEAR(triangles.getColor(0).b(), 0.0, EPS);
}

TEST(DoomMapLinePainterTest, given_eyesOfThePlayer_when_framesPainted_then_theSameWidthInPixelsAtAnyDistance)
{
    double distance;

    for ( distance = 100.0; distance < 1000.0; distance *= 3.0 ) {
        // Arrange
        Gizmo3DDrawList list;
        Camera camera;
        Vector3Dd one;
        Vector3Dd other;
        placeEyes(&camera, distance);

        // Action
        DoomMapLinePainter::paintFrames(&list, frames(), camera, FALSE);

        // Assert: the line at the height 72 goes through the center of the view
        ASSERT_EQ(list.getPrimitives().size(), 1);
        const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
        ASSERT_EQ(triangles.getNumberOfVertices(), 5 * 6);
        ASSERT_TRUE(camera.projectPoint(triangles.getVertex(6), &one));
        ASSERT_TRUE(camera.projectPoint(triangles.getVertex(11), &other));
        EXPECT_NEAR(one.x(), other.x(), 1.0e-3);
        EXPECT_NEAR(Math::abs(one.y() - other.y()), DoomMapLinePainter::WIDTH, 1.0e-3);
    }
}

TEST(DoomMapLinePainterTest, given_lineThatGoesBehindThePlayer_when_framesPainted_then_onlyItsPartInFront)
{
    int i;

    // Arrange: the player on the line looks along it, from its middle and a little to its side
    Gizmo3DDrawList list;
    Camera camera;
    camera.updateViewportResize(400, 200);
    camera.setPosition(Vector3Dd(0, 5, 40));
    camera.setUpDirect(Vector3Dd(0, 0, 1));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(1000, 5, 40));
    camera.setNearPlaneDistance(1.0);
    camera.updateVectors();

    // Action
    DoomMapLinePainter::paintFrames(&list, frames(), camera, FALSE);

    // Assert: the vertical line behind is not there
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& triangles = list.getPrimitives().get(0);
    ASSERT_EQ(triangles.getNumberOfVertices(), 4 * 6);
    for ( i = 0; i < triangles.getNumberOfVertices(); i++ ) {
        EXPECT_TRUE(triangles.getVertex(i).x() > 0.9);
    }
}

TEST(DoomMapLinePainterTest, given_planView_when_labelsPainted_then_theNumbersBeyondTheEnds)
{
    // Arrange
    FixedTextMeasurer measurer;
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera);

    // Action
    DoomMapLinePainter::paintLabels(&list, frames().get(0), &camera, &measurer);

    // Assert
    const double distance = DoomMapLinePainter::LABEL_GAP + 20.0;
    const ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 2);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "17");
    EXPECT_NEAR(labels.get(0).getX(0), 150.0 - distance, EPS);
    EXPECT_NEAR(labels.get(0).getY(0), 100.0, EPS);
    EXPECT_STREQ(labels.get(1).getText().c_str(), "18");
    EXPECT_NEAR(labels.get(1).getX(0), 250.0 + distance, EPS);
    EXPECT_NEAR(labels.get(1).getColor().b(), 0.0, EPS);
}

TEST(DoomMapLinePainterTest, given_endOutOfTheView_when_labelsPainted_then_onlyTheOther)
{
    // Arrange
    FixedTextMeasurer measurer;
    Gizmo2DDrawList list;
    Camera camera;
    placePlanCamera(&camera);
    camera.setPosition(camera.getPosition().add(Vector3Dd(200, 0, 0)));
    camera.updateVectors();

    // Action
    DoomMapLinePainter::paintLabels(&list, frames().get(0), &camera, &measurer);

    // Assert: over the end, as there is no direction
    const ArrayList<Gizmo2DDrawList::Primitive> labels = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    EXPECT_STREQ(labels.get(0).getText().c_str(), "18");
    EXPECT_NEAR(labels.get(0).getX(0), 50.0, EPS);
    EXPECT_NEAR(labels.get(0).getY(0), 90.0 - DoomMapLinePainter::LABEL_GAP, EPS);
}

VITRAL_TEST_MAIN()
