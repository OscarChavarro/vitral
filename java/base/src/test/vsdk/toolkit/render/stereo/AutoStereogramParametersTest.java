package vsdk.toolkit.render.stereo;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the parameters of the autostereogram stereo strategy.
*/
class AutoStereogramParametersTest
{
    @Test
    void given_defaultParameters_when_read_then_commonSirdValues()
    {
        // 1. Arrange
        AutoStereogramParameters p = new AutoStereogramParameters();

        // Action
        double observation = p.getObservationDistance();

        // Assert
        assertThat(observation).isEqualTo(14.0);
        assertThat(p.getEyeSeparationDistance()).isEqualTo(2.3228);
        assertThat(p.getMaxDistance()).isEqualTo(12);
        assertThat(p.getMinDistance()).isEqualTo(6);
        assertThat(p.getHorizontalPPI()).isEqualTo(112);
        assertThat(p.getVerticalPPI()).isEqualTo(112);
    }

    @Test
    void given_parameters_when_changed_then_newValuesKept()
    {
        // 1. Arrange
        AutoStereogramParameters p = new AutoStereogramParameters(10, 2, 8, 4, 96, 72);

        // Action
        p.setMinDistance(5);
        p.setVerticalPPI(80);

        // Assert
        assertThat(p.getObservationDistance()).isEqualTo(10);
        assertThat(p.getMinDistance()).isEqualTo(5);
        assertThat(p.getVerticalPPI()).isEqualTo(80);
        assertThat(p.getHorizontalPPI()).isEqualTo(96);
    }
}
