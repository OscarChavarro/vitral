package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Vertex;

import static org.assertj.core.api.Assertions.assertThat;

class TriangleStripMeshTest
{
    /** Vertexes (0, 0), (0, 1), (1, 0), (1, 1), (2, 0)... of a strip on the plane z = -1. */
    private static Vertex[] buildVertexes(int n)
    {
        Vertex[] vertexes = new Vertex[n];
        for ( int i = 0; i < n; i++ ) {
            vertexes[i] = new Vertex(new Vector3Dd(i / 2, i % 2, -1));
        }
        return vertexes;
    }

    @Test
    void given_aStrip_when_exported_then_allTheTrianglesHaveTheOrientationOfTheFirst()
    {
        // 1. Arrange
        TriangleStripMesh mesh = new TriangleStripMesh();
        mesh.setVertexes(buildVertexes(6));
        mesh.setStrips(new int[][] { {0, 2, 1, 3}, null, {2, 4}, {2, 4, 3, 5} });

        // Action
        TriangleMesh exported = mesh.exportToTriangleMesh();
        exported.calculateNormals();

        // Assert
        assertThat(exported.getTriangleIndexes())
            .containsExactly(0, 2, 1, 1, 2, 3, 2, 4, 3, 3, 4, 5);
        for ( int i = 0; i < 4; i++ ) {
            assertThat(exported.getTriangleNormals()[3*i+2]).isEqualTo(1.0);
        }
    }

    @Test
    void given_aStripWithRepeatedVertexes_when_exported_then_theJoinsAreSkipped()
    {
        // 1. Arrange
        TriangleStripMesh mesh = new TriangleStripMesh();
        mesh.setVertexes(buildVertexes(6));
        mesh.setStrips(new int[][] { {0, 2, 1, 1, 3, 3, 2, 4} });

        // Action
        TriangleMesh exported = mesh.exportToTriangleMesh();

        // Assert
        assertThat(exported.getTriangleIndexes()).containsExactly(0, 2, 1, 2, 3, 4);
    }

    @Test
    void given_noVertexesOrStrips_when_exported_then_thereIsNoMesh()
    {
        // 1. Arrange
        TriangleStripMesh empty = new TriangleStripMesh();
        TriangleStripMesh withoutStrips = new TriangleStripMesh();
        withoutStrips.setVertexes(buildVertexes(3));

        // Action
        TriangleMesh exportedEmpty = empty.exportToTriangleMesh();
        TriangleMesh exportedWithoutStrips = withoutStrips.exportToTriangleMesh();

        // Assert
        assertThat(exportedEmpty).isNull();
        assertThat(exportedWithoutStrips).isNull();
    }

    @Test
    void given_vertexes_when_askingTheBox_then_itContainsThem()
    {
        // 1. Arrange
        TriangleStripMesh mesh = new TriangleStripMesh();
        Vertex[] vertexes = buildVertexes(6);
        mesh.setVertexes(vertexes);
        mesh.setStrips(new int[][] { {0, 1, 2} });

        // Action
        double[] minMax = mesh.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(0, 0, -1, 2, 1, -1);
        assertThat(mesh.getVertexes()).isSameAs(vertexes);
        assertThat(mesh.getVertexAt(3)).isSameAs(vertexes[3]);
        assertThat(mesh.getStrips()).hasDimensions(1, 3);
    }
}
