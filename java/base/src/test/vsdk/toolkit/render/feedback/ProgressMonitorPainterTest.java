package vsdk.toolkit.render.feedback;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.feedback.ProgressMonitorInRam;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the bar of a progress monitor.
*/
class ProgressMonitorPainterTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_monitorAtAQuarter_when_painted_then_isAFrameItsInteriorAndAQuarterBar()
    {
        // 1. Arrange
        ProgressMonitorInRam monitor = new ProgressMonitorInRam();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        monitor.update(0, 100, 25);

        // Action
        ProgressMonitorPainter.paint(list, monitor, 1, 2, 4, 1);

        // Assert
        assertThat(list.getPrimitives()).hasSize(3);
        Gizmo3DDrawList.Primitive frame = list.getPrimitives().get(0);
        Gizmo3DDrawList.Primitive interior = list.getPrimitives().get(1);
        Gizmo3DDrawList.Primitive bar = list.getPrimitives().get(2);
        assertThat(frame.getColor(0)).isEqualTo(ProgressMonitorPainter.FRAME_COLOR);
        assertThat(interior.getColor(0)).isEqualTo(ProgressMonitorPainter.BACKGROUND_COLOR);
        assertThat(bar.getColor(0)).isEqualTo(ProgressMonitorPainter.BAR_COLOR);
        assertThat(frame.getVertex(0).x()).isCloseTo(1, offset(EPS));
        assertThat(frame.getVertex(2).x()).isCloseTo(5, offset(EPS));
        assertThat(interior.getVertex(0).x()).isCloseTo(1.05, offset(EPS));
        assertThat(interior.getVertex(2).y()).isCloseTo(2.95, offset(EPS));
        // A quarter of the interior width, (4 - 2*0.05)
        assertThat(bar.getVertex(0).x()).isCloseTo(1.05, offset(EPS));
        assertThat(bar.getVertex(2).x() - bar.getVertex(0).x())
            .isCloseTo(0.25 * 3.9, offset(EPS));
    }
}
