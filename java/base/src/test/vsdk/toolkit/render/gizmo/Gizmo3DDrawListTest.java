package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the list of world space primitives of the gizmos drawn with a
depth buffer.
*/
class Gizmo3DDrawListTest
{
    private static final ColorRgb RED = new ColorRgb(1, 0, 0);
    private static final ColorRgb GREEN = new ColorRgb(0, 1, 0);

    private static Vector3Dd[] triangle()
    {
        return new Vector3Dd[] {
            new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)
        };
    }

    @Test
    void given_opaqueAndTranslucentPrimitives_when_ordered_then_opaqueOnesGoFirst()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        list.addStrip(triangle(), RED, 0.5);
        list.addFanTriangles(triangle(), RED, 1.0);
        list.addTriangles(triangle(), GREEN, 0.25);
        list.addPolygon(triangle(), GREEN, 1.0);

        // Action
        ArrayList<Gizmo3DDrawList.Primitive> ordered = list.getPrimitivesInDrawingOrder();

        // Assert
        assertThat(list.hasTranslucentPrimitives()).isTrue();
        assertThat(ordered).extracting(Gizmo3DDrawList.Primitive::getKind)
            .containsExactly(Gizmo3DDrawList.Kind.TRIANGLE_FAN,
                Gizmo3DDrawList.Kind.TRIANGLE_FAN,
                Gizmo3DDrawList.Kind.TRIANGLE_STRIP,
                Gizmo3DDrawList.Kind.TRIANGLES);
        assertThat(ordered.get(2).getOpacity()).isEqualTo(0.5);
        assertThat(ordered.get(3).isTranslucent()).isTrue();
    }

    @Test
    void given_degeneratePrimitives_when_added_then_areIgnored()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Vector3Dd[] two = {new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)};

        // Action
        list.addPolygon(two, RED, 1.0);
        list.addStrip(two, RED, 1.0);
        list.addFanTriangles(two, RED, 1.0);
        list.addFanAsPolygon(two, RED, 1.0);
        list.addTriangles(two, RED, 1.0);

        // Assert
        assertThat(list.getPrimitives()).isEmpty();
        assertThat(list.hasTranslucentPrimitives()).isFalse();
    }

    @Test
    void given_consecutiveSegments_when_added_then_sameStyleOnesShareAPrimitive()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Vector3Dd a = new Vector3Dd(0, 0, 0);
        Vector3Dd b = new Vector3Dd(1, 0, 0);

        // Action
        list.addSegment(a, b, RED, 2.0, -0.001);
        list.addSegment(b, a, GREEN, 2.0, -0.001);
        list.addSegment(a, b, RED, 3.0, -0.001);
        list.addTriangles(triangle(), RED, 1.0);
        list.addSegment(a, b, RED, 3.0, -0.001);

        // Assert
        ArrayList<Gizmo3DDrawList.Primitive> primitives = list.getPrimitives();
        assertThat(primitives).hasSize(4);
        Gizmo3DDrawList.Primitive first = primitives.get(0);
        assertThat(first.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(first.getNumberOfVertices()).isEqualTo(4);
        assertThat(first.getLineWidth()).isEqualTo(2.0);
        assertThat(first.getDepthBias()).isEqualTo(-0.001);
        assertThat(first.getColor(2)).isEqualTo(GREEN);
        assertThat(primitives.get(1).getNumberOfVertices()).isEqualTo(2);
    }

    @Test
    void given_primitive_when_arraysBuilt_then_holdItsVerticesAndColors()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        list.addStrip(triangle(), GREEN, 0.5);
        Gizmo3DDrawList.Primitive p = list.getPrimitives().get(0);

        // Action
        float[] positions = p.buildPositions();
        float[] rgb = p.buildRgbColors();
        float[] rgba = p.buildRgbaColors();

        // Assert
        assertThat(positions).containsExactly(0, 0, 0, 1, 0, 0, 0, 1, 0);
        assertThat(rgb).containsExactly(0, 1, 0, 0, 1, 0, 0, 1, 0);
        assertThat(rgba).containsExactly(0, 1, 0, 0.5f, 0, 1, 0, 0.5f, 0, 1, 0, 0.5f);
    }

    @Test
    void given_list_when_cleared_then_isEmpty()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        list.addTriangles(triangle(), RED, 1.0);

        // Action
        list.clear();

        // Assert
        assertThat(list.getPrimitives()).isEmpty();
    }

    @Test
    void given_pointsOfTwoSizes_when_added_then_consecutiveEqualOnesShareAPrimitive()
    {
        // 1. Arrange
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Vector3Dd a = new Vector3Dd(0, 0, 0);
        Vector3Dd b = new Vector3Dd(1, 0, 0);

        // Action
        list.addPoint(a, RED, 4.0, -0.001);
        list.addPoint(b, GREEN, 4.0, -0.001);
        list.addPoint(a, RED, 2.0, -0.001);
        list.addSegment(a, b, RED, 2.0, -0.001);
        list.addPoint(b, RED, 2.0, -0.001);

        // Assert
        ArrayList<Gizmo3DDrawList.Primitive> primitives = list.getPrimitives();
        assertThat(primitives).hasSize(4);
        Gizmo3DDrawList.Primitive first = primitives.get(0);
        assertThat(first.getKind()).isEqualTo(Gizmo3DDrawList.Kind.POINTS);
        assertThat(first.getNumberOfVertices()).isEqualTo(2);
        assertThat(first.getPointSize()).isEqualTo(4.0);
        assertThat(first.getDepthBias()).isEqualTo(-0.001);
        assertThat(first.isTranslucent()).isFalse();
        assertThat(first.getColor(1)).isEqualTo(GREEN);
        assertThat(primitives.get(1).getPointSize()).isEqualTo(2.0);
        assertThat(primitives.get(2).getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
        assertThat(primitives.get(3).getNumberOfVertices()).isEqualTo(1);
    }
}
