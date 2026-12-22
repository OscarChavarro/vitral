package vsdk.toolkit.render;

import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The HUD bar of a palette of 4 colors over a viewport of 1000 x 500 pixels:
the bar is 400 pixels high from y = 50, 24 pixels wide from x = 928, and
each band is 100 pixels high.
*/
class RGBColorPalettePainterTest
{
    private static final double EPS = 1.0e-9;
    private static final int WIDTH = 1000;
    private static final int HEIGHT = 500;
    // Ten pixels per character, twenty of height
    private static final InputGizmo2DPainter.TextMeasurer MEASURER =
        new InputGizmo2DPainter.TextMeasurer() {
            @Override
            public int getTextWidth(String text, int fontSize)
            {
                return 10 * text.length();
            }

            @Override
            public int getTextHeight(int fontSize)
            {
                return 20;
            }
        };

    private static RGBColorPalette createPalette()
    {
        RGBColorPalette palette = new RGBColorPalette();

        palette.init(4);
        palette.setColorAt(2, new ColorRgb(1, 0, 0));
        return palette;
    }

    @Test
    void given_paletteWithoutSelection_when_painted_then_bandsFrameAndName()
    {
        // 1. Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, createPalette(), "palette[0]", -1, WIDTH, HEIGHT, MEASURER);

        // Assert
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives).hasSize(4 + 4 + 1);
        Gizmo2DDrawList.Primitive band = primitives.get(2);
        assertThat(band.getKind()).isEqualTo(Gizmo2DDrawList.Kind.POLYGON);
        assertThat(band.getX(0)).isCloseTo(928, offset(EPS));
        assertThat(band.getY(0)).isCloseTo(250, offset(EPS));
        assertThat(band.getY(2)).isCloseTo(350, offset(EPS));
        assertThat(band.getColor()).isEqualTo(new ColorRgb(1, 0, 0));
        Gizmo2DDrawList.Primitive frameTop = primitives.get(4);
        assertThat(frameTop.getKind()).isEqualTo(Gizmo2DDrawList.Kind.LINE);
        assertThat(frameTop.getX(0)).isCloseTo(926, offset(EPS));
        assertThat(frameTop.getY(0)).isCloseTo(48, offset(EPS));
        Gizmo2DDrawList.Primitive name = primitives.get(8);
        assertThat(name.getKind()).isEqualTo(Gizmo2DDrawList.Kind.LABEL);
        assertThat(name.getText()).isEqualTo("palette[0]");
        assertThat(name.getX(0)).isCloseTo(940, offset(EPS));
        assertThat(name.getY(0)).isCloseTo(25, offset(EPS));
    }

    @Test
    void given_selectedColor_when_painted_then_twoTrianglesPointToItsBand()
    {
        // 1. Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, createPalette(), "palette[3]", 2, WIDTH, HEIGHT, MEASURER);

        // Assert
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives).hasSize(2 + 4 + 4 + 2);
        Gizmo2DDrawList.Primitive before = primitives.get(0);
        assertThat(before.isOverlay()).isFalse();
        assertThat(before.getX(1)).isCloseTo(922, offset(EPS));
        assertThat(before.getY(1)).isCloseTo(300, offset(EPS));
        Gizmo2DDrawList.Primitive after = primitives.get(1);
        assertThat(after.getX(1)).isCloseTo(958, offset(EPS));
        assertThat(after.getY(1)).isCloseTo(300, offset(EPS));
        Gizmo2DDrawList.Primitive code = primitives.get(11);
        assertThat(code.getText()).isEqualTo("#FF0000");
        assertThat(code.getX(0)).isCloseTo(869, offset(EPS));
        assertThat(code.getY(0)).isCloseTo(300, offset(EPS));
    }

    @Test
    void given_colors_when_coded_then_twoUppercaseHexadecimalDigitsPerComponent()
    {
        // 1. Arrange
        ColorRgb doomRed = new ColorRgb(171 / 255.0, 15 / 255.0, 0.0);

        // Action
        String code = RGBColorPalettePainter.colorCode(doomRed);

        // Assert
        assertThat(code).isEqualTo("#AB0F00");
        assertThat(RGBColorPalettePainter.colorCode(new ColorRgb(1, 1, 1))).isEqualTo("#FFFFFF");
        assertThat(RGBColorPalettePainter.colorCode(new ColorRgb(-0.5, 0.5, 2))).isEqualTo("#0080FF");
    }

    @Test
    void given_colorOutOfThePalette_when_painted_then_noTriangles()
    {
        // 1. Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, createPalette(), "palette[0]", 4, WIDTH, HEIGHT, MEASURER);

        // Assert
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(4 + 4 + 1);
    }

    @Test
    void given_emptyPalette_when_painted_then_nothing()
    {
        // 1. Arrange
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(0);
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        RGBColorPalettePainter.paint(list, palette, "palette[0]", 0, WIDTH, HEIGHT, MEASURER);

        // Assert
        assertThat(list.isEmpty()).isTrue();
    }
}
