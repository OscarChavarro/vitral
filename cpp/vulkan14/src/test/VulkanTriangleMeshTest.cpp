#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"

/** A wavy square of `side` x `side` cells, with normals and coordinates */
static TriangleMesh
createWaves(int side, double height, bool isSmooth)
{
    java::ArrayList<double> positions;
    java::ArrayList<double> normals;
    java::ArrayList<double> uvs;
    java::ArrayList<int> indices;
    for (int i = 0; i <= side; i++) {
        for (int j = 0; j <= side; j++) {
            const double x = 2.0 * i / side - 1.0;
            const double y = 2.0 * j / side - 1.0;
            positions.add(x);
            positions.add(y);
            positions.add(height + 0.3 * std::sin(4.0 * x) * std::cos(3.0 * y));
            const Vector3Dd n = Vector3Dd(-1.2 * std::cos(4.0 * x) * std::cos(3.0 * y),
                0.9 * std::sin(4.0 * x) * std::sin(3.0 * y), 1.0).normalized();
            normals.add(n.x());
            normals.add(n.y());
            normals.add(n.z());
            uvs.add(static_cast<double>(i) / side);
            uvs.add(static_cast<double>(j) / side);
        }
    }
    for (int i = 0; i < side; i++) {
        for (int j = 0; j < side; j++) {
            const int a = i * (side + 1) + j;
            const int b = a + side + 1;
            const int cell[6] = {a, b, b + 1, a, b + 1, a + 1};
            for (int k = 0; k < 6; k++) {
                indices.add(cell[k]);
            }
        }
    }
    TriangleMesh mesh;
    mesh.initVertexPositionsArray((side + 1) * (side + 1));
    mesh.getVertexPositions() = positions;
    mesh.initTriangleArrays(2 * side * side);
    mesh.getTriangleIndexes() = indices;
    mesh.calculateNormals();
    if (isSmooth) {
        mesh.getVertexNormals() = normals;
        mesh.getVertexUvs() = uvs;
    }
    return mesh;
}

TEST(VulkanTriangleMeshTest, FlatAndSmoothMeshes)
{
    GeometryDifference::check("Smooth mesh", new TriangleMesh(createWaves(40, 0.0, true)),
        GeometryDifference::SURFACE);
    GeometryDifference::check("Flat mesh", new TriangleMesh(createWaves(12, 0.0, false)),
        GeometryDifference::SURFACE);
}

TEST(VulkanTriangleMeshTest, GroupOfMeshes)
{
    TriangleMeshGroup *group = new TriangleMeshGroup();
    group->addMesh(createWaves(10, 0.0, true));
    group->addMesh(createWaves(20, 0.4, false));
    GeometryDifference::check("Group of meshes", group, GeometryDifference::SURFACE);
}
