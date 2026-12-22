package vsdk.toolkit.media.shapeDescriptor;

import java.util.Locale;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;

import static org.assertj.core.api.Assertions.assertThat;

class PrimitiveCountShapeDescriptorTest
{
    private static final int FEATURES = VSDK.PRIMITIVE_TYPE_COUNT;

    @Test
    void given_counts_when_setFeature_then_onlyKnownPrimitiveTypesAreStored()
    {
        // 1. Arrange
        final PrimitiveCountShapeDescriptor descriptor = new PrimitiveCountShapeDescriptor("counts");

        // Action
        descriptor.setFeature(VSDK.TRIANGLE, 1200);
        descriptor.setFeature(-1, 5);
        descriptor.setFeature(FEATURES, 5);

        // Assert
        final double[] expected = new double[FEATURES];
        expected[VSDK.TRIANGLE] = 1200;
        assertThat(descriptor.getFeatureVector()).containsExactly(expected);
        assertThat(descriptor.getLabel()).isEqualTo("counts");
    }

    @Test
    void given_featureVector_when_set_then_onlyOneOfTheRightSizeIsCopied()
    {
        // 1. Arrange
        final PrimitiveCountShapeDescriptor descriptor = new PrimitiveCountShapeDescriptor("counts");
        final double[] features = new double[FEATURES];
        features[1] = 3;

        // Action
        descriptor.setFeatureVector(features);
        features[1] = 0;
        descriptor.setFeatureVector(new double[FEATURES + 1]);

        // Assert
        assertThat(descriptor.getFeatureVector()).hasSize(FEATURES);
        assertThat(descriptor.getFeatureVector()[1]).isEqualTo(3.0);
    }

    @Test
    void given_descriptor_when_convertedToText_then_thereIsOneLinePerType()
    {
        // 1. Arrange
        final PrimitiveCountShapeDescriptor descriptor = new PrimitiveCountShapeDescriptor("counts");
        descriptor.setFeature(0, 12);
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
        assertThat(lines[1]).isEqualTo("  - 12.00");
    }
}
