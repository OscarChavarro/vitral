package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the points, wires and vertex normals of a torus.
*/
class TorusPainterTest
{
    private static final double EPS = 1.0e-9;

    private static int countVertices(Gizmo3DDrawList list, Gizmo3DDrawList.Kind kind)
    {
        int count = 0;
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            if ( p.getKind() == kind ) {
                count += p.getNumberOfVertices();
            }
        }
        return count;
    }

    @Test
    void given_torus_when_pointsPainted_then_onePointPerGridPoint()
    {
        // 1. Arrange
        Torus torus = new Torus(2, 0.5);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        TorusPainter.paintPoints(list, torus, 10, 6);

        // Assert
        assertThat(countVertices(list, Gizmo3DDrawList.Kind.POINTS)).isEqualTo(60);
        Gizmo3DDrawList.Primitive first = list.getPrimitives().get(0);
        Vector3Dd p = first.getVertex(0);
        assertThat(p.x()).isCloseTo(2.5, offset(EPS));
        assertThat(p.z()).isCloseTo(0, offset(EPS));
        assertThat(first.getColor(0)).isEqualTo(TorusPainter.POINT_COLOR);
    }

    @Test
    void given_torus_when_wiresPainted_then_twoSegmentsPerGridPoint()
    {
        // 1. Arrange
        Torus torus = new Torus(2, 0.5);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        TorusPainter.paintWires(list, torus, 10, 6);

        // Assert
        assertThat(countVertices(list, Gizmo3DDrawList.Kind.LINES))
            .isEqualTo(10 * 6 * 2 * 2);
    }

    @Test
    void given_torus_when_normalsPainted_then_segmentsOfNormalLengthOutwards()
    {
        // 1. Arrange
        Torus torus = new Torus(2, 0.5);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        TorusPainter.paintVertexNormals(list, torus, 10, 6);

        // Assert
        Gizmo3DDrawList.Primitive lines = list.getPrimitives().get(0);
        assertThat(lines.getNumberOfVertices()).isEqualTo(10 * 6 * 2);
        Vector3Dd start = lines.getVertex(0);
        Vector3Dd end = lines.getVertex(1);
        assertThat(end.subtract(start).length())
            .isCloseTo(TorusPainter.NORMAL_LENGTH, offset(EPS));
        assertThat(end.x()).isCloseTo(2.5 + TorusPainter.NORMAL_LENGTH, offset(EPS));
    }
}
