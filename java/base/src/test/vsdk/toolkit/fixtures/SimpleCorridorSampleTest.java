package vsdk.toolkit.fixtures;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the geometry of the sample corridor scene.
*/
class SimpleCorridorSampleTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_defaultCorridor_when_painted_then_tilesInColorGroups()
    {
        // 1. Arrange
        SimpleCorridorSample corridor = new SimpleCorridorSample();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        corridor.paint(list);

        // Assert
        // Floor and ceiling (room and 4 corridors each), 4 end walls and 2
        // side walls per corridor
        assertThat(list.getPrimitives()).hasSize(5 + 5 + 4 + 8);
        int quads = 0;
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            assertThat(p.getKind()).isEqualTo(Gizmo3DDrawList.Kind.TRIANGLES);
            assertThat(p.isTranslucent()).isFalse();
            quads += p.getNumberOfVertices() / 6;
        }
        assertThat(quads).isEqualTo(2 * (6 * 6 + 4 * 20 * 6) + 4 * 4 * 6 +
            4 * (4 * 20 + 20 * 4));
        assertThat(list.getPrimitives().get(0).getColor(0))
            .isEqualTo(SimpleCorridorSample.FLOOR_COLOR);
        assertThat(list.getPrimitives().get(5).getColor(0))
            .isEqualTo(SimpleCorridorSample.CEILING_COLOR);
        assertThat(list.getPrimitives().get(12).getColor(0))
            .isEqualTo(SimpleCorridorSample.END_WALL_COLORS[2]);
        assertThat(list.getPrimitives().get(21).getColor(0))
            .isEqualTo(SimpleCorridorSample.SIDE_WALL_COLOR);
    }

    @Test
    void given_defaultCorridor_when_painted_then_floorTilesAreUnderTheFloorAndFaceUp()
    {
        // 1. Arrange
        SimpleCorridorSample corridor = new SimpleCorridorSample();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        corridor.paint(list);

        // Assert
        Gizmo3DDrawList.Primitive room = list.getPrimitives().get(0);
        Vector3Dd a = room.getVertex(0);
        Vector3Dd b = room.getVertex(1);
        Vector3Dd c = room.getVertex(2);
        assertThat(a.x()).isCloseTo(-3 + 0.025, offset(EPS));
        assertThat(a.y()).isCloseTo(-3 + 0.025, offset(EPS));
        assertThat(a.z()).isCloseTo(-SimpleCorridorSample.ROOM_FLOOR_OFFSET, offset(EPS));
        assertThat(b.subtract(a).crossProduct(c.subtract(a)).z()).isGreaterThan(0);
        // The ceiling faces down, at the height of the corridor
        Gizmo3DDrawList.Primitive ceiling = list.getPrimitives().get(5);
        Vector3Dd d = ceiling.getVertex(0);
        Vector3Dd e = ceiling.getVertex(1);
        Vector3Dd f = ceiling.getVertex(2);
        assertThat(d.z()).isCloseTo(corridor.getHeight() +
            SimpleCorridorSample.ROOM_FLOOR_OFFSET, offset(EPS));
        assertThat(e.subtract(d).crossProduct(f.subtract(d)).z()).isLessThan(0);
    }

    @Test
    void given_defaultCorridor_when_reading_then_itsTilesMeasureOneUnit()
    {
        // Action
        SimpleCorridorSample corridor = new SimpleCorridorSample();

        // Assert
        assertThat(corridor.getWidth()).isEqualTo(6.0);
        assertThat(corridor.getWidthTiles()).isEqualTo(6);
        assertThat(corridor.getLength()).isEqualTo(20.0);
        assertThat(corridor.getLengthTiles()).isEqualTo(20);
        assertThat(corridor.getHeight()).isEqualTo(4.0);
        assertThat(corridor.getHeightTiles()).isEqualTo(4);
        // The space between tiles leaves the first one at half of it from
        // the wall, as the painted floor shows
        assertThat(corridor.getInterSpace()).isEqualTo(0.05);
    }
}
