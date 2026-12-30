package vsdk.toolkit.render.doom;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafBoundary;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafTestFixtures;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The leaf 0 of DoomBspLeafTestFixtures.splitRoom, the right half of the room,
with its three walls and the opening of the node 0 on x = 64, at the height
128, seen in a plan view of 400 x 200 pixels that frames the room.
*/
class DoomBspLeafPainterTest
{
    private static final double EPS = 1.0e-6;

    private static Camera planCamera()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        DoomViewerPlanView.frame(camera, new Vector3Dd(0, 0, 0), new Vector3Dd(128, 128, 128));
        camera.updateVectors();
        return camera;
    }

    private static DoomBspLeafBoundary boundaryOf(DoomMap map, int leaf)
    {
        return new DoomBspLeafBoundary(map, new DoomBspTree(map.getNodes()),
            new DoomBspLeafPolygons(map).getPolygon(leaf), leaf);
    }

    private static void expectColor(Gizmo3DDrawList.Primitive primitive, double r, double g, double b)
    {
        final ColorRgb color = primitive.getColor(0);
        assertThat(color.getR()).isCloseTo(r, offset(EPS));
        assertThat(color.getG()).isCloseTo(g, offset(EPS));
        assertThat(color.getB()).isCloseTo(b, offset(EPS));
    }

    private static ArrayList<String> textsOf(Gizmo2DDrawList list)
    {
        ArrayList<String> texts = new ArrayList<String>();
        final List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        for ( int i = 0; i < primitives.size(); i++ ) {
            texts.add(primitives.get(i).getText());
        }
        return texts;
    }

    @Test
    void given_leafAlone_when_painted_then_dashedOpeningThenWallsWithMarks()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomBspLeafPainter.paintLeaf(list, map, boundaryOf(map, 0), 128.0, planCamera(), true);

        // Assert
        assertThat(list.getPrimitives()).hasSize(2);
        final Gizmo3DDrawList.Primitive openings = list.getPrimitives().get(0);
        final Gizmo3DDrawList.Primitive walls = list.getPrimitives().get(1);
        assertThat(openings.getNumberOfVertices() % 6).isEqualTo(0);
        assertThat(openings.getNumberOfVertices()).isGreaterThan(6);
        assertThat(walls.getNumberOfVertices()).isEqualTo(3 * 6 + 3 * 6);
        expectColor(openings, 0.0, 1.0, 1.0);
        expectColor(walls, 1.0, 1.0, 0.0);
        assertThat(walls.getVertex(0).z()).isCloseTo(128.0, offset(EPS));
    }

    @Test
    void given_leafAmongOthers_when_painted_then_thinWallsWithoutMarks()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        DoomBspLeafPainter.paintLeaf(list, map, boundaryOf(map, 0), 128.0, planCamera(), false);

        // Assert
        assertThat(list.getPrimitives()).hasSize(2);
        assertThat(list.getPrimitives().get(1).getNumberOfVertices()).isEqualTo(3 * 6);
    }

    @Test
    void given_leafAlone_when_labeled_then_nameSegsAndNode()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();
        Gizmo2DDrawList alone = new Gizmo2DDrawList();
        Gizmo2DDrawList among = new Gizmo2DDrawList();

        // Action
        DoomBspLeafPainter.paintLabels(alone, map, boundaryOf(map, 0), 128.0, planCamera(), true);
        DoomBspLeafPainter.paintLabels(among, map, boundaryOf(map, 0), 128.0, planCamera(), false);

        // Assert
        assertThat(textsOf(alone)).containsExactly("s0", "0", "1", "2", "node 0");
        assertThat(textsOf(among)).containsExactly("s0");
    }

    @Test
    void given_leaf_when_hudPainted_then_nameSegsAndOpenings()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomBspLeafPainter.paintHud(list, map, boundaryOf(map, 0));

        // Assert
        assertThat(textsOf(list)).containsExactly(
            "Sub sector s0, sector 0",
            "seg 0: vertex 4 to 3, lineDef 0, front",
            "seg 1: vertex 3 to 2, lineDef 1, front",
            "seg 2: vertex 2 to 1, lineDef 2, front",
            "opening: partition of node 0");
        assertThat(list.getPrimitivesInDrawingOrder().get(0).getColor().getR()).isCloseTo(1.0, offset(EPS));
        assertThat(list.getPrimitivesInDrawingOrder().get(4).getColor().getR()).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_selectedLineSegment_when_hudPainted_then_itsRowIsWhite()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomBspLeafPainter.paintHud(list, map, boundaryOf(map, 1), 4);

        // Assert: the rows of the segs 3, 4 and 5, with the seg 4 in white
        final List<Gizmo2DDrawList.Primitive> rows = list.getPrimitivesInDrawingOrder();
        assertThat(rows.get(2).getText()).startsWith("seg 4:");
        assertThat(rows.get(1).getColor().getB()).isCloseTo(0.0, offset(EPS));
        assertThat(rows.get(2).getColor().getB()).isCloseTo(1.0, offset(EPS));
        assertThat(rows.get(3).getColor().getB()).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_leaf_when_figureHeightAsked_then_floorOfItsSector()
    {
        // Arrange
        final DoomMap map = DoomBspLeafTestFixtures.splitRoom();

        // Action
        final double height = DoomBspLeafPainter.getFigureHeight(map, 1);

        // Assert: the room has its floor at 0 and its ceiling at 128
        assertThat(height).isCloseTo(0.0, offset(EPS));
    }
}
