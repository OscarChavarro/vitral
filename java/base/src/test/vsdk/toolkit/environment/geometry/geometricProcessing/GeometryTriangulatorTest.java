package vsdk.toolkit.environment.geometry.geometricProcessing;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.volume.Sphere;

import static org.assertj.core.api.Assertions.assertThat;

class GeometryTriangulatorTest
{
    @Test
    void given_meshes_when_exported_then_areNotCopied()
    {
        // 1. Arrange
        TriangleMeshGroup group = new TriangleMeshGroup();
        TriangleMesh mesh = new TriangleMesh();

        // Action
        TriangleMeshGroup fromGroup = GeometryTriangulator.exportToTriangleMeshGroup(group);
        TriangleMeshGroup fromMesh = GeometryTriangulator.exportToTriangleMeshGroup(mesh);

        // Assert
        assertThat(fromGroup).isSameAs(group);
        assertThat(fromMesh.getMeshes()).containsExactly(mesh);
    }

    @Test
    void given_aQuadMesh_when_exported_then_eachQuadGivesTwoTriangles()
    {
        // 1. Arrange
        QuadMesh quads = new QuadMesh();
        quads.initVertexPositionsArray(4);
        double[] square = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0 };
        System.arraycopy(square, 0, quads.getVertexPositions(), 0, square.length);
        quads.initQuadArrays(1);
        quads.setQuadAt(0, 0, 1, 2, 3);

        // Action
        TriangleMeshGroup group = GeometryTriangulator.exportToTriangleMeshGroup(quads);

        // Assert
        assertThat(group.getMeshes()).hasSize(1);
        assertThat(group.getMeshAt(0).getNumTriangles()).isEqualTo(2);
    }

    @Test
    void given_aFunctionalSurface_when_exported_then_itsInternalMeshIsUsed()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("x*y");

        // Action
        TriangleMeshGroup group = GeometryTriangulator.exportToTriangleMeshGroup(surface);

        // Assert
        assertThat(group.getMeshes()).containsExactly(surface.getInternalTriangleMesh());
    }

    @Test
    void given_geometriesWithoutTriangles_when_exported_then_returnsNull()
    {
        // Action
        TriangleMeshGroup fromNull = GeometryTriangulator.exportToTriangleMeshGroup(null);
        TriangleMeshGroup fromSphere =
            GeometryTriangulator.exportToTriangleMeshGroup(new Sphere(1));
        TriangleMeshGroup fromEmptyStrips =
            GeometryTriangulator.exportToTriangleMeshGroup(new TriangleStripMesh());

        // Assert
        assertThat(fromNull).isNull();
        assertThat(fromSphere).isNull();
        assertThat(fromEmptyStrips).isNull();
    }
}
