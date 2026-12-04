package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class RayGizmoRollIndicatorTest
{
    @Test
    void rollIndicator_isDisabledByDefault()
    {
        // Action / Assert
        assertThat(new RayGizmo(null, 0).isRollIndicatorEnabled()).isFalse();
    }
}
