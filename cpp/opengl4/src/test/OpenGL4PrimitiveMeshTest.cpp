#include <cmath>
#include <memory>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.h"

namespace {

/// A new mesh (owned by the caller) with the arrays, which are released
OpenGL4MeshRenderer::Mesh* toMesh(TriangleArrayBuilder::TriangleArrays* arrays)
{
    OpenGL4MeshRenderer::Mesh* mesh = OpenGL4MeshBuilder::toMesh(arrays);
    delete arrays;
    return mesh;
}

Vector3Dd point(const java::ArrayList<float>& data, int index)
{
    return Vector3Dd(data.get(3 * index), data.get(3 * index + 1), data.get(3 * index + 2));
}

void checkClosedMesh(OpenGL4MeshRenderer::Mesh* mesh, double expectedVolume)
{
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> owned(mesh);
    ASSERT_NE(nullptr, mesh);
    ASSERT_GT(mesh->vertexCount, 0);
    ASSERT_EQ(0, mesh->vertexCount % 3);
    ASSERT_EQ(mesh->vertexCount * 3, mesh->positions.size());
    ASSERT_EQ(mesh->positions.size(), mesh->normals.size());
    double signedVolume = 0;
    for (int i = 0; i < mesh->vertexCount; i += 3) {
        const Vector3Dd a = point(mesh->positions, i);
        const Vector3Dd b = point(mesh->positions, i + 1);
        const Vector3Dd c = point(mesh->positions, i + 2);
        Vector3Dd cross = b.subtract(a).crossProduct(c.subtract(a));
        EXPECT_GT(cross.lengthSquared(), 1e-15);
        EXPECT_GT(cross.dotProduct(point(mesh->normals, i)), 0);
        signedVolume += a.dotProduct(b.crossProduct(c)) / 6;
        for (int k = 0; k < 3; ++k)
            EXPECT_NEAR(1, point(mesh->normals, i + k).length(), 1e-6);
    }
    // Tessellated circles have less area than their analytic counterparts.
    EXPECT_NEAR(expectedVolume, signedVolume, expectedVolume * 0.03);
}
}

TEST(OpenGL4PrimitiveMeshTest, BoxRespectsOffsetBoundsAndVolume)
{
    Box box(Vector3Dd(2, 3, 4), Vector3Dd(4, 7, 10));
    std::unique_ptr<OpenGL4MeshRenderer::Mesh> mesh(toMesh(GeometryTessellator::tessellateBox(&box, true)));
    ASSERT_TRUE(mesh);
    ASSERT_EQ(36, mesh->vertexCount);
    double minimum[3] = {INFINITY, INFINITY, INFINITY};
    double maximum[3] = {-INFINITY, -INFINITY, -INFINITY};
    for (int i = 0; i < mesh->vertexCount; ++i) {
        for (int c = 0; c < 3; ++c) {
            double value = mesh->positions.get(3 * i + c);
            minimum[c] = std::fmin(minimum[c], value);
            maximum[c] = std::fmax(maximum[c], value);
        }
    }
    EXPECT_DOUBLE_EQ(2, minimum[0]); EXPECT_DOUBLE_EQ(3, minimum[1]); EXPECT_DOUBLE_EQ(4, minimum[2]);
    EXPECT_DOUBLE_EQ(4, maximum[0]); EXPECT_DOUBLE_EQ(7, maximum[1]); EXPECT_DOUBLE_EQ(10, maximum[2]);
    checkClosedMesh(mesh.release(), 48);
}

TEST(OpenGL4PrimitiveMeshTest, BoxCacheKeyDistinguishesLocationAndDimensions)
{
    Box centered(2, 4, 6), same(2, 4, 6), shifted(Vector3Dd(2, 3, 4), Vector3Dd(4, 7, 10));
    EXPECT_TRUE(GeometryTessellator::boxMeshKey(&centered).equals(GeometryTessellator::boxMeshKey(&same)));
    EXPECT_FALSE(GeometryTessellator::boxMeshKey(&centered).equals(GeometryTessellator::boxMeshKey(&shifted)));
    same.setSizeX(3);
    EXPECT_FALSE(GeometryTessellator::boxMeshKey(&centered).equals(GeometryTessellator::boxMeshKey(&same)));
}

TEST(OpenGL4PrimitiveMeshTest, ConesAndInvertedConesHaveOutwardNondegenerateFaces)
{
    for (bool inverted : {false, true}) {
        Cone cone(inverted ? 0 : 1, inverted ? 1 : 0, 2);
        checkClosedMesh(toMesh(GeometryTessellator::tessellateCone(&cone, true)), 2 * M_PI / 3);
    }
    Cone frustum(1, 0.5, 2);
    checkClosedMesh(toMesh(GeometryTessellator::tessellateCone(&frustum, true)), 2 * M_PI * 1.75 / 3);
}

TEST(OpenGL4PrimitiveMeshTest, HollowAndSolidTubesHaveCorrectSignedVolume)
{
    for (double inner : {0.0, 0.5}) {
        Tube tube(inner, 1, 2);
        checkClosedMesh(toMesh(GeometryTessellator::tessellateTube(&tube, true)), 2 * M_PI * (1 - inner * inner));
    }
}

TEST(OpenGL4PrimitiveMeshTest, TorusHasOutwardFacesAndExpectedVolume)
{
    Torus torus(2, 0.5);
    checkClosedMesh(toMesh(GeometryTessellator::tessellateTorus(&torus,
        GeometryTessellator::TORUS_MAJOR_SEGMENTS,
        GeometryTessellator::TORUS_MINOR_SEGMENTS, true)), M_PI * M_PI);
}

TEST(OpenGL4PrimitiveMeshTest, ArrowHasOutwardFacesAndExpectedVolume)
{
    Arrow arrow(2, 1, 0.2, 0.5);
    checkClosedMesh(toMesh(GeometryTessellator::tessellateArrow(&arrow,
        GeometryTessellator::SLICES, true)), M_PI * (0.08 + 0.25 / 3));
}
