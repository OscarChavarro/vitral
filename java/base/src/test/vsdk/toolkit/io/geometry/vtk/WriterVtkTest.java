package vsdk.toolkit.io.geometry.vtk;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;

import static org.assertj.core.api.Assertions.assertThat;

/**
A VTK file has lines of text and, after each one that counts elements, their
numbers in big endian order; the positions are in thousandths of the unit.
*/
class WriterVtkTest
{
    /**
    Two triangles, 0 1 2 and 0 2 3, of the square of side 1 at the height 0.5:
    they share the edge between the vertices 0 and 2.
    */
    private static TriangleMesh square(boolean withNormals)
    {
        double[] corners = {0, 0, 0.5, 1, 0, 0.5, 1, 1, 0.5, 0, 1, 0.5};
        int[] indexes = {0, 1, 2, 0, 2, 3};
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(4);
        System.arraycopy(corners, 0, mesh.getVertexPositions(), 0, 12);
        if ( withNormals ) {
            mesh.initVertexNormalsArray();
            for ( int i = 0; i < 12; i++ ) {
                mesh.getVertexNormals()[i] = i % 3 == 2 ? 1 : 0;
            }
        }
        mesh.initTriangleArrays(2);
        System.arraycopy(indexes, 0, mesh.getTriangleIndexes(), 0, 6);
        return mesh;
    }

    private static SimpleScene scene(Geometry... geometries)
    {
        SimpleScene scene = new SimpleScene();
        for ( Geometry geometry : geometries ) {
            SimpleBody body = new SimpleBody();
            body.setGeometry(geometry);
            scene.getSimpleBodies().add(body);
        }
        return scene;
    }

    @Test
    void given_meshWithNormals_when_writing_then_writesPointsPolygonsAndNormals()
        throws Exception
    {
        // 1. Arrange
        float[] positions = {0, 0, 500, 1000, 0, 500, 1000, 1000, 500, 0, 1000, 500};
        long[] polygons = {3, 0, 1, 2, 3, 0, 2, 3};
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        // Action
        EnvironmentPersistence.exportEnvironmentVtk(out, scene(square(true)));

        // Assert
        FilePersistenceElement in = new FilePersistenceElement(
            new ByteArrayInputStream(out.toByteArray()));
        assertThat(in.readAsciiLine()).isEqualTo("# vtk DataFile Version 3.0");
        assertThat(in.readAsciiLine()).isEqualTo("vtk output");
        assertThat(in.readAsciiLine()).isEqualTo("BINARY");
        assertThat(in.readAsciiLine()).isEqualTo("DATASET POLYDATA");
        assertThat(in.readAsciiLine()).isEqualTo("POINTS 4 float");
        for ( float position : positions ) {
            assertThat(in.readFloat32BE()).isEqualTo(position);
        }
        assertThat(in.readAsciiLine()).isEmpty();
        assertThat(in.readAsciiLine()).isEqualTo("POLYGONS 2 8");
        for ( long index : polygons ) {
            assertThat(in.readUInt32BE()).isEqualTo(index);
        }
        assertThat(in.readAsciiLine()).isEmpty();
        assertThat(in.readAsciiLine()).isEqualTo("CELL_DATA 2");
        assertThat(in.readAsciiLine()).isEqualTo("POINT_DATA 4");
        assertThat(in.readAsciiLine()).isEqualTo("NORMALS Normals float");
        for ( int i = 0; i < 12; i++ ) {
            assertThat(in.readFloat32BE()).isEqualTo(i % 3 == 2 ? 1.0f : 0.0f);
        }
        assertThat(in.readAsciiLine()).isEmpty();
        assertThat(in.position()).isEqualTo(out.size());
    }

    @Test
    void given_severalGeometries_when_writing_then_writesOnlyTheFirstMesh()
        throws Exception
    {
        // 1. Arrange
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        ByteArrayOutputStream outAlone = new ByteArrayOutputStream();

        // Action
        EnvironmentPersistence.exportEnvironmentVtk(out, scene(new Sphere(1),
            square(false), new FunctionalExplicitSurface("x*y")));
        EnvironmentPersistence.exportEnvironmentVtk(outAlone,
            scene(square(false)));

        // Assert
        String text = out.toString(StandardCharsets.ISO_8859_1);
        assertThat(text).contains("POINTS 4 float").doesNotContain("NORMALS");
        assertThat(out.toByteArray()).isEqualTo(outAlone.toByteArray());
    }
}
