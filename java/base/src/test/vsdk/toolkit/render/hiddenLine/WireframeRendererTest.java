package vsdk.toolkit.render.hiddenLine;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.environment.geometry.volume.Box;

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

    private static final double TAN_30 = 0.57735026918962576451;

    private static SimpleBody createTriangle(Vector3Dd a, Vector3Dd b, Vector3Dd c)
    {
        final Vector3Dd[] p = {a, b, c};
        final TriangleMesh mesh = new TriangleMesh();
        final SimpleBody body = new SimpleBody();

        mesh.initVertexPositionsArray(3);
        mesh.initTriangleArrays(1);
        for ( int i = 0; i < 3; i++ ) {
            mesh.getVertexPositions()[3*i] = p[i].x();
            mesh.getVertexPositions()[3*i + 1] = p[i].y();
            mesh.getVertexPositions()[3*i + 2] = p[i].z();
            mesh.getTriangleIndexes()[i] = i;
        }
        body.setGeometry(mesh);
        return body;
    }

    /// The first side of a triangle, from a to b, drawn by the default camera
    private static void expectFirstLine(Vector3Dd a, Vector3Dd b, double x0, double y0, double x1, double y1)
    {
        final Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        WireframeRenderer.execute(lines,
            new ArrayList<>(List.of(createTriangle(a, b, new Vector3Dd(-0.5, 0, 1.5)))), new Camera());

        assertThat(lines.getNumLines()).isPositive();
        assertThat(lines.get2DLine(0)[0].x()).isCloseTo(x0, within(1.0e-4));
        assertThat(lines.get2DLine(0)[0].y()).isCloseTo(y0, within(1.0e-4));
        assertThat(lines.get2DLine(0)[1].x()).isCloseTo(x1, within(1.0e-3));
        assertThat(lines.get2DLine(0)[1].y()).isCloseTo(y1, within(1.0e-3));
    }

    /// The edges of a solid, not the triangles of its faces: each corner of a
    /// box ends three lines, at (x, z - 1)/(depth*tan(30 degrees)) for a camera
    /// at (0, -5, 1) that looks along +y with a field of view of 60 degrees
    @Test
    void given_aBox_when_drawn_then_itsEdgesAreInTheirPlaces()
    {
        // 1. Arrange
        final SimpleBody body = new SimpleBody();
        body.setGeometry(new Box(1, 1, 1));
        final ArrayList<SimpleBody> scene = new ArrayList<>(List.of(new SimpleBody(), body));
        final Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        WireframeRenderer.execute(lines, scene, new Camera());

        // Assert
        assertThat(lines.getNumLines()).isEqualTo(12);
        for ( int corner = 0; corner < 8; corner++ ) {
            final double depth = (corner & 1) != 0 ? 4.5 : 5.5;
            final double u = ((corner & 2) != 0 ? 0.5 : -0.5)/(depth*TAN_30);
            final double v = ((corner & 4) != 0 ? -0.5 : -1.5)/(depth*TAN_30);
            int ends = 0;
            for ( int i = 0; i < 12; i++ ) {
                for ( int k = 0; k < 2; k++ ) {
                    final Vector3Dd p = lines.get2DLine(i)[k];
                    ends += Math.abs(p.x() - u) < 1.0e-6 && Math.abs(p.y() - v) < 1.0e-6 ? 1 : 0;
                }
            }
            assertThat(ends).as("corner " + corner).isEqualTo(3);
        }
    }

    @Test
    void given_aLineOutOfTheView_when_drawn_then_isClippedToTheLowerNearAndFarPlanes()
    {
        // Action / Assert: down from the center of the view
        expectFirstLine(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -10), 0, 0, 0, -1);
        // To a point behind the camera, by x = 0.01 at the near plane (depth 0.05)
        expectFirstLine(new Vector3Dd(0.5, 0, 1), new Vector3Dd(0.5 - 0.49*10/4.95, -10, 1),
            0.5/(5*TAN_30), 0, 0.01/(0.05*TAN_30), 0);
        // To a point at depth 200, by x = 20*95/195 at the far plane (depth 100)
        expectFirstLine(new Vector3Dd(0, 0, 1), new Vector3Dd(20, 195, 1), 0, 0, 20*95/195.0/(100*TAN_30), 0);
    }

    @Test
    void given_aTriangleBehindTheCamera_when_drawn_then_thereAreNoLines()
    {
        // 1. Arrange
        final Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        WireframeRenderer.execute(lines, new ArrayList<>(List.of(createTriangle(
            new Vector3Dd(0, -6, 1), new Vector3Dd(1, -7, 1), new Vector3Dd(0, -8, 2)))), new Camera());

        // Assert
        assertThat(lines.getNumLines()).isZero();
    }
}
