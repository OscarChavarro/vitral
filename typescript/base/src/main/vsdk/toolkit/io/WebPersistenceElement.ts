import { EOFException } from "../../../java/io/EOFException.js";
import { InputStream } from "../../../java/io/InputStream.js";
import { IOException } from "../../../java/io/IOException.js";
import { FilePersistenceElement } from "./FilePersistenceElement.js";
import { PersistenceDataNotLoadedException } from "./PersistenceDataNotLoadedException.js";
import type { PersistenceElement, PersistenceLabelType } from "./PersistenceElement.js";
import { PersistenceLabel } from "./PersistenceLabel.js";
import type { RandomAccessByteSource } from "./RandomAccessByteSource.js";

/** How much of its source `WebPersistenceElement.open` loads. */
export interface WebPersistenceElementOptions {
    /**
    "all" (the default) loads the whole source before the element is given,
    so every read succeeds; "none" loads nothing, and a read of bytes not
    loaded throws `PersistenceDataNotLoadedException`.
    */
    preload?: "all" | "none";
}

/**
The `PersistenceElement` of a `RandomAccessByteSource`, such as a resource
of a web server (`HttpRangeByteSource`): the default element of the
TypeScript port for data that are not on a local file system.

Readers of file formats are synchronous and network sources are not, so the
element is opened asynchronously, loading its source first, and then it reads
synchronously. It only reads: its write operations throw `IOException`.
*/
export class WebPersistenceElement implements PersistenceElement {
    /** The largest source that `open` loads whole: 256 MiB. */
    public static readonly MAXIMUM_PRELOAD = 256 * 1024 * 1024;

    private currentPosition = 0;
    private closed = false;
    private inputView: InputStream | null = null;
    private readonly scalar = new Uint8Array(8);
    private readonly scalarView = new DataView(this.scalar.buffer);

    /// BORROW: `sourceRef`: byte source of the caller; must outlive this element
    private constructor(private readonly sourceRef: RandomAccessByteSource) {}

    /**
    The element of a source, once the source knows its size and, by default,
    once it is loaded whole.
    @throws IOException when the source can not be reached, or is larger
    than `MAXIMUM_PRELOAD` and has to be loaded whole
    */
    /// BORROW: `optionsRef`: valid during the call
    /// BORROW: `sourceRef`: kept by the new element; must outlive it
    public static async open(
        sourceRef: RandomAccessByteSource,
        optionsRef: WebPersistenceElementOptions = {},
    ): Promise<WebPersistenceElement> {
        await sourceRef.prepare();
        if ((optionsRef.preload ?? "all") === "all") {
            if (sourceRef.length > WebPersistenceElement.MAXIMUM_PRELOAD) {
                throw new IOException(
                    "The source has " +
                        String(sourceRef.length) +
                        " bytes, more than the " +
                        String(WebPersistenceElement.MAXIMUM_PRELOAD) +
                        " that can be loaded whole",
                );
            }
            await sourceRef.load(0, sourceRef.length);
        }
        return new WebPersistenceElement(sourceRef);
    }

    public isSeekable(): boolean {
        return true;
    }

    public position(): number {
        return this.currentPosition;
    }

    public seek(position: number): void {
        this.requireOpen();
        if (position < 0) {
            throw new IOException("Negative position " + String(position));
        }
        if (position > this.sourceRef.length) {
            throw new EOFException(
                "Position " +
                    String(position) +
                    " is after the end of the data (" +
                    String(this.sourceRef.length) +
                    ")",
            );
        }
        this.currentPosition = position;
    }

    public skip(count: number): void {
        if (count < 0) {
            throw new IOException("Negative count " + String(count));
        }
        if (this.currentPosition + count > this.sourceRef.length) {
            this.seek(this.sourceRef.length);
            throw new EOFException("The data end before skipping " + String(count) + " bytes");
        }
        this.seek(this.currentPosition + count);
    }

    public length(): number {
        return this.sourceRef.length;
    }

    private requireOpen(): void {
        if (this.closed) {
            throw new IOException("The element is closed");
        }
    }

    /** Reads `length` bytes, or the ones left before the end and then throws EOFException. */
    private readFully(target: Uint8Array, offset: number, length: number): void {
        this.requireOpen();
        InputStream.requireRange(target, offset, length);
        const available = Math.min(length, this.sourceRef.length - this.currentPosition);
        const end = this.currentPosition + available;
        if (!this.sourceRef.isLoaded(this.currentPosition, end)) {
            throw new PersistenceDataNotLoadedException(this.currentPosition, end);
        }
        this.sourceRef.read(this.currentPosition, target, offset, available);
        this.currentPosition = end;
        if (available < length) {
            throw new EOFException(
                "Could not read requested length (" + String(available) + "/" + String(length) + ")",
            );
        }
    }

    private readByteOrEnd(): number {
        if (this.currentPosition >= this.sourceRef.length) {
            return -1;
        }
        this.readFully(this.scalar, 0, 1);
        return this.scalar[0]!;
    }

    private readScalar(size: number): DataView {
        this.readFully(this.scalar, 0, size);
        return this.scalarView;
    }

    /** The data of this element as an `InputStream`, for the text operations of `FilePersistenceElement`. */
    private asInputStream(): InputStream {
        if (this.inputView === null) {
            const owner = this;
            this.inputView = new (class extends InputStream {
                public override read(): number {
                    return owner.readByteOrEnd();
                }
            })();
        }
        return this.inputView;
    }

    public readInt8(): number {
        return this.readScalar(1).getInt8(0);
    }

    public readUInt8(): number {
        return this.readScalar(1).getUint8(0);
    }

    public readInt16LE(): number {
        return this.readScalar(2).getInt16(0, true);
    }

    public readInt16BE(): number {
        return this.readScalar(2).getInt16(0, false);
    }

    public readUInt16LE(): number {
        return this.readScalar(2).getUint16(0, true);
    }

    public readUInt16BE(): number {
        return this.readScalar(2).getUint16(0, false);
    }

    public readInt32LE(): number {
        return this.readScalar(4).getInt32(0, true);
    }

    public readInt32BE(): number {
        return this.readScalar(4).getInt32(0, false);
    }

    public readUInt32LE(): number {
        return this.readScalar(4).getUint32(0, true);
    }

    public readUInt32BE(): number {
        return this.readScalar(4).getUint32(0, false);
    }

    public readInt64LE(): bigint {
        return this.readScalar(8).getBigInt64(0, true);
    }

    public readInt64BE(): bigint {
        return this.readScalar(8).getBigInt64(0, false);
    }

    public readFloat32LE(): number {
        return this.readScalar(4).getFloat32(0, true);
    }

    public readFloat32BE(): number {
        return this.readScalar(4).getFloat32(0, false);
    }

    public readFloat64LE(): number {
        return this.readScalar(8).getFloat64(0, true);
    }

    public readFloat64BE(): number {
        return this.readScalar(8).getFloat64(0, false);
    }

    public readBoolean(): boolean {
        return this.readUInt8() !== 0;
    }

    public readBytes(buffer: Uint8Array, offset: number, length: number): void {
        this.readFully(buffer, offset, length);
    }

    public readFixedSizeAsciiString(size: number): string {
        if (size <= 0) {
            return "";
        }
        const text = new Uint8Array(size);
        this.readFully(text, 0, size);
        let result = "";
        for (let i = 0; i < size && text[i] !== 0x00; i++) {
            result += String.fromCharCode(text[i]!);
        }
        return result;
    }

    public readAsciiString(): string {
        return FilePersistenceElement.readAsciiString(this.asInputStream());
    }

    public readUtf8String(): string {
        return FilePersistenceElement.readUtf8String(this.asInputStream());
    }

    public readAsciiLine(): string {
        return FilePersistenceElement.readAsciiLine(this.asInputStream());
    }

    public readUtf8Line(): string {
        return FilePersistenceElement.readUtf8Line(this.asInputStream());
    }

    public readAsciiToken(separators: Uint8Array): string {
        return FilePersistenceElement.readAsciiToken(this.asInputStream(), separators);
    }

    private static readOnly(): never {
        throw new IOException("A WebPersistenceElement can not write");
    }

    public writeInt8(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeInt16LE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeInt16BE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeInt32LE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeInt32BE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeInt64LE(_value: bigint): void {
        WebPersistenceElement.readOnly();
    }

    public writeInt64BE(_value: bigint): void {
        WebPersistenceElement.readOnly();
    }

    public writeFloat32LE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeFloat32BE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeFloat64LE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeFloat64BE(_value: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeBoolean(_value: boolean): void {
        WebPersistenceElement.readOnly();
    }

    public writeBytes(_buffer: Uint8Array, _offset: number, _length: number): void {
        WebPersistenceElement.readOnly();
    }

    public writeAsciiString(_text: string | null): void {
        WebPersistenceElement.readOnly();
    }

    public writeUtf8String(_text: string | null): void {
        WebPersistenceElement.readOnly();
    }

    public writeAsciiLine(_text: string | null): void {
        WebPersistenceElement.readOnly();
    }

    public writeUtf8Line(_text: string | null): void {
        WebPersistenceElement.readOnly();
    }

    public flush(): void {}

    /// BORROW (return): attribute `NONE`
    public startLabel(_type: PersistenceLabelType, _name: string): PersistenceLabel {
        return PersistenceLabel.NONE;
    }

    /// BORROW: `_labelRef`: valid during the call
    public endLabel(_labelRef: PersistenceLabel): void {}

    public close(): void {
        this.closed = true;
    }
}
