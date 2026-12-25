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

/**
Same cases as `java/base/src/test/vsdk/toolkit/io/geometry/gts/WriterGtsTest.java`:
a GTS file has the counts of vertices, edges and faces, the vertices, the
edges (two vertices each) and the faces (three edges each), counted from 1.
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

std::string write(SimpleScene& scene)
{
    java::ByteArrayOutputStream out;
    EnvironmentPersistence::exportEnvironmentGts(out, &scene);
    return std::string((const char*)out.toByteArray(), out.size());
}

}

TEST(WriterGtsTest, given_trianglesWithACommonEdge_when_writing_then_writesTheEdgeOnce)
{
    // 1. Arrange
    SimpleScene scene;
    addBodies(scene, {square(false)});

    // Action
    const std::string text = write(scene);

    // Assert
    EXPECT_EQ("4 5 2 GtsSurface GtsFace GtsEdge GtsVertex\n"
        "0.0 0.0 0.5\n1.0 0.0 0.5\n1.0 1.0 0.5\n0.0 1.0 0.5\n"
        "1 2\n2 3\n3 1\n3 4\n4 1\n"
        "1 2 3\n3 4 5\n", text);
}

TEST(WriterGtsTest, given_geometriesOfSeveralKinds_when_writing_then_writesASurfaceForEachOneWithATriangleMesh)
{
    // 1. Arrange
    FunctionalExplicitSurface* surface = new FunctionalExplicitSurface("x*y");
    SimpleScene scene;
    addBodies(scene, {square(false), new Sphere(1), surface});

    // Action
    const std::string text = write(scene);

    // Assert
    const size_t first = text.find("GtsSurface");
    const size_t second = text.find("GtsSurface", first + 1);
    ASSERT_NE(std::string::npos, second);
    EXPECT_EQ(std::string::npos, text.find("GtsSurface", second + 1));
    const std::string header = text.substr(text.rfind('\n', second) + 1);
    EXPECT_EQ(0u, header.find(std::to_string(surface->getInternalTriangleMesh()->getNumVertices()) + " "));
}
