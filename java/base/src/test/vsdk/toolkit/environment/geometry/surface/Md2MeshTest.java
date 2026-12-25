package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.animation.AnimationEvent;
import vsdk.toolkit.animation.Md2AnimationListener;

import static org.assertj.core.api.Assertions.assertThat;

class Md2MeshTest
{
    private static Md2Mesh buildAnimated()
    {
        Md2Mesh mesh = new Md2Mesh();
        // The names are stored in 16 bytes, filled with zeros and garbage
        for ( String name : new String[] {
                "stand1\0\0ab", "stand2", "stand10", "run1", "run2\0", "death\0" } ) {
            mesh.getFrameNames().add(name);
        }
        return mesh;
    }

    @Test
    void given_framesWithNames_when_askingAnAnimation_then_itGivesItsFrames()
    {
        // 1. Arrange
        Md2Mesh mesh = buildAnimated();
        short[][] byIndex = new short[3][2];
        short[][] byName = new short[4][2];
        byName[3][0] = byName[3][1] = 9;

        // Action
        for ( short i = 0; i < 3; i++ ) {
            mesh.returnStartEndAnim(i, byIndex[i]);
        }
        mesh.returnStartEndAnim("stand", byName[0]);
        mesh.returnStartEndAnim(" run ", byName[1]);
        mesh.returnStartEndAnim("death", byName[2]);
        mesh.returnStartEndAnim("fly", byName[3]);

        // Assert
        assertThat(byIndex).isDeepEqualTo(new short[][] { {0, 2}, {3, 4}, {5, 5} });
        assertThat(byName).isDeepEqualTo(new short[][] { {0, 2}, {3, 4}, {5, 5}, {0, 0} });
        assertThat(mesh.getMaxAnimationInd()).isEqualTo((short)2);
        assertThat(mesh.getAnimationName((short)0)).isEqualTo("stand");
        assertThat(mesh.getAnimationName((short)-1)).isEqualTo("stand");
        assertThat(mesh.getAnimationName((short)7)).isEqualTo("death");
    }

    @Test
    void given_noNames_when_askingAnAnimation_then_itGivesTheFrame0()
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();
        short[] byIndex = {5, 6};
        short[] byName = {5, 6};

        // Action
        mesh.returnStartEndAnim((short)0, byIndex);
        mesh.returnStartEndAnim("stand", byName);

        // Assert
        assertThat(byIndex).containsExactly((short)0, (short)0);
        assertThat(byName).containsExactly((short)0, (short)0);
        assertThat(mesh.getAnimationName((short)0)).isEmpty();
    }

    @Test
    void given_anIndexAfterTheLastAnimation_when_set_then_itStartsAgain()
    {
        // 1. Arrange
        Md2Mesh mesh = buildAnimated();
        mesh.getAnimationName((short)0);

        // Action
        mesh.setCurrentAnimationInd((short)4);

        // Assert
        assertThat(mesh.getCurrentAnimationInd()).isEqualTo((short)1);
    }

    @Test
    void given_aFrame_when_exported_then_itIsAMeshWithItsPositions()
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();
        mesh.getFrameVertices().add(new float[9]);
        mesh.getFrameVertices().add(new float[] {0, 0, 1, 2, 0, 1, 0, 3, 1});
        mesh.setNumTriangles(1);

        // Action
        TriangleMesh withoutTriangles = mesh.exportToTriangleMesh(1);
        // Vertex indexes and texture coordinate indexes of each triangle
        mesh.setTriangles(new int[][] { {0, 1, 2}, {7, 8, 9} });
        TriangleMesh exported = mesh.exportToTriangleMesh(1);
        TriangleMesh before = mesh.exportToTriangleMesh(-1);
        TriangleMesh after = mesh.exportToTriangleMesh(2);

        // Assert
        assertThat(exported.getVertexPositions()).containsExactly(0, 0, 1, 2, 0, 1, 0, 3, 1);
        assertThat(exported.getTriangleIndexes()).containsExactly(0, 1, 2);
        assertThat(withoutTriangles).isNull();
        assertThat(before).isNull();
        assertThat(after).isNull();
    }

    @Test
    void given_aListener_when_theTimeAdvances_then_theMeshHasTheTimeOfTheEvent()
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();
        mesh.setFrameTimeSeg(0.5f);
        AnimationEvent event = new AnimationEvent();
        event.setTime(2.5);

        // Action
        new Md2AnimationListener(mesh).tick(event);
        new Md2AnimationListener(null).tick(event);

        // Assert
        assertThat(mesh.getElapsedTimeSeg()).isEqualTo(2.5f);
        assertThat(mesh.getFrameTimeSeg()).isEqualTo(0.5f);
    }
}
