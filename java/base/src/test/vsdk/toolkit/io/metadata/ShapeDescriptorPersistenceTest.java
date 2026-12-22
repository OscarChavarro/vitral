package vsdk.toolkit.io.metadata;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.shapeDescriptor.FourierShapeDescriptor;
import vsdk.toolkit.media.shapeDescriptor.GeometryMetadata;
import vsdk.toolkit.media.shapeDescriptor.PrimitiveCountShapeDescriptor;
import vsdk.toolkit.media.shapeDescriptor.ShapeDescriptor;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Metadata of models written and read back, and streams with descriptors of
other types, of other formats and truncated.
*/
class ShapeDescriptorPersistenceTest
{
    private static byte[] bytes(int... values)
    {
        byte[] out = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            out[i] = (byte)values[i];
        }
        return out;
    }

    @Test
    void given_metadataWithDescriptors_when_writingAndReading_then_hasTheRegisteredOnes()
        throws Exception
    {
        // 1. Arrange
        GeometryMetadata metadata = new GeometryMetadata();
        metadata.setId(7);
        metadata.setFilename("models/cow.obj");
        FourierShapeDescriptor fourier = new FourierShapeDescriptor("fourier");
        fourier.setFeature(1, 2, 3, 4);
        PrimitiveCountShapeDescriptor counts = new PrimitiveCountShapeDescriptor("counts");
        counts.setFeature(0, 12);
        counts.setFeature(2, 3);
        // A class without type is not written
        ShapeDescriptor other = new ShapeDescriptor("other") { };
        metadata.getDescriptors().add(fourier);
        metadata.getDescriptors().add(other);
        metadata.getDescriptors().add(counts);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action
        ShapeDescriptorPersistence.exportGeometryMetadata(output, metadata);
        ByteArrayInputStream input = new ByteArrayInputStream(output.toByteArray());
        GeometryMetadata read = ShapeDescriptorPersistence.importGeometryMetadata(input);

        // Assert
        assertThat(input.available()).isZero();
        assertThat(read.getId()).isEqualTo(7);
        assertThat(read.getFilename()).isEqualTo("models/cow.obj");
        assertThat(read.getDescriptors()).hasSize(2);
        assertThat(read.getDescriptors().get(0)).isInstanceOf(FourierShapeDescriptor.class);
        assertThat(read.getDescriptors().get(0).getLabel()).isEqualTo("fourier");
        assertThat(read.getDescriptors().get(0).getFeatureVector())
            .containsExactly(fourier.getFeatureVector());
        assertThat(read.getDescriptors().get(1)).isInstanceOf(PrimitiveCountShapeDescriptor.class);
        assertThat(read.getDescriptors().get(1).getLabel()).isEqualTo("counts");
        assertThat(read.getDescriptors().get(1).getFeatureVector())
            .containsExactly(12, 0, 3, 0, 0, 0);
    }

    @Test
    void given_descriptorsOfOtherTypes_when_reading_then_skipsThem()
        throws Exception
    {
        // 1. Arrange
        // A descriptor of type 9 with 3 bytes, and one of primitive counts
        // with 2 extra bytes after its vector
        ByteArrayInputStream input = new ByteArrayInputStream(bytes(
            0, 0, 1, 0, 0x02, 'a', 0,
            0x09, 0, 3, 0xff, 0xff, 0xff,
            0x04, 'p', 0, 0, 26,
            0x3f, 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0, 0, 0, 0xee, 0xee,
            0x01, 42));

        // Action
        GeometryMetadata read = ShapeDescriptorPersistence.importGeometryMetadata(input);

        // Assert
        assertThat(read.getId()).isEqualTo(256);
        assertThat(read.getFilename()).isEqualTo("a");
        assertThat(read.getDescriptors()).hasSize(1);
        assertThat(read.getDescriptors().get(0).getLabel()).isEqualTo("p");
        assertThat(read.getDescriptors().get(0).getFeatureVector())
            .containsExactly(1, 0, 0, 0, 0, 2);
        assertThat(input.read()).isEqualTo(42);
    }

    @Test
    void given_streamOfOtherFormat_when_reading_then_givesNull()
        throws Exception
    {
        // 1. Arrange
        ByteArrayInputStream input = new ByteArrayInputStream(bytes(
            0, 0, 0, 1, 0x05, 'a', 0, 0x01));

        // Action
        GeometryMetadata read = ShapeDescriptorPersistence.importGeometryMetadata(input);

        // Assert
        assertThat(read).isNull();
    }

    @Test
    void given_truncatedStreams_when_reading_then_throwsEOFException()
    {
        // 1. Arrange
        byte[][] streams = {
            bytes(0, 0),
            bytes(0, 0, 0, 1),
            bytes(0, 0, 0, 1, 0x02, 'a', 0),
            bytes(0, 0, 0, 1, 0x02, 'a', 0, 0x09, 0, 3, 0xff)};

        for ( byte[] stream : streams ) {
            // Action + Assert
            assertThatThrownBy(() -> ShapeDescriptorPersistence
                .importGeometryMetadata(new ByteArrayInputStream(stream)))
                .isInstanceOf(EOFException.class);
        }
    }
}
