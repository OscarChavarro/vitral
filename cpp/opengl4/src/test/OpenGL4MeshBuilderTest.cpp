#include <memory>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.h"

TEST(OpenGL4MeshBuilderTest, CharacteristicSizeUsesLongestAbsoluteSide)
{
    EXPECT_DOUBLE_EQ(1.0, OpenGL4MeshBuilder::characteristicSize(nullptr));
    const double bounds[] = {4, -2, 5, -2, 1, 7};
    EXPECT_DOUBLE_EQ(6.0, OpenGL4MeshBuilder::characteristicSize(bounds));
}

TEST(OpenGL4MeshBuilderTest, DoubleSidedBuildIsRepeatableAndReversesWinding)
{
    OpenGL4MeshBuilder builder(2);
    const Vector3Dd n(0, 0, 1);
    builder.addTriangle(Vector3Dd(0, 0, 0), n, 0, 0,
                        Vector3Dd(1, 0, 0), n, 1, 0,
                        Vector3Dd(0, 1, 0), n, 0, 1);
    builder.setDoubleSided(true);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> first(builder.build());
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> second(builder.build());
    ASSERT_EQ(6, first->vertexCount);
    ASSERT_EQ(6, second->vertexCount);
    EXPECT_EQ(3, second->frontVertexCount);
    for (int i = 0; i < 3; ++i) {
        for (int c = 0; c < 3; ++c) {
            EXPECT_FLOAT_EQ(first->positions.get((2 - i) * 3 + c),
                            first->positions.get((3 + i) * 3 + c));
            EXPECT_FLOAT_EQ(-first->normals.get((2 - i) * 3 + c),
                            first->normals.get((3 + i) * 3 + c));
        }
    }
    builder.setDoubleSided(false);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> single(builder.build());
    EXPECT_EQ(3, single->vertexCount);
}

TEST(OpenGL4MeshBuilderTest, FrustumsAndDisksGenerateExpectedTriangles)
{
    OpenGL4MeshBuilder builder(1);
    builder.addFrustum(0, 1, 0, 1, 4); // Degenerate profile.
    builder.addFrustum(0, 1, 1, 0, 4); // Cone: one triangle per slice.
    builder.addFrustum(0, 1, 1, 1, 4); // Cylinder: two per slice.
    builder.addDisk(0, 0, 1, true, 4);
    builder.addDisk(0, 0, 1, false, 4);
    builder.addDisk(0, 0.5, 1, true, 4);
    builder.addDisk(0, 0.5, 1, false, 4);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> mesh(builder.build());
    EXPECT_EQ(108, mesh->vertexCount);
    EXPECT_EQ(mesh->vertexCount, mesh->frontVertexCount);
}

TEST(OpenGL4MeshBuilderTest, DiskWindingMatchesItsNormal)
{
    for (int ring = 0; ring < 2; ++ring) {
        for (int up = 0; up < 2; ++up) {
            OpenGL4MeshBuilder builder(1);
            builder.addDisk(2, ring ? 0.5 : 0, 1, up != 0, 8);
            std::unique_ptr<OpenGL4MeshRenderer::Mesh> mesh(builder.build());
            ASSERT_GT(mesh->vertexCount, 0);
            for (int i = 0; i < mesh->vertexCount; i += 3) {
                const float ax = mesh->positions.get(3 * (i + 1)) - mesh->positions.get(3 * i);
                const float ay = mesh->positions.get(3 * (i + 1) + 1) - mesh->positions.get(3 * i + 1);
                const float bx = mesh->positions.get(3 * (i + 2)) - mesh->positions.get(3 * i);
                const float by = mesh->positions.get(3 * (i + 2) + 1) - mesh->positions.get(3 * i + 1);
                EXPECT_GT((ax * by - ay * bx) * (up ? 1 : -1), 0);
                EXPECT_FLOAT_EQ(up ? 1 : -1, mesh->normals.get(3 * i + 2));
            }
        }
    }
}

TEST(OpenGL4MeshBuilderTest, AddingGeometryAfterBuildKeepsOnlyOriginalFrontFaces)
{
    OpenGL4MeshBuilder builder(1);
    builder.setDoubleSided(true);
    builder.addDisk(0, 0, 1, true, 4);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> first(builder.build());
    builder.addDisk(1, 0, 1, true, 4);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> second(builder.build());
    EXPECT_EQ(12, first->frontVertexCount);
    EXPECT_EQ(24, first->vertexCount);
    EXPECT_EQ(24, second->frontVertexCount);
    EXPECT_EQ(48, second->vertexCount);
}

TEST(OpenGL4MeshBuilderTest, FrustumWithLowerApexHasNoDegenerateTriangles)
{
    OpenGL4MeshBuilder builder(1);
    builder.addFrustum(0, 0, 1, 1, 8);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> mesh(builder.build());
    ASSERT_EQ(24, mesh->vertexCount);
    for (int i = 0; i < mesh->vertexCount; i += 3) {
        Vector3Dd p[3];
        for (int k = 0; k < 3; ++k)
            p[k] = Vector3Dd(mesh->positions.get(3 * (i + k)),
                            mesh->positions.get(3 * (i + k) + 1),
                            mesh->positions.get(3 * (i + k) + 2));
        Vector3Dd cross = p[1].subtract(p[0]).crossProduct(p[2].subtract(p[0]));
        Vector3Dd normal(mesh->normals.get(3 * i), mesh->normals.get(3 * i + 1), mesh->normals.get(3 * i + 2));
        EXPECT_GT(cross.dotProduct(cross), 0);
        EXPECT_GT(cross.dotProduct(normal), 0);
    }
}

TEST(OpenGL4MeshBuilderTest, ZeroAreaProfilesProduceNoSurface)
{
    OpenGL4MeshBuilder builder(1);
    builder.addFrustum(0, 0, 1, 0, 8);
    builder.addDisk(0, 0, 0, true, 8);
    builder.addDisk(0, 0.5, 0.5, false, 8);
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> mesh(builder.build());
    EXPECT_EQ(0, mesh->vertexCount);
}
