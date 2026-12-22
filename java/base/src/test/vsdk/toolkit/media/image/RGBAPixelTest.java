package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class RGBAPixelTest
{
    @Test
    void given_components_when_set_then_theyAreReadAndWrittenAsUnsigned()
    {
        // 1. Arrange
        final RGBAPixel pixel = new RGBAPixel();

        // Action
        pixel.setR((byte)1);
        pixel.setG((byte)128);
        pixel.setB((byte)255);
        pixel.setA((byte)200);

        // Assert
        assertThat(pixel).hasToString("<1, 128, 255 / (200)>");
        assertThat(new byte[] {pixel.getR(), pixel.getG(), pixel.getB(), pixel.getA()})
            .containsExactly(1, 128, 255, 200);
    }
}
