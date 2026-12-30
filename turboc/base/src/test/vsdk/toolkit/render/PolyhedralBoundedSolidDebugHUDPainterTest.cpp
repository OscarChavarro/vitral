#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `PolyhedralBoundedSolidDebugHUDPainterTest`: a
unit cube seen from the front, along the x axis, so its front face
(x = 0.5) hides the back one.
*/
static const int SIZE = 400;
static const int FONT_SIZE = 12;

static void initCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(SIZE, SIZE);
    camera.setPosition(Vector3Dd(5, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

static PolyhedralBoundedSolid* createCube()
{
    Box box(Vector3Dd(1, 1, 1));

    return box.exportToPolyhedralBoundedSolid();
}

/**
@return the index of the face whose vertices are all at the front (x = 0.5)
*/
static int findFrontFace(PolyhedralBoundedSolid* solid)
{
    for ( int i = 0; i < (int)solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        _PolyhedralBoundedSolidHalfEdge* start =
            face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge* he = start;
        BOOLEAN front = TRUE;

        do {
            front = front && he->getStartingVertex()->getPosition().x() > 0.25;
            he = he->next();
        } while ( he != start );
        if ( front ) {
            return i;
        }
    }
    return -1;
}

TEST(PolyhedralBoundedSolidDebugHUDPainterTest, given_cubeSeenFromTheFront_when_vertexLabelsPainted_then_onlyTheFrontVerticesAreListed)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Camera camera;
    Gizmo2DDrawList list;
    ArrayList<String> frontIds;
    ArrayList<String> labelledIds;

    initCamera(camera);
    for ( int i = 0; i < (int)solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = solid->getVerticesList().get(i);
        if ( v->getPosition().x() > 0.25 ) {
            frontIds.add(String::valueOf(v->getId()));
        }
    }

    // Action
    PolyhedralBoundedSolidDebugHUDPainter::paintDebugVertexLabels(&list,
        solid, &camera, SIZE, SIZE, FONT_SIZE);

    // Assert
    // Each back vertex projects near a front one, and shares its label
    ArrayList<Gizmo2DDrawList::Primitive> labels =
        list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 4);
    for ( int i = 0; i < (int)labels.size(); i++ ) {
        const Gizmo2DDrawList::Primitive& label = labels.get(i);
        EXPECT_EQ(label.getKind(), Gizmo2DDrawList::Kind::LABEL);
        EXPECT_EQ(label.getColor().distance(
            PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_COLOR), 0.0);
        EXPECT_EQ(label.getFontSize(), FONT_SIZE);
        // Every label is the id of a different front vertex
        EXPECT_TRUE(frontIds.contains(label.getText()));
        EXPECT_FALSE(labelledIds.contains(label.getText()));
        labelledIds.add(label.getText());
    }
    EXPECT_EQ(labelledIds.size(), frontIds.size());
    delete solid;
}

TEST(PolyhedralBoundedSolidDebugHUDPainterTest, given_frontFace_when_faceLabelPainted_then_isItsIdAtTheCenterOfTheViewport)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    Camera camera;
    Gizmo2DDrawList list;
    Gizmo2DDrawList none;
    int faceIndex = findFrontFace(solid);

    initCamera(camera);

    // Action
    PolyhedralBoundedSolidDebugHUDPainter::paintSelectedFaceLabel(&list,
        solid, faceIndex, &camera, SIZE, SIZE, FONT_SIZE);
    PolyhedralBoundedSolidDebugHUDPainter::paintSelectedFaceLabel(&none,
        solid, (int)solid->getPolygonsList().size(), &camera, SIZE, SIZE,
        FONT_SIZE);

    // Assert
    ASSERT_GE(faceIndex, 0);
    ArrayList<Gizmo2DDrawList::Primitive> labels =
        list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(labels.size(), 1);
    const Gizmo2DDrawList::Primitive& label = labels.get(0);
    EXPECT_TRUE(label.getText().equals(
        String::valueOf(solid->getPolygonsList().get(faceIndex)->getId())));
    EXPECT_EQ(label.getColor().distance(
        PolyhedralBoundedSolidDebugHUDPainter::FACE_LABEL_COLOR), 0.0);
    EXPECT_EQ(label.getX(0), SIZE / 2.0);
    EXPECT_EQ(label.getY(0), SIZE / 2.0);
    EXPECT_TRUE(none.isEmpty());
    delete solid;
}

VITRAL_TEST_MAIN()
