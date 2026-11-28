import * as zlib from "node:zlib";
import { EOFException } from "@vitral/base/java/io/EOFException";
import { InputStream } from "@vitral/base/java/io/InputStream";
import { ZipException } from "@vitral/base/java/util/zip/ZipException";

/**
Synchronous `java.util.zip.GZIPInputStream` over Node's zlib. As in Java, the
constructor reads the member header and throws `EOFException` when the input
ends inside it, and `ZipException("Not in GZIP format")` or
`ZipException("Unsupported compression method")` for a bad header. Java
inflates lazily, so a corrupt deflate body fails on the read that reaches
it; here the whole input is inflated by the constructor, and a corrupt body
throws `ZipException` there. A truncated body answers the bytes inflated so
far, then the end of the stream, where Java throws `EOFException`
("Unexpected end of ZLIB input stream") on the read that reaches it.
(`@vitral/base` keeps the asynchronous web-stream adapter of the same name.)
*/
export class GZIPInputStream extends InputStream {
    private readonly data: Uint8Array;
    private position = 0;

    public constructor(input: InputStream) {
        super();
        const compressed = input.readAllBytes();
        if (compressed.length < 2) {
            throw new EOFException();
        }
        if (compressed[0] !== 0x1f || compressed[1] !== 0x8b) {
            throw new ZipException("Not in GZIP format");
        }
        if (compressed.length < 3) {
            throw new EOFException();
        }
        if (compressed[2] !== 8) {
            throw new ZipException("Unsupported compression method");
        }
        if (compressed.length < 10) {
            throw new EOFException();
        }
        try {
            this.data = zlib.gunzipSync(compressed, { finishFlush: zlib.constants.Z_SYNC_FLUSH });
        } catch (error) {
            throw new ZipException(error instanceof Error ? error.message : String(error));
        }
    }

    public override read(): number {
        if (this.position >= this.data.length) {
            return -1;
        }
        return this.data[this.position++]!;
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        if (length === 0) {
            return 0;
        }
        if (this.position >= this.data.length) {
            return -1;
        }
        const count = Math.min(length, this.data.length - this.position);
        buffer.set(this.data.subarray(this.position, this.position + count), offset);
        this.position += count;
        return count;
    }

    public override available(): number {
        return this.position >= this.data.length ? 0 : 1;
    }
}
