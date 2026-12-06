package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the line and point presentations of a 2D polygon: a square with
a triangular hole.
*/
class Polygon2DPainterTest
{
    private static final double EPS = 1.0e-9;
    private static final ColorRgb RED = new ColorRgb(1, 0, 0);

    private static Polygon2D createPolygon()
    {
        Polygon2D polygon = new Polygon2D();

        polygon.addVertex(0, 0);
        polygon.addVertex(4, 0);
        polygon.addVertex(4, 4);
        polygon.addVertex(0, 4);
        polygon.nextLoop();
        polygon.addVertex(1, 1);
        polygon.addVertex(2, 1);
        polygon.addVertex(1, 2);
        return polygon;
    }

    @Test
    void given_polygon_when_contoursPainted_then_closedOutlinesOnThePlaneYZero()
    {
        // 1. Arrange
        Polygon2D polygon = createPolygon();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        Polygon2DPainter.paintContours(list, polygon, RED);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive lines = list.getPrimitives().get(0);
        assertThat(lines.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(lines.getNumberOfVertices()).isEqualTo((4 + 3) * 2);
        assertThat(lines.getLineWidth()).isEqualTo(Polygon2DPainter.CONTOUR_LINE_WIDTH);
        assertThat(lines.getColor(0)).isEqualTo(RED);
        // The last segment of the square closes it, and (x, y) is (x, 0, y)
        assertThat(lines.getVertex(6).x()).isCloseTo(0, offset(EPS));
        assertThat(lines.getVertex(6).z()).isCloseTo(4, offset(EPS));
        assertThat(lines.getVertex(7).x()).isCloseTo(0, offset(EPS));
        assertThat(lines.getVertex(7).y()).isCloseTo(0, offset(EPS));
        assertThat(lines.getVertex(7).z()).isCloseTo(0, offset(EPS));
    }

    @Test
    void given_polygon_when_verticesPainted_then_onePointPerVertex()
    {
        // 1. Arrange
        Polygon2D polygon = createPolygon();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        Polygon2DPainter.paintVertices(list, polygon, RED);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive points = list.getPrimitives().get(0);
        assertThat(points.getKind()).isEqualTo(Gizmo3DDrawList.Kind.POINTS);
        assertThat(points.getNumberOfVertices()).isEqualTo(7);
        assertThat(points.getPointSize()).isEqualTo(Polygon2DPainter.VERTEX_POINT_SIZE);
        assertThat(points.getVertex(4).z()).isCloseTo(1, offset(EPS));
    }

    @Test
    void given_configurationWithoutPoints_when_painted_then_onlyTheContours()
    {
        // 1. Arrange
        Polygon2D polygon = createPolygon();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        RendererConfiguration quality = new RendererConfiguration();

        quality.setWires(true);
        quality.setPoints(false);

        // Action
        Polygon2DPainter.paint(list, polygon, quality, RED);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        assertThat(list.getPrimitives().get(0).getKind())
            .isEqualTo(Gizmo3DDrawList.Kind.LINES);
    }
}
