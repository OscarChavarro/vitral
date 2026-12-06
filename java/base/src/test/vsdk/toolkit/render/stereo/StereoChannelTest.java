package vsdk.toolkit.render.stereo;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the channel arithmetic of the stereo strategies.
*/
class StereoChannelTest
{
    @Test
    void given_channels_when_swappedOrNot_then_eyeFollows()
    {
        // 1. Arrange
        boolean swapped = true;

        // Action
        boolean leftOfLeft = StereoChannel.isLeftEye(true, !swapped);
        boolean leftOfSwappedLeft = StereoChannel.isLeftEye(true, swapped);
        boolean leftOfSwappedRight = StereoChannel.isLeftEye(false, swapped);

        // Assert
        assertThat(leftOfLeft).isTrue();
        assertThat(leftOfSwappedLeft).isFalse();
        assertThat(leftOfSwappedRight).isTrue();
    }

    @Test
    void given_viewport_when_sideBySideComputed_then_halvesForEachEye()
    {
        // 1. Arrange
        int[] viewport = { 10, 20, 301, 200 };

        // Action
        int[] left = StereoChannel.calculateSideBySideViewport(viewport, true);
        int[] right = StereoChannel.calculateSideBySideViewport(viewport, false);

        // Assert
        assertThat(left).containsExactly(10, 20, 150, 200);
        assertThat(right).containsExactly(160, 20, 150, 200);
    }

    @Test
    void given_oddHeight_when_interlaceRowsComputed_then_everyOtherRowFromZero()
    {
        // 1. Arrange
        int height = 5;

        // Action
        int[] rows = StereoChannel.calculateInterlaceMarkedRows(height);

        // Assert
        assertThat(rows).containsExactly(0, 2, 4);
        assertThat(StereoChannel.calculateInterlaceMarkedRows(0)).isEmpty();
        assertThat(StereoChannel.isDrawnOnMarkedRows(false)).isTrue();
        assertThat(StereoChannel.isDrawnOnMarkedRows(true)).isFalse();
    }
}
