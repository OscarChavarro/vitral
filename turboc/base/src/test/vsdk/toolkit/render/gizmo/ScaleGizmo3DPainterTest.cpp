#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.h"
#include "GizmoPainterFixtures.h"

/*
C++ counterpart of Java's `ScaleGizmo3DPainterTest`.
*/

class ScaleGizmo3DPainterTestFixture {
public:
    Camera camera;
    ScaleGizmo* gizmo;

    ScaleGizmo3DPainterTestFixture()
    {
        gizmoFixturesInitCamera(camera);
        gizmo = new ScaleGizmo(&camera);
        gizmo->setTransformationMatrix(Matrix4x4d());
    }

    ~ScaleGizmo3DPainterTestFixture()
    {
        delete gizmo;
    }
};

TEST(ScaleGizmo3DPainterTest, given_gizmo_when_painted_then_theContourIsOneBiasedLinePrimitive)
{
    // 1. Arrange
    ScaleGizmo3DPainterTestFixture fixture;
    ScaleGizmo* gizmo = fixture.gizmo;
    Gizmo3DDrawList list;

    // Action
    ScaleGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_FALSE(list.hasTranslucentPrimitives());
    EXPECT_EQ(gizmoFixturesCount(list, Gizmo3DDrawList::Kind::LINES,
                                          FALSE), 1);
    const ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    for ( long i = 0; i < primitives.size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = primitives.get(i);
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            EXPECT_EQ(p.getNumberOfVertices(),
                      2 * (int)gizmo->buildContourSegments().size());
            EXPECT_EQ(p.getLineWidth(), gizmo->getLineWidth());
            EXPECT_EQ(p.getDepthBias(), ScaleGizmo3DPainter::CONTOUR_DEPTH_BIAS);
        }
    }
    EXPECT_GT(gizmoFixturesCount(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, FALSE), 3);
}

TEST(ScaleGizmo3DPainterTest, given_selectedBand_when_painted_then_itsInteriorIsTranslucent)
{
    // 1. Arrange
    ScaleGizmo3DPainterTestFixture fixture;
    ScaleGizmo* gizmo = fixture.gizmo;
    Gizmo3DDrawList list;

    gizmo->setPersistentSelection(ScaleGizmo::XY_GROUP);

    // Action
    ScaleGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_EQ(gizmoFixturesCount(list,
        Gizmo3DDrawList::Kind::TRIANGLE_STRIP, TRUE), 1);
    const Gizmo3DDrawList::Primitive& band =
        list.getPrimitives().get(list.getPrimitives().size() - 1);
    EXPECT_EQ(band.getOpacity(), ScaleGizmo3DPainter::HANDLE_OPACITY);
    EXPECT_EQ(band.getColor(0).distance(ScaleGizmo::HANDLE_FILL_COLOR), 0.0);
}

TEST(ScaleGizmo3DPainterTest, given_selectedUniformHandle_when_painted_then_itsTrianglesAreTranslucent)
{
    // 1. Arrange
    ScaleGizmo3DPainterTestFixture fixture;
    ScaleGizmo* gizmo = fixture.gizmo;
    Gizmo3DDrawList list;

    gizmo->setPersistentSelection(ScaleGizmo::UNIFORM_GROUP);

    // Action
    ScaleGizmo3DPainter::paint(&list, gizmo);

    // Assert
    EXPECT_EQ(gizmoFixturesCount(list,
        Gizmo3DDrawList::Kind::TRIANGLES, TRUE), 1);
}

VITRAL_TEST_MAIN()
