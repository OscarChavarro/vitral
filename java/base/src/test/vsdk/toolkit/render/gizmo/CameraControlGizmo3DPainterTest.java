package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the presentation decisions of the camera control gizmo for the
renderers that draw it in 3D, and its labels.
*/
class CameraControlGizmo3DPainterTest
{
    private static CameraControlGizmo createGizmo()
    {
        Camera camera = new Camera();
        CameraControlGizmo gizmo = new CameraControlGizmo();

        camera.setPosition(new Vector3Dd(5, -5, 5));
        camera.setRotation(CameraControlGizmo.createCameraRotation(
            new Vector3Dd(-1, 1, -1), new Vector3Dd(0, 0, 1)));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 80, 20, null);
        return gizmo;
    }

    @Test
    void given_gizmo_when_edgesPainted_then_areOneBiasedLinePrimitiveOfTheLineColor()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int floats = 0;

        for ( int p = 0; p < CameraControlGizmo.NUMBER_OF_PARTS; p++ ) {
            floats += gizmo.getEdgeSegments(p).length;
        }

        // Action
        CameraControlGizmo3DPainter.paintEdges(list, gizmo, 2.0);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive edges = list.getPrimitives().get(0);
        assertThat(edges.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(edges.getNumberOfVertices()).isEqualTo(floats / 3);
        assertThat(edges.getLineWidth()).isEqualTo(2.0);
        assertThat(edges.getDepthBias()).isEqualTo(CameraControlGizmo3DPainter.EDGE_DEPTH_BIAS);
        assertThat(edges.getColor(0)).isEqualTo(gizmo.getLineColor());
    }

    @Test
    void given_partsQuality_when_created_then_isGouraudSurfacesOnly()
    {
        // Action
        RendererConfiguration quality = CameraControlGizmo3DPainter.createPartsQuality();

        // Assert
        assertThat(quality.isSurfacesSet()).isTrue();
        assertThat(quality.isWiresSet()).isFalse();
        assertThat(quality.isTextureSet()).isFalse();
        assertThat(quality.getShadingType()).isEqualTo(RendererConfiguration.SHADING_TYPE_GOURAUD);
    }

    @Test
    void given_cornerView_when_labelsPainted_then_theThreeVisibleFacesAreNamed()
    {
        // 1. Arrange
        CameraControlGizmo gizmo = createGizmo();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        CameraControlGizmo2DPainter.paintLabels(list, gizmo, null);

        // Assert
        assertThat(list.getPrimitivesInDrawingOrder())
            .extracting(Gizmo2DDrawList.Primitive::getText)
            .containsExactlyInAnyOrder("TOP", "FRONT", "RIGHT");
    }
}
