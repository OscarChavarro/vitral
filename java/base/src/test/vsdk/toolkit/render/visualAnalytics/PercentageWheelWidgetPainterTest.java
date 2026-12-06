package vsdk.toolkit.render.visualAnalytics;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.visualAnalytics.PercentageWheelWidget;
import vsdk.toolkit.gui.visualAnalytics.VisualDoubleVariable;
import vsdk.toolkit.gui.visualAnalytics.VisualVariableSet;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentation of a percentage wheel of four variables.
*/
class PercentageWheelWidgetPainterTest
{
    private static final double EPS = 1.0e-9;

    /**
    Measures each character as wide as its font size, except the "W", twice
    as wide.
    */
    private static final InputGizmo2DPainter.TextMeasurer MEASURER =
        new InputGizmo2DPainter.TextMeasurer() {
            @Override
            public int getTextWidth(String text, int fontSize)
            {
                return text.equals("W") ? 2 * fontSize : fontSize;
            }

            @Override
            public int getTextHeight(int fontSize)
            {
                return fontSize;
            }
        };

    private static PercentageWheelWidget createWidget()
    {
        VisualVariableSet dataset = new VisualVariableSet();
        String[] names = {"AW", "B", "C", "D"};
        double[] values = {0.5, 1.5, -1.0, 0.25};

        for ( int i = 0; i < names.length; i++ ) {
            VisualDoubleVariable v = new VisualDoubleVariable();
            v.setName(names[i]);
            v.setDescription("Line one\nLine two");
            v.setCurrentValue(values[i]);
            dataset.getDoubles().add(v);
        }
        return new PercentageWheelWidget(dataset);
    }

    private static double radius(Gizmo3DDrawList.Primitive p, int vertex)
    {
        return Math.hypot(p.getVertex(vertex).x(), p.getVertex(vertex).y());
    }

    @Test
    void given_wheel_when_painted_then_hasItsLayersInOrder()
    {
        // 1. Arrange
        PercentageWheelWidget widget = createWidget();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        widget.setSelectedSector(1);
        widget.setHighligtedSector(2);

        // Action
        PercentageWheelWidgetPainter.paintWheel(list, widget);

        // Assert
        // 4 borders, 4 backgrounds, 4 values, the scale circles, the track
        // and the separators
        assertThat(list.getPrimitives()).hasSize(4 + 4 + 4 + 1 + 1 + 1);
        Gizmo3DDrawList.Primitive border = list.getPrimitives().get(0);
        assertThat(border.getKind()).isEqualTo(Gizmo3DDrawList.Kind.TRIANGLE_STRIP);
        assertThat(border.getColor(0)).isEqualTo(widget.getBorderBackgroundColor());
        assertThat(list.getPrimitives().get(1).getColor(0))
            .isEqualTo(widget.getBorderSelectedColor());
        assertThat(list.getPrimitives().get(2).getColor(0))
            .isEqualTo(widget.getBorderHighlightedColor());
        assertThat(radius(border, 0)).isCloseTo(widget.getOuterRadius(), offset(EPS));
        assertThat(radius(border, 1)).isCloseTo(
            widget.getOuterRadius() + widget.getBorderWidth(), offset(EPS));
        // A sector of 90 degrees, in steps of 360/160 degrees
        assertThat(border.getNumberOfVertices()).isEqualTo(2 * 41);
        assertThat(list.getPrimitives().get(4).getColor(0))
            .isEqualTo(widget.getWheelBackgroundColor());
        assertThat(radius(list.getPrimitives().get(4), 0)).isCloseTo(0, offset(EPS));
        // The values are clamped to [0, 1]
        double ring = widget.getOuterRadius() - widget.getInnerRadius();
        assertThat(radius(list.getPrimitives().get(8), 1)).isCloseTo(
            widget.getInnerRadius() + 0.5 * ring, offset(EPS));
        assertThat(radius(list.getPrimitives().get(9), 1)).isCloseTo(
            widget.getOuterRadius(), offset(EPS));
        assertThat(radius(list.getPrimitives().get(10), 1)).isCloseTo(
            widget.getInnerRadius(), offset(EPS));
        assertThat(list.getPrimitives().get(9).getColor(0))
            .isEqualTo(widget.getSelectedSectorColor());
        assertThat(list.getPrimitives().get(10).getColor(0))
            .isEqualTo(widget.getHighlightedSectorColor());
        // 10 circles of 160 segments
        Gizmo3DDrawList.Primitive circles = list.getPrimitives().get(12);
        assertThat(circles.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(circles.getNumberOfVertices()).isEqualTo(10 * 160 * 2);
        assertThat(circles.getColor(0)).isEqualTo(widget.getTrackLineColor());
        assertThat(list.getPrimitives().get(13).getColor(0))
            .isEqualTo(widget.getSectorLineColor());
        Gizmo3DDrawList.Primitive separators = list.getPrimitives().get(14);
        assertThat(separators.getNumberOfVertices()).isEqualTo(2 * 4);
        assertThat(radius(separators, 0)).isCloseTo(widget.getInnerRadius(), offset(EPS));
    }

    @Test
    void given_names_when_sectorTextsLaidOut_then_eachCharacterTakesItsPartOfTheSector()
    {
        // 1. Arrange
        PercentageWheelWidget widget = createWidget();

        // Action
        ArrayList<PercentageWheelWidgetPainter.TextPlacement> texts =
            PercentageWheelWidgetPainter.layoutSectorTexts(widget, MEASURER);

        // Assert
        assertThat(texts).hasSize(5);
        PercentageWheelWidgetPainter.TextPlacement a = texts.get(0);
        PercentageWheelWidgetPainter.TextPlacement w = texts.get(1);
        double r = widget.getOuterRadius() + widget.getBorderWidth() / 3;
        assertThat(a.getText()).isEqualTo("A");
        assertThat(a.isBig()).isFalse();
        assertThat(a.getColor()).isEqualTo(PercentageWheelWidgetPainter.SECTOR_TEXT_COLOR);
        assertThat(a.getScale()).isCloseTo(widget.getBorderWidth() * 0.8, offset(EPS));
        // The first sector ends at 90 degrees; "A" takes a third of it
        assertThat(a.getRotation()).isCloseTo(0, offset(EPS));
        assertThat(a.getX()).isCloseTo(0, offset(EPS));
        assertThat(a.getY()).isCloseTo(r, offset(EPS));
        assertThat(w.getRotation()).isCloseTo(30, offset(EPS));
        assertThat(texts.get(2).getRotation()).isCloseTo(-90, offset(EPS));
    }

    @Test
    void given_selection_when_titleLaidOut_then_isTheDefaultTitleOrTheValueAndDescription()
    {
        // 1. Arrange
        PercentageWheelWidget widget = createWidget();

        // Action
        ArrayList<PercentageWheelWidgetPainter.TextPlacement> unselected =
            PercentageWheelWidgetPainter.layoutTitle(widget);
        widget.setSelectedSector(0);
        ArrayList<PercentageWheelWidgetPainter.TextPlacement> selected =
            PercentageWheelWidgetPainter.layoutTitle(widget);

        // Assert
        double scale = 0.1 * widget.getInnerRadius();
        assertThat(unselected).hasSize(1);
        assertThat(unselected.get(0).getText()).isEqualTo(widget.getDefaultTitle());
        assertThat(unselected.get(0).isBig()).isTrue();
        assertThat(unselected.get(0).getScale()).isCloseTo(scale, offset(EPS));
        assertThat(selected).hasSize(3);
        assertThat(selected.get(0).getText()).isEqualTo("50.0%");
        assertThat(selected.get(1).getText()).isEqualTo("Line one");
        assertThat(selected.get(2).getText()).isEqualTo("Line two");
        assertThat(selected.get(1).isBig()).isFalse();
        assertThat(selected.get(1).getScale()).isCloseTo(scale * scale * 2, offset(EPS));
        // The lines are placed relative to the value, in its scale
        assertThat(selected.get(1).getY() - selected.get(2).getY())
            .isCloseTo(scale * 0.05, offset(EPS));
    }
}
