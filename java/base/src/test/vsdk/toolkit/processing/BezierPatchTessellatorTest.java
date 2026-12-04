package vsdk.toolkit.processing;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.BezierPatchSubdivision;
import vsdk.toolkit.environment.geometry.surface.SubdividedBezierPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/processing/BezierPatchTessellatorTest.cpp`;
each test method has the name of its cpp test.
*/
class BezierPatchTessellatorTest
{
    // The patch mesh samples the Bezier surface and faces its u x v side.
    @Test
    void VerticesLieOnTheBezierSurface()
    {
        // 1. Arrange
        Vector3Dd[][] net = new Vector3Dd[4][4];
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                net[i][j] = new Vector3Dd(i, j, (i == 1 || i == 2) && (j == 1 || j == 2) ? 0.6 : 0.2*i);
            }
        }
        SubdividedBezierPatch patch = new SubdividedBezierPatch(BezierPatchSubdivision.UniformGrid, 4, 4, 0.0, net);

        // Action
        TriangleMesh mesh = BezierPatchTessellator.tessellate(patch, 6, 9);

        // Assert
        final double[] uvs = mesh.getVertexUvs();
        assertThat(mesh).isNotNull();
        expectEq(7*10, mesh.getNumVertices());
        expectEq(2*6*9, mesh.getNumTriangles());
        for (int v = 0; v < mesh.getNumVertices(); v++) {
            final Vector3Dd expected = patch.evaluate(uvs[v*2], uvs[v*2 + 1]);
            expectLt(TessellationMeshCheck.vertex(mesh, v).subtract(expected).length(), 1e-12);
        }

        final double[] faceNormals = mesh.getTriangleNormals();
        final int[] indices = mesh.getTriangleIndexes();

        for (int t = 0; t < mesh.getNumTriangles(); t++) {
            // 1. Arrange
            double u = 0, v = 0;
            for (int k = 0; k < 3; k++) {
                u += uvs[indices[t*3 + k]*2]/3.0;
                v += uvs[indices[t*3 + k]*2 + 1]/3.0;
            }
            final Vector3Dd n = new Vector3Dd(faceNormals[t*3], faceNormals[t*3 + 1], faceNormals[t*3 + 2]);

            // Action
            final Vector3Dd surfaceNormal = BezierPatchTessellator.surfaceNormal(patch, u, v);

            // Assert
            expectGt(n.dotProduct(surfaceNormal), 0.9, "" + t);
        }

        // Action
        // The vertex normals are S_u x S_v, here +z at the center of the flat-sided net.
        final Vector3Dd center = BezierPatchTessellator.surfaceNormal(patch, 0.5, 0.5);
        final TriangleMesh firstMesh = BezierPatchTessellator.tessellate(patch, 0, 3);
        final TriangleMesh secondMesh =
            BezierPatchTessellator.tessellate(patch, 3, BezierPatchTessellator.MAXIMUM_STEPS + 1);

        // Assert
        expectGt(center.z(), 0.9);
        assertThat(firstMesh).isNull();
        assertThat(secondMesh).isNull();
    }
}
