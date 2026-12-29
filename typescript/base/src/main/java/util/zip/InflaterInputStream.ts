import { EOFException } from "../../io/EOFException.js";
import { InputStream } from "../../io/InputStream.js";
import { IOException } from "../../io/IOException.js";
import { IllegalArgumentException } from "../../lang/IllegalArgumentException.js";
import { DataFormatException } from "./DataFormatException.js";
import { Inflater } from "./Inflater.js";
import { ZipException } from "./ZipException.js";

/**
`java.util.zip.InflaterInputStream`: gives the bytes that were compressed in
another stream in the format DEFLATE, inside the one of zlib or as the given
`Inflater` says.

TypeScript port note: the layer has no `FilterInputStream`, the superclass in
Java.
*/
export class InflaterInputStream extends InputStream {
    private static readonly DEFAULT_SIZE = 512;

    /// BORROW: stream of the caller, which `close` closes
    protected readonly in: InputStream;
    protected readonly inf: Inflater;
    /** The compressed bytes that were read */
    protected readonly buf: Uint8Array;
    /** How many bytes `buf` has */
    protected len = 0;
    /** `close` also ends the inflater */
    protected usesDefaultInflater: boolean;
    private closed = false;
    private endReached = false;

    /**
    @param inflater of the caller, which ends it; without one, the data are in
    the format of zlib
    @param size how many compressed bytes are read each time
    @throws IllegalArgumentException when the size is not positive
    */
    /// BORROW: `input`, `inflater`: objects of the caller; must outlive this one
    public constructor(input: InputStream, inflater?: Inflater, size = InflaterInputStream.DEFAULT_SIZE) {
        super();
        if (size <= 0) {
            throw new IllegalArgumentException("buffer size <= 0");
        }
        this.in = input;
        this.usesDefaultInflater = inflater === undefined;
        this.inf = inflater ?? new Inflater();
        this.buf = new Uint8Array(size);
    }

    /** @throws IOException when this stream is closed */
    protected ensureOpen(): void {
        if (this.closed) {
            throw new IOException("Stream closed");
        }
    }

    public override read(): number {
        const single = new Uint8Array(1);
        return this.readBytes(single, 0, 1) === -1 ? -1 : single[0]!;
    }

    /**
    @returns the number of bytes given, or -1 after the end of the compressed
    data, or when they need a dictionary
    @throws EOFException when the other stream ends before the compressed data
    @throws ZipException when the data are damaged
    @throws IOException when this stream is closed
    */
    /// BORROW: `buffer`: valid during the call
    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        this.ensureOpen();
        InputStream.requireRange(buffer, offset, length);
        if (length === 0) {
            return 0;
        }
        try {
            for (;;) {
                const count = this.inf.inflate(buffer, offset, length);
                if (count > 0) {
                    return count;
                }
                if (this.inf.finished() || this.inf.needsDictionary()) {
                    this.endReached = true;
                    return -1;
                }
                if (this.inf.needsInput()) {
                    this.fill();
                }
            }
        } catch (caught) {
            if (caught instanceof DataFormatException) {
                throw new ZipException(caught.getMessage() ?? "Invalid ZLIB data format");
            }
            throw caught;
        }
    }

    /** @returns 0 after the end was found, or 1 */
    public override available(): number {
        this.ensureOpen();
        this.endReached = this.endReached || this.inf.finished();
        return this.endReached ? 0 : 1;
    }

    /** @throws IllegalArgumentException when the count is negative */
    public override skip(count: number): number {
        if (count < 0) {
            throw new IllegalArgumentException("negative skip length");
        }
        this.ensureOpen();
        const discarded = new Uint8Array(InflaterInputStream.DEFAULT_SIZE);
        // As Java, which counts them with an int
        const total = globalThis.Math.min(count, 0x7fffffff);
        let skipped = 0;
        while (skipped < total) {
            const given = this.readBytes(discarded, 0, globalThis.Math.min(discarded.length, total - skipped));
            if (given === -1) {
                this.endReached = true;
                break;
            }
            skipped += given;
        }
        return skipped;
    }

    /** Closes also the other stream */
    public override close(): void {
        if (this.closed) {
            return;
        }
        if (this.usesDefaultInflater) {
            this.inf.end();
        }
        this.in.close();
        this.closed = true;
    }

    /**
    Reads more compressed bytes and gives them to the inflater
    @throws EOFException when the other stream has no more
    */
    protected fill(): void {
        this.ensureOpen();
        this.len = this.in.readBytes(this.buf, 0, this.buf.length);
        if (this.len === -1) {
            throw new EOFException("Unexpected end of ZLIB input stream");
        }
        this.inf.setInput(this.buf, 0, this.len);
    }
}
