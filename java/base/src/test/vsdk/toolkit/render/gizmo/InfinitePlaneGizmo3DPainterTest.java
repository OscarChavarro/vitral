package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.InfinitePlaneGizmo;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the primitives of the infinite plane gizmo.
*/
class InfinitePlaneGizmo3DPainterTest
{
    @Test
    void given_plane_when_painted_then_isAClosedFrameOfFourWideSegments()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();
        Camera camera = GizmoPainterFixtures.createCamera();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        gizmo.setPlane(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Action
        InfinitePlaneGizmo3DPainter.paint(list, gizmo, camera);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive frame = list.getPrimitives().get(0);
        Vector3Dd[] corners = gizmo.buildFrameCorners(camera);
        assertThat(frame.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(frame.getNumberOfVertices()).isEqualTo(8);
        assertThat(frame.getLineWidth()).isEqualTo(InfinitePlaneGizmo3DPainter.LINE_WIDTH);
        assertThat(frame.getColor(0)).isEqualTo(InfinitePlaneGizmo.DEFAULT_FRAME_COLOR);
        for ( int i = 0; i < 4; i++ ) {
            assertThat(Vector3Dd.distance(frame.getVertex(2*i), corners[i])).isLessThan(1e-9);
            assertThat(Vector3Dd.distance(frame.getVertex(2*i + 1), corners[(i + 1) % 4]))
                .isLessThan(1e-9);
        }
    }

    @Test
    void given_frameColorOrHiddenGizmo_when_painted_then_colorIsUsedOrNothingIsAdded()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();
        Camera camera = GizmoPainterFixtures.createCamera();
        Gizmo3DDrawList colored = new Gizmo3DDrawList();
        Gizmo3DDrawList hidden = new Gizmo3DDrawList();
        ColorRgb red = new ColorRgb(1, 0, 0);

        gizmo.setPlane(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));
        gizmo.setFrameColor(red);

        // Action
        InfinitePlaneGizmo3DPainter.paint(colored, gizmo, camera);
        gizmo.setVisible(false);
        InfinitePlaneGizmo3DPainter.paint(hidden, gizmo, camera);

        // Assert
        assertThat(colored.getPrimitives().get(0).getColor(0)).isEqualTo(red);
        assertThat(hidden.getPrimitives()).isEmpty();
    }
}
