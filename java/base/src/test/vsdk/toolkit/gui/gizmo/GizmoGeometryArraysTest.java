package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the geometry shared by the renderers of the gizmos: the arrays of
vertex attributes, the plane quads and the size of the light billboards.
*/
class GizmoGeometryArraysTest
{
    @Test
    void given_points_when_packed_then_eachOneTakesThreeFloats()
    {
        // 1. Arrange
        Vector3Dd[] points = {new Vector3Dd(1, 2, 3), new Vector3Dd(-4, 5.5, 6)};

        // Action
        float[] positions = GizmoVertexArrayBuilder.buildPositions(points);

        // Assert
        assertThat(positions).containsExactly(1, 2, 3, -4, 5.5f, 6);
    }

    @Test
    void given_aColor_when_packed_then_isRepeatedForEachVertex()
    {
        // 1. Arrange
        ColorRgb color = new ColorRgb(0.25, 0.5, 0.75);

        // Action
        float[] opaque = GizmoVertexArrayBuilder.buildRgbColors(2, color);
        float[] transparent = GizmoVertexArrayBuilder.buildRgbaColors(2, color, 0.125);

        // Assert
        assertThat(opaque).containsExactly(0.25f, 0.5f, 0.75f, 0.25f, 0.5f, 0.75f);
        assertThat(transparent).containsExactly(0.25f, 0.5f, 0.75f, 0.125f, 0.25f, 0.5f, 0.75f, 0.125f);
    }

    @Test
    void given_aFrame_when_buildingAPlaneQuad_then_isAStripCenteredInIt()
    {
        // 1. Arrange
        Matrix4x4d local = new Matrix4x4d().withTranslation(new Vector3Dd(10, 20, 30));
        Vector3Dd[] expected = {
            new Vector3Dd(9, 17, 30), new Vector3Dd(11, 17, 30),
            new Vector3Dd(9, 23, 30), new Vector3Dd(11, 23, 30)
        };

        // Action
        Vector3Dd[] quad = GizmoSolidTessellator.buildPlaneQuad(local, 2, 6);

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            assertThat(quad[i].distance(expected[i])).as("" + i).isCloseTo(0.0, offset(1.0e-9));
        }
    }

    @Test
    void given_anOrthogonalCamera_when_sizingALightBillboard_then_dependsOnlyOnTheZoom()
    {
        // 1. Arrange
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(0.25);

        // Action
        double near = LightGizmoOmniBillboard.calculateWorldHalfSize(camera, new Vector3Dd(0, 0, 0), 600, 400);
        double far = LightGizmoOmniBillboard.calculateWorldHalfSize(camera, new Vector3Dd(0, 500, 0), 600, 400);

        // Assert
        // The billboard takes 5% of the 400 pixels that show 8 units
        assertThat(near).isCloseTo(0.05 * 8 / 2, offset(1.0e-9));
        assertThat(far).isCloseTo(near, offset(1.0e-9));
    }
}
