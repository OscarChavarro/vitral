package vsdk.framework.shapeMatching;

import java.io.ByteArrayInputStream;
import java.util.HashMap;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.shapeDescriptor.FourierShapeDescriptor;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The circular harmonics descriptor samples 32 circles of the image, centered
on it, at 64 angles each, and keeps the amplitudes of the first 16 harmonics
of each circle (an unnormalized Fourier transform: the harmonic 0 of a
circle is the sum of its 64 samples, of gray levels between 0 and 1).
*/
class ShapeDescriptor2DGeneratorTest
{
    /**
    @return a 64x64 gray image, white on the columns before `whiteColumns`
    and black on the rest
    */
    static IndexedColorImageUncompressed image(int whiteColumns)
    {
        IndexedColorImageUncompressed image = new IndexedColorImageUncompressed();
        image.init(64, 64);
        for ( int y = 0; y < 64; y++ ) {
            for ( int x = 0; x < 64; x++ ) {
                image.putPixel(x, y, x < whiteColumns ? 255 : 0);
            }
        }
        return image;
    }

    static double feature(FourierShapeDescriptor descriptor, int circle, int harmonic)
    {
        return descriptor.getFeatureVector()[circle * 16 + harmonic];
    }

    @Test
    void given_baseGenerator_when_calculatingADescriptorFromAStream_then_hasNone()
    {
        // 1. Arrange
        ShapeDescriptor2DGenerator generator = new ShapeDescriptor2DGenerator();

        // Action / Assert
        assertThat(generator.calculateShapeDescriptor(
            new ByteArrayInputStream(new byte[0]), "none", new HashMap<>())).isNull();
    }

    @Test
    void given_whiteImage_when_calculatingItsDescriptor_then_onlyItsHarmonicZeroIsNotNull()
    {
        // 1. Arrange
        ShapeDescriptor2DGenerator generator = new ShapeDescriptor2DGenerator();

        // Action
        FourierShapeDescriptor descriptor =
            generator.calculateCircularHarmonicsShapeDescriptor(image(64), "white");

        // Assert
        assertThat(descriptor.getLabel()).isEqualTo("white");
        assertThat(descriptor.getFeatureVector()).hasSize(32 * 16);
        for ( int circle = 0; circle < 32; circle++ ) {
            assertThat(feature(descriptor, circle, 0)).isCloseTo(64.0, within(1e-9));
            for ( int harmonic = 1; harmonic < 16; harmonic++ ) {
                assertThat(feature(descriptor, circle, harmonic))
                    .as("circle %d, harmonic %d", circle, harmonic)
                    .isCloseTo(0.0, within(1e-9));
            }
        }
    }

    @Test
    void given_halfWhiteImage_when_calculatingItsDescriptor_then_itsCirclesAreSquareWaves()
    {
        // 1. Arrange
        ShapeDescriptor2DGenerator generator = new ShapeDescriptor2DGenerator();

        // Action
        FourierShapeDescriptor descriptor =
            generator.calculateCircularHarmonicsShapeDescriptor(image(32), "half");

        // Assert
        // From the circle 12 on, the samples are not blended with the
        // neighbor columns: a circle is white on 31 samples (the two of its
        // vertical diameter fall on the column 32, black), a square wave whose
        // odd harmonics fall as 64 / (pi k)
        for ( int circle = 12; circle < 32; circle++ ) {
            assertThat(feature(descriptor, circle, 0)).as("circle %d", circle)
                .isCloseTo(31.0, within(1e-9));
            assertThat(feature(descriptor, circle, 1)).as("circle %d", circle)
                .isCloseTo(64.0 / Math.PI, within(0.5));
            assertThat(feature(descriptor, circle, 2)).as("circle %d", circle)
                .isCloseTo(1.0, within(1e-9));
            assertThat(feature(descriptor, circle, 3)).as("circle %d", circle)
                .isCloseTo(64.0 / (3 * Math.PI), within(0.2));
        }
        // The circle 0 is the center, on the column 32
        assertThat(feature(descriptor, 0, 0)).isZero();
    }
}
