package vsdk.toolkit.media.shapeDescriptor;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Reference: [BUST2005] Bustos et al., "Feature-Based Similarity Search in 3D
Databases", for the Minkowski distance.
*/
class GeometryMetadataTest
{
    private static GeometryMetadata withCounts(String label, long first, long second)
    {
        final GeometryMetadata metadata = new GeometryMetadata();
        final PrimitiveCountShapeDescriptor descriptor = new PrimitiveCountShapeDescriptor(label);
        descriptor.setFeature(0, first);
        descriptor.setFeature(1, second);
        metadata.getDescriptors().add(new PrimitiveCountShapeDescriptor("empty"));
        metadata.getDescriptors().add(descriptor);
        return metadata;
    }

    /// Features (1, 10) and (4, 6): differences 3 and 4
    @ParameterizedTest
    @CsvSource({"1, 7.0", "2, 5.0", "3, 4.497941445275415"})
    void given_comparableDescriptors_when_doMinskowskiDistance_then_factorIsTheNorm(
        double factor, double expected)
    {
        // 1. Arrange
        final GeometryMetadata first = withCounts("counts", 1, 10);
        final GeometryMetadata second = withCounts("counts", 4, 6);

        // Action
        final double distance = first.doMinskowskiDistance(second, factor, "counts");
        final double inverse = second.doMinskowskiDistance(first, factor, "counts");
        final double own = first.doMinskowskiDistance(first, factor, "counts");

        // Assert
        assertThat(distance).isCloseTo(expected, within(1.0e-12));
        assertThat(inverse).isEqualTo(distance);
        assertThat(own).isZero();
    }

    @Test
    void given_descriptorsThatAreNotComparable_when_doMinskowskiDistance_then_itIsInfinite()
    {
        // 1. Arrange
        final GeometryMetadata counts = withCounts("counts", 1, 2);
        final GeometryMetadata others = withCounts("others", 1, 2);
        final GeometryMetadata fourier = new GeometryMetadata();
        fourier.getDescriptors().add(new FourierShapeDescriptor("counts"));

        // Action / Assert
        assertThat(counts.doMinskowskiDistance(others, 2, "counts")).isEqualTo(Double.MAX_VALUE);
        assertThat(counts.doMinskowskiDistance(others, 2, "others")).isEqualTo(Double.MAX_VALUE);
        // Same label, but another number of features
        assertThat(counts.doMinskowskiDistance(fourier, 2, "counts")).isEqualTo(Double.MAX_VALUE);
    }

    @Test
    void given_explicitId_when_set_then_laterIdsAreGreater()
    {
        // 1. Arrange
        final GeometryMetadata first = new GeometryMetadata();
        final GeometryMetadata second = new GeometryMetadata();
        final long reserved = second.getId() + 50;

        // Action
        second.setId(reserved);
        final GeometryMetadata third = new GeometryMetadata();
        second.setId(first.getId());
        final GeometryMetadata fourth = new GeometryMetadata();

        // Assert
        assertThat(second.getId()).isEqualTo(first.getId());
        assertThat(third.getId()).isGreaterThan(reserved);
        assertThat(fourth.getId()).isGreaterThan(third.getId());
    }

    @Test
    void given_emptyFilename_when_set_then_thereIsNoFilename()
    {
        // 1. Arrange
        final GeometryMetadata metadata = new GeometryMetadata();

        // Action
        metadata.setFilename("cow.obj");
        final String filename = metadata.getFilename();
        metadata.setFilename("");
        final String afterEmpty = metadata.getFilename();
        metadata.setFilename("cow.obj");
        metadata.setFilename(null);

        // Assert
        assertThat(filename).isEqualTo("cow.obj");
        assertThat(afterEmpty).isNull();
        assertThat(metadata.getFilename()).isNull();
    }

    @Test
    void given_descriptors_when_searchedOrReported_then_theyAreFoundByLabel()
    {
        // 1. Arrange
        final GeometryMetadata metadata = withCounts("counts", 1, 2);
        metadata.setFilename("cow.obj");

        // Action
        final ShapeDescriptor found = metadata.getDescriptorByName("counts");
        final ShapeDescriptor missing = metadata.getDescriptorByName("fourier");

        // Assert
        assertThat(found).isSameAs(metadata.getDescriptors().get(1));
        assertThat(missing).isNull();
        assertThat(metadata.toString()).startsWith("cow.obj").contains("2 shape descriptors")
            .contains(PrimitiveCountShapeDescriptor.class.getName());
    }

    /// The whole vectors count, also after a feature that is zero in both
    @Test
    void given_zeroFeatures_when_doMinskowskiDistance_then_laterFeaturesCount()
    {
        // 1. Arrange
        final GeometryMetadata first = new GeometryMetadata();
        final GeometryMetadata second = new GeometryMetadata();
        final PrimitiveCountShapeDescriptor firstCounts = new PrimitiveCountShapeDescriptor("counts");
        final PrimitiveCountShapeDescriptor secondCounts = new PrimitiveCountShapeDescriptor("counts");
        firstCounts.setFeature(0, 7);
        firstCounts.setFeature(5, 2);
        firstCounts.setFeature(4, 1);
        secondCounts.setFeature(0, 7);
        secondCounts.setFeature(3, 4);
        first.getDescriptors().add(firstCounts);
        second.getDescriptors().add(secondCounts);

        // Action
        final double distance = first.doMinskowskiDistance(second, 1, "counts");

        // Assert
        assertThat(distance).isCloseTo(7.0, within(1.0e-12));
    }
}
