package vsdk.toolkit.gui.viewer.md2;

import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
What the MD2 viewer draws for a selection, on a model of five vertices in a
plane z = 0 and one animation of two key frames, where the model moves 2
units along x. It is shown halfway between them (t = 0.5), where it has
moved 1 unit. Its vertex normals point to +z. Its OpenGL commands are a
strip of four vertices, then a fan of three, wound clockwise seen from +z.
*/
class Md2ViewerSelectionGeometryTest
{
    private static final float EPS = 1.0e-6f;

    private static Md2Mesh createMesh()
    {
        Md2Mesh mesh = new Md2Mesh();

        mesh.getFrameNames().add("run1");
        mesh.getFrameNames().add("run2");
        mesh.getFrameVertices().add(new float[] {
            0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0, 2, 0, 0});
        mesh.getFrameVertices().add(new float[] {
            2, 0, 0, 3, 0, 0, 2, 1, 0, 3, 1, 0, 4, 0, 0});
        mesh.getFrameNormalIndices().add(new short[] {0, 0, 0, 0, 0});
        mesh.getFrameNormalIndices().add(new short[] {1, 1, 1, 1, 1});
        mesh.setNumTriangles(1);
        mesh.setTriangles(new int[][] { {0, 1, 2}, {5, 6, 7} });
        mesh.getGlCmdIsStrip().add(true);
        mesh.getGlCmdVertIndexStrip().add(new int[] {0, 1, 2, 3});
        mesh.getGlCmdTexCoordsStrip().add(new float[8]);
        mesh.getGlCmdIsStrip().add(false);
        mesh.getGlCmdVertIndexFan().add(new int[] {1, 3, 4});
        mesh.getGlCmdTexCoordsFan().add(new float[6]);
        mesh.setFrameTimeSeg(0.25f);
        mesh.setElapsedTimeSeg(0.125f);
        return mesh;
    }

    private static Md2ViewerSelection command(int index)
    {
        return new Md2ViewerSelection(Md2ViewerSelectionKind.GL_COMMAND,
            index, -1, "md2.glCommands[" + index + "]", "Md2GlCommand");
    }

    private static void assertVector(Vector3Dd actual, double x, double y,
        double z)
    {
        assertThat(actual.x()).isCloseTo(x, offset((double)EPS));
        assertThat(actual.y()).isCloseTo(y, offset((double)EPS));
        assertThat(actual.z()).isCloseTo(z, offset((double)EPS));
    }

    @Test
    void given_aStrip_when_built_then_itsTrianglesAlternateTheirWinding()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();

        // Action
        Md2ViewerSelectionGeometry geometry =
            Md2ViewerSelectionGeometry.build(mesh, command(0));

        // Assert
        assertThat(geometry.getTriangles()).containsExactly(new float[] {
            1, 0, 0, 2, 0, 0, 1, 1, 0,
            1, 1, 0, 2, 0, 0, 2, 1, 0}, offset(EPS));
        assertThat(geometry.getEdges()).hasSize(2 * 18);
        assertThat(java.util.Arrays.copyOfRange(geometry.getEdges(), 0, 6))
            .containsExactly(new float[] {1, 0, 0, 2, 0, 0}, offset(EPS));
        assertVector(geometry.getCenter(), 1.5, 0.5, 0);
        assertVector(geometry.getNormal(), 0, 0, 1);
        assertThat(geometry.getDescription())
            .isEqualTo("glCommand 0 · triangle strip of 4 vertices");
        assertThat(geometry.getCorners()).extracting(
            Md2ViewerCornerLabel::getText).containsExactly(
            "0: v 0", "1: v 1", "2: v 2", "3: v 3");
    }

    @Test
    void given_aFanWoundClockwise_when_built_then_itFacesItsVertexNormals()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();

        // Action
        Md2ViewerSelectionGeometry.CommandList list =
            Md2ViewerSelectionGeometry.commandList(mesh, 1);
        Md2ViewerSelectionGeometry geometry =
            Md2ViewerSelectionGeometry.build(mesh, command(1));

        // Assert
        assertThat(list.isStrip()).isFalse();
        assertThat(list.getIndex()).isZero();
        assertThat(geometry.getTriangles()).containsExactly(new float[] {
            2, 0, 0, 2, 1, 0, 3, 0, 0}, offset(EPS));
        assertVector(geometry.getCenter(), 7.0 / 3.0, 1.0 / 3.0, 0);
        assertVector(geometry.getNormal(), 0, 0, 1);
        assertThat(geometry.getDescription())
            .isEqualTo("glCommand 1 · triangle fan of 3 vertices");
    }

    @Test
    void given_aTriangleWithACorner_when_built_then_itsLabelsNameItsIndices()
    {
        // 1. Arrange
        Md2Mesh mesh = createMesh();
        Md2ViewerSelection selection = new Md2ViewerSelection(
            Md2ViewerSelectionKind.TRIANGLE, 0, 1,
            "md2.triangles[0].vertexIndices.indices[1]", "uint16");

        // Action
        Md2ViewerSelectionGeometry geometry =
            Md2ViewerSelectionGeometry.build(mesh, selection);

        // Assert
        List<Md2ViewerCornerLabel> corners = geometry.getCorners();
        assertThat(geometry.getTriangles()).hasSize(9);
        assertThat(geometry.getDescription()).isEqualTo(
            "triangle 0 · vertices 0, 1, 2 · texture coordinates 5, 6, 7");
        assertThat(corners).extracting(Md2ViewerCornerLabel::getText)
            .containsExactly("v 0 · t 5", "v 1 · t 6", "v 2 · t 7");
        assertThat(corners).extracting(Md2ViewerCornerLabel::isEmphasized)
            .containsExactly(false, true, false);
        assertVector(corners.get(1).getPosition(), 2, 0, 0);
        assertVector(geometry.getCenter(), 4.0 / 3.0, 1.0 / 3.0, 0);
    }

    @Test
    void given_aModelWithoutFrames_when_built_then_thereIsNoGeometry()
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();
        mesh.getGlCmdIsStrip().add(true);
        mesh.getGlCmdVertIndexStrip().add(new int[] {0, 1, 2});

        // Action
        Md2ViewerSelectionGeometry geometry =
            Md2ViewerSelectionGeometry.build(mesh, command(0));

        // Assert
        assertThat(geometry).isNull();
    }
}
