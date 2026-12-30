package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.gizmo.RotateGizmo;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the primitives of the rotate gizmo, shared by its OpenGL and 2D
presentations, and the label of its arc.
*/
class RotateGizmo3DPainterTest
{
    private static RotateGizmo createGizmo()
    {
        RotateGizmo gizmo = new RotateGizmo(GizmoPainterFixtures.createCamera());

        gizmo.setTransformationMatrix(new Matrix4x4d());
        return gizmo;
    }

    private static void setArc(RotateGizmo gizmo)
    {
        gizmo.setArc(2, new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0),
            Math.toRadians(10), Math.toRadians(45));
    }

    @Test
    void given_gizmoWithoutArc_when_painted_then_hasOnlyOpaqueRings()
    {
        // 1. Arrange
        RotateGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int strips = 1;

        for ( int ring = 0; ring < RotateGizmo.RING_COUNT; ring++ ) {
            strips += gizmo.buildRingStrips(ring).size();
        }

        // Action
        RotateGizmo3DPainter.paint(list, gizmo);

        // Assert
        assertThat(list.hasTranslucentPrimitives()).isFalse();
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLE_STRIP, false)).isEqualTo(strips);
        Gizmo3DDrawList.Primitive cameraRing =
            list.getPrimitives().get(list.getPrimitives().size() - 1);
        assertThat(cameraRing.getColor(0)).isEqualTo(gizmo.getCameraRingColor());
    }

    @Test
    void given_gizmoWithArc_when_painted_then_theArcIsATranslucentFan()
    {
        // 1. Arrange
        RotateGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        setArc(gizmo);

        // Action
        RotateGizmo3DPainter.paint(list, gizmo);

        // Assert
        Gizmo3DDrawList.Primitive arc =
            list.getPrimitives().get(list.getPrimitives().size() - 1);
        assertThat(arc.getKind()).isEqualTo(Gizmo3DDrawList.Kind.TRIANGLE_FAN);
        assertThat(arc.getOpacity()).isEqualTo(RotateGizmo3DPainter.ARC_OPACITY);
        assertThat(arc.getNumberOfVertices()).isEqualTo(gizmo.buildArcFan().length);
        assertThat(arc.getColor(0)).isEqualTo(gizmo.getArcColor());
    }

    @Test
    void given_gizmoWithArc_when_arcLabelPainted_then_hasOneCenteredLabelWithTheAngle()
    {
        // 1. Arrange
        RotateGizmo gizmo = createGizmo();
        Gizmo2DDrawList withoutArc = new Gizmo2DDrawList();
        Gizmo2DDrawList withArc = new Gizmo2DDrawList();

        // Action
        RotateGizmo2DPainter.paintArcLabel(withoutArc, gizmo,
            GizmoPainterFixtures.createCamera(), GizmoPainterFixtures.createScaler());
        setArc(gizmo);
        RotateGizmo2DPainter.paintArcLabel(withArc, gizmo,
            GizmoPainterFixtures.createCamera(), GizmoPainterFixtures.createScaler());

        // Assert
        assertThat(withoutArc.isEmpty()).isTrue();
        assertThat(withArc.getPrimitivesInDrawingOrder()).hasSize(1);
        Gizmo2DDrawList.Primitive label = withArc.getPrimitivesInDrawingOrder().get(0);
        assertThat(label.getText()).startsWith("45");
        assertThat(label.getAlignment()).isEqualTo(Gizmo2DDrawList.Alignment.CENTER);
    }
}
