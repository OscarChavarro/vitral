#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/hiddenLine/WireframeRenderer.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"

// A triangle whose vertices are in the projectors of three pixels
static TriangleMesh *createMesh(const Camera &camera, const int pixels[3][2]) {
    TriangleMesh *mesh = new TriangleMesh();

    mesh->initVertexPositionsArray(3);
    mesh->initTriangleArrays(1);
    for ( int i = 0; i < 3; i++ ) {
        const Ray ray = CameraRaySampler(camera).generateRay(pixels[i][0], pixels[i][1]);
        const Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(4 + 5*i));

        mesh->getVertexPositions().set(3*i, p.x());
        mesh->getVertexPositions().set(3*i + 1, p.y());
        mesh->getVertexPositions().set(3*i + 2, p.z());
        mesh->getTriangleIndexes().set(i, i);
    }
    return mesh;
}

// Coordinate in the range [-1, 1] of a pixel, as seen by its projector
static void expectPixel(Vector3Dd *actual, const int pixel[2]) {
    EXPECT_NEAR(pixel[0]/150.0 - 1, actual->x(), 1.0e-6);
    EXPECT_NEAR(1 - (pixel[1] + 1)/100.0, actual->y(), 1.0e-6);
    delete actual;
}

// The objects used to be projected smaller than they are seen
static const double TAN_30 = 0.57735026918962576451;

static TriangleMesh *createTriangle(const Vector3Dd &a, const Vector3Dd &b, const Vector3Dd &c) {
    const Vector3Dd p[3] = {a, b, c};
    TriangleMesh *mesh = new TriangleMesh();

    mesh->initVertexPositionsArray(3);
    mesh->initTriangleArrays(1);
    for ( int i = 0; i < 3; i++ ) {
        mesh->getVertexPositions().set(3*i, p[i].x());
        mesh->getVertexPositions().set(3*i + 1, p[i].y());
        mesh->getVertexPositions().set(3*i + 2, p[i].z());
        mesh->getTriangleIndexes().set(i, i);
    }
    return mesh;
}

// The first side of a triangle, from a to b, drawn by the default camera
static void expectFirstLine(const Vector3Dd &a, const Vector3Dd &b, double x0, double y0, double x1, double y1) {
    const Camera camera;
    SimpleBody body;
    body.setGeometry(createTriangle(a, b, Vector3Dd(-0.5, 0, 1.5)));
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    WireframeRenderer::execute(&lines, bodies, &camera);

    ASSERT_GE(lines.getNumLines(), 1);
    double c[4];
    lines.get2DLine(0, c[0], c[1], c[2], c[3]);
    EXPECT_NEAR(x0, c[0], 1.0e-4);
    EXPECT_NEAR(y0, c[1], 1.0e-4);
    EXPECT_NEAR(x1, c[2], 1.0e-3);
    EXPECT_NEAR(y1, c[3], 1.0e-3);
}

TEST(WireframeRendererTest, DrawsTheVerticesInTheirPixels) {
    // 1. Arrange
    const int pixels[3][2] = {{40, 60}, {250, 90}, {100, 180}};
    Camera camera;
    camera.setPosition(Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(2, 1, 0));
    camera.updateViewportResize(300, 200);
    TriangleMesh *mesh = createMesh(camera, pixels);
    SimpleBody body;
    body.setGeometry(mesh);
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    // Action
    WireframeRenderer::execute(&lines, bodies, &camera);

    // Assert
    ASSERT_EQ(3, lines.getNumLines());
    for ( int i = 0; i < 3; i++ ) {
        expectPixel(lines.get2DLinePoint0(i), pixels[i]);
        expectPixel(lines.get2DLinePoint1(i), pixels[(i + 1) % 3]);
    }
}

// Only the visible part is drawn: its ends are in the borders of the viewport
TEST(WireframeRendererTest, ClipsTheLinesToTheViewport) {
    // 1. Arrange
    const int pixels[3][2] = {{-60, 60}, {400, 60}, {150, -700}};
    Camera camera;
    camera.setPosition(Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(2, 1, 0));
    camera.updateViewportResize(300, 200);
    TriangleMesh *mesh = createMesh(camera, pixels);
    SimpleBody body;
    body.setGeometry(mesh);
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    // Action
    WireframeRenderer::execute(&lines, bodies, &camera);

    // Assert
    ASSERT_GE(lines.getNumLines(), 1);
    Vector3Dd *start = lines.get2DLinePoint0(0);
    Vector3Dd *end = lines.get2DLinePoint1(0);
    EXPECT_NEAR(-1.0, start->x(), 1.0e-4);
    EXPECT_NEAR(1.0, end->x(), 1.0e-4);
    EXPECT_NEAR(0.39, start->y(), 1.0e-4);
    EXPECT_NEAR(0.39, end->y(), 1.0e-4);
    delete start;
    delete end;
}

// The edges of a solid, not the triangles of its faces: each corner of a box
// ends three lines, at (x, z - 1)/(depth*tan(30 degrees)) for a camera at
// (0, -5, 1) that looks along +y with a field of view of 60 degrees
TEST(WireframeRendererTest, DrawsTheEdgesOfABox) {
    // 1. Arrange
    const Camera camera;
    SimpleBody body;
    SimpleBody empty;
    body.setGeometry(new Box(1, 1, 1));
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&empty);
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    // Action
    WireframeRenderer::execute(&lines, bodies, &camera);

    // Assert
    ASSERT_EQ(12, lines.getNumLines());
    for ( int corner = 0; corner < 8; corner++ ) {
        const double depth = (corner & 1) != 0 ? 4.5 : 5.5;
        const double u = ((corner & 2) != 0 ? 0.5 : -0.5)/(depth*TAN_30);
        const double v = ((corner & 4) != 0 ? -0.5 : -1.5)/(depth*TAN_30);
        int ends = 0;
        for ( int i = 0; i < 12; i++ ) {
            double c[4];
            lines.get2DLine(i, c[0], c[1], c[2], c[3]);
            ends += std::fabs(c[0] - u) < 1.0e-6 && std::fabs(c[1] - v) < 1.0e-6 ? 1 : 0;
            ends += std::fabs(c[2] - u) < 1.0e-6 && std::fabs(c[3] - v) < 1.0e-6 ? 1 : 0;
        }
        EXPECT_EQ(3, ends) << "corner " << corner;
    }
}

TEST(WireframeRendererTest, ClipsALineToTheLowerNearAndFarPlanes) {
    // Action / Assert: down from the center of the view
    expectFirstLine(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -10), 0, 0, 0, -1);
    // To a point behind the camera, by x = 0.01 at the near plane (depth 0.05)
    expectFirstLine(Vector3Dd(0.5, 0, 1), Vector3Dd(0.5 - 0.49*10/4.95, -10, 1),
        0.5/(5*TAN_30), 0, 0.01/(0.05*TAN_30), 0);
    // To a point at depth 200, by x = 20*95/195 at the far plane (depth 100)
    expectFirstLine(Vector3Dd(0, 0, 1), Vector3Dd(20, 195, 1), 0, 0, 20*95/195.0/(100*TAN_30), 0);
}

TEST(WireframeRendererTest, DrawsNothingBehindTheCamera) {
    // 1. Arrange
    const Camera camera;
    SimpleBody body;
    body.setGeometry(createTriangle(Vector3Dd(0, -6, 1), Vector3Dd(1, -7, 1), Vector3Dd(0, -8, 2)));
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(&body);
    Calligraphic2DBuffer lines;

    // Action
    WireframeRenderer::execute(&lines, bodies, &camera);

    // Assert
    EXPECT_EQ(0, lines.getNumLines());
}
