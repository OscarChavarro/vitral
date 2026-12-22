package vsdk.toolkit.render.doom;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomBspLeafTestFixtures;
import vsdk.toolkit.environment.scene.doom.DoomBspLineSegmentElevation;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The seg 0 of DoomBspLeafTestFixtures.splitLines, the right half of the top line of the room, over the wall of its side
in a viewport of 1000 x 800 pixels: the side is 128 x 128 map units, 300 pixels wide (0.3 of the viewport), so a map
unit is 300 / 128 pixels and the frame goes from 676 to 976 and from 56 to 356.
*/
class DoomBspLineSegmentElevationPainterTest
{
    private static final double EPS = 1.0e-6;
    private static final InputGizmo2DPainter.TextMeasurer MEASURER = new InputGizmo2DPainter.TextMeasurer()
    {
        @Override
        public int getTextWidth(String text, int fontSize)
        {
            return 10 * text.length();
        }

        @Override
        public int getTextHeight(int fontSize)
        {
            return fontSize;
        }
    };

    /**
    Images without textures or flats: the walls of the room have none
    */
    private static DoomMapMedia media()
    {
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        indexes.add(0);
        return new DoomMapMedia(new RGBColorPalette(), new ArrayList<String>(), new ArrayList<DoomPicture>(),
            new ArrayList<String>(), new ArrayList<DoomPicture>(), new DoomPicture(1, 1, 0, 0, indexes, indexes));
    }

    private static DoomBspLineSegmentElevation elevation()
    {
        return new DoomBspLineSegmentElevation(DoomBspLeafTestFixtures.splitLines(), media(), 0);
    }

    @Test
    void given_lineSegment_when_spanPlaced_then_itsPartOfTheFrameOfItsSide()
    {
        // Action
        final double[] span = DoomBspLineSegmentElevationPainter.calculateSpanRectangle(elevation(), 1000, 800);

        // Assert
        assertThat(span[0]).isCloseTo(826.0, offset(EPS));
        assertThat(span[1]).isCloseTo(56.0, offset(EPS));
        assertThat(span[2]).isCloseTo(976.0, offset(EPS));
        assertThat(span[3]).isCloseTo(356.0, offset(EPS));
    }

    @Test
    void given_lineSegment_when_spanPainted_then_veilCutFrameAndName()
    {
        // Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomBspLineSegmentElevationPainter.paintSpan(list, elevation(), 1000, 800, MEASURER);

        // Assert: the veil over the left half (the right one is the seg), the cut of the node, the four sides of the
        // frame and the name under it
        final List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives).hasSize(7);
        assertThat(primitives.get(0).getKind()).isEqualTo(Gizmo2DDrawList.Kind.POLYGON);
        assertThat(primitives.get(0).getX(0)).isCloseTo(676.0, offset(EPS));
        assertThat(primitives.get(0).getX(1)).isCloseTo(826.0, offset(EPS));
        assertThat(primitives.get(0).getOpacity()).isCloseTo(DoomBspLineSegmentElevationPainter.VEIL_OPACITY,
            offset(EPS));
        assertThat(primitives.get(1).getKind()).isEqualTo(Gizmo2DDrawList.Kind.LINE);
        assertThat(primitives.get(1).getX(0)).isCloseTo(826.0, offset(EPS));
        assertThat(primitives.get(1).getColor().getR()).isCloseTo(0.0, offset(EPS));
        assertThat(primitives.get(2).getColor().getR()).isCloseTo(1.0, offset(EPS));
        assertThat(primitives.get(6).getText()).isEqualTo("seg[0]  offset 64, length 64");
        assertThat(primitives.get(6).getY(0)).isCloseTo(356.0 + 8.0 + 10.0, offset(EPS));
    }
}
