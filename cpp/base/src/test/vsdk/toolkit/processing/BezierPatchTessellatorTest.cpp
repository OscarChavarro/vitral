#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/processing/BezierPatchTessellator.h"
#include "vsdk/toolkit/processing/TessellationMeshCheck.h"

// The patch mesh samples the Bezier surface and faces its u x v side.
TEST(BezierPatchTessellatorTest, VerticesLieOnTheBezierSurface) {
    // 1. Arrange
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            net[i][j] = Vector3Dd(i, j, (i == 1 || i == 2) && (j == 1 || j == 2) ? 0.6 : 0.2*i);
        }
    }
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    // The vertex normals are S_u x S_v, here +z at the center of the flat-sided net.
    const Vector3Dd center = BezierPatchTessellator::surfaceNormal(patch, 0.5, 0.5);

    // Action
    TriangleMesh* mesh = BezierPatchTessellator::tessellate(patch, 6, 9);

    // Assert
    ASSERT_NE(nullptr, mesh);
    EXPECT_EQ(7*10, mesh->getNumVertices());
    EXPECT_EQ(2*6*9, mesh->getNumTriangles());

    // Action / Assert
    const java::ArrayList<double>& uvs = mesh->getVertexUvs();
    const java::ArrayList<double>& faceNormals = mesh->getTriangleNormals();
    const java::ArrayList<int>& indices = mesh->getTriangleIndexes();
    for (int v = 0; v < mesh->getNumVertices(); v++) {
        const Vector3Dd expected = patch.evaluate(uvs.get(v*2), uvs.get(v*2 + 1));
        EXPECT_LT(TessellationMeshCheck::vertex(*mesh, v).subtract(expected).length(), 1e-12);
    }
    for (int t = 0; t < mesh->getNumTriangles(); t++) {
        double u = 0, v = 0;
        for (int k = 0; k < 3; k++) {
            u += uvs.get(indices.get(t*3 + k)*2)/3.0;
            v += uvs.get(indices.get(t*3 + k)*2 + 1)/3.0;
        }
        const Vector3Dd n(faceNormals.get(t*3), faceNormals.get(t*3 + 1), faceNormals.get(t*3 + 2));
        EXPECT_GT(n.dotProduct(BezierPatchTessellator::surfaceNormal(patch, u, v)), 0.9) << t;
    }

    // Assert
    EXPECT_GT(center.z(), 0.9);
    delete mesh;

    // Action
    TriangleMesh* tessellated1 = BezierPatchTessellator::tessellate(patch, 0, 3);
    TriangleMesh* tessellated2 =
        BezierPatchTessellator::tessellate(patch, 3, BezierPatchTessellator::MAXIMUM_STEPS + 1);

    // Assert
    EXPECT_EQ(nullptr, tessellated1);
    EXPECT_EQ(nullptr, tessellated2);
}

TEST(BezierPatchTessellatorTest, given_aPatch_when_tessellatedInQuads_then_itsCellsFollowTheParameters) {
    // 1. Arrange
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            net[i][j] = Vector3Dd(i, j, 0.2*i*j);
        }
    }
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    static const int FIRST[4] = {0, 4, 5, 1};
    static const int LAST[4] = {6, 10, 11, 7};

    // Action
    QuadMesh* mesh = BezierPatchTessellator::tessellateQuads(patch, 2, 3);

    // Assert
    ASSERT_NE(nullptr, mesh);
    ASSERT_EQ(3*4, mesh->getNumVertices());
    ASSERT_EQ(2*3, mesh->getNumQuads());
    const java::ArrayList<double>& p = mesh->getVertexPositions();
    for (int i = 0; i <= 2; i++) {
        for (int j = 0; j <= 3; j++) {
            const int v = 3*(i*4 + j);
            const Vector3Dd expected = patch.evaluate(i/2.0, j/3.0);
            EXPECT_EQ(expected, Vector3Dd(p.get(v), p.get(v + 1), p.get(v + 2)));
        }
    }
    // First and last cells: along +u and then along +v
    for (int k = 0; k < 4; k++) {
        EXPECT_EQ(FIRST[k], mesh->getQuadIndices().get(k));
        EXPECT_EQ(LAST[k], mesh->getQuadIndices().get(20 + k));
    }
    delete mesh;
}

TEST(BezierPatchTessellatorTest, given_stepsOutOfRange_when_tessellated_then_returnsNull) {
    // 1. Arrange
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            net[i][j] = Vector3Dd(i, j, 0);
        }
    }
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    const int over = BezierPatchTessellator::MAXIMUM_STEPS + 1;
    const int wrongSteps[4][2] = {{0, 1}, {1, 0}, {over, 1}, {1, over}};

    for (int k = 0; k < 4; k++) {
        // Action
        TriangleMesh* triangles = BezierPatchTessellator::tessellate(patch, wrongSteps[k][0], wrongSteps[k][1]);
        QuadMesh* quads = BezierPatchTessellator::tessellateQuads(patch, wrongSteps[k][0], wrongSteps[k][1]);

        // Assert
        EXPECT_EQ(nullptr, triangles);
        EXPECT_EQ(nullptr, quads);
    }
}

TEST(BezierPatchTessellatorTest,
    given_aPatchWithACollapsedEdge_when_tessellated_then_theNormalsThereAreTheOnesOfItsTriangles) {
    // 1. Arrange
    // All the points of the edge u = 0 are the apex, where S_v vanishes
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            net[i][j] = Vector3Dd(i, i*(j - 1.5), 0);
        }
    }
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);

    // Action
    const Vector3Dd atTheApex = BezierPatchTessellator::surfaceNormal(patch, 0, 0.5);
    TriangleMesh* mesh = BezierPatchTessellator::tessellate(patch, 2, 2);

    // Assert
    EXPECT_EQ(0, atTheApex.length());
    ASSERT_NE(nullptr, mesh);
    const java::ArrayList<double>& normals = mesh->getVertexNormals();
    for (int v = 0; v < mesh->getNumVertices(); v++) {
        // The last vertex of the collapsed edge only has a triangle without area
        if (v == 2) continue;
        const Vector3Dd n(normals.get(3*v), normals.get(3*v + 1), normals.get(3*v + 2));
        EXPECT_LT(n.subtract(Vector3Dd(0, 0, 1)).length(), 1e-12) << v;
    }
    delete mesh;
}

TEST(BezierPatchTessellatorTest, given_aPatchCollapsedToAPoint_when_tessellated_then_itsNormalsStayZero) {
    // 1. Arrange
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            net[i][j] = Vector3Dd(1, 2, 3);
        }
    }
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);

    // Action
    TriangleMesh* mesh = BezierPatchTessellator::tessellate(patch, 1, 1);

    // Assert
    ASSERT_NE(nullptr, mesh);
    for (int i = 0; i < mesh->getVertexNormals().size(); i++) {
        EXPECT_EQ(0.0, mesh->getVertexNormals().get(i));
    }
    for (int i = 0; i < mesh->getTriangleNormals().size(); i++) {
        EXPECT_EQ(0.0, mesh->getTriangleNormals().get(i));
    }
    delete mesh;
}
