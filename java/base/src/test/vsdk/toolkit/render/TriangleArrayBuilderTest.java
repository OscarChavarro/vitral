package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the vertex arrays of tessellated surfaces (the tests of the C++
`OpenGL4MeshBuilderTest`, over the arrays the adapters build their meshes
from).
*/
class TriangleArrayBuilderTest
{
    @Test
    void given_boundingBox_when_characteristicSize_then_isItsLongestAbsoluteSide()
    {
        // Action and assert
        assertThat(TriangleArrayBuilder.characteristicSize(null)).isEqualTo(1.0);
        assertThat(TriangleArrayBuilder.characteristicSize(
            new double[] {4, -2, 5, -2, 1, 7})).isEqualTo(6.0);
    }

    @Test
    void given_doubleSidedTriangle_when_builtTwice_then_backSidesReverseWindingEachTime()
    {
        // 1. Arrange
        TriangleArrayBuilder builder = new TriangleArrayBuilder(2, true);
        Vector3Dd n = new Vector3Dd(0, 0, 1);

        builder.addTriangle(new Vector3Dd(0, 0, 0), n, 0, 0,
                            new Vector3Dd(1, 0, 0), n, 1, 0,
                            new Vector3Dd(0, 1, 0), n, 0, 1);
        builder.setDoubleSided(true);

        // Action
        TriangleArrayBuilder.TriangleArrays first = builder.buildArrays();
        TriangleArrayBuilder.TriangleArrays second = builder.buildArrays();
        builder.setDoubleSided(false);
        TriangleArrayBuilder.TriangleArrays single = builder.buildArrays();

        // Assert
        assertThat(first.getVertexCount()).isEqualTo(6);
        assertThat(second.getVertexCount()).isEqualTo(6);
        assertThat(second.getFrontVertexCount()).isEqualTo(3);
        for ( int i = 0; i < 3; i++ ) {
            for ( int c = 0; c < 3; c++ ) {
                assertThat(first.getPositions()[(3 + i) * 3 + c])
                    .isEqualTo(first.getPositions()[(2 - i) * 3 + c]);
                assertThat(first.getNormals()[(3 + i) * 3 + c])
                    .isEqualTo(-first.getNormals()[(2 - i) * 3 + c]);
                assertThat(first.getTangents()[(3 + i) * 3 + c])
                    .isEqualTo(-first.getTangents()[(2 - i) * 3 + c]);
            }
        }
        assertThat(single.getVertexCount()).isEqualTo(3);
        assertThat(first.getCharacteristicSize()).isEqualTo(2.0);
    }

    @Test
    void given_frustumsAndDisks_when_built_then_haveTheExpectedTriangles()
    {
        // 1. Arrange
        TriangleArrayBuilder builder = new TriangleArrayBuilder(1, false);

        builder.addFrustum(0, 1, 0, 1, 4); // Degenerate profile
        builder.addFrustum(0, 1, 1, 0, 4); // Cone: one triangle per slice
        builder.addFrustum(0, 1, 1, 1, 4); // Cylinder: two per slice
        builder.addDisk(0, 0, 1, true, 4);
        builder.addDisk(0, 0, 1, false, 4);
        builder.addDisk(0, 0.5, 1, true, 4);
        builder.addDisk(0, 0.5, 1, false, 4);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays = builder.buildArrays();

        // Assert
        assertThat(arrays.getVertexCount()).isEqualTo(108);
        assertThat(arrays.getFrontVertexCount()).isEqualTo(arrays.getVertexCount());
        assertThat(arrays.getTangents()).isNull();
        assertThat(arrays.getBiNormals()).isNull();
        assertThat(arrays.getUvs()).hasSize(108 * 2);
    }

    @Test
    void given_disks_when_built_then_theWindingMatchesTheNormal()
    {
        for ( int ring = 0; ring < 2; ring++ ) {
            for ( int up = 0; up < 2; up++ ) {
                // 1. Arrange
                TriangleArrayBuilder builder = new TriangleArrayBuilder(1, true);

                builder.addDisk(2, ring == 1 ? 0.5 : 0, 1, up == 1, 8);

                // Action
                TriangleArrayBuilder.TriangleArrays arrays = builder.buildArrays();

                // Assert
                float[] p = arrays.getPositions();
                assertThat(arrays.getVertexCount()).isPositive();
                for ( int i = 0; i < arrays.getVertexCount(); i += 3 ) {
                    float ax = p[3 * (i + 1)] - p[3 * i];
                    float ay = p[3 * (i + 1) + 1] - p[3 * i + 1];
                    float bx = p[3 * (i + 2)] - p[3 * i];
                    float by = p[3 * (i + 2) + 1] - p[3 * i + 1];
                    assertThat((ax * by - ay * bx) * (up == 1 ? 1 : -1)).isPositive();
                    assertThat(arrays.getNormals()[3 * i + 2]).isEqualTo(up == 1 ? 1.0f : -1.0f);
                }
            }
        }
    }

    @Test
    void given_geometryAddedAfterABuild_when_builtAgain_then_onlyTheFrontSidesAreKept()
    {
        // 1. Arrange
        TriangleArrayBuilder builder = new TriangleArrayBuilder(1, true);

        builder.setDoubleSided(true);
        builder.addDisk(0, 0, 1, true, 4);

        // Action
        TriangleArrayBuilder.TriangleArrays first = builder.buildArrays();
        builder.addDisk(1, 0, 1, true, 4);
        TriangleArrayBuilder.TriangleArrays second = builder.buildArrays();

        // Assert
        assertThat(first.getFrontVertexCount()).isEqualTo(12);
        assertThat(first.getVertexCount()).isEqualTo(24);
        assertThat(second.getFrontVertexCount()).isEqualTo(24);
        assertThat(second.getVertexCount()).isEqualTo(48);
    }

    @Test
    void given_frustumWithItsApexBelow_when_built_then_hasNoDegenerateTriangles()
    {
        // 1. Arrange
        TriangleArrayBuilder builder = new TriangleArrayBuilder(1, true);

        builder.addFrustum(0, 0, 1, 1, 8);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays = builder.buildArrays();

        // Assert
        float[] q = arrays.getPositions();
        float[] m = arrays.getNormals();
        assertThat(arrays.getVertexCount()).isEqualTo(24);
        for ( int i = 0; i < arrays.getVertexCount(); i += 3 ) {
            Vector3Dd[] p = new Vector3Dd[3];
            for ( int k = 0; k < 3; k++ ) {
                p[k] = new Vector3Dd(q[3 * (i + k)], q[3 * (i + k) + 1], q[3 * (i + k) + 2]);
            }
            Vector3Dd cross = p[1].subtract(p[0]).crossProduct(p[2].subtract(p[0]));
            Vector3Dd normal = new Vector3Dd(m[3 * i], m[3 * i + 1], m[3 * i + 2]);
            assertThat(cross.dotProduct(cross)).isPositive();
            assertThat(cross.dotProduct(normal)).isPositive();
        }
    }

    @Test
    void given_profilesOfZeroArea_when_built_then_produceNoSurface()
    {
        // 1. Arrange
        TriangleArrayBuilder builder = new TriangleArrayBuilder(1, true);

        builder.addFrustum(0, 0, 1, 0, 8);
        builder.addDisk(0, 0, 0, true, 8);
        builder.addDisk(0, 0.5, 0.5, false, 8);

        // Action
        TriangleArrayBuilder.TriangleArrays arrays = builder.buildArrays();

        // Assert
        assertThat(arrays.getVertexCount()).isZero();
    }
}
