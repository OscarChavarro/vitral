package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the primitives of the scale gizmo, shared by its OpenGL and 2D
presentations.
*/
class ScaleGizmo3DPainterTest
{
    private static ScaleGizmo createGizmo()
    {
        ScaleGizmo gizmo = new ScaleGizmo(GizmoPainterFixtures.createCamera());

        gizmo.setTransformationMatrix(new Matrix4x4d());
        return gizmo;
    }

    @Test
    void given_gizmo_when_painted_then_theContourIsOneBiasedLinePrimitive()
    {
        // 1. Arrange
        ScaleGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        ScaleGizmo3DPainter.paint(list, gizmo);

        // Assert
        assertThat(list.hasTranslucentPrimitives()).isFalse();
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.LINES, false)).isEqualTo(1);
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            if ( p.getKind() == Gizmo3DDrawList.Kind.LINES ) {
                assertThat(p.getNumberOfVertices())
                    .isEqualTo(2 * gizmo.buildContourSegments().size());
                assertThat(p.getLineWidth()).isEqualTo(gizmo.getLineWidth());
                assertThat(p.getDepthBias()).isEqualTo(ScaleGizmo3DPainter.CONTOUR_DEPTH_BIAS);
            }
        }
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLE_STRIP, false)).isGreaterThan(3);
    }

    @Test
    void given_selectedBand_when_painted_then_itsInteriorIsTranslucent()
    {
        // 1. Arrange
        ScaleGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        gizmo.setPersistentSelection(ScaleGizmo.XY_GROUP);

        // Action
        ScaleGizmo3DPainter.paint(list, gizmo);

        // Assert
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLE_STRIP, true)).isEqualTo(1);
        Gizmo3DDrawList.Primitive band =
            list.getPrimitives().get(list.getPrimitives().size() - 1);
        assertThat(band.getOpacity()).isEqualTo(ScaleGizmo3DPainter.HANDLE_OPACITY);
        assertThat(band.getColor(0)).isEqualTo(ScaleGizmo.HANDLE_FILL_COLOR);
    }

    @Test
    void given_selectedUniformHandle_when_painted_then_itsTrianglesAreTranslucent()
    {
        // 1. Arrange
        ScaleGizmo gizmo = createGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        gizmo.setPersistentSelection(ScaleGizmo.UNIFORM_GROUP);

        // Action
        ScaleGizmo3DPainter.paint(list, gizmo);

        // Assert
        assertThat(GizmoPainterFixtures.count(list,
            Gizmo3DDrawList.Kind.TRIANGLES, true)).isEqualTo(1);
    }
}
