package vsdk.toolkit.gui.viewer.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.scene.doom.DoomSurface;

import static org.assertj.core.api.Assertions.assertThat;

/**
Vertices at (0, 0) and (100, 0) and a surface with another one at (50, 0), in a plan view where a map unit is a pixel
and (0, 0) is the pixel (200, 100).
*/
class DoomMapVertexPickerTest
{
    private static DoomMapVertexPicker picker(int surfaceKind)
    {
        ArrayList<DoomMapVertexColumn> columns = new ArrayList<DoomMapVertexColumn>();
        for ( int i = 0; i < 2; i++ ) {
            ArrayList<Integer> heights = new ArrayList<Integer>();
            heights.add(0);
            heights.add(128);
            columns.add(new DoomMapVertexColumn(i, new Vector2Di(100 * i, 0), heights));
        }
        ArrayList<Vector3Dd> vertices = new ArrayList<Vector3Dd>();
        vertices.add(new Vector3Dd(0.1, 0, 0));
        vertices.add(new Vector3Dd(50, 0, 0));
        DoomMapVertexPicker picker = new DoomMapVertexPicker(columns);
        picker.addSurface(new DoomSurface(surfaceKind, "", 0, vertices, new ArrayList<Vector2Dd>()));
        return picker;
    }

    private static Camera planCamera()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        double half = 100.0 * DoomViewerPlanView.FILL;
        DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
        return camera;
    }

    @Test
    void given_pointerNearAVertexOfTheMap_when_picked_then_itsIndex()
    {
        // Action
        DoomMapVertexPick pick = picker(DoomSurface.FLOOR).pick(planCamera(), 293.0, 106.0);

        // Assert
        assertThat(pick.getKind()).isEqualTo(DoomMapVertexPick.MAP_VERTEX);
        assertThat(pick.getVertex()).isEqualTo(1);
        assertThat(pick.getNote()).isEmpty();
    }

    @Test
    void given_vertexOfTheModelOnAVertexOfTheMap_when_picked_then_theOneOfTheMap()
    {
        // Action
        DoomMapVertexPick pick = picker(DoomSurface.FLOOR).pick(planCamera(), 202.0, 100.0);

        // Assert
        assertThat(pick.getKind()).isEqualTo(DoomMapVertexPick.MAP_VERTEX);
        assertThat(pick.getVertex()).isZero();
    }

    @Test
    void given_vertexThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex()
    {
        // Action
        DoomMapVertexPick floor = picker(DoomSurface.FLOOR).pick(planCamera(), 252.0, 97.0);
        DoomMapVertexPick wall = picker(DoomSurface.WALL).pick(planCamera(), 252.0, 97.0);

        // Assert
        assertThat(floor.getKind()).isEqualTo(DoomMapVertexPick.BSP_VERTEX);
        assertThat(floor.getVertex()).isEqualTo(-1);
        assertThat(floor.getNote()).isEqualTo("BSP only, not in vertices[]");
        assertThat(wall.getKind()).isEqualTo(DoomMapVertexPick.TEXTURE_VERTEX);
        assertThat(wall.getNote()).isEqualTo("Texture only, not in vertices[]");
    }

    @Test
    void given_pointerFarFromEveryVertex_when_picked_then_null()
    {
        // Action / Assert
        assertThat(picker(DoomSurface.FLOOR).pick(planCamera(), 225.0, 100.0)).isNull();
        assertThat(picker(DoomSurface.FLOOR).pick(planCamera(), 200.0, 126.0)).isNull();
    }
}
