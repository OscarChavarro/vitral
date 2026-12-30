package vsdk.toolkit.environment.background;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class SimpleBackgroundTest
{
    @Test
    void given_aNewBackground_when_sampled_then_itIsBlack()
    {
        // 1. Arrange
        final SimpleBackground background = new SimpleBackground();

        // Action
        final ColorRgb color = background.colorInDireccion(new Vector3Dd(1, 0, 0));

        // Assert
        assertThat(color).isEqualTo(new ColorRgb(0, 0, 0));
    }

    @Test
    void given_aColor_when_sampled_then_itIsTheSameInEveryDirection()
    {
        // 1. Arrange
        final SimpleBackground background = new SimpleBackground();
        background.setColor(0.25, 0.5, 0.75);

        // Action
        final ColorRgb up = background.colorInDireccion(new Vector3Dd(0, 0, 1));
        final ColorRgb down = background.colorInDireccion(new Vector3Dd(0, 0, -1));

        // Assert
        assertThat(up).isEqualTo(new ColorRgb(0.25, 0.5, 0.75));
        assertThat(down).isEqualTo(up);
    }
}
