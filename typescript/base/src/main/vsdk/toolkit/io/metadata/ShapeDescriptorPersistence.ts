import { InputStream } from "../../../../java/io/InputStream.js";
import { OutputStream } from "../../../../java/io/OutputStream.js";
import { NegativeArraySizeException } from "../../../../java/lang/NegativeArraySizeException.js";
import { FourierShapeDescriptor } from "../../media/FourierShapeDescriptor.js";
import { GeometryMetadata } from "../../media/GeometryMetadata.js";
import { PrimitiveCountShapeDescriptor } from "../../media/PrimitiveCountShapeDescriptor.js";
import { ShapeDescriptor } from "../../media/ShapeDescriptor.js";
import { PersistenceElement } from "../PersistenceElement.js";

export class ShapeDescriptorPersistence extends PersistenceElement {
    private static readonly TYPE_ENDING = 0x01;
    private static readonly TYPE_STRING = 0x02;
    private static readonly TYPE_FOURIER_DESCRIPTOR = 0x03;
    private static readonly TYPE_PRIMITIVECOUNT_DESCRIPTOR = 0x04;

    public static exportGeometryMetadata(writer: OutputStream, m: GeometryMetadata): void {
        let list: ShapeDescriptor[];

        ShapeDescriptorPersistence.writeLongBE(writer, m.getId());
        ShapeDescriptorPersistence.exportByte(writer, ShapeDescriptorPersistence.TYPE_STRING);
        ShapeDescriptorPersistence.writeAsciiString(writer, m.getFilename());
        list = m.getDescriptors();
        ShapeDescriptorPersistence.exportDescriptorMetadata(writer, list);
        ShapeDescriptorPersistence.exportEnding(writer);
    }

    /**
    Returns null if gets error... can also return Exception
    */
    public static importGeometryMetadata(reader: InputStream): GeometryMetadata | null {
        let m: GeometryMetadata;
        let subChunkId: number;
        let chunkId: number;
        let bytesToSkip: number;
        let vector: Float64Array;
        let i: number;
        let shapeDescriptor: ShapeDescriptor;
        let label: string;
        let metadataId: number;

        metadataId = ShapeDescriptorPersistence.readLongBE(reader);
        chunkId = ShapeDescriptorPersistence.importByte(reader);
        switch (chunkId) {
            case ShapeDescriptorPersistence.TYPE_STRING:
                m = new GeometryMetadata();
                m.setId(metadataId);
                m.setFilename(ShapeDescriptorPersistence.readAsciiString(reader));
                do {
                    subChunkId = ShapeDescriptorPersistence.importByte(reader);
                    switch (subChunkId) {
                        case ShapeDescriptorPersistence.TYPE_ENDING:
                            break;
                        case ShapeDescriptorPersistence.TYPE_FOURIER_DESCRIPTOR:
                            label = ShapeDescriptorPersistence.readAsciiString(reader);
                            bytesToSkip = ShapeDescriptorPersistence.readSignedShortBE(reader);
                            vector = ShapeDescriptorPersistence.newVector(bytesToSkip);
                            for (i = 0; i < vector.length; i++) {
                                vector[i] = ShapeDescriptorPersistence.readFloatBE(reader);
                            }
                            shapeDescriptor = new FourierShapeDescriptor(label);
                            shapeDescriptor.setFeatureVector(vector);
                            m.getDescriptors().push(shapeDescriptor);
                            reader.skip(bytesToSkip - vector.length * 4);
                            break;
                        case ShapeDescriptorPersistence.TYPE_PRIMITIVECOUNT_DESCRIPTOR:
                            label = ShapeDescriptorPersistence.readAsciiString(reader);
                            bytesToSkip = ShapeDescriptorPersistence.readSignedShortBE(reader);
                            vector = ShapeDescriptorPersistence.newVector(bytesToSkip);
                            for (i = 0; i < vector.length; i++) {
                                vector[i] = ShapeDescriptorPersistence.readFloatBE(reader);
                            }
                            shapeDescriptor = new PrimitiveCountShapeDescriptor(label);
                            shapeDescriptor.setFeatureVector(vector);
                            m.getDescriptors().push(shapeDescriptor);
                            reader.skip(bytesToSkip - vector.length * 4);
                            break;
                        default:
                            bytesToSkip = ShapeDescriptorPersistence.readSignedShortBE(reader);
                            console.log("Skipping bytes: " + bytesToSkip);
                            reader.skip(bytesToSkip);
                            break;
                    }
                } while (subChunkId !== ShapeDescriptorPersistence.TYPE_ENDING);
                break;
            default:
                console.error("ERROR importing database (wrong format " + chunkId + ")!");
                return null;
        }
        return m;
    }

    /** `new double[bytesToSkip/4]`: integer division, and Java's exception for a negative size. */
    private static newVector(bytesToSkip: number): Float64Array {
        const length = Math.trunc(bytesToSkip / 4);
        if (length < 0) throw new NegativeArraySizeException(String(length));
        return new Float64Array(length);
    }

    private static exportByte(writer: OutputStream, value: number): void {
        const data = new Uint8Array(1);
        data[0] = value;
        writer.writeBytes(data, 0, data.length);
    }

    /** At the end of the stream `read` leaves the zeroed array unchanged, as in Java. */
    private static importByte(reader: InputStream): number {
        const data = new Int8Array(1);
        const bytes = new Uint8Array(data.buffer);
        reader.readBytes(bytes, 0, bytes.length);
        return data[0]!;
    }

    private static exportEnding(writer: OutputStream): void {
        ShapeDescriptorPersistence.exportByte(writer, ShapeDescriptorPersistence.TYPE_ENDING);
    }

    private static exportDescriptorMetadata(writer: OutputStream, inShapeDescriptorsArray: ShapeDescriptor[]): void {
        let i: number;
        let j: number;
        let s: ShapeDescriptor;
        let featureVector: Float64Array;

        for (i = 0; i < inShapeDescriptorsArray.length; i++) {
            s = inShapeDescriptorsArray[i]!;
            //-----------------------------------------------------------------
            if (s instanceof FourierShapeDescriptor) {
                ShapeDescriptorPersistence.exportByte(writer, ShapeDescriptorPersistence.TYPE_FOURIER_DESCRIPTOR);
            } else if (s instanceof PrimitiveCountShapeDescriptor) {
                ShapeDescriptorPersistence.exportByte(
                    writer,
                    ShapeDescriptorPersistence.TYPE_PRIMITIVECOUNT_DESCRIPTOR,
                );
            } else {
                console.log("Non registered class. Dumping skipped.");
                return;
            }

            //-----------------------------------------------------------------
            ShapeDescriptorPersistence.writeAsciiString(writer, s.getLabel());

            //-----------------------------------------------------------------
            featureVector = s.getFeatureVector();
            ShapeDescriptorPersistence.writeSignedShortBE(writer, featureVector.length * 4); // Bytes to skip
            for (j = 0; j < featureVector.length; j++) {
                ShapeDescriptorPersistence.writeFloatBE(writer, Math.fround(featureVector[j]!));
            }
        }
    }
}
