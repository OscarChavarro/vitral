import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { EOFException } from "java/io/EOFException.js";
import { ShapeDescriptorPersistence } from "vsdk/toolkit/io/metadata/ShapeDescriptorPersistence.js";
import { FourierShapeDescriptor } from "vsdk/toolkit/media/shapeDescriptor/FourierShapeDescriptor.js";
import { GeometryMetadata } from "vsdk/toolkit/media/shapeDescriptor/GeometryMetadata.js";
import { PrimitiveCountShapeDescriptor } from "vsdk/toolkit/media/shapeDescriptor/PrimitiveCountShapeDescriptor.js";
import { ShapeDescriptor } from "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.js";

// Metadata of models written and read back, and streams with descriptors of
// other types, of other formats and truncated.

/** A descriptor of a class without type */
class OtherShapeDescriptor extends ShapeDescriptor {
    public getFeatureVector(): Float64Array {
        return new Float64Array(0);
    }

    public setFeatureVector(_vector: Float64Array | number[]): void {}
}

describe("ShapeDescriptorPersistenceTest", () => {
    it("given_metadataWithDescriptors_when_writingAndReading_then_hasTheRegisteredOnes", () => {
        // 1. Arrange
        const metadata = new GeometryMetadata();
        metadata.setId(7);
        metadata.setFilename("models/cow.obj");
        const fourier = new FourierShapeDescriptor("fourier");
        fourier.setFeature(1, 2, 3, 4);
        const counts = new PrimitiveCountShapeDescriptor("counts");
        counts.setFeature(0, 12);
        counts.setFeature(2, 3);
        // A class without type is not written
        metadata.getDescriptors().push(fourier, new OtherShapeDescriptor("other"), counts);
        const output = new ByteArrayOutputStream();

        // Action
        ShapeDescriptorPersistence.exportGeometryMetadata(output, metadata);
        const input = new ByteArrayInputStream(output.toByteArray());
        const read = ShapeDescriptorPersistence.importGeometryMetadata(input)!;

        // Assert
        expect(input.available()).toBe(0);
        expect(read.getId()).toBe(7);
        expect(read.getFilename()).toBe("models/cow.obj");
        expect(read.getDescriptors()).toHaveLength(2);
        expect(read.getDescriptors()[0]).toBeInstanceOf(FourierShapeDescriptor);
        expect(read.getDescriptors()[0]!.getLabel()).toBe("fourier");
        expect([...read.getDescriptors()[0]!.getFeatureVector()]).toEqual([...fourier.getFeatureVector()]);
        expect(read.getDescriptors()[1]).toBeInstanceOf(PrimitiveCountShapeDescriptor);
        expect(read.getDescriptors()[1]!.getLabel()).toBe("counts");
        expect([...read.getDescriptors()[1]!.getFeatureVector()]).toEqual([12, 0, 3, 0, 0, 0]);
    });

    it("given_descriptorsOfOtherTypes_when_reading_then_skipsThem", () => {
        // 1. Arrange
        // A descriptor of type 9 with 3 bytes, and one of primitive counts
        // with 2 extra bytes after its vector
        const input = new ByteArrayInputStream(
            Uint8Array.of(
                0,
                0,
                1,
                0,
                0x02,
                0x61,
                0,
                0x09,
                0,
                3,
                0xff,
                0xff,
                0xff,
                0x04,
                0x70,
                0,
                0,
                26,
                0x3f,
                0x80,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0x40,
                0,
                0,
                0,
                0xee,
                0xee,
                0x01,
                42,
            ),
        );

        // Action
        const read = ShapeDescriptorPersistence.importGeometryMetadata(input)!;

        // Assert
        expect(read.getId()).toBe(256);
        expect(read.getFilename()).toBe("a");
        expect(read.getDescriptors()).toHaveLength(1);
        expect(read.getDescriptors()[0]!.getLabel()).toBe("p");
        expect([...read.getDescriptors()[0]!.getFeatureVector()]).toEqual([1, 0, 0, 0, 0, 2]);
        expect(input.read()).toBe(42);
    });

    it("given_streamOfOtherFormat_when_reading_then_givesNull", () => {
        // 1. Arrange
        const input = new ByteArrayInputStream(Uint8Array.of(0, 0, 0, 1, 0x05, 0x61, 0, 0x01));

        // Action
        const read = ShapeDescriptorPersistence.importGeometryMetadata(input);

        // Assert
        expect(read).toBeNull();
    });

    it("given_truncatedStreams_when_reading_then_throwsEOFException", () => {
        // 1. Arrange
        const streams = [
            Uint8Array.of(0, 0),
            Uint8Array.of(0, 0, 0, 1),
            Uint8Array.of(0, 0, 0, 1, 0x02, 0x61, 0),
            Uint8Array.of(0, 0, 0, 1, 0x02, 0x61, 0, 0x09, 0, 3, 0xff),
        ];

        for (const stream of streams) {
            // Action + Assert
            expect(() => ShapeDescriptorPersistence.importGeometryMetadata(new ByteArrayInputStream(stream))).toThrow(
                EOFException,
            );
        }
    });
});
