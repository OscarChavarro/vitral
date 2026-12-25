package vsdk.toolkit.gui.viewport;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the scale of the elements drawn over a viewport, which depends on
the resolution of the screen compared with a reference one.
*/
class ViewportElementScalerTest
{
    @Test
    void given_anUnknownResolution_when_scaling_then_theSizesAreKept()
    {
        // 1. Arrange
        ViewportElementScaler scaler = new ViewportElementScaler();

        // Action / Assert
        assertThat(scaler.getScreenWidthInPixels()).isEqualTo(0);
        assertThat(scaler.getScreenHeightInPixels()).isEqualTo(0);
        assertThat(scaler.getReferenceWidthInPixels()).isEqualTo(1024);
        assertThat(scaler.getReferenceHeightInPixels()).isEqualTo(768);
        assertThat(scaler.getScale()).isCloseTo(1.0, offset(0.0));
        assertThat(scaler.scaleLength(2.5)).isCloseTo(2.5, offset(0.0));
        assertThat(scaler.scaleSize(12)).isEqualTo(12);
    }

    @Test
    void given_screenResolutions_when_scaling_then_theSmallestRatioIsRoundedToTheStep()
    {
        // 1. Arrange
        ViewportElementScaler scaler = new ViewportElementScaler();
        // {width, height, scale}: the ratios are taken from 1024 x 768
        double[][] cases = {
            {1024, 768, 1.0},
            {2048, 1536, 2.0},
            {2048, 768, 1.0},
            {1024, 1536, 1.0},
            {1920, 1080, 1.5},
            {3840, 2160, 2.75},
            {640, 480, 1.0},
            {10240, 7680, 4.0}
        };

        for ( int i = 0; i < 8; i++ ) {
            // Action
            scaler.setScreenResolution((int)cases[i][0], (int)cases[i][1]);

            // Assert
            assertThat(scaler.getScale()).as("" + cases[i][0]).isCloseTo(cases[i][2], offset(1.0e-12));
            assertThat(scaler.getScreenWidthInPixels()).isEqualTo((int)cases[i][0]);
            assertThat(scaler.getScreenHeightInPixels()).isEqualTo((int)cases[i][1]);
        }
    }

    @Test
    void given_anotherReferenceStepAndMaximum_when_scaling_then_theyAreUsed()
    {
        // 1. Arrange
        ViewportElementScaler scaler = new ViewportElementScaler();

        scaler.setReferenceResolution(1000, 500);
        scaler.setScreenResolution(3400, 1700);

        // Action
        scaler.setScaleStep(1.0);
        double scaleWithUnitStep = scaler.getScale();
        scaler.setScaleStep(0.5);
        double scaleWithHalfStep = scaler.getScale();
        scaler.setMaximumScale(2.0);
        double limitedScale = scaler.getScale();

        // Assert
        assertThat(scaleWithUnitStep).isCloseTo(3.0, offset(1.0e-12));
        assertThat(scaleWithHalfStep).isCloseTo(3.5, offset(1.0e-12));
        assertThat(limitedScale).isCloseTo(2.0, offset(1.0e-12));
        assertThat(scaler.scaleLength(1.5)).isCloseTo(3.0, offset(1.0e-12));
        assertThat(scaler.scaleSize(7)).isEqualTo(14);
        assertThat(scaler.getScaleStep()).isCloseTo(0.5, offset(0.0));
        assertThat(scaler.getMaximumScale()).isCloseTo(2.0, offset(0.0));
    }

    @Test
    void given_invalidParameters_when_set_then_theyAreIgnored()
    {
        // 1. Arrange
        ViewportElementScaler scaler = new ViewportElementScaler();

        // Action
        scaler.setReferenceResolution(0, 500);
        scaler.setReferenceResolution(500, -1);
        scaler.setScaleStep(0.0);
        scaler.setScaleStep(-0.25);
        scaler.setMaximumScale(0.5);

        // Assert
        assertThat(scaler.getReferenceWidthInPixels()).isEqualTo(1024);
        assertThat(scaler.getReferenceHeightInPixels()).isEqualTo(768);
        assertThat(scaler.getScaleStep()).isCloseTo(0.25, offset(0.0));
        assertThat(scaler.getMaximumScale()).isCloseTo(4.0, offset(0.0));
    }

    @Test
    void given_verySmallSizes_when_scaling_then_theyKeepAtLeastOnePixel()
    {
        // 1. Arrange
        ViewportElementScaler scaler = new ViewportElementScaler();

        scaler.setScreenResolution(1920, 1080);

        // Action / Assert
        assertThat(scaler.scaleSize(0)).isEqualTo(1);
        assertThat(scaler.scaleSize(1)).isEqualTo(2);
        assertThat(scaler.scaleSize(3)).isEqualTo(5);
    }
}
