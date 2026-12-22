package vsdk.toolkit.media.shapeDescriptor;

import java.util.Locale;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Amplitudes of 16 harmonics for each one of 32 spheres, as in [FUNK2003]
Funkhouser et al., "A Search Engine for 3D Models".
*/
class FourierShapeDescriptorTest
{
    private static final int FEATURES = 32 * 16;

    @Test
    void given_complexHarmonic_when_setFeature_then_itsAmplitudeIsStored()
    {
        // 1. Arrange
        final FourierShapeDescriptor descriptor = new FourierShapeDescriptor("fourier");

        // Action
        descriptor.setFeature(0, 15, 3, -4);
        descriptor.setFeature(31, 0, 0, 2);

        // Assert
        final double[] expected = new double[FEATURES];
        expected[15] = 5;
        expected[31 * 16] = 2;
        assertThat(descriptor.getFeatureVector()).containsExactly(expected);
    }

    @Test
    void given_harmonicOutOfRange_when_setFeature_then_itIsIgnored()
    {
        // 1. Arrange
        final FourierShapeDescriptor descriptor = new FourierShapeDescriptor("fourier");

        // Action
        descriptor.setFeature(-1, 0, 1, 1);
        descriptor.setFeature(32, 0, 1, 1);
        descriptor.setFeature(0, -1, 1, 1);
        descriptor.setFeature(0, 16, 1, 1);

        // Assert
        assertThat(descriptor.getFeatureVector()).containsOnly(0.0);
    }

    @Test
    void given_featureVector_when_set_then_onlyOneOfTheRightSizeIsCopied()
    {
        // 1. Arrange
        final FourierShapeDescriptor descriptor = new FourierShapeDescriptor("fourier");
        final double[] features = new double[FEATURES];
        features[7] = 7.5;

        // Action
        descriptor.setFeatureVector(features);
        features[7] = 0;
        descriptor.setFeatureVector(new double[FEATURES - 1]);

        // Assert
        assertThat(descriptor.getFeatureVector()).hasSize(FEATURES);
        assertThat(descriptor.getFeatureVector()[7]).isEqualTo(7.5);
    }

    @Test
    void given_descriptor_when_convertedToText_then_thereIsOneLinePerAmplitude()
    {
        // 1. Arrange
        final FourierShapeDescriptor descriptor = new FourierShapeDescriptor("fourier");
        descriptor.setFeature(0, 1, 2.5, 0);
        final Locale previous = Locale.getDefault();
        Locale.setDefault(Locale.ROOT);

        // Action
        final String[] lines;
        try {
            lines = descriptor.toString().split("\n");
        }
        finally {
            Locale.setDefault(previous);
        }

        // Assert
        assertThat(lines).hasSize(1 + FEATURES);
        assertThat(lines[0]).contains("32 spheres", "16 harmonics");
        assertThat(lines[2]).isEqualTo("  - 2.50");
    }
}
