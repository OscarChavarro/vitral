#include <initializer_list>
#include <string>

#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "java/io/ByteArrayInputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

/**
Same cases as `java/base/src/test/vsdk/toolkit/io/geometry/vtk/WriterVtkTest.java`:
a VTK file has lines of text and, after each one that counts elements, their
numbers in big endian order; the positions are in thousandths of the unit.
*/
namespace {

/**
Two triangles, 0 1 2 and 0 2 3, of the square of side 1 at the height 0.5:
they share the edge between the vertices 0 and 2.
*/
TriangleMesh* square(bool withNormals)
{
    const double corners[12] = {0, 0, 0.5, 1, 0, 0.5, 1, 1, 0.5, 0, 1, 0.5};
    const int indexes[6] = {0, 1, 2, 0, 2, 3};
    TriangleMesh* mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(4);
    for ( int i = 0; i < 12; i++ ) {
        mesh->getVertexPositions().set(i, corners[i]);
    }
    if ( withNormals ) {
        mesh->initVertexNormalsArray();
        for ( int i = 0; i < 12; i++ ) {
            mesh->getVertexNormals().set(i, i % 3 == 2 ? 1 : 0);
        }
    }
    mesh->initTriangleArrays(2);
    for ( int i = 0; i < 6; i++ ) {
        mesh->getTriangleIndexes().set(i, indexes[i]);
    }
    return mesh;
}

/** A scene that owns a body for each geometry. */
void addBodies(SimpleScene& scene, std::initializer_list<Geometry*> geometries)
{
    for ( Geometry* geometry : geometries ) {
        SimpleBody* body = new SimpleBody();
        body->setGeometry(geometry);
        scene.getSimpleBodies().add(body);
    }
}

std::string line(java::InputStream& in)
{
    java::String text;
    EXPECT_EQ(PERSISTENCE_OK, FilePersistenceElement::readAsciiLineChecked(in, &text));
    return text.c_str();
}

}

TEST(WriterVtkTest, given_meshWithNormals_when_writing_then_writesPointsPolygonsAndNormals)
{
    // 1. Arrange
    const float positions[12] = {0, 0, 500, 1000, 0, 500, 1000, 1000, 500, 0, 1000, 500};
    const long polygons[8] = {3, 0, 1, 2, 3, 0, 2, 3};
    SimpleScene scene;
    addBodies(scene, {square(true)});
    java::ByteArrayOutputStream out;

    // Action
    EnvironmentPersistence::exportEnvironmentVtk(out, &scene);

    // Assert
    java::ByteArrayInputStream in(out.toByteArray(), out.size());
    EXPECT_EQ("# vtk DataFile Version 3.0", line(in));
    EXPECT_EQ("vtk output", line(in));
    EXPECT_EQ("BINARY", line(in));
    EXPECT_EQ("DATASET POLYDATA", line(in));
    EXPECT_EQ("POINTS 4 float", line(in));
    for ( float position : positions ) {
        EXPECT_EQ(position, FilePersistenceElement::readFloatBE(in));
    }
    EXPECT_EQ("", line(in));
    EXPECT_EQ("POLYGONS 2 8", line(in));
    for ( long index : polygons ) {
        EXPECT_EQ(index, FilePersistenceElement::readLongBE(in));
    }
    EXPECT_EQ("", line(in));
    EXPECT_EQ("CELL_DATA 2", line(in));
    EXPECT_EQ("POINT_DATA 4", line(in));
    EXPECT_EQ("NORMALS Normals float", line(in));
    for ( int i = 0; i < 12; i++ ) {
        EXPECT_EQ(i % 3 == 2 ? 1.0F : 0.0F, FilePersistenceElement::readFloatBE(in));
    }
    EXPECT_EQ("", line(in));
    EXPECT_EQ(-1, in.read());
}

TEST(WriterVtkTest, given_severalGeometries_when_writing_then_writesOnlyTheFirstMesh)
{
    // 1. Arrange
    SimpleScene scene;
    addBodies(scene, {new Sphere(1), square(false), new FunctionalExplicitSurface("x*y")});
    SimpleScene alone;
    addBodies(alone, {square(false)});
    java::ByteArrayOutputStream out;
    java::ByteArrayOutputStream outAlone;

    // Action
    EnvironmentPersistence::exportEnvironmentVtk(out, &scene);
    EnvironmentPersistence::exportEnvironmentVtk(outAlone, &alone);

    // Assert
    const std::string text((const char*)out.toByteArray(), out.size());
    EXPECT_NE(std::string::npos, text.find("POINTS 4 float"));
    EXPECT_EQ(std::string::npos, text.find("NORMALS"));
    EXPECT_EQ(std::string((const char*)outAlone.toByteArray(), outAlone.size()), text);
}
