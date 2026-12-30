package vsdk.toolkit.gui.viewer.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.scene.doom.DoomSurface;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The line 0 from (0, 0) to (100, 0) and the line 1 from (100, 0) to (100, 60), from 0 to 128, and a floor with the corners
(0, 0), (100, 0), (100, 60) and (0, 60), in a plan view where a map unit is a pixel and (0, 0) is the pixel (200, 100).
*/
class DoomMapLinePickerTest
{
    private static DoomMapVertexColumn column(int index, int x, int y)
    {
        ArrayList<Integer> heights = new ArrayList<Integer>();
        heights.add(0);
        heights.add(128);
        return new DoomMapVertexColumn(index, new Vector2Di(x, y), heights);
    }

    private static DoomMapLinePicker picker(int surfaceKind)
    {
        ArrayList<DoomMapLineFrame> frames = new ArrayList<DoomMapLineFrame>();
        frames.add(new DoomMapLineFrame(0, column(0, 0, 0), column(1, 100, 0)));
        frames.add(new DoomMapLineFrame(1, column(1, 100, 0), column(2, 100, 60)));
        ArrayList<Vector3Dd> vertices = new ArrayList<Vector3Dd>();
        vertices.add(new Vector3Dd(0, 0, 0));
        vertices.add(new Vector3Dd(100, 0, 0));
        vertices.add(new Vector3Dd(100, 60, 0));
        vertices.add(new Vector3Dd(0, 60, 0));
        DoomMapLinePicker picker = new DoomMapLinePicker(frames);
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
    void given_pointerNearALineOfTheMap_when_picked_then_itsIndex()
    {
        // Action
        DoomMapLinePick bottom = picker(DoomSurface.FLOOR).pick(planCamera(), 270.0, 107.0);
        DoomMapLinePick right = picker(DoomSurface.FLOOR).pick(planCamera(), 305.0, 70.0);

        // Assert
        assertThat(bottom.getKind()).isEqualTo(DoomMapLinePick.MAP_LINE);
        assertThat(bottom.getLine()).isZero();
        assertThat(bottom.getPosition().x()).isCloseTo(70.0, offset(1.0e-6));
        assertThat(bottom.getPosition().y()).isCloseTo(0.0, offset(1.0e-6));
        assertThat(bottom.getNote("lineDefs")).isEmpty();
        assertThat(right.getLine()).isEqualTo(1);
    }

    @Test
    void given_pointerBeyondAnEnd_when_picked_then_onlyInsideTheRoundEnd()
    {
        // Action / Assert
        assertThat(picker(DoomSurface.WALL).pick(planCamera(), 192.0, 106.0).getLine()).isZero();
        assertThat(picker(DoomSurface.WALL).pick(planCamera(), 190.0, 109.0)).isNull();
    }

    @Test
    void given_edgeThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex()
    {
        // Action: the upper side of the floor, and the middle of its diagonal from (0, 0)
        DoomMapLinePick side = picker(DoomSurface.FLOOR).pick(planCamera(), 230.0, 38.0);
        DoomMapLinePick diagonal = picker(DoomSurface.FLOOR).pick(planCamera(), 250.0, 70.0);

        // Assert
        assertThat(side.getKind()).isEqualTo(DoomMapLinePick.BSP_EDGE);
        assertThat(side.getLine()).isEqualTo(-1);
        assertThat(side.getNote("lineDefs")).isEqualTo("BSP only, not in lineDefs[]");
        assertThat(diagonal.getKind()).isEqualTo(DoomMapLinePick.TRIANGULATION_EDGE);
        assertThat(diagonal.getNote("sideDefs")).isEqualTo("Triangulation only, not in sideDefs[]");
    }

    @Test
    void given_edgeAsNearAsALineOfTheMap_when_picked_then_theLineOfTheMap()
    {
        // Action: beside the corner where the line 0 and the diagonal start, and near the corner, on the diagonal
        DoomMapLinePick corner = picker(DoomSurface.FLOOR).pick(planCamera(), 199.0, 100.0);
        DoomMapLinePick diagonal = picker(DoomSurface.FLOOR).pick(planCamera(), 208.0, 95.2);

        // Assert
        assertThat(corner.getKind()).isEqualTo(DoomMapLinePick.MAP_LINE);
        assertThat(corner.getLine()).isZero();
        assertThat(diagonal.getKind()).isEqualTo(DoomMapLinePick.MAP_LINE);
        assertThat(diagonal.getLine()).isZero();
    }

    @Test
    void given_perspective_when_picked_then_theRadiusInPixelsAtTheDepthOfTheLine()
    {
        // Arrange: 100 units up and down at the distance 100, so a map unit is a pixel at the height 128
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, 0, 228));
        camera.setUpDirect(new Vector3Dd(0, 1, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.setFov(90.0);

        // Action / Assert
        assertThat(picker(DoomSurface.WALL).pick(camera, 270.0, 111.0).getLine()).isZero();
        assertThat(picker(DoomSurface.WALL).pick(camera, 270.0, 113.0)).isNull();
    }

    @Test
    void given_linesBehindThePerspectiveCamera_when_picked_then_null()
    {
        // Arrange
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, 0, 228));
        camera.setUpDirect(new Vector3Dd(0, 1, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 500));

        // Action / Assert
        assertThat(picker(DoomSurface.WALL).pick(camera, 200.0, 100.0)).isNull();
    }

    @Test
    void given_pointerAtEachSideOfALine_when_picked_then_theFrontAtItsRightAndTheBackAtItsLeft()
    {
        // Action: the line 0 goes to the right of the view, so its right is below it
        DoomMapLinePicker picker = picker(DoomSurface.WALL);
        DoomMapLinePick below = picker.pick(planCamera(), 250.0, 104.0);
        DoomMapLinePick above = picker.pick(planCamera(), 250.0, 96.0);
        DoomMapLinePick edge = picker(DoomSurface.FLOOR).pick(planCamera(), 230.0, 38.0);

        // Assert
        assertThat(below.getSide()).isZero();
        assertThat(above.getLine()).isZero();
        assertThat(above.getSide()).isEqualTo(1);
        assertThat(edge.getSide()).isEqualTo(-1);
    }

    @Test
    void given_tiltedView_when_picked_then_theSideOnThePlaneOfTheLine()
    {
        // Arrange: the eye at the south of the line 0, over it, looks at its middle at the height 128
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(50, -100, 158));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(50, 0, 128));

        // Action
        DoomMapLinePick nearer = picker(DoomSurface.WALL).pick(camera, 200.0, 103.0);
        DoomMapLinePick farther = picker(DoomSurface.WALL).pick(camera, 200.0, 97.0);

        // Assert
        assertThat(nearer.getLine()).isZero();
        assertThat(nearer.getSide()).isZero();
        assertThat(farther.getLine()).isZero();
        assertThat(farther.getSide()).isEqualTo(1);
    }

    @Test
    void given_pointerBesideALineAndOnAnEdge_when_sidePicked_then_theSideOfTheLine()
    {
        // Action: on the diagonal from (0, 0), 11 units over the line 0
        DoomMapLinePicker picker = picker(DoomSurface.FLOOR);
        DoomMapLinePick line = picker.pick(planCamera(), 218.0, 89.0);
        DoomMapLinePick side = picker.pickSide(planCamera(), 218.0, 89.0);
        DoomMapLinePick far = picker.pickSide(planCamera(), 250.0, 70.0);

        // Assert
        assertThat(line.getKind()).isEqualTo(DoomMapLinePick.TRIANGULATION_EDGE);
        assertThat(side.getKind()).isEqualTo(DoomMapLinePick.MAP_LINE);
        assertThat(side.getLine()).isZero();
        assertThat(side.getSide()).isEqualTo(1);
        assertThat(far.getKind()).isEqualTo(DoomMapLinePick.TRIANGULATION_EDGE);
    }
}
