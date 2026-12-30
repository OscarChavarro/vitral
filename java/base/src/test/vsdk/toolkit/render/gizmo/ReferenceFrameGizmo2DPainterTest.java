package vsdk.toolkit.render.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentations of the reference frame gizmo: its axes, the
area of the viewport they cover and the labels of its axes.
*/
class ReferenceFrameGizmo2DPainterTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_gizmo_when_painted3D_then_hasOneStripForEachAxis()
    {
        // 1. Arrange
        ReferenceFrameGizmo gizmo = new ReferenceFrameGizmo();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        Gizmo3DDrawList hidden = new Gizmo3DDrawList();

        // Action
        ReferenceFrameGizmo3DPainter.paint(list, gizmo, new Matrix4x4d());
        gizmo.setVisible(false);
        ReferenceFrameGizmo3DPainter.paint(hidden, gizmo, new Matrix4x4d());

        // Assert
        assertThat(list.getPrimitives()).hasSize(ReferenceFrameGizmo.NUMBER_OF_AXES);
        for ( int axis = 0; axis < ReferenceFrameGizmo.NUMBER_OF_AXES; axis++ ) {
            Gizmo3DDrawList.Primitive p = list.getPrimitives().get(axis);
            assertThat(p.getKind()).isEqualTo(Gizmo3DDrawList.Kind.TRIANGLE_STRIP);
            assertThat(p.getColor(0)).isEqualTo(gizmo.getAxisColor(axis));
        }
        assertThat(hidden.getPrimitives()).isEmpty();
    }

    @Test
    void given_gizmo_when_areaProjectionCalculated_then_itsSquareCoversTheLowerLeftCorner()
    {
        // 1. Arrange
        ReferenceFrameGizmo gizmo = new ReferenceFrameGizmo();

        // Action
        Matrix4x4d m = ReferenceFrameGizmo2DPainter.calculateAreaProjection(gizmo, 640, 320);

        // Assert
        Vector3Dd lowerLeft = m.multiply(new Vector3Dd(-1, -1, 0));
        Vector3Dd upperRight = m.multiply(new Vector3Dd(1, 1, 0));
        double size = gizmo.getSizeInPixels();
        assertThat(lowerLeft.x()).isCloseTo(-1.0, offset(EPS));
        assertThat(lowerLeft.y()).isCloseTo(-1.0, offset(EPS));
        assertThat((upperRight.x() + 1) / 2 * 640).isCloseTo(size, offset(EPS));
        assertThat((upperRight.y() + 1) / 2 * 320).isCloseTo(size, offset(EPS));
    }

    @Test
    void given_gizmo_when_painted2D_then_axesAreInItsAreaAndLabelsAtTheirEnds()
    {
        // 1. Arrange
        ReferenceFrameGizmo gizmo = new ReferenceFrameGizmo();
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Matrix4x4d cameraRotation = new Matrix4x4d();
        int size = gizmo.getSizeInPixels();

        // Action
        ReferenceFrameGizmo2DPainter.paint(list, gizmo, cameraRotation, 640, 480,
            GizmoPainterFixtures.createScaler());

        // Assert
        int labels = 0;
        Matrix4x4d orientation = gizmo.estimateOrientation(cameraRotation);
        for ( Gizmo2DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
            if ( p.getKind() == Gizmo2DDrawList.Kind.LABEL ) {
                int axis = labels++;
                Vector3Dd end = orientation.multiply(gizmo.getLabelPosition(axis));
                assertThat(p.getText()).isEqualTo(gizmo.getAxisLabel(axis));
                assertThat(p.getX(0)).isCloseTo((end.x() + 1) * size / 2, offset(EPS));
                assertThat(p.getY(0)).isCloseTo(480 - (end.y() + 1) * size / 2, offset(EPS));
                continue;
            }
            // The strips are as wide as the lines, around the axes
            double margin = gizmo.getLineWidth();
            for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
                assertThat(p.getX(i)).isBetween(-margin, size + margin);
                assertThat(p.getY(i)).isBetween(480 - size - margin, 480 + margin);
            }
        }
        assertThat(labels).isEqualTo(ReferenceFrameGizmo.NUMBER_OF_AXES);
    }
}
