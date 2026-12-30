package vsdk.toolkit.gui.tangibleInterfaces;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Quaterniond;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class TangibleInterfaceEventTest
{
    @Test
    void given_pose_when_buildingAnEvent_then_keepsItsMarkerGroupAndPose()
    {
        // 1. Arrange
        Vector3Dd position = new Vector3Dd(1, 2, 3);
        Quaterniond rotation = new Quaterniond(new Vector3Dd(0, 1, 0), 1);

        // Action
        TangibleInterfaceEvent event = new TangibleInterfaceEvent("rayCube", position, rotation);

        // Assert
        assertThat(event.getId()).isEqualTo("rayCube");
        assertThat(event.getPosition()).isSameAs(position);
        assertThat(event.getRotation()).isSameAs(rotation);
        assertThat(event.toString()).isEqualTo(
            "TangibleInterfaceEvent{id=rayCube, position=" + position + ", rotation=" + rotation + "}");
    }
}
