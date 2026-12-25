import { InputStream } from "../../../../java/io/InputStream.js";
import { OutputStream } from "../../../../java/io/OutputStream.js";
import { FourierShapeDescriptor } from "../../media/shapeDescriptor/FourierShapeDescriptor.js";
import { GeometryMetadata } from "../../media/shapeDescriptor/GeometryMetadata.js";
import { PrimitiveCountShapeDescriptor } from "../../media/shapeDescriptor/PrimitiveCountShapeDescriptor.js";
import { ShapeDescriptor } from "../../media/shapeDescriptor/ShapeDescriptor.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
Binary persistence of the `GeometryMetadata` of a model: its id (4 bytes, big
endian), a `TYPE_STRING` byte and its file name (a string ended by a null
character), then its descriptors and a `TYPE_ENDING` byte. Each descriptor is
its type byte, its label, the number of bytes of its feature vector (2 bytes,
big endian) and the vector, as 4-byte floats. Descriptors of other types are
skipped when read, and the ones of a class without type are not written.
*/
export class ShapeDescriptorPersistence extends FilePersistenceElement {
    private static readonly TYPE_ENDING = 0x01;
    private static readonly TYPE_STRING = 0x02;
    private static readonly TYPE_FOURIER_DESCRIPTOR = 0x03;
    private static readonly TYPE_PRIMITIVECOUNT_DESCRIPTOR = 0x04;

    /// BORROW: `mRef`: valid during the call
    public static exportGeometryMetadata(writer: OutputStream, mRef: GeometryMetadata): void {
        ShapeDescriptorPersistence.writeLongBE(writer, mRef.getId());
        ShapeDescriptorPersistence.writeByte(writer, ShapeDescriptorPersistence.TYPE_STRING);
        ShapeDescriptorPersistence.writeAsciiString(writer, mRef.getFilename());
        ShapeDescriptorPersistence.exportDescriptors(writer, mRef.getDescriptors());
        ShapeDescriptorPersistence.writeByte(writer, ShapeDescriptorPersistence.TYPE_ENDING);
    }

    /**
    @return the metadata, or null if the stream does not start one
    @throws EOFException if the stream ends before the metadata
    */
    /// OWN (return): new object; the caller owns it
    public static importGeometryMetadata(reader: InputStream): GeometryMetadata | null {
        const metadataId = ShapeDescriptorPersistence.readLongBE(reader);
        const chunkId = ShapeDescriptorPersistence.readByteInt(reader);
        if (chunkId !== ShapeDescriptorPersistence.TYPE_STRING) {
            console.error("ERROR importing database (wrong format " + chunkId + ")!");
            return null;
        }

        /// OWN: returned to the caller
        const m = new GeometryMetadata();
        m.setId(metadataId);
        m.setFilename(ShapeDescriptorPersistence.readAsciiString(reader));
        let type = ShapeDescriptorPersistence.readByteInt(reader);
        while (type !== ShapeDescriptorPersistence.TYPE_ENDING) {
            /// OWN: handed to list `m.getDescriptors()`
            let descriptor: ShapeDescriptor | null = null;
            if (type === ShapeDescriptorPersistence.TYPE_FOURIER_DESCRIPTOR) {
                descriptor = new FourierShapeDescriptor(ShapeDescriptorPersistence.readAsciiString(reader));
            } else if (type === ShapeDescriptorPersistence.TYPE_PRIMITIVECOUNT_DESCRIPTOR) {
                descriptor = new PrimitiveCountShapeDescriptor(ShapeDescriptorPersistence.readAsciiString(reader));
            }
            const vectorBytes = ShapeDescriptorPersistence.readSignedShortBE(reader);
            if (descriptor === null) {
                ShapeDescriptorPersistence.readBytes(reader, new Uint8Array(vectorBytes));
            } else {
                const vector = new Float64Array(Math.trunc(vectorBytes / 4));
                for (let i = 0; i < vector.length; i++) {
                    vector[i] = ShapeDescriptorPersistence.readFloatBE(reader);
                }
                ShapeDescriptorPersistence.readBytes(reader, new Uint8Array(vectorBytes - vector.length * 4));
                descriptor.setFeatureVector(vector);
                m.getDescriptors().push(descriptor);
            }
            type = ShapeDescriptorPersistence.readByteInt(reader);
        }
        return m;
    }

    private static exportDescriptors(writer: OutputStream, descriptors: ShapeDescriptor[]): void {
        /// BORROW: element of `descriptors`; valid in this function
        for (const sRef of descriptors) {
            if (sRef instanceof FourierShapeDescriptor) {
                ShapeDescriptorPersistence.writeByte(writer, ShapeDescriptorPersistence.TYPE_FOURIER_DESCRIPTOR);
            } else if (sRef instanceof PrimitiveCountShapeDescriptor) {
                ShapeDescriptorPersistence.writeByte(writer, ShapeDescriptorPersistence.TYPE_PRIMITIVECOUNT_DESCRIPTOR);
            } else {
                continue;
            }
            ShapeDescriptorPersistence.writeAsciiString(writer, sRef.getLabel());
            const featureVector = sRef.getFeatureVector();
            ShapeDescriptorPersistence.writeSignedShortBE(writer, featureVector.length * 4);
            for (const value of featureVector) {
                ShapeDescriptorPersistence.writeFloatBE(writer, Math.fround(value));
            }
        }
    }
}
