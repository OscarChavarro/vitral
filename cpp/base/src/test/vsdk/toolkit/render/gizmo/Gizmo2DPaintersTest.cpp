#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `Gizmo2DPaintersTest`: the primitives in pixels of
the 2D presentation of the gizmos.
*/
namespace {

typedef Gizmo2DDrawList::Primitive Primitive;
typedef Gizmo2DDrawList::Kind Kind;

const ColorRgb RED(1, 0, 0);
const ColorRgb BLUE(0, 0, 1);

/** Characters of 8 pixels, as high as the size of the font. */
class FixedTextMeasurer : public InputGizmo2DPainter::TextMeasurer {
public:
    int getTextWidth(const java::String& text, int) const override { return 8 * (int)text.length(); }
    int getTextHeight(int fontSize) const override { return fontSize; }
};

void expectVertices(const Primitive& p, Kind kind, const double* xy, int vertexCount)
{
    EXPECT_EQ(kind, p.getKind());
    ASSERT_EQ(vertexCount, p.getNumberOfVertices());
    for ( int i = 0; i < vertexCount; i++ ) {
        EXPECT_NEAR(xy[2 * i], p.getX(i), 1e-9) << i;
        EXPECT_NEAR(xy[2 * i + 1], p.getY(i), 1e-9) << i;
    }
}

void expectRectangle(const Primitive& p, double x, double y, double width, double height, const ColorRgb& color)
{
    const double xy[] = {x, y, x + width, y, x + width, y + height, x, y + height};
    expectVertices(p, Kind::POLYGON, xy, 4);
    EXPECT_TRUE(p.isOverlay());
    EXPECT_EQ(0.0, color.distance(p.getColor()));
}

java::ArrayList<Vector3Dd> points(const double* xyz, int n)
{
    java::ArrayList<Vector3Dd> out;
    for ( int i = 0; i < n; i++ ) {
        out.add(Vector3Dd(xyz[3 * i], xyz[3 * i + 1], xyz[3 * i + 2]));
    }
    return out;
}

}

TEST(Gizmo2DPaintersTest, given_mixedPrimitives_when_sorted_then_overlaysFollowTheOnesSortedByDepth)
{
    // 1. Arrange
    Gizmo2DDrawList list;
    const double x[] = {0, 5, 0};
    const double y[] = {0, 0, 5};
    list.addOverlayPolygon(x, y, 3, BLUE);
    list.addLine(1, 2, 3, 4, 0.25, RED, 3.0);
    list.addLine(5, 6, 7, 8, 0.75, BLUE, 1.0);
    list.addLine(9, 9, 9, 9, 0.25, BLUE, 1.0);

    // Action
    const java::ArrayList<Primitive> primitives = list.getPrimitivesInDrawingOrder();

    // Assert
    ASSERT_EQ(4, primitives.size());
    EXPECT_EQ(0.75, primitives.get(0).getDepth());
    const double line[] = {1, 2, 3, 4};
    expectVertices(primitives.get(1), Kind::LINE, line, 2);
    EXPECT_EQ(3.0, primitives.get(1).getWidth());
    EXPECT_EQ(1.0, primitives.get(1).getOpacity());
    EXPECT_FALSE(primitives.get(1).isOverlay());
    EXPECT_EQ(9.0, primitives.get(2).getX(0));
    EXPECT_TRUE(primitives.get(3).isOverlay());

    // Action
    list.clear();

    // Assert
    EXPECT_TRUE(list.isEmpty());
}

TEST(Gizmo2DPaintersTest, given_stripsAndFans_when_projected_then_theyAreDividedInPolygons)
{
    // 1. Arrange
    const double zigzag[] = {-0.5, -0.5, 0, -0.5, 0.5, 0, 0, -0.5, 0, 0, 0.5, 0, 0.5, -0.5, 0};
    const java::ArrayList<Vector3Dd> five = points(zigzag, 5);
    const java::ArrayList<Vector3Dd> two = points(zigzag, 2);
    Gizmo2DDrawList strip;
    Gizmo2DDrawList fan;
    Gizmo2DDrawList fanPolygon;
    Gizmo2DDrawList triangles;

    // Action
    Gizmo2DProjector(Matrix4x4d(), 100, 200, &strip).addStrip(five, RED, 0.5);
    Gizmo2DProjector(Matrix4x4d(), 100, 200, &strip).addStrip(two, RED, 0.5);
    Gizmo2DProjector(Matrix4x4d(), 100, 200, &fan).addFanTriangles(five, RED, 0.5);
    Gizmo2DProjector(Matrix4x4d(), 100, 200, &fanPolygon).addFanAsPolygon(five, RED, 0.5);
    Gizmo2DProjector(Matrix4x4d(), 100, 200, &fanPolygon).addFanAsPolygon(two, RED, 0.5);
    Gizmo2DProjector(Matrix4x4d(), 100, 200, &triangles).addTriangles(five, RED, 0.5);

    // Assert: y grows down
    const java::ArrayList<Primitive> stripParts = strip.getPrimitivesInDrawingOrder();
    ASSERT_EQ(2, stripParts.size());
    const double quad[] = {25, 150, 25, 50, 50, 50, 50, 150};
    expectVertices(stripParts.get(0), Kind::POLYGON, quad, 4);
    EXPECT_EQ(0.5, stripParts.get(0).getOpacity());
    const double last[] = {50, 150, 50, 50, 75, 150};
    expectVertices(stripParts.get(1), Kind::POLYGON, last, 3);
    // The second triangle of the fan has its three vertices, although two of its sides overlap
    EXPECT_EQ(3, fan.getPrimitivesInDrawingOrder().size());
    ASSERT_EQ(1, fanPolygon.getPrimitivesInDrawingOrder().size());
    EXPECT_EQ(5, fanPolygon.getPrimitivesInDrawingOrder().get(0).getNumberOfVertices());
    ASSERT_EQ(1, triangles.getPrimitivesInDrawingOrder().size());
    const double first[] = {25, 150, 25, 50, 50, 150};
    expectVertices(triangles.getPrimitivesInDrawingOrder().get(0), Kind::POLYGON, first, 3);
}

TEST(Gizmo2DPaintersTest, given_elementsThroughTheViewVolume_when_projected_then_theyAreClipped)
{
    // 1. Arrange
    Gizmo2DDrawList list;
    Gizmo2DProjector projector(Matrix4x4d(), 100, 200, &list);
    const double outside[] = {2, 0, 0, 3, 0, 0, 2, 1, 0};
    double pixel[2] = {0, 0};

    // Action
    projector.addPolygon(points(outside, 3), RED, 1.0);
    projector.addSegment(Vector3Dd(2, 0, 0), Vector3Dd(3, 0, 0), RED, 1, 0);

    // Assert
    EXPECT_TRUE(list.isEmpty());

    // Action
    projector.addSegment(Vector3Dd(-3, 0, 0.5), Vector3Dd(0, 0, 0.5), RED, 2, -0.25);

    // Assert
    ASSERT_EQ(1, list.getPrimitivesInDrawingOrder().size());
    const Primitive segment = list.getPrimitivesInDrawingOrder().get(0);
    const double line[] = {0, 100, 50, 100};
    expectVertices(segment, Kind::LINE, line, 2);
    EXPECT_NEAR(0.25, segment.getDepth(), 1e-12);

    // Action / Assert
    EXPECT_FALSE(projector.projectPoint(Vector3Dd(0, 0, 1.5), pixel));
    EXPECT_FALSE(projector.projectPoint(Vector3Dd(0, 0, -1.5), pixel));
    ASSERT_TRUE(projector.projectPoint(Vector3Dd(2, 0.5, 0), pixel));
    EXPECT_NEAR(150, pixel[0], 1e-9);
    EXPECT_NEAR(50, pixel[1], 1e-9);
}

TEST(Gizmo2DPaintersTest, given_camera_when_itsTargetIsProjected_then_itIsAtTheCenterOfTheViewport)
{
    // 1. Arrange
    Camera camera;
    GizmoPainterFixtures::initCamera(camera);
    Gizmo2DDrawList list;
    Gizmo2DProjector projector(&camera, &list);
    double pixel[2] = {0, 0};

    // Action / Assert: (10, -12, 8) is behind the camera
    ASSERT_TRUE(projector.projectPoint(Vector3Dd(0, 0, 0), pixel));
    EXPECT_NEAR(200, pixel[0], 1e-6);
    EXPECT_NEAR(200, pixel[1], 1e-6);
    EXPECT_FALSE(projector.projectPoint(Vector3Dd(10, -12, 8), pixel));
    EXPECT_EQ(&list, projector.getGizmo2DDrawList());
}

TEST(Gizmo2DPaintersTest, given_inputGizmo_when_painted_then_itsBoxesAreAtTheLowerRightCorner)
{
    // 1. Arrange: the reference text, -0.000, is 48 pixels wide
    InputGizmo gizmo(2);
    gizmo.setValue(0, 1.5);
    gizmo.setValue(1, -12.25);
    gizmo.setFieldColor(0, RED);
    gizmo.setFieldColor(1, BLUE);
    ViewportElementScaler scaler;
    GizmoPainterFixtures::initScaler(scaler);
    Gizmo2DDrawList list;

    // Action
    InputGizmo2DPainter::paint(&list, &gizmo, 400, 300, &scaler, FixedTextMeasurer());

    // Assert: boxes of 56 and 64 x 18 pixels, 4 apart, with a margin of 10
    const java::ArrayList<Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(11, primitives.size());
    expectRectangle(primitives.get(0), 266, 272, 56, 1, RED);
    expectRectangle(primitives.get(1), 266, 289, 56, 1, RED);
    expectRectangle(primitives.get(2), 266, 273, 1, 16, RED);
    expectRectangle(primitives.get(3), 321, 273, 1, 16, RED);
    // The first box is the selected one
    expectRectangle(primitives.get(4), 266, 292, 56, 2, RED);
    const double firstLabel[] = {274, 288};
    expectVertices(primitives.get(5), Kind::LABEL, firstLabel, 1);
    EXPECT_STREQ("1.500", primitives.get(5).getText().c_str());
    EXPECT_EQ(14, primitives.get(5).getFontSize());
    expectRectangle(primitives.get(6), 326, 272, 64, 1, BLUE);
    const double secondLabel[] = {330, 288};
    expectVertices(primitives.get(10), Kind::LABEL, secondLabel, 1);
    EXPECT_STREQ("-12.250", primitives.get(10).getText().c_str());
}

TEST(Gizmo2DPaintersTest, given_inputGizmoWithDeletedText_when_painted_then_itsBoxIsBlank)
{
    // 1. Arrange
    InputGizmo gizmo(1);
    KeyEvent digit;
    digit.setUnicodeId('7');
    KeyEvent backspace;
    backspace.setKeycode(KeyEvent::KEY_BACKSPACE);
    gizmo.processKeyPressedEvent(digit);
    gizmo.processKeyPressedEvent(backspace);
    ViewportElementScaler scaler;
    GizmoPainterFixtures::initScaler(scaler);
    Gizmo2DDrawList list;

    // Action
    InputGizmo2DPainter::paint(&list, &gizmo, 400, 300, &scaler, FixedTextMeasurer());
    InputGizmo2DPainter::paint(&list, nullptr, 400, 300, &scaler, FixedTextMeasurer());

    // Assert
    const java::ArrayList<Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(6, primitives.size());
    expectRectangle(primitives.get(0), 334, 272, 56, 1, gizmo.getFieldDisplayColor(0));
    EXPECT_STREQ(" ", primitives.get(5).getText().c_str());
}

TEST(Gizmo2DPaintersTest, given_rotateGizmo_when_painted_then_hasItsRingsAndTheLabelOfItsArc)
{
    // 1. Arrange
    Camera camera;
    GizmoPainterFixtures::initCamera(camera);
    ViewportElementScaler scaler;
    GizmoPainterFixtures::initScaler(scaler);
    RotateGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    gizmo.setArc(2, Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0),
        java::Math::toRadians(10), java::Math::toRadians(45));
    Gizmo2DDrawList list;
    Gizmo2DDrawList expected;
    Gizmo2DProjector projector(&camera, &expected);
    RotateGizmo3DPainter::paint(&projector, &gizmo);

    // Action
    RotateGizmo2DPainter::paint(&list, &gizmo, &camera, &scaler);

    // Assert
    EXPECT_FALSE(expected.isEmpty());
    EXPECT_EQ(expected.getPrimitivesInDrawingOrder().size() + 1, list.getPrimitivesInDrawingOrder().size());
    EXPECT_EQ(1, GizmoPainterFixtures::countLabels(list));

    // Action: without a camera, or a gizmo
    Gizmo2DDrawList empty;
    RotateGizmo2DPainter::paint(&empty, &gizmo, nullptr, &scaler);
    RotateGizmo2DPainter::paintArcLabel(&empty, nullptr, &camera, &scaler);

    // Assert
    EXPECT_TRUE(empty.isEmpty());
}

TEST(Gizmo2DPaintersTest, given_scaleGizmo_when_painted_then_itIsAroundItsOriginInPixels)
{
    // 1. Arrange
    Camera camera;
    GizmoPainterFixtures::initCamera(camera);
    ScaleGizmo gizmo(&camera);
    gizmo.setTransformationMatrix(Matrix4x4d());
    Gizmo2DDrawList list;
    Gizmo2DDrawList empty;

    // Action
    ScaleGizmo2DPainter::paint(&list, &gizmo, &camera);
    ScaleGizmo2DPainter::paint(&empty, &gizmo, nullptr);

    // Assert
    EXPECT_TRUE(empty.isEmpty());
    const java::ArrayList<Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_GT(primitives.size(), 0);
    double minX = 1e9;
    double maxX = -1e9;
    for ( long i = 0; i < primitives.size(); i++ ) {
        for ( int v = 0; v < primitives.get(i).getNumberOfVertices(); v++ ) {
            minX = java::Math::min(minX, primitives.get(i).getX(v));
            maxX = java::Math::max(maxX, primitives.get(i).getX(v));
        }
    }
    // The origin is at the pixel 200
    EXPECT_LT(minX, 200);
    EXPECT_GT(maxX, 200);
    EXPECT_GT(minX, 0);
    EXPECT_LT(maxX, 400);
}

TEST(Gizmo2DPaintersTest, given_translateGizmoWithPlane_when_painted_then_itsHandleIsATranslucentQuad)
{
    // 1. Arrange
    Camera camera;
    GizmoPainterFixtures::initCamera(camera);
    ViewportElementScaler scaler;
    GizmoPainterFixtures::initScaler(scaler);
    const int planes[3] = {
        TranslateGizmo::XY_PLANE_GROUP, TranslateGizmo::YZ_PLANE_GROUP, TranslateGizmo::XZ_PLANE_GROUP
    };

    for ( int plane = 0; plane < 3; plane++ ) {
        TranslateGizmo gizmo(&camera);
        gizmo.setPersistentSelection(planes[plane]);
        gizmo.setTransformationMatrix(Matrix4x4d());
        Gizmo2DDrawList list;
        Gizmo3DDrawList solid;

        // Action
        TranslateGizmo2DPainter::paint(&list, &gizmo, &camera, &scaler);
        TranslateGizmo3DPainter::paint(&solid, &gizmo);

        // Assert
        const java::ArrayList<Primitive> primitives = list.getPrimitivesInDrawingOrder();
        int translucent = 0;
        for ( long i = 0; i < primitives.size(); i++ ) {
            if ( primitives.get(i).getOpacity() < 1 ) {
                EXPECT_EQ(4, primitives.get(i).getNumberOfVertices());
                translucent++;
            }
        }
        EXPECT_EQ(1, translucent) << plane;
        EXPECT_EQ(3, GizmoPainterFixtures::countLabels(list)) << plane;
        // The plane of the handle contains the origin and two axes
        const int normalAxis = plane == 0 ? 2 : plane == 1 ? 0 : 1;
        for ( long i = 0; i < solid.getPrimitives().size(); i++ ) {
            const Gizmo3DDrawList::Primitive& p = solid.getPrimitives().get(i);
            for ( int v = 0; p.isTranslucent() && v < p.getNumberOfVertices(); v++ ) {
                const Vector3Dd position = p.getVertex(v);
                const double c[3] = {position.x(), position.y(), position.z()};
                EXPECT_NEAR(0, c[normalAxis], 1e-9) << plane;
            }
        }
    }

    // Action: without a gizmo or a camera
    Gizmo2DDrawList empty;
    TranslateGizmo2DPainter::paint(&empty, nullptr, &camera, &scaler);
    TranslateGizmo2DPainter::paintLabels(&empty, nullptr, &camera, &scaler);
    Gizmo3DDrawList emptySolid;
    TranslateGizmo3DPainter::paint(&emptySolid, nullptr);

    // Assert
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_EQ(0, emptySolid.getPrimitives().size());
}
