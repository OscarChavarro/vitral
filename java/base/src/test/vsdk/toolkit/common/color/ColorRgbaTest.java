package vsdk.toolkit.common.color;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class ColorRgbaTest
{
    private static double[] components(ColorRgba c)
    {
        return new double[] {c.getR(), c.getG(), c.getB(), c.getA()};
    }

    @Test
    void given_noArguments_when_constructed_then_colorIsTransparentBlack()
    {
        // Action
        final ColorRgba color = new ColorRgba();

        // Assert
        assertThat(components(color)).containsExactly(0.0, 0.0, 0.0, 0.0);
    }

    @Test
    void given_color_when_copied_then_laterChangesDoNotReachTheCopies()
    {
        // 1. Arrange
        final ColorRgba original = new ColorRgba(0.1, 0.2, 0.3, 0.4);
        final ColorRgba assigned = new ColorRgba(1.0, 1.0, 1.0, 1.0);

        // Action
        final ColorRgba constructed = new ColorRgba(original);
        assigned.set(original);
        original.setR(0.5);
        original.setG(0.6);
        original.setB(0.7);
        original.setA(0.8);

        // Assert
        assertThat(components(original)).containsExactly(0.5, 0.6, 0.7, 0.8);
        assertThat(components(constructed)).containsExactly(0.1, 0.2, 0.3, 0.4);
        assertThat(components(assigned)).containsExactly(0.1, 0.2, 0.3, 0.4);
    }
}
