package vsdk.toolkit.render.viewport;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportSet;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the decorations of the viewports shared by the adapters: border,
reference grid and title.
*/
class ViewportDecorationPainterTest
{
    private static final double EPS = 1.0e-9;

    /**
    Measures each character as 7 pixels wide, and the texts as tall as their
    font size.
    */
    private static final InputGizmo2DPainter.TextMeasurer MEASURER =
        new InputGizmo2DPainter.TextMeasurer() {
            @Override
            public int getTextWidth(String text, int fontSize)
            {
                return 7 * text.length();
            }

            @Override
            public int getTextHeight(int fontSize)
            {
                return fontSize;
            }
        };

    private static ViewportSet createSet()
    {
        ViewportSet set = ViewportSet.createStandardSet("test");

        set.resize(800, 600);
        return set;
    }

    @Test
    void given_selectedViewport_when_borderPainted_then_isAHighlightedFrameAroundABlackArea()
    {
        // 1. Arrange
        ViewportSet set = createSet();
        Viewport selected = set.getSelectedViewport();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        selected.setBorder(2);

        // Action
        ViewportDecorationPainter.paintBorder(list, set, selected);

        // Assert
        assertThat(list.getPrimitives()).hasSize(2);
        Gizmo3DDrawList.Primitive outer = list.getPrimitives().get(0);
        Gizmo3DDrawList.Primitive inner = list.getPrimitives().get(1);
        assertThat(outer.getKind()).isEqualTo(Gizmo3DDrawList.Kind.TRIANGLE_FAN);
        assertThat(outer.getColor(0)).isEqualTo(ViewportDecorationPainter.SELECTED_BORDER_COLOR);
        assertThat(inner.getColor(0)).isEqualTo(ViewportDecorationPainter.BORDER_INTERIOR_COLOR);
        double x1 = selected.getStartXPercent()*2 - 1;
        assertThat(outer.getVertex(0).x()).isCloseTo(x1, offset(EPS));
        // Two border widths of 2 pixels, in a surface 800 pixels wide
        assertThat(inner.getVertex(0).x() - outer.getVertex(0).x())
            .isCloseTo(2 * 2 * 2.0 / 800, offset(EPS));
    }

    @Test
    void given_otherViewports_when_borderPainted_then_isPlainOrMissing()
    {
        // 1. Arrange
        ViewportSet set = createSet();
        Viewport other = set.getViewport(0);
        Gizmo3DDrawList plain = new Gizmo3DDrawList();
        Gizmo3DDrawList none = new Gizmo3DDrawList();

        other.setBorder(1);

        // Action
        ViewportDecorationPainter.paintBorder(plain, set, other);
        other.setBorder(0);
        ViewportDecorationPainter.paintBorder(none, set, other);

        // Assert
        assertThat(plain.getPrimitives().get(0).getColor(0))
            .isEqualTo(ViewportDecorationPainter.BORDER_COLOR);
        assertThat(none.getPrimitives()).isEmpty();
    }

    @Test
    void given_perspectiveCamera_when_gridPainted_then_hasItsLinesOverTheFloorWithTheAxesLast()
    {
        // 1. Arrange
        Camera camera = new Camera();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);

        // Action
        ViewportDecorationPainter.paintGrid(list, camera);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive lines = list.getPrimitives().get(0);
        int n = lines.getNumberOfVertices();
        assertThat(lines.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(lines.getLineWidth()).isEqualTo(1.0);
        assertThat(n).isEqualTo(2 * 2 * (ViewportDecorationPainter.GRID_CELLS + 1));
        for ( int i = 0; i < n; i++ ) {
            assertThat(lines.getVertex(i).z()).isCloseTo(0.0, offset(EPS));
            assertThat(lines.getColor(i)).isEqualTo(i < n - 4 ?
                ViewportDecorationPainter.GRID_COLOR :
                ViewportDecorationPainter.GRID_AXES_COLOR);
        }
    }

    @Test
    void given_orthogonalViews_when_gridTransformCalculated_then_sideViewsFaceTheGrid()
    {
        // 1. Arrange
        ViewportSet set = createSet();

        for ( Viewport viewport : set.getViewports() ) {
            Camera camera = viewport.getActiveCamera();
            camera.updateVectors();

            // Action
            Matrix4x4d m = ViewportDecorationPainter.calculateGridTransform(camera);

            // Assert
            Vector3Dd normal = m.multiply(new Vector3Dd(0, 0, 1)).subtract(
                m.multiply(new Vector3Dd(0, 0, 0))).normalized();
            if ( camera.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
                assertThat(Math.abs(normal.dotProduct(camera.getFront().normalized())))
                    .isCloseTo(1.0, offset(1.0e-6));
            }
            else {
                assertThat(normal.z()).isCloseTo(1.0, offset(EPS));
            }
        }
    }

    @Test
    void given_viewport_when_titlePainted_then_isALabelAtTheUpperLeftCornerWithItsArea()
    {
        // 1. Arrange
        ViewportSet set = createSet();
        Viewport viewport = set.getSelectedViewport();
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        String title = set.getTitleFor(viewport);
        int fontSize = set.getElementScaler().scaleSize(
            ViewportDecorationPainter.BASE_TITLE_FONT_SIZE);
        int borderx = set.getElementScaler().scaleSize(
            ViewportDecorationPainter.BASE_TITLE_BORDER_X);
        int bordery = set.getElementScaler().scaleSize(
            ViewportDecorationPainter.BASE_TITLE_BORDER_Y);

        // Action
        ViewportDecorationPainter.paintTitle(list, set, viewport, MEASURER);

        // Assert
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(1);
        Gizmo2DDrawList.Primitive label = list.getPrimitivesInDrawingOrder().get(0);
        assertThat(label.getText()).isEqualTo(title);
        assertThat(label.getColor()).isEqualTo(set.getTitleColorFor(viewport));
        assertThat(label.getFontSize()).isEqualTo(fontSize);
        assertThat(label.getAlignment()).isEqualTo(Gizmo2DDrawList.Alignment.LOWER_LEFT);
        assertThat(label.getX(0)).isCloseTo(borderx, offset(EPS));
        assertThat(label.getY(0)).isCloseTo(fontSize + bordery, offset(EPS));
        assertThat(viewport.getTitleAreaSizeX()).isEqualTo(7 * title.length() + 2 * borderx);
        assertThat(viewport.getTitleAreaSizeY()).isEqualTo(fontSize + 2 * bordery);
    }
}
