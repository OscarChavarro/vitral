package vsdk.toolkit.render.doom;

import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomColorMap;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The HUD of a light map over a viewport of 1000 x 500 pixels, for a palette of
4 colors: both bars are 400 pixels high from y = 50 and 24 pixels wide, A from
x = 856 and B from x = 928, and each band is 100 pixels high.
*/
class DoomColorMapPainterTest
{
    private static final double EPS = 1.0e-9;
    private static final int WIDTH = 1000;
    private static final int HEIGHT = 500;
    private static final ColorRgb RED = new ColorRgb(1, 0, 0);
    private static final ColorRgb GREEN = new ColorRgb(0, 1, 0);
    private static final ColorRgb BLUE = new ColorRgb(0, 0, 1);
    private static final ColorRgb WHITE = new ColorRgb(1, 1, 1);

    private static RGBColorPalette createPalette()
    {
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(4);
        palette.setColorAt(0, RED);
        palette.setColorAt(1, GREEN);
        palette.setColorAt(2, BLUE);
        palette.setColorAt(3, WHITE);
        return palette;
    }

    /** A map that darkens every color to the next one, and the last to the first. */
    private static DoomColorMap createMap()
    {
        return new DoomColorMap(new byte[] {1, 2, 3, 0});
    }

    @Test
    void given_paletteAndMap_when_remapped_then_eachColorTakesTheColorOfItsIndex()
    {
        // 1. Arrange
        RGBColorPalette palette = createPalette();

        // Action
        RGBColorPalette remapped = createMap().remap(palette);

        // Assert
        assertThat(remapped.size()).isEqualTo(4);
        assertThat(remapped.getColorAt(0)).isEqualTo(GREEN);
        assertThat(remapped.getColorAt(1)).isEqualTo(BLUE);
        assertThat(remapped.getColorAt(2)).isEqualTo(WHITE);
        assertThat(remapped.getColorAt(3)).isEqualTo(RED);
        assertThat(palette.getColorAt(0)).isEqualTo(RED);
    }

    @Test
    void given_paletteAndMap_when_painted_then_barsAOfThePaletteAndBOfTheMap()
    {
        // 1. Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomColorMapPainter.paint(list, createPalette(), createMap(), WIDTH, HEIGHT);

        // Assert
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives).hasSize(2 * (4 + 4) + 2 + 7);
        Gizmo2DDrawList.Primitive firstOfA = primitives.get(0);
        assertThat(firstOfA.getX(0)).isCloseTo(856, offset(EPS));
        assertThat(firstOfA.getY(0)).isCloseTo(50, offset(EPS));
        assertThat(firstOfA.getColor()).isEqualTo(RED);
        Gizmo2DDrawList.Primitive firstOfB = primitives.get(8);
        assertThat(firstOfB.getX(0)).isCloseTo(928, offset(EPS));
        assertThat(firstOfB.getColor()).isEqualTo(GREEN);
        Gizmo2DDrawList.Primitive a = primitives.get(16);
        assertThat(a.getText()).isEqualTo("A");
        assertThat(a.getX(0)).isCloseTo(868, offset(EPS));
        assertThat(a.getY(0)).isCloseTo(25, offset(EPS));
        Gizmo2DDrawList.Primitive b = primitives.get(17);
        assertThat(b.getText()).isEqualTo("B");
        assertThat(b.getX(0)).isCloseTo(940, offset(EPS));
        Gizmo2DDrawList.Primitive arrowTail = primitives.get(18);
        assertThat(arrowTail.getKind()).isEqualTo(Gizmo2DDrawList.Kind.LINE);
        assertThat(arrowTail.getX(0)).isCloseTo(890, offset(EPS));
        assertThat(arrowTail.getY(0)).isCloseTo(22, offset(EPS));
        Gizmo2DDrawList.Primitive arrowTip = primitives.get(21);
        assertThat(arrowTip.getX(0)).isCloseTo(918, offset(EPS));
        assertThat(arrowTip.getY(0)).isCloseTo(25, offset(EPS));
    }

    @Test
    void given_emptyPalette_when_painted_then_nothing()
    {
        // 1. Arrange
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(0);
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomColorMapPainter.paint(list, palette, createMap(), WIDTH, HEIGHT);

        // Assert
        assertThat(list.isEmpty()).isTrue();
    }
}
