package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
A vertex at (100, 200) with the heights 0, 72 and 128, seen in a view of 400 x 200 pixels.
*/
class DoomMapVertexPainterTest
{
    private static final double EPS = 1.0e-6;

    private static DoomMapVertexColumn column()
    {
        ArrayList<Integer> heights = new ArrayList<Integer>();
        heights.add(0);
        heights.add(72);
        heights.add(128);
        return new DoomMapVertexColumn(17, new Vector2Di(100, 200), heights);
    }

    /** A plan view that shows 100 map units around the vertex up and down. */
    private static Camera planCamera(double halfHeight)
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        double half = halfHeight * DoomViewerPlanView.FILL;
        DoomViewerPlanView.frame(camera, new Vector3Dd(100 - half, 200 - half, 0), new Vector3Dd(100 + half, 200 + half,
            128));
        camera.updateVectors();
        return camera;
    }

    @Test
    void given_column_when_boxPainted_then_twelveEdgesFromTheLowestToTheHighest()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomMapVertexPainter.paintBox(list, column(), 8.0, false);

        // Assert
        Gizmo3DDrawList.Primitive edges = list.getPrimitives().get(0);
        assertThat(list.getPrimitives()).hasSize(1);
        assertThat(edges.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(edges.getNumberOfVertices()).isEqualTo(24);
        for ( int i = 0; i < 24; i++ ) {
            assertThat(Math.abs(edges.getVertex(i).x() - 100.0)).isCloseTo(4.0, offset(EPS));
            assertThat(Math.abs(edges.getVertex(i).y() - 200.0)).isCloseTo(4.0, offset(EPS));
            assertThat(edges.getVertex(i).z()).isIn(0.0, 128.0);
        }
    }

    @Test
    void given_column_when_pointsPainted_then_aRedPointAtEachHeight()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomMapVertexPainter.paintPoints(list, column(), true);

        // Assert
        Gizmo3DDrawList.Primitive points = list.getPrimitives().get(0);
        assertThat(points.getKind()).isEqualTo(Gizmo3DDrawList.Kind.POINTS);
        assertThat(points.getNumberOfVertices()).isEqualTo(3);
        assertThat(points.getVertex(1).z()).isCloseTo(72.0, offset(EPS));
        assertThat(points.getColor(0).r()).isCloseTo(1.0, offset(EPS));
        assertThat(points.getColor(0).g()).isCloseTo(0.0, offset(EPS));
        assertThat(points.getPointSize()).isCloseTo(DoomMapVertexPainter.EMPHASIZED_POINT_SIZE, offset(EPS));
    }

    @Test
    void given_planView_when_labelPainted_then_theIndexBesideTheSquare()
    {
        // Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Camera camera = planCamera(100.0);

        // Action
        DoomMapVertexPainter.paintLabel(list, column(), camera, 8.0, false);

        // Assert: a map unit is a pixel, and the vertex is at the center of the view
        Gizmo2DDrawList.Primitive label = list.getPrimitivesInDrawingOrder().get(0);
        assertThat(label.getText()).isEqualTo("17");
        assertThat(label.getX(0)).isCloseTo(200.0 + 4.0 + DoomMapVertexPainter.LABEL_GAP, offset(EPS));
        assertThat(label.getY(0)).isCloseTo(100.0, offset(EPS));
    }

    @Test
    void given_vertexOutOfTheView_when_labelPainted_then_nothing()
    {
        // Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Camera camera = planCamera(100.0);
        camera.setPosition(camera.getPosition().add(new Vector3Dd(1000, 0, 0)));
        camera.updateVectors();

        // Action
        DoomMapVertexPainter.paintLabel(list, column(), camera, 8.0, false);

        // Assert
        assertThat(list.getPrimitivesInDrawingOrder()).isEmpty();
    }

    @Test
    void given_camera_when_boxSized_then_neverLostInThePlanView()
    {
        // Arrange
        Camera near = planCamera(100.0);
        Camera far = planCamera(2000.0);
        Camera perspective = new Camera();

        // Action / Assert: 20 map units per pixel in the far view
        assertThat(DoomMapVertexPainter.getBoxSize(near)).isCloseTo(10.0, offset(EPS));
        assertThat(DoomMapVertexPainter.getBoxSize(far)).isCloseTo(200.0, offset(EPS));
        assertThat(DoomMapVertexPainter.getBoxSize(perspective)).isCloseTo(DoomMapVertexPainter.BOX_SIZE,
            offset(EPS));
    }

    @Test
    void given_vertexNearTheRightSide_when_notePainted_then_wholeInsideTheView()
    {
        // Arrange: a text of 100 x 20 pixels
        InputGizmo2DPainter.TextMeasurer measurer = new InputGizmo2DPainter.TextMeasurer() {
            @Override
            public int getTextWidth(String text, int fontSize)
            {
                return 100;
            }

            @Override
            public int getTextHeight(int fontSize)
            {
                return 20;
            }
        };
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action: the vertex is at the pixel (390, 100)
        DoomMapVertexPainter.paintNote(list, new Vector3Dd(290, 200, 0), "note", planCamera(100.0), measurer);

        // Assert
        Gizmo2DDrawList.Primitive label = list.getPrimitivesInDrawingOrder().get(0);
        assertThat(label.getText()).isEqualTo("note");
        assertThat(label.getX(0)).isCloseTo(350.0 - DoomMapVertexPainter.NOTE_GAP, offset(EPS));
        assertThat(label.getY(0)).isCloseTo(90.0 - DoomMapVertexPainter.NOTE_GAP, offset(EPS));
    }
}
