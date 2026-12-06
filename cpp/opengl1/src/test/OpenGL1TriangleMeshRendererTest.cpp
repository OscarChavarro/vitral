#include <memory>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.h"

namespace {

/// A new mesh (owned by the caller) with the arrays, which are released
OpenGL1MeshRenderer::Mesh* toMesh(TriangleArrayBuilder::TriangleArrays* arrays)
{
    OpenGL1MeshRenderer::Mesh* mesh = OpenGL1MeshBuilder::toMesh(arrays);
    delete arrays;
    return mesh;
}

void addTriangle(TriangleMesh& mesh)
{
    const double positions[] = {0, 0, 0, 2, 0, 0, 0, 1, 0};
    for (double value : positions) mesh.getVertexPositions().add(value);
    for (int i = 0; i < 3; ++i) mesh.getTriangleIndexes().add(i);
}
}

TEST(OpenGL1TriangleMeshRendererTest, EmptyPositionsOrIndicesReturnNull)
{
    TriangleMesh mesh;
    EXPECT_EQ(nullptr, toMesh(GeometryTessellator::tessellateTriangleMesh(
            &mesh, false, false)));
    mesh.getVertexPositions().add(0);
    EXPECT_EQ(nullptr, toMesh(GeometryTessellator::tessellateTriangleMesh(
            &mesh, false, false)));
    mesh.getVertexPositions().clear();
    mesh.getTriangleIndexes().add(0);
    EXPECT_EQ(nullptr, toMesh(GeometryTessellator::tessellateTriangleMesh(
            &mesh, false, false)));
}

TEST(OpenGL1TriangleMeshRendererTest, MissingAttributesUseDefaultsAndBackFacesReverse)
{
    TriangleMesh source;
    addTriangle(source);
    std::unique_ptr<OpenGL1MeshRenderer::Mesh> mesh(
        toMesh(GeometryTessellator::tessellateTriangleMesh(
            &source, true, false)));
    ASSERT_TRUE(mesh);
    EXPECT_EQ(6, mesh->vertexCount);
    EXPECT_EQ(3, mesh->frontVertexCount);
    EXPECT_DOUBLE_EQ(2, mesh->characteristicSize);
    for (int i = 0; i < 3; ++i) {
        EXPECT_FLOAT_EQ(1, mesh->normals.get(3 * i + 2));
        EXPECT_FLOAT_EQ(-1, mesh->normals.get(3 * (i + 3) + 2));
        EXPECT_FLOAT_EQ(0, mesh->uvs.get(2 * i));
        EXPECT_FLOAT_EQ(0, mesh->uvs.get(2 * i + 1));
        for (int c = 0; c < 3; ++c)
            EXPECT_FLOAT_EQ(mesh->positions.get(3 * (2 - i) + c),
                            mesh->positions.get(3 * (i + 3) + c));
    }
}

TEST(OpenGL1TriangleMeshRendererTest, CopiesAvailableNormalsAndTextureCoordinates)
{
    TriangleMesh source;
    addTriangle(source);
    const double normal[] = {0, 2, 0};
    const double uv[] = {0.25, 0.75};
    for (double value : normal) source.getVertexNormals().add(value);
    for (double value : uv) source.getVertexUvs().add(value);
    std::unique_ptr<OpenGL1MeshRenderer::Mesh> mesh(
        toMesh(GeometryTessellator::tessellateTriangleMesh(
            &source, false, false)));
    ASSERT_TRUE(mesh);
    ASSERT_EQ(3, mesh->vertexCount);
    EXPECT_FLOAT_EQ(1, mesh->normals.get(1));
    EXPECT_FLOAT_EQ(1, mesh->normals.get(5));
    EXPECT_FLOAT_EQ(0.25, mesh->uvs.get(0));
    EXPECT_FLOAT_EQ(0.75, mesh->uvs.get(1));
    EXPECT_FLOAT_EQ(0, mesh->uvs.get(2));
}
