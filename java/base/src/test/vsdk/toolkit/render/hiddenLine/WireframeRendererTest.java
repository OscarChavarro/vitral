package vsdk.toolkit.render.hiddenLine;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class WireframeRendererTest
{
    private static Camera createCamera()
    {
        final Camera camera = new Camera();

        camera.setPosition(new Vector3Dd(1, -5, 3));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(2, 1, 0));
        camera.updateViewportResize(300, 200);
        return camera;
    }

    /// A triangle whose vertices are in the projectors of three pixels
    private static ArrayList<SimpleBody> createScene(Camera camera, int[][] pixels)
    {
        final TriangleMesh mesh = new TriangleMesh();
        final SimpleBody body = new SimpleBody();

        mesh.initVertexPositionsArray(3);
        mesh.initTriangleArrays(1);
        for ( int i = 0; i < 3; i++ ) {
            final Ray ray = new CameraRaySampler(camera).generateRay(pixels[i][0], pixels[i][1]);
            final Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(4 + 5*i));

            mesh.getVertexPositions()[3*i] = p.x();
            mesh.getVertexPositions()[3*i + 1] = p.y();
            mesh.getVertexPositions()[3*i + 2] = p.z();
            mesh.getTriangleIndexes()[i] = i;
        }
        body.setGeometry(mesh);
        return new ArrayList<>(List.of(body));
    }

    /// Coordinate in the range [-1, 1] of a pixel, as seen by its projector
    private static void expectPixel(Vector3Dd actual, int[] pixel)
    {
        assertThat(actual.x()).isCloseTo(pixel[0]/150.0 - 1, within(1.0e-6));
        assertThat(actual.y()).isCloseTo(1 - (pixel[1] + 1)/100.0, within(1.0e-6));
    }

    /// The objects used to be projected smaller than they are seen
    @Test
    void given_aMesh_when_drawn_then_itsVerticesAreInTheirPixels()
    {
        // 1. Arrange
        final int[][] pixels = {{40, 60}, {250, 90}, {100, 180}};
        final Camera camera = createCamera();
        final ArrayList<SimpleBody> scene = createScene(camera, pixels);
        final Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        WireframeRenderer.execute(lines, scene, camera);

        // Assert
        assertThat(lines.getNumLines()).isEqualTo(3);
        for ( int i = 0; i < 3; i++ ) {
            expectPixel(lines.get2DLine(i)[0], pixels[i]);
            expectPixel(lines.get2DLine(i)[1], pixels[(i + 1) % 3]);
        }
    }

    /// Only the visible part is drawn: its ends are in the borders of the viewport
    @Test
    void given_aMeshWiderThanTheView_when_drawn_then_itIsClippedToTheViewport()
    {
        // 1. Arrange
        final Camera camera = createCamera();
        final ArrayList<SimpleBody> scene =
            createScene(camera, new int[][] {{-60, 60}, {400, 60}, {150, -700}});
        final Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        WireframeRenderer.execute(lines, scene, camera);

        // Assert
        assertThat(lines.getNumLines()).isPositive();
        assertThat(lines.get2DLine(0)[0].x()).isCloseTo(-1, within(1.0e-4));
        assertThat(lines.get2DLine(0)[0].y()).isCloseTo(0.39, within(1.0e-4));
        assertThat(lines.get2DLine(0)[1].x()).isCloseTo(1, within(1.0e-4));
        assertThat(lines.get2DLine(0)[1].y()).isCloseTo(0.39, within(1.0e-4));
    }
}
