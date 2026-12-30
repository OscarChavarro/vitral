package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentation of a transformation matrix.
*/
class MatrixAxesPainterTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_scaledAndTranslatedMatrix_when_painted_then_areItsAxesFromItsTranslation()
    {
        // 1. Arrange
        Matrix4x4d a = new Matrix4x4d().translation(1, 2, 3)
            .multiply(new Matrix4x4d().scale(2, 3, 4));
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        MatrixAxesPainter.paint(list, a);

        // Assert
        assertThat(list.getPrimitives()).hasSize(1);
        Gizmo3DDrawList.Primitive axes = list.getPrimitives().get(0);
        assertThat(axes.getNumberOfVertices()).isEqualTo(3 * 2);
        for ( int i = 0; i < 3; i++ ) {
            assertThat(axes.getVertex(2*i).x()).isCloseTo(1, offset(EPS));
            assertThat(axes.getVertex(2*i).y()).isCloseTo(2, offset(EPS));
            assertThat(axes.getVertex(2*i).z()).isCloseTo(3, offset(EPS));
        }
        assertThat(axes.getVertex(1).x()).isCloseTo(3, offset(EPS));
        assertThat(axes.getVertex(3).y()).isCloseTo(5, offset(EPS));
        assertThat(axes.getVertex(5).z()).isCloseTo(7, offset(EPS));
        assertThat(axes.getColor(0)).isEqualTo(MatrixAxesPainter.X_COLOR);
        assertThat(axes.getColor(2)).isEqualTo(MatrixAxesPainter.Y_COLOR);
        assertThat(axes.getColor(4)).isEqualTo(MatrixAxesPainter.Z_COLOR);
    }
}
