package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.gui.gizmo.LightGizmoOmniBillboard;
import vsdk.toolkit.gui.gizmo.LightGizmoStyle;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentation of the gizmo of a light.
*/
class LightGizmo3DPainterTest
{
    private static final double EPS = 1.0e-9;
    private static final int WIDTH = 400;
    private static final int HEIGHT = 200;

    private static PointLight createLight()
    {
        return new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(0.5, 0.25, 1));
    }

    @Test
    void given_lightWithoutCamera_when_painted_then_isACrossOfItsEmission()
    {
        // 1. Arrange
        PointLight light = createLight();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        double d = LightGizmoOmniBillboard.calculateWorldHalfSize(null,
            light.getPosition(), WIDTH, HEIGHT) * 2;

        // Action
        LightGizmo3DPainter.paint(list, light, null,
            LightGizmoStyle.OMNI_BILLBOARD, false, WIDTH, HEIGHT, 2);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive cross = list.getPrimitives().get(0);
        assertThat(cross.getNumberOfVertices()).isEqualTo(3 * 2);
        assertThat(cross.getLineWidth()).isEqualTo(LightGizmo3DPainter.LINE_WIDTH);
        assertThat(cross.getColor(0)).isEqualTo(light.getEmission());
        assertThat(cross.getVertex(0).x()).isCloseTo(1 - d, offset(EPS));
        assertThat(cross.getVertex(1).x()).isCloseTo(1 + d, offset(EPS));
        assertThat(cross.getVertex(3).y()).isCloseTo(2 + d, offset(EPS));
        assertThat(cross.getVertex(5).z()).isCloseTo(3 + d, offset(EPS));
    }

    @Test
    void given_selectedLight_when_painted_then_isWiderAndOfTheSelectionColor()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        LightGizmo3DPainter.paint(list, createLight(), new Camera(),
            LightGizmoStyle.CROSS, true, WIDTH, HEIGHT, 1);

        // Assert
        Gizmo3DDrawList.Primitive cross = list.getPrimitives().get(0);
        assertThat(cross.getNumberOfVertices()).isEqualTo(3 * 2);
        assertThat(cross.getLineWidth()).isEqualTo(LightGizmo3DPainter.SELECTED_LINE_WIDTH);
        assertThat(cross.getColor(0)).isEqualTo(LightGizmo3DPainter.SELECTED_COLOR);
    }

    @Test
    void given_cameraAndBillboardStyle_when_painted_then_isThePatternFacingTheCamera()
    {
        // 1. Arrange
        PointLight light = createLight();
        Camera camera = new Camera();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int lines = LightGizmoOmniBillboard.createLinePattern().getNumLines();

        // Action
        LightGizmo3DPainter.paint(list, light, camera,
            LightGizmoStyle.OMNI_BILLBOARD, false, WIDTH, HEIGHT, 1);

        // Assert
        Gizmo3DDrawList.Primitive pattern = list.getPrimitives().get(0);
        assertThat(pattern.getNumberOfVertices()).isEqualTo(lines * 2);
        Vector3Dd front = camera.getFront().normalized();
        for ( int i = 0; i < pattern.getNumberOfVertices(); i++ ) {
            Vector3Dd v = pattern.getVertex(i).subtract(light.getPosition());
            assertThat(v.dotProduct(front)).isCloseTo(0, offset(1.0e-6));
        }
    }

    @Test
    void given_center_when_crossPainted_then_threeAxisSegmentsOfTheHalfSize()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        ColorRgb color = new ColorRgb(0.2, 0.4, 0.6);

        // Action
        LightGizmo3DPainter.paintCross(list, new Vector3Dd(1, 2, 3), 0.1,
            color, LightGizmo3DPainter.LINE_WIDTH);

        // Assert
        Gizmo3DDrawList.Primitive lines = list.getPrimitives().get(0);
        assertThat(lines.getNumberOfVertices()).isEqualTo(6);
        assertThat(lines.getVertex(0).x()).isCloseTo(0.9, offset(1.0e-9));
        assertThat(lines.getVertex(3).y()).isCloseTo(2.1, offset(1.0e-9));
        assertThat(lines.getVertex(4).z()).isCloseTo(2.9, offset(1.0e-9));
        assertThat(lines.getColor(5)).isEqualTo(color);
        assertThat(lines.getLineWidth()).isEqualTo(LightGizmo3DPainter.LINE_WIDTH);
    }
}
