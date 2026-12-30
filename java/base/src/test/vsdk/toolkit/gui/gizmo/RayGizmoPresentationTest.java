package vsdk.toolkit.gui.gizmo;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentation decisions of the ray gizmo shared by its
renderers: lights, surface configuration and the roll indicator.
*/
class RayGizmoPresentationTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_noLights_when_selected_then_aWhiteLightIsAtTheCamera()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(1, 2, 3));

        // Action
        List<Light> fromNull = RayGizmo.selectLights(null, camera);
        List<Light> fromEmpty = RayGizmo.selectLights(new ArrayList<Light>(), camera);

        // Assert
        assertThat(fromNull).hasSize(1);
        assertThat(fromEmpty).hasSize(1);
        assertThat(Vector3Dd.distance(fromNull.get(0).getPosition(),
            new Vector3Dd(1, 2, 3))).isLessThan(EPS);
        assertThat(fromNull.get(0).getEmission()).isEqualTo(new ColorRgb(1, 1, 1));
    }

    @Test
    void given_sceneLights_when_selected_then_areKept()
    {
        // 1. Arrange
        List<Light> lights = new ArrayList<Light>();
        lights.add(new PointLight(new Vector3Dd(0, 0, 9), new ColorRgb(1, 0, 0)));

        // Action
        List<Light> selected = RayGizmo.selectLights(lights, new Camera());

        // Assert
        assertThat(selected).isSameAs(lights);
    }

    @Test
    void given_surfaceQualityAndMaterial_when_created_then_areLitSurfacesInYellow()
    {
        // Action
        RendererConfiguration quality = RayGizmo.createSurfaceQuality();
        SimpleMaterial material = RayGizmo.createRollIndicatorMaterial();

        // Assert
        assertThat(quality.isSurfacesSet()).isTrue();
        assertThat(quality.isWiresSet()).isFalse();
        assertThat(quality.isPointsSet()).isFalse();
        assertThat(quality.isTextureSet()).isFalse();
        assertThat(material.getDiffuse()).isEqualTo(new ColorRgb(1.0, 0.9, 0.0));
        assertThat(material.getPhongExponent()).isEqualTo(64.0);
    }

    @Test
    void given_rollAngle_when_transformationAsked_then_turnsTheArrowFrameAroundZ()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)),
            Math.toRadians(90));
        gizmo.acquireSnapshot();
        Camera camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);

        // Action
        Matrix4x4d arrow = gizmo.getRollIndicatorModelMatrix(camera);
        Matrix4x4d fin = gizmo.getRollIndicatorTransformation(camera);

        // Assert
        // The local +X of the fin is the local +Y of the arrow
        Vector3Dd finX = fin.multiply(new Vector3Dd(1, 0, 0));
        Vector3Dd arrowY = arrow.multiply(new Vector3Dd(0, 1, 0));
        assertThat(finX.x()).isCloseTo(arrowY.x(), offset(EPS));
        assertThat(finX.y()).isCloseTo(arrowY.y(), offset(EPS));
        assertThat(finX.z()).isCloseTo(arrowY.z(), offset(EPS));
    }
}
