package vsdk.toolkit.render.stereo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the colors of the anaglyph stereo strategy.
*/
class StereoAnaglyphModelTest
{
    @Test
    void given_defaultModel_when_queried_then_redLeftBlueRightBlended()
    {
        // 1. Arrange
        StereoAnaglyphModel model = new StereoAnaglyphModel();

        // Action
        ColorRgb leftBlend = model.calculateBlendColor(true);

        // Assert
        assertThat(model.isColorBlendMethod()).isTrue();
        assertThat(model.getEyeColor(true)).isEqualTo(StereoAnaglyphModel.DEFAULT_LEFT_COLOR);
        assertThat(model.getEyeColor(false)).isEqualTo(StereoAnaglyphModel.DEFAULT_RIGHT_COLOR);
        assertThat(leftBlend.r()).isCloseTo(0, offset(1e-12));
        assertThat(leftBlend.g()).isCloseTo(1, offset(1e-12));
        assertThat(leftBlend.b()).isCloseTo(1, offset(1e-12));
    }

    @Test
    void given_maskMethod_when_masksComputed_then_channelsAboveOneHalf()
    {
        // 1. Arrange
        StereoAnaglyphModel model = new StereoAnaglyphModel();
        model.setBlendingMethod(false, new ColorRgb(0.9, 0.5, 0.1),
            new ColorRgb(0.2, 0.6, 0.7));

        // Action
        boolean[] left = model.calculateColorMask(true);
        boolean[] right = model.calculateColorMask(false);

        // Assert
        assertThat(model.isColorBlendMethod()).isFalse();
        assertThat(left).containsExactly(true, false, false);
        assertThat(right).containsExactly(false, true, true);
    }
}
