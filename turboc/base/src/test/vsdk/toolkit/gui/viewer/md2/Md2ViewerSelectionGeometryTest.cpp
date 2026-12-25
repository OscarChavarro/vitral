#include <math.h>
#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"

// Port of java/base/src/test/vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometryTest.java:
// what the MD2 viewer draws for a selection, on a model of five vertices in
// a plane z = 0 and one animation of two key frames, where the model moves
// 2 units along x. It is shown halfway between them (t = 0.5), where it has
// moved 1 unit. Its vertex normals point to +z. Its OpenGL commands are a
// strip of four vertices, then a fan of three, wound clockwise seen from +z.

static const double EPS = 1.0e-6;
/// " · " in UTF-8
#define SEPARATOR " \xc2\xb7 "

static ArrayList<float>
floats(const float *values, int count)
{
    ArrayList<float> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(values[i]);
    }
    return list;
}

static ArrayList<int>
ints(const int *values, int count)
{
    ArrayList<int> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(values[i]);
    }
    return list;
}

static ArrayList<short>
shorts(short value, int count)
{
    ArrayList<short> list;
    int i;

    for ( i = 0; i < count; i++ ) {
        list.add(value);
    }
    return list;
}

static void
initMesh(Md2Mesh &mesh)
{
    static const float frame0[] = {0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0, 2, 0, 0};
    static const float frame1[] = {2, 0, 0, 3, 0, 0, 2, 1, 0, 3, 1, 0, 4, 0, 0};
    static const int vertices[] = {0, 1, 2};
    static const int texCoords[] = {5, 6, 7};
    static const int strip[] = {0, 1, 2, 3};
    static const int fan[] = {1, 3, 4};
    static const float zeros[] = {0, 0, 0, 0, 0, 0, 0, 0};

    mesh.getFrameNames().add(String("run1"));
    mesh.getFrameNames().add(String("run2"));
    mesh.getFrameVertices().add(floats(frame0, 15));
    mesh.getFrameVertices().add(floats(frame1, 15));
    mesh.getFrameNormalIndices().add(shorts(0, 5));
    mesh.getFrameNormalIndices().add(shorts(1, 5));
    mesh.setNumTriangles(1);
    mesh.getTriangles().add(ints(vertices, 3));
    mesh.getTriangles().add(ints(texCoords, 3));
    mesh.getGlCmdIsStrip().add(TRUE);
    mesh.getGlCmdVertIndexStrip().add(ints(strip, 4));
    mesh.getGlCmdTexCoordsStrip().add(floats(zeros, 8));
    mesh.getGlCmdIsStrip().add(FALSE);
    mesh.getGlCmdVertIndexFan().add(ints(fan, 3));
    mesh.getGlCmdTexCoordsFan().add(floats(zeros, 6));
    mesh.setFrameTimeSeg(0.25f);
    mesh.setElapsedTimeSeg(0.125f);
}

static Md2ViewerSelection
command(int index)
{
    return Md2ViewerSelection(Md2ViewerSelectionKind::GL_COMMAND, index, -1,
                              String("md2.glCommands[") + String::valueOf(index) + "]",
                              String("Md2GlCommand"));
}

static void
expectVector(const Vector3Dd &actual, double x, double y, double z)
{
    EXPECT_NEAR(actual.x(), x, EPS);
    EXPECT_NEAR(actual.y(), y, EPS);
    EXPECT_NEAR(actual.z(), z, EPS);
}

static void
expectFloats(const ArrayList<float> &actual, const float *expected, int count)
{
    int i;

    EXPECT_EQ((long)count, actual.size());
    for ( i = 0; i < count && i < actual.size(); i++ ) {
        EXPECT_NEAR(actual.get(i), expected[i], EPS);
    }
}

TEST(Md2ViewerSelectionGeometryTest, given_aStrip_when_built_then_itsTrianglesAlternateTheirWinding)
{
    // 1. Arrange
    Md2Mesh mesh;
    static const float triangles[] = {1, 0, 0, 2, 0, 0, 1, 1, 0, 1, 1, 0, 2, 0, 0, 2, 1, 0};
    static const float firstEdge[] = {1, 0, 0, 2, 0, 0};
    static const char *const labels[] = {"0: v 0", "1: v 1", "2: v 2", "3: v 3"};
    ArrayList<float> edges;
    int i;
    initMesh(mesh);

    // Action
    Md2ViewerSelectionGeometry *geometry = Md2ViewerSelectionGeometry::build(&mesh, command(0));

    // Assert
    ASSERT_TRUE(geometry != NULL);
    expectFloats(geometry->getTriangles(), triangles, 18);
    EXPECT_EQ(2L * 18, geometry->getEdges().size());
    for ( i = 0; i < 6; i++ ) {
        edges.add(geometry->getEdges().get(i));
    }
    expectFloats(edges, firstEdge, 6);
    expectVector(geometry->getCenter(), 1.5, 0.5, 0);
    EXPECT_TRUE(geometry->hasNormal());
    expectVector(geometry->getNormal(), 0, 0, 1);
    EXPECT_STREQ("glCommand 0" SEPARATOR "triangle strip of 4 vertices",
                 geometry->getDescription().c_str());
    ASSERT_EQ(4L, geometry->getCorners().size());
    for ( i = 0; i < 4; i++ ) {
        EXPECT_STREQ(labels[i], geometry->getCorners().get(i).getText().c_str());
    }
    delete geometry;
}

TEST(Md2ViewerSelectionGeometryTest, given_aFanWoundClockwise_when_built_then_itFacesItsVertexNormals)
{
    // 1. Arrange
    Md2Mesh mesh;
    static const float triangles[] = {2, 0, 0, 2, 1, 0, 3, 0, 0};
    initMesh(mesh);

    // Action
    Md2ViewerSelectionGeometry::CommandList list = Md2ViewerSelectionGeometry::commandList(&mesh, 1);
    Md2ViewerSelectionGeometry *geometry = Md2ViewerSelectionGeometry::build(&mesh, command(1));

    // Assert
    EXPECT_FALSE(list.isStrip());
    EXPECT_EQ(0, list.getIndex());
    ASSERT_TRUE(geometry != NULL);
    expectFloats(geometry->getTriangles(), triangles, 9);
    expectVector(geometry->getCenter(), 7.0 / 3.0, 1.0 / 3.0, 0);
    EXPECT_TRUE(geometry->hasNormal());
    expectVector(geometry->getNormal(), 0, 0, 1);
    EXPECT_STREQ("glCommand 1" SEPARATOR "triangle fan of 3 vertices",
                 geometry->getDescription().c_str());
    delete geometry;
}

TEST(Md2ViewerSelectionGeometryTest, given_aTriangleWithACorner_when_built_then_itsLabelsNameItsIndices)
{
    // 1. Arrange
    Md2Mesh mesh;
    static const char *const labels[] = {
        "v 0" SEPARATOR "t 5", "v 1" SEPARATOR "t 6", "v 2" SEPARATOR "t 7"
    };
    int i;
    initMesh(mesh);
    Md2ViewerSelection selection(Md2ViewerSelectionKind::TRIANGLE, 0, 1,
                                 String("md2.triangles[0].vertexIndices.indices[1]"),
                                 String("uint16"));

    // Action
    Md2ViewerSelectionGeometry *geometry = Md2ViewerSelectionGeometry::build(&mesh, selection);

    // Assert
    ASSERT_TRUE(geometry != NULL);
    EXPECT_EQ(9L, geometry->getTriangles().size());
    EXPECT_STREQ("triangle 0" SEPARATOR "vertices 0, 1, 2" SEPARATOR "texture coordinates 5, 6, 7",
                 geometry->getDescription().c_str());
    ASSERT_EQ(3L, geometry->getCorners().size());
    for ( i = 0; i < 3; i++ ) {
        EXPECT_STREQ(labels[i], geometry->getCorners().get(i).getText().c_str());
        EXPECT_TRUE((i == 1 && geometry->getCorners().get(i).isEmphasized()) ||
                    (i != 1 && !geometry->getCorners().get(i).isEmphasized()));
    }
    expectVector(geometry->getCorners().get(1).getPosition(), 2, 0, 0);
    expectVector(geometry->getCenter(), 4.0 / 3.0, 1.0 / 3.0, 0);
    delete geometry;
}

TEST(Md2ViewerSelectionGeometryTest, given_aModelWithoutFrames_when_built_then_thereIsNoGeometry)
{
    // 1. Arrange
    Md2Mesh mesh;
    static const int strip[] = {0, 1, 2};
    mesh.getGlCmdIsStrip().add(TRUE);
    mesh.getGlCmdVertIndexStrip().add(ints(strip, 3));

    // Action
    Md2ViewerSelectionGeometry *geometry = Md2ViewerSelectionGeometry::build(&mesh, command(0));

    // Assert
    EXPECT_TRUE(geometry == NULL);
    delete geometry;
}

VITRAL_TEST_MAIN()
