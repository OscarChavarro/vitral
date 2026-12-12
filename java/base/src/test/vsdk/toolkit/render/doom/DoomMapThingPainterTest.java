package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The blocks of the things for a size of 192 map units: the arrow is the arrow of the player, 192 long, 48 wide at its
shaft, 128 at its head and 32 high.
*/
class DoomMapThingPainterTest
{
    private static final double EPS = 1.0e-9;
    private static final double SIZE = 192.0;

    @Test
    void given_arrow_when_outlined_then_sevenCornersPointingToX()
    {
        // Arrange
        DoomMapThingShape shape = DoomMapThingShape.ARROW;

        // Action
        ArrayList<Vector3Dd> outline = DoomMapThingPainter.createOutline(shape, SIZE);

        // Assert
        assertThat(outline).hasSize(7);
        assertThat(outline.get(0).x()).isCloseTo(-96.0, offset(EPS));
        assertThat(outline.get(0).y()).isCloseTo(-24.0, offset(EPS));
        assertThat(outline.get(1).x()).isCloseTo(16.0, offset(EPS));
        assertThat(outline.get(2).y()).isCloseTo(-64.0, offset(EPS));
        assertThat(outline.get(3).x()).isCloseTo(96.0, offset(EPS));
        assertThat(outline.get(3).y()).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_eachShape_when_outlined_then_counterclockwiseAndOfItsCorners()
    {
        // Arrange
        final DoomMapThingShape[] shapes = DoomMapThingShape.values();
        final int[] corners = {7, 12, 12, 4, 4, 8, 3};

        for ( int i = 0; i < shapes.length; i++ ) {
            // Action
            ArrayList<Vector3Dd> outline = DoomMapThingPainter.createOutline(shapes[i], SIZE);

            // Assert
            assertThat(outline).hasSize(corners[i]);
            assertThat(signedArea(outline)).isPositive();
        }
    }

    @Test
    void given_eachShape_when_built_then_aValidPrism()
    {
        // Arrange
        DoomMapThingPainter painter = new DoomMapThingPainter(SIZE);
        final DoomMapThingShape[] shapes = DoomMapThingShape.values();

        for ( int i = 0; i < shapes.length; i++ ) {
            // Action
            PolyhedralBoundedSolid solid = painter.getSolid(shapes[i]);

            // Assert
            final int corners = DoomMapThingPainter.createOutline(shapes[i], SIZE).size();
            assertThat(solid.getVerticesList().size()).isEqualTo(2 * corners);
            assertThat(solid.getPolygonsList().size()).isEqualTo(corners + 2);
            final double[] minMax = solid.getMinMax();
            assertThat(minMax[2]).isCloseTo(0.0, offset(EPS));
            assertThat(minMax[5]).isCloseTo(32.0, offset(EPS));
            assertThat(painter.getSolid(shapes[i])).isSameAs(solid);
        }
    }

    @Test
    void given_categories_when_shaped_then_arrowsForPlayersAndMonstersAndAStarForTeleports()
    {
        // Arrange
        DoomMapThingPainter painter = new DoomMapThingPainter(SIZE);

        // Action
        PolyhedralBoundedSolid player = painter.getSolid(DoomMapThingCategory.PLAYER_START);
        PolyhedralBoundedSolid monster = painter.getSolid(DoomMapThingCategory.MONSTER);

        // Assert
        assertThat(monster).isSameAs(player);
        assertThat(DoomMapThingPainter.getShape(DoomMapThingCategory.TELEPORT_DESTINATION))
            .isEqualTo(DoomMapThingShape.STAR);
        assertThat(DoomMapThingPainter.getColor(DoomMapThingCategory.PLAYER_START).getB()).isCloseTo(0.0, offset(EPS));
        assertThat(DoomMapThingPainter.getColor(DoomMapThingCategory.MONSTER).getR()).isGreaterThan(0.8);
        assertThat(DoomMapThingPainter.getMaterial(DoomMapThingCategory.PLAYER_START).getAmbient().getG())
            .isCloseTo(0.3825, offset(EPS));
    }

    @Test
    void given_thingFacingNorth_when_placed_then_itsTipPointsToY()
    {
        // Arrange
        Matrix4x4d model = DoomMapThingPainter.getModelMatrix(100.0, 200.0, 8.0, Math.PI / 2.0);

        // Action
        Vector3Dd tip = model.multiply(new Vector3Dd(96.0, 0.0, 0.0));

        // Assert
        assertThat(tip.x()).isCloseTo(100.0, offset(1.0e-6));
        assertThat(tip.y()).isCloseTo(296.0, offset(1.0e-6));
        assertThat(tip.z()).isCloseTo(10.0, offset(1.0e-6));
    }

    private static double signedArea(ArrayList<Vector3Dd> outline)
    {
        double area = 0.0;
        for ( int i = 0; i < outline.size(); i++ ) {
            final Vector3Dd a = outline.get(i);
            final Vector3Dd b = outline.get((i + 1) % outline.size());
            area += a.x() * b.y() - b.x() * a.y();
        }
        return area / 2.0;
    }
}
