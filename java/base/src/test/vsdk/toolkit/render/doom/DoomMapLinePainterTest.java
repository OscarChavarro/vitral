package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapLineSideFrame;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
A line from the vertex 17 at (-50, 0) to the vertex 18 at (50, 0) with the heights 0, 72 and 128, seen in a view of
400 x 200 pixels.
*/
class DoomMapLinePainterTest
{
    private static final double EPS = 1.0e-6;

    /** A text of 40 x 20 pixels */
    private static final InputGizmo2DPainter.TextMeasurer MEASURER = new InputGizmo2DPainter.TextMeasurer() {
        @Override
        public int getTextWidth(String text, int fontSize)
        {
            return 40;
        }

        @Override
        public int getTextHeight(int fontSize)
        {
            return 20;
        }
    };

    private static DoomMapVertexColumn column(int index, int x)
    {
        ArrayList<Integer> heights = new ArrayList<Integer>();
        heights.add(0);
        heights.add(72);
        heights.add(128);
        return new DoomMapVertexColumn(index, new Vector2Di(x, 0), heights);
    }

    private static ArrayList<DoomMapLineFrame> frames()
    {
        ArrayList<DoomMapLineFrame> frames = new ArrayList<DoomMapLineFrame>();
        frames.add(new DoomMapLineFrame(3, column(17, -50), column(18, 50)));
        return frames;
    }

    private static ArrayList<DoomMapLineSideFrame> sides(int startX, int endX)
    {
        ArrayList<DoomMapLineSideFrame> sides = new ArrayList<DoomMapLineSideFrame>();
        sides.add(new DoomMapLineSideFrame(5, 2, new DoomMapLineFrame(3, column(17, startX), column(18, endX))));
        return sides;
    }

    /** The least (0) and the greatest (1) y of the mark of the lowest height, after the lines of the three heights */
    private static double[] extentOfTheMark(ArrayList<DoomMapLineSideFrame> sides, double width,
                                            double markLength)
    {
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        DoomMapLinePainter.paintSides(list, sides, planCamera(), width, markLength);
        Gizmo3DDrawList.Primitive triangles = list.getPrimitives().get(0);
        assertThat(triangles.getNumberOfVertices()).isEqualTo(6 * 6);
        double[] extent = {1000.0, -1000.0};
        for ( int i = 18; i < 24; i++ ) {
            assertThat(Math.abs(triangles.getVertex(i).x())).isCloseTo(width / 2.0, offset(EPS));
            extent[0] = Math.min(extent[0], triangles.getVertex(i).y());
            extent[1] = Math.max(extent[1], triangles.getVertex(i).y());
        }
        return extent;
    }

    /** A plan view where a map unit is a pixel */
    private static Camera planCamera()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        double half = 100.0 * DoomViewerPlanView.FILL;
        DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
        camera.updateVectors();
        return camera;
    }

    /** The eyes of a player at a distance of the line, looking at it */
    private static Camera eyes(double distance)
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, -distance, 72));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 1000, 72));
        camera.setFov(90.0);
        camera.setNearPlaneDistance(1.0);
        camera.updateVectors();
        return camera;
    }

    @Test
    void given_planView_when_framesPainted_then_aYellowQuadrilateralAtEachHeight()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomMapLinePainter.paintFrames(list, frames(), planCamera(), true);

        // Assert: the vertical lines are points from above, without quadrilaterals
        Gizmo3DDrawList.Primitive triangles = list.getPrimitives().get(0);
        assertThat(list.getPrimitives()).hasSize(1);
        assertThat(triangles.getKind()).isEqualTo(Gizmo3DDrawList.Kind.TRIANGLES);
        assertThat(triangles.getNumberOfVertices()).isEqualTo(3 * 6);
        for ( int i = 0; i < 18; i++ ) {
            assertThat(Math.abs(triangles.getVertex(i).x())).isCloseTo(50.0, offset(EPS));
            assertThat(Math.abs(triangles.getVertex(i).y())).isCloseTo(DoomMapLinePainter.EMPHASIZED_WIDTH / 2.0,
                offset(EPS));
        }
        assertThat(triangles.getColor(0).r()).isCloseTo(1.0, offset(EPS));
        assertThat(triangles.getColor(0).g()).isCloseTo(1.0, offset(EPS));
        assertThat(triangles.getColor(0).b()).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_eyesOfThePlayer_when_framesPainted_then_theSameWidthInPixelsAtAnyDistance()
    {
        for ( double distance = 100.0; distance < 1000.0; distance *= 3.0 ) {
            // Arrange
            Gizmo3DDrawList list = new Gizmo3DDrawList();
            Camera camera = eyes(distance);

            // Action
            DoomMapLinePainter.paintFrames(list, frames(), camera, false);

            // Assert: the line at the height 72 goes through the center of the view
            Gizmo3DDrawList.Primitive triangles = list.getPrimitives().get(0);
            assertThat(triangles.getNumberOfVertices()).isEqualTo(5 * 6);
            Vector3Dd one = camera.projectPoint(triangles.getVertex(6));
            Vector3Dd other = camera.projectPoint(triangles.getVertex(11));
            assertThat(one.x()).isCloseTo(other.x(), offset(1.0e-3));
            assertThat(Math.abs(one.y() - other.y())).isCloseTo(DoomMapLinePainter.WIDTH, offset(1.0e-3));
        }
    }

    @Test
    void given_lineThatGoesBehindThePlayer_when_framesPainted_then_onlyItsPartInFront()
    {
        // Arrange: the player on the line looks along it, from its middle and a little to its side
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        camera.setPosition(new Vector3Dd(0, 5, 40));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(1000, 5, 40));
        camera.setNearPlaneDistance(1.0);
        camera.updateVectors();

        // Action
        DoomMapLinePainter.paintFrames(list, frames(), camera, false);

        // Assert: the vertical line behind is not there
        Gizmo3DDrawList.Primitive triangles = list.getPrimitives().get(0);
        assertThat(triangles.getNumberOfVertices()).isEqualTo(4 * 6);
        for ( int i = 0; i < triangles.getNumberOfVertices(); i++ ) {
            assertThat(triangles.getVertex(i).x()).isGreaterThan(0.9);
        }
    }

    @Test
    void given_planView_when_labelsPainted_then_theNumbersBeyondTheEnds()
    {
        // Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomMapLinePainter.paintLabels(list, frames().get(0), planCamera(), MEASURER);

        // Assert
        double distance = DoomMapLinePainter.LABEL_GAP + 20.0;
        Gizmo2DDrawList.Primitive start = list.getPrimitivesInDrawingOrder().get(0);
        Gizmo2DDrawList.Primitive end = list.getPrimitivesInDrawingOrder().get(1);
        assertThat(start.getText()).isEqualTo("17");
        assertThat(start.getX(0)).isCloseTo(150.0 - distance, offset(EPS));
        assertThat(start.getY(0)).isCloseTo(100.0, offset(EPS));
        assertThat(end.getText()).isEqualTo("18");
        assertThat(end.getX(0)).isCloseTo(250.0 + distance, offset(EPS));
        assertThat(end.getColor().b()).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_endOutOfTheView_when_labelsPainted_then_onlyTheOther()
    {
        // Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Camera camera = planCamera();
        camera.setPosition(camera.getPosition().add(new Vector3Dd(200, 0, 0)));
        camera.updateVectors();

        // Action
        DoomMapLinePainter.paintLabels(list, frames().get(0), camera, MEASURER);

        // Assert: over the end, as there is no direction
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(1);
        Gizmo2DDrawList.Primitive end = list.getPrimitivesInDrawingOrder().get(0);
        assertThat(end.getText()).isEqualTo("18");
        assertThat(end.getX(0)).isCloseTo(50.0, offset(EPS));
        assertThat(end.getY(0)).isCloseTo(90.0 - DoomMapLinePainter.LABEL_GAP, offset(EPS));
    }

    @Test
    void given_edgesInBothDirections_when_sidesPainted_then_theMarkFromTheMiddleToTheRight()
    {
        // Action: to the east the right is the south, and to the west it is the north
        double[] east = extentOfTheMark(sides(-50, 50), DoomMapLinePainter.RING_SIDE_WIDTH,
            DoomMapLinePainter.MARK_LENGTH);
        double[] west = extentOfTheMark(sides(50, -50), DoomMapLinePainter.SELECTED_SIDE_WIDTH,
            DoomMapLinePainter.EMPHASIZED_MARK_LENGTH);

        // Assert
        assertThat(east[0]).isCloseTo(-DoomMapLinePainter.MARK_LENGTH, offset(EPS));
        assertThat(east[1]).isCloseTo(0.0, offset(EPS));
        assertThat(west[0]).isCloseTo(0.0, offset(EPS));
        assertThat(west[1]).isCloseTo(DoomMapLinePainter.EMPHASIZED_MARK_LENGTH, offset(EPS));
    }

    @Test
    void given_shortEdge_when_sidesPainted_then_theMarkInProportionToIt()
    {
        // Action
        double[] extent = extentOfTheMark(sides(-5, 5), DoomMapLinePainter.RING_SIDE_WIDTH,
            DoomMapLinePainter.MARK_LENGTH);

        // Assert
        assertThat(extent[0]).isCloseTo(-10.0 * DoomMapLinePainter.MARK_PROPORTION, offset(EPS));
    }

    @Test
    void given_eyesOfThePlayer_when_sidesPainted_then_aMarkAtEachHeight()
    {
        // Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomMapLinePainter.paintSides(list, sides(-50, 50), eyes(100.0), DoomMapLinePainter.WIDTH,
            DoomMapLinePainter.MARK_LENGTH);

        // Assert: the mark at the height of the eyes is seen along its direction, without quadrilateral
        assertThat(list.getPrimitives().get(0).getNumberOfVertices()).isEqualTo((5 + 2) * 6);
    }
}
