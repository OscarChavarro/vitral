#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `RotateGizmo3DPainterTest`.
*/

class RotateGizmo3DPainterTestFixture {
public:
    Camera camera;
    RotateGizmo* gizmo;

    RotateGizmo3DPainterTestFixture()
    {
        gizmoFixturesInitCamera(camera);
        gizmo = new RotateGizmo(&camera);
        gizmo->setTransformationMatrix(Matrix4x4d());
    }

    ~RotateGizmo3DPainterTestFixture()
    {
        delete gizmo;
    }

    void setArc()
    {
        gizmo->setArc(2, Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0),
            Math::toRadians(10), Math::toRadians(45));
    }
};

TEST(RotateGizmo3DPainterTest, given_gizmoWithoutArc_when_painted_then_hasOnlyOpaqueRings)
{
    // 1. Arrange
    RotateGizmo3DPainterTestFixture fixture;
    RotateGizmo* gizmo = fixture.gizmo;
    Gizmo3DDrawList list;
    int strips = 1;

    for ( int ring = 0; ring < RotateGizmo::RING_COUNT; ring++ ) {
        strips += (int)gizmo->buildRingStrips(ring).size();
    }

    // Action
    RotateGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_FALSE(list.hasTranslucentPrimitives());
    EXPECT_EQ(gizmoFixturesCount(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, FALSE), strips);
    const Gizmo3DDrawList::Primitive& cameraRing =
        list.getPrimitives().get(list.getPrimitives().size() - 1);
    EXPECT_EQ(cameraRing.getColor(0).distance(gizmo->getCameraRingColor()),
              0.0);
}

TEST(RotateGizmo3DPainterTest, given_gizmoWithArc_when_painted_then_theArcIsATranslucentFan)
{
    // 1. Arrange
    RotateGizmo3DPainterTestFixture fixture;
    RotateGizmo* gizmo = fixture.gizmo;
    Gizmo3DDrawList list;

    fixture.setArc();

    // Action
    RotateGizmo3DPainter::paint(&list, gizmo);

    // Assert
    const Gizmo3DDrawList::Primitive& arc =
        list.getPrimitives().get(list.getPrimitives().size() - 1);
    EXPECT_EQ(arc.getKind(), Gizmo3DDrawList::Kind::TRIANGLE_FAN);
    EXPECT_EQ(arc.getOpacity(), RotateGizmo3DPainter::ARC_OPACITY);
    EXPECT_EQ(arc.getNumberOfVertices(), (int)gizmo->buildArcFan().size());
    EXPECT_EQ(arc.getColor(0).distance(gizmo->getArcColor()), 0.0);
}

TEST(RotateGizmo3DPainterTest, given_gizmoWithArc_when_arcLabelPainted_then_hasOneCenteredLabelWithTheAngle)
{
    // 1. Arrange
    RotateGizmo3DPainterTestFixture fixture;
    RotateGizmo* gizmo = fixture.gizmo;
    Gizmo2DDrawList withoutArc;
    Gizmo2DDrawList withArc;
    Camera viewCamera;
    ViewportElementScaler scaler;
    gizmoFixturesInitCamera(viewCamera);
    gizmoFixturesInitScaler(scaler);

    // Action
    RotateGizmo2DPainter::paintArcLabel(&withoutArc, gizmo, &viewCamera,
                                        &scaler);
    fixture.setArc();
    RotateGizmo2DPainter::paintArcLabel(&withArc, gizmo, &viewCamera, &scaler);

    // Assert
    EXPECT_TRUE(withoutArc.isEmpty());
    ArrayList<Gizmo2DDrawList::Primitive> labels =
        withArc.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    EXPECT_TRUE(labels.get(0).getText().startsWith("45"));
    EXPECT_EQ(labels.get(0).getAlignment(), Gizmo2DDrawList::Alignment::CENTER);
}

VITRAL_TEST_MAIN()
