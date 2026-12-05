package vsdk.toolkit.io.geometry;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.util.Arrays;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class ViewpointBinaryPersistenceTest
{
    /** Big endian integers and floats. */
    private static byte[] stream(int[] header, double[] floats, int[] quads)
        throws IOException
    {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        DataOutputStream out = new DataOutputStream(bytes);

        for ( int value : header ) {
            out.writeInt(value);
        }
        for ( double value : floats ) {
            out.writeFloat((float)value);
        }
        for ( int value : quads ) {
            out.writeInt(value);
        }
        return bytes.toByteArray();
    }

    /** Two quads over six vertices i at (i, 2i, 0) with normal z. */
    private static byte[] geometry(int version, int primitiveType)
        throws IOException
    {
        double[] floats = new double[36];
        for ( int i = 0; i < 6; i++ ) {
            floats[3 * i] = i;
            floats[3 * i + 1] = 2 * i;
            floats[18 + 3 * i + 2] = 1;
        }
        return stream(new int[] {version, primitiveType, 2, 8, 6}, floats,
            new int[] {1, 2, 3, 4, 3, 4, 5, 6});
    }

    /** Vertex i has the color (i / 10, 0.5, 1) and a fourth value 9. */
    private static byte[] colors()
        throws IOException
    {
        double[] floats = new double[24];
        for ( int i = 0; i < 6; i++ ) {
            floats[4 * i] = i / 10.0;
            floats[4 * i + 1] = 0.5;
            floats[4 * i + 2] = 1;
            floats[4 * i + 3] = 9;
        }
        return stream(new int[0], floats, new int[0]);
    }

    private static SimpleScene importStreams(byte[] geometry, byte[] colors)
        throws Exception
    {
        SimpleScene scene = new SimpleScene();

        ViewpointBinaryPersistence.importViewpointPolygonBinary(
            new ByteArrayInputStream(geometry),
            new ByteArrayInputStream(colors), scene);
        return scene;
    }

    @Test
    void given_quadMeshStreams_when_importing_then_addsItsBody()
        throws Exception
    {
        // 1. Arrange
        byte[] geometry = geometry(0, 7);
        byte[] colors = colors();

        // Action
        SimpleScene scene = importStreams(geometry, colors);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        QuadMesh mesh = (QuadMesh)scene.getSimpleBodies().get(0).getGeometry();
        assertThat(mesh.getQuadIndices())
            .containsExactly(0, 1, 2, 3, 2, 3, 4, 5);
        assertThat(Arrays.copyOfRange(mesh.getVertexPositions(), 3, 6))
            .containsExactly(1, 2, 0);
        assertThat(mesh.getVertexNormals()[17]).isEqualTo(1.0);
        assertThat(Arrays.copyOfRange(mesh.getVertexColors(), 15, 18))
            .containsExactly(0.5, 0.5, 1);
        assertThat(scene.getSimpleBodies().get(0).getMaterial()
            .isDoubleSided()).isTrue();
    }

    @Test
    void given_wrongStreams_when_importing_then_throws() throws Exception
    {
        // 1. Arrange
        byte[] geometry = geometry(0, 7);
        byte[] colors = colors();
        byte[][][] cases = {
            {geometry(1, 7), colors},
            {geometry(0, 3), colors},
            {Arrays.copyOf(geometry, geometry.length - 2), colors},
            {geometry, Arrays.copyOf(colors, colors.length - 4)}
        };
        String[] problems = {"version 1 is not supported",
            "primitive type 3 is not supported", null, null};

        for ( int i = 0; i < cases.length; i++ ) {
            final byte[][] streams = cases[i];

            // Action / Assert
            var thrown = assertThatThrownBy(() ->
                importStreams(streams[0], streams[1])).as("case %d", i)
                .isInstanceOf(IOException.class);
            if ( problems[i] != null ) {
                thrown.hasMessageContaining(problems[i]);
            }
        }
    }
}
