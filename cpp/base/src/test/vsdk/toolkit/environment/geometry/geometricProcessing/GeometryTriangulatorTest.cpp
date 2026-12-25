#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

static TriangleMesh buildNamedMesh(const char *name) {
    TriangleMesh mesh;
    mesh.setName(name);
    mesh.initVertexPositionsArray(3);
    mesh.initTriangleArrays(1);
    return mesh;
}

// In C++ the result is a copy, in the group given by the caller
TEST(GeometryTriangulatorTest, given_meshes_when_exported_then_theyReplaceTheContentsOfTheGroup) {
    // 1. Arrange
    TriangleMeshGroup group;
    group.addMesh(buildNamedMesh("first"));
    group.addMesh(buildNamedMesh("second"));
    TriangleMesh mesh = buildNamedMesh("single");
    TriangleMeshGroup fromGroup;
    TriangleMeshGroup fromMesh;
    fromMesh.addMesh(buildNamedMesh("old"));

    // Action
    const bool groupExported = GeometryTriangulator::exportToTriangleMeshGroup(&group, fromGroup);
    const bool meshExported = GeometryTriangulator::exportToTriangleMeshGroup(&mesh, fromMesh);

    // Assert
    EXPECT_TRUE(groupExported);
    ASSERT_EQ(2, fromGroup.getMeshes().size());
    EXPECT_STREQ("second", fromGroup.getMeshAt(1).getName().c_str());
    EXPECT_TRUE(meshExported);
    ASSERT_EQ(1, fromMesh.getMeshes().size());
    EXPECT_STREQ("single", fromMesh.getMeshAt(0).getName().c_str());
}

TEST(GeometryTriangulatorTest, given_aQuadMesh_when_exported_then_eachQuadGivesTwoTriangles) {
    // 1. Arrange
    static const double SQUARE[12] = {0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0};
    QuadMesh quads;
    quads.initVertexPositionsArray(4);
    for ( int i = 0; i < 12; i++ ) {
        quads.getVertexPositions().set(i, SQUARE[i]);
    }
    quads.initQuadArrays(1);
    quads.setQuadAt(0, 0, 1, 2, 3);
    TriangleMeshGroup group;

    // Action
    const bool exported = GeometryTriangulator::exportToTriangleMeshGroup(&quads, group);

    // Assert
    EXPECT_TRUE(exported);
    ASSERT_EQ(1, group.getMeshes().size());
    EXPECT_EQ(2, group.getMeshAt(0).getNumTriangles());
}

TEST(GeometryTriangulatorTest, given_aStripMesh_when_exported_then_itHasItsTriangles) {
    // 1. Arrange
    java::ArrayList<Vertex> vertexes;
    java::ArrayList<int> strip;
    for ( int i = 0; i < 5; i++ ) {
        vertexes.add(Vertex(i / 2, i % 2, 0));
        strip.add(i);
    }
    java::ArrayList<java::ArrayList<int> > indexes;
    indexes.add(strip);
    TriangleStripMesh strips;
    strips.setVertexes(vertexes);
    strips.setStrips(indexes);
    TriangleMeshGroup group;

    // Action
    const bool exported = GeometryTriangulator::exportToTriangleMeshGroup(&strips, group);

    // Assert
    EXPECT_TRUE(exported);
    ASSERT_EQ(1, group.getMeshes().size());
    EXPECT_EQ(3, group.getMeshAt(0).getNumTriangles());
}

TEST(GeometryTriangulatorTest, given_aFunctionalSurface_when_exported_then_itsInternalMeshIsUsed) {
    // 1. Arrange
    FunctionalExplicitSurface surface("x*y");
    TriangleMeshGroup group;

    // Action
    const bool exported = GeometryTriangulator::exportToTriangleMeshGroup(&surface, group);

    // Assert
    EXPECT_TRUE(exported);
    ASSERT_EQ(1, group.getMeshes().size());
    EXPECT_TRUE(group.getMeshAt(0).getVertexPositions().equals(
        surface.getInternalTriangleMesh()->getVertexPositions()));
}

TEST(GeometryTriangulatorTest, given_geometriesWithoutTriangles_when_exported_then_returnsNull) {
    // 1. Arrange
    Sphere sphere(1);
    TriangleStripMesh emptyStrips;
    TriangleMeshGroup group;

    // Action
    const bool fromNull = GeometryTriangulator::exportToTriangleMeshGroup(nullptr, group);
    const bool fromSphere = GeometryTriangulator::exportToTriangleMeshGroup(&sphere, group);
    const bool fromEmptyStrips = GeometryTriangulator::exportToTriangleMeshGroup(&emptyStrips, group);

    // Assert
    EXPECT_FALSE(fromNull);
    EXPECT_FALSE(fromSphere);
    EXPECT_FALSE(fromEmptyStrips);
}
