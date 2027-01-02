package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.geometry.surface.QuantizedVertexNormals;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the poses of an animated MD2 model: one triangle, and one
animation of two key frames where the triangle moves 2 units along x.
*/
class Md2FrameBuilderTest
{
    private static final double EPS = 1.0e-6;

    private static Md2Mesh createMesh()
    {
        Md2Mesh mesh = new Md2Mesh();

        mesh.getFrameNames().add("run1");
        mesh.getFrameNames().add("run2");
        mesh.getFrameVertices().add(new float[] {0, 0, 0, 1, 0, 0, 0, 1, 0});
        mesh.getFrameVertices().add(new float[] {2, 0, 0, 3, 0, 0, 2, 1, 0});
        mesh.getFrameNormalIndices().add(new short[] {0, 0, 0});
        mesh.getFrameNormalIndices().add(new short[] {2, 2, 2});
        mesh.setNumTriangles(1);
        mesh.setTriangles(new int[][] { {0, 1, 2}, {0, 1, 2} });
        mesh.setTexCoords(new float[] {0, 0, 1, 0, 0, 0.25f});
        mesh.setFrameTimeSeg(0.25f);
        return mesh;
    }

    @Test
    void given_halfwayBetweenFrames_when_built_then_positionsAndNormalsAreInterpolated()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();

        mesh.setElapsedTimeSeg(0.125f);

        // Action
        Md2FrameBuilder.Frame frame = Md2FrameBuilder.buildFrame(mesh);

        // Assert
        assertThat(frame.getVertexCount()).isEqualTo(3);
        assertThat(frame.getPositions()[0]).isCloseTo(1.0f, offset((float)EPS));
        assertThat(frame.getPositions()[3]).isCloseTo(2.0f, offset((float)EPS));
        float expected = ((float)QuantizedVertexNormals.get(0).z() + (float)QuantizedVertexNormals.get(2).z()) / 2;
        assertThat(frame.getNormals()[2]).isCloseTo(expected, offset((float)EPS));
        // The texture coordinate v is flipped
        assertThat(frame.getUvs()[5]).isCloseTo(0.75f, offset((float)EPS));
    }

    @Test
    void given_lastFrameOfTheAnimation_when_framesSelected_then_itLoopsToTheFirst()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();

        mesh.setElapsedTimeSeg(0.25f * 1.5f);

        // Action
        float[] selection = Md2FrameBuilder.selectFrames(mesh);

        // Assert
        assertThat(selection[0]).isEqualTo(1.0f);
        assertThat(selection[1]).isEqualTo(0.0f);
        assertThat(selection[2]).isCloseTo(0.5f, offset((float)EPS));
    }

    @Test
    void given_stripsAndFans_when_built_then_theyAreTurnedToTriangles()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();

        mesh.getGlCmdVertIndexStrip().add(new int[] {0, 1, 2, 0});
        mesh.getGlCmdTexCoordsStrip().add(new float[] {0, 0, 1, 0, 0, 1, 0, 0});
        mesh.getGlCmdVertIndexFan().add(new int[] {2, 0, 1});
        mesh.getGlCmdTexCoordsFan().add(new float[] {0, 1, 0, 0, 1, 0});

        // Action
        Md2FrameBuilder.Frame frame = Md2FrameBuilder.buildFrame(mesh);

        // Assert
        // A strip of 4 vertices makes 2 triangles, a fan of 3 makes 1
        assertThat(frame.getVertexCount()).isEqualTo(9);
        // The second triangle of the strip is turned around: 2, 1, 0
        assertThat(frame.getPositions()[3 * 3 + 1]).isCloseTo(1.0f, offset((float)EPS));
        assertThat(frame.getPositions()[4 * 3]).isCloseTo(1.0f, offset((float)EPS));
        // The fan starts at its center, vertex 2
        assertThat(frame.getPositions()[6 * 3 + 1]).isCloseTo(1.0f, offset((float)EPS));
    }

    @Test
    void given_meshWithoutFrames_when_built_then_isNull()
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();

        // Action
        Md2FrameBuilder.Frame frame = Md2FrameBuilder.buildFrame(mesh);

        // Assert
        assertThat(frame).isNull();
    }
}
