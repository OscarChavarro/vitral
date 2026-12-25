import { EOFException } from "../../../../../java/io/EOFException.js";
import type { InputStream } from "../../../../../java/io/InputStream.js";
import { IOException } from "../../../../../java/io/IOException.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Integer } from "../../../../../java/lang/Integer.js";
import { _ReaderPlyHeader, type _ReaderPlyElement, type _ReaderPlyProperty } from "./_ReaderPlyHeader.js";

/**
The values of the element records of a PLY file, which are the same for its
three formats once read: an ASCII record is a line of numbers, and a binary
record is a run of scalars of the types of the header.
*/
export abstract class _ReaderPlyRecords {
    /// OWN (return): new object; the caller owns it
    public static of(header: _ReaderPlyHeader, input: InputStream): _ReaderPlyRecords {
        if (header.getFormat() === _ReaderPlyHeader.ASCII) {
            return new _ReaderPlyAsciiRecords(input);
        }
        return new _ReaderPlyBinaryRecords(input, header.getFormat() === _ReaderPlyHeader.BINARY_BIG_ENDIAN);
    }

    /**
    Starts the next record.
    @throws IOException when the stream ends before the record
    */
    public abstract begin(): void;

    /** False when an ASCII record has no values left. */
    public abstract hasMore(): boolean;

    public abstract readDouble(type: string): number;

    public abstract readInt(type: string): number;

    public abstract skip(type: string): void;

    /** Skips what is left of the record. */
    public abstract skipRest(element: _ReaderPlyElement): void;

    /** Skips a list property, with as many values as the record has. */
    public skipList(property: _ReaderPlyProperty): void {
        const count = this.readInt(property.getCountType()!);
        for (let i = 0; i < count && this.hasMore(); i++) {
            this.skip(property.getType());
        }
    }
}

class _ReaderPlyAsciiRecords extends _ReaderPlyRecords {
    private values: string[] = [];
    private next = 0;

    public constructor(private readonly input: InputStream) {
        super();
    }

    public begin(): void {
        const line = _ReaderPlyHeader.readLine(this.input);
        if (line === null) {
            throw new IOException("PLY file ends before its data");
        }
        this.values = _ReaderPlyHeader.splitWhitespace(line);
        this.next = 0;
    }

    public hasMore(): boolean {
        return this.next < this.values.length;
    }

    public readDouble(_type: string): number {
        return Double.parseDouble(this.values[this.next++]!);
    }

    public readInt(_type: string): number {
        return Integer.parseInt(this.values[this.next++]!);
    }

    public skip(_type: string): void {
        this.next++;
    }

    /** The line of the record is already read. */
    public skipRest(_element: _ReaderPlyElement): void {}
}

class _ReaderPlyBinaryRecords extends _ReaderPlyRecords {
    public constructor(
        private readonly input: InputStream,
        private readonly bigEndian: boolean,
    ) {
        super();
    }

    public begin(): void {}

    public hasMore(): boolean {
        return true;
    }

    private static size(type: string): number {
        switch (type) {
            case "char":
            case "int8":
            case "uchar":
            case "uint8":
                return 1;
            case "short":
            case "int16":
            case "ushort":
            case "uint16":
                return 2;
            case "int":
            case "int32":
            case "uint":
            case "uint32":
            case "float":
            case "float32":
                return 4;
            case "double":
            case "float64":
                return 8;
            default:
                throw new IOException('PLY type "' + type + '" is not supported');
        }
    }

    private read(type: string): DataView {
        const size = _ReaderPlyBinaryRecords.size(type);
        const bytes = this.input.readNBytes(size);
        if (bytes.length < size) {
            throw new EOFException("PLY file ends before its data");
        }
        return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    }

    public readDouble(type: string): number {
        const value = this.read(type);
        const little = !this.bigEndian;
        switch (type) {
            case "char":
            case "int8":
                return value.getInt8(0);
            case "uchar":
            case "uint8":
                return value.getUint8(0);
            case "short":
            case "int16":
                return value.getInt16(0, little);
            case "ushort":
            case "uint16":
                return value.getUint16(0, little);
            case "int":
            case "int32":
                return value.getInt32(0, little);
            case "uint":
            case "uint32":
                return value.getUint32(0, little);
            case "float":
            case "float32":
                return value.getFloat32(0, little);
            default:
                return value.getFloat64(0, little);
        }
    }

    /** Java's `(int)` of the value: 0 for NaN, saturated to the int range. */
    public readInt(type: string): number {
        const value = this.readDouble(type);
        if (Number.isNaN(value)) {
            return 0;
        }
        return Math.max(Integer.MIN_VALUE, Math.min(Integer.MAX_VALUE, Math.trunc(value)));
    }

    public skip(type: string): void {
        this.read(type);
    }

    public skipRest(element: _ReaderPlyElement): void {
        for (const property of element.getProperties()) {
            if (property.isList()) {
                this.skipList(property);
            } else {
                this.skip(property.getType());
            }
        }
    }
}
