import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { IOException } from "./IOException.js";
import { InputStream } from "./InputStream.js";

/**
`java.io.PushbackInputStream`: a stream that can give back bytes that were
read, which the next reads return again.
*/
export class PushbackInputStream extends InputStream {
    private readonly pushed: Uint8Array;
    private position: number;
    private closed = false;

    /** @throws IllegalArgumentException when the size is not positive */
    public constructor(
        private readonly input: InputStream,
        size = 1,
    ) {
        super();
        if (size <= 0) throw new IllegalArgumentException("size <= 0");
        this.pushed = new Uint8Array(size);
        this.position = size;
    }

    /** @throws IOException when this stream is closed */
    private requireOpen(): void {
        if (this.closed) throw new IOException("Stream closed");
    }

    public override read(): number {
        this.requireOpen();
        if (this.position < this.pushed.length) {
            return this.pushed[this.position++]!;
        }
        return this.input.read();
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        this.requireOpen();
        InputStream.requireRange(buffer, offset, length);
        if (length === 0) return 0;
        const fromPushed = globalThis.Math.min(length, this.pushed.length - this.position);
        buffer.set(this.pushed.subarray(this.position, this.position + fromPushed), offset);
        this.position += fromPushed;
        if (fromPushed === length) return length;
        const read = this.input.readBytes(buffer, offset + fromPushed, length - fromPushed);
        if (read < 0) return fromPushed === 0 ? -1 : fromPushed;
        return fromPushed + read;
    }

    /** Pushes back the bytes, so that the next read returns `bytes[0]`. */
    public unread(bytes: Uint8Array): void {
        this.requireOpen();
        if (bytes.length > this.position) {
            throw new IOException("Push back buffer is full");
        }
        this.position -= bytes.length;
        this.pushed.set(bytes, this.position);
    }

    public override available(): number {
        this.requireOpen();
        return this.pushed.length - this.position + this.input.available();
    }

    public override close(): void {
        if (this.closed) return;
        this.closed = true;
        this.input.close();
    }
}
