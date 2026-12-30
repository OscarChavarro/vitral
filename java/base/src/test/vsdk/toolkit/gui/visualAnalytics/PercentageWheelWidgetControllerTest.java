package vsdk.toolkit.gui.visualAnalytics;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;

/**
The selection of the sectors of a percentage wheel with the mouse. The
camera is at (0, -10, 10) looking at the origin, so the central pixel of its
320x320 viewport (160, 159) sees the origin; the wheel is moved so that the
origin is at 45, 135, 225 or 315 degrees around its position.
*/
class PercentageWheelWidgetControllerTest
{
    private static Camera camera()
    {
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -10, 10));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    private static MouseEvent centralPixel()
    {
        MouseEvent event = new MouseEvent();
        event.setX(160);
        event.setY(159);
        return event;
    }

    private static PercentageWheelWidget wheel(int sectors)
    {
        VisualVariableSet dataset = new VisualVariableSet();
        int i;
        for ( i = 0; i < sectors; i++ ) {
            dataset.getDoubles().add(new VisualDoubleVariable());
        }
        return new PercentageWheelWidget(dataset);
    }

    @Test
    void given_fourSectors_when_pressingOverEachOne_then_selectsItCounterclockwiseFromX()
    {
        // 1. Arrange
        PercentageWheelWidget wheel = wheel(4);
        PercentageWheelWidgetController controller =
            new PercentageWheelWidgetController(wheel);
        Vector3Dd[] positions = {
            new Vector3Dd(-0.3, -0.3, 0), new Vector3Dd(0.3, -0.3, 0),
            new Vector3Dd(0.3, 0.3, 0), new Vector3Dd(-0.3, 0.3, 0)
        };
        int i;

        for ( i = 0; i < positions.length; i++ ) {
            // 1. Arrange
            wheel.setPosition(positions[i]);

            // Action
            boolean pressed = controller.processMousePressedEvent(centralPixel(), camera());

            // Assert
            assertThat(pressed).isTrue();
            assertThat(wheel.getSelectedSector()).isEqualTo(i);
        }
        assertThat(wheel.getHighligtedSector()).isEqualTo(-1);
        assertThat(controller.getControlledWidget()).isSameAs(wheel);
    }

    @Test
    void given_wheel_when_movingOverASector_then_highlightsIt()
    {
        // 1. Arrange
        PercentageWheelWidget wheel = wheel(4);
        PercentageWheelWidgetController controller =
            new PercentageWheelWidgetController(wheel);
        wheel.setPosition(new Vector3Dd(0.3, -0.3, 0));

        // Action
        boolean moved = controller.processMouseMovedEvent(centralPixel(), camera());

        // Assert
        assertThat(moved).isTrue();
        assertThat(wheel.getHighligtedSector()).isEqualTo(1);
        assertThat(wheel.getSelectedSector()).isEqualTo(-1);
    }

    @Test
    void given_pointOutsideTheRing_when_pressing_then_nothingIsSelected()
    {
        // 1. Arrange
        PercentageWheelWidget wheel = wheel(4);
        PercentageWheelWidgetController controller =
            new PercentageWheelWidgetController(wheel);

        // Action
        // The origin at the center of the wheel, inside its label
        boolean atTheCenter = controller.processMousePressedEvent(centralPixel(), camera());
        // The origin at 0.42 units, beyond the border of a wheel scaled to 0.4
        wheel.setPosition(new Vector3Dd(-0.3, -0.3, 0));
        wheel.setScale(0.4);
        boolean beyondTheBorder = controller.processMouseMovedEvent(centralPixel(), camera());

        // Assert
        assertThat(atTheCenter).isFalse();
        assertThat(beyondTheBorder).isFalse();
        assertThat(wheel.getSelectedSector()).isEqualTo(-1);
        assertThat(wheel.getHighligtedSector()).isEqualTo(-1);
    }

    @Test
    void given_wheelWithoutSectors_when_pressing_then_nothingIsSelected()
    {
        // 1. Arrange
        PercentageWheelWidget wheel = wheel(0);
        PercentageWheelWidgetController controller =
            new PercentageWheelWidgetController(wheel);
        wheel.setPosition(new Vector3Dd(-0.3, -0.3, 0));

        // Action
        boolean pressed = controller.processMousePressedEvent(centralPixel(), camera());

        // Assert
        assertThat(pressed).isFalse();
        assertThat(wheel.getSelectedSector()).isEqualTo(-1);
    }

    @Test
    void given_cameraLookingAwayFromThePlane_when_pressing_then_nothingIsSelected()
    {
        // 1. Arrange
        PercentageWheelWidget wheel = wheel(4);
        PercentageWheelWidgetController controller =
            new PercentageWheelWidgetController(wheel);
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -10, 10));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 20));
        camera.updateVectors();

        // Action
        boolean pressed = controller.processMousePressedEvent(centralPixel(), camera);

        // Assert
        assertThat(pressed).isFalse();
    }

    @Test
    void given_wheel_when_releasingOrClicking_then_nothingHappens()
    {
        // 1. Arrange
        PercentageWheelWidgetController controller =
            new PercentageWheelWidgetController(wheel(4));

        // Action
        boolean released = controller.processMouseReleasedEvent(centralPixel());
        boolean clicked = controller.processMouseClickedEvent(centralPixel());

        // Assert
        assertThat(released).isFalse();
        assertThat(clicked).isFalse();
    }
}
