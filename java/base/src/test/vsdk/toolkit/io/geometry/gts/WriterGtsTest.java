package vsdk.toolkit.io.geometry.gts;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;

import static org.assertj.core.api.Assertions.assertThat;

/**
A GTS file has the counts of vertices, edges and faces, the vertices, the
edges (two vertices each) and the faces (three edges each), counted from 1.
*/
class WriterGtsTest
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

    private static String write(SimpleScene scene) throws Exception
    {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        EnvironmentPersistence.exportEnvironmentGts(out, scene);
        return out.toString(StandardCharsets.UTF_8);
    }

    @Test
    void given_trianglesWithACommonEdge_when_writing_then_writesTheEdgeOnce()
        throws Exception
    {
        // 1. Arrange
        SimpleScene scene = scene(square(false));

        // Action
        String text = write(scene);

        // Assert
        assertThat(text).isEqualTo(
            "4 5 2 GtsSurface GtsFace GtsEdge GtsVertex\n" +
            "0.0 0.0 0.5\n1.0 0.0 0.5\n1.0 1.0 0.5\n0.0 1.0 0.5\n" +
            "1 2\n2 3\n3 1\n3 4\n4 1\n" +
            "1 2 3\n3 4 5\n");
    }

    @Test
    void given_geometriesOfSeveralKinds_when_writing_then_writesASurfaceForEachOneWithATriangleMesh()
        throws Exception
    {
        // 1. Arrange
        FunctionalExplicitSurface surface =
            new FunctionalExplicitSurface("x*y");
        SimpleScene scene = scene(square(false), new Sphere(1), surface);

        // Action
        String text = write(scene);

        // Assert
        String[] headers = text.lines()
            .filter(line -> line.contains("GtsSurface"))
            .toArray(String[]::new);
        assertThat(headers).hasSize(2);
        assertThat(headers[1]).startsWith(
            surface.getInternalTriangleMesh().getNumVertices() + " ");
    }
}
