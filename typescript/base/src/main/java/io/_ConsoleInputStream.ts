import type { _ArrivedBytes } from "./_ArrivedBytes.js";
import { InputStream } from "./InputStream.js";
import { IOException } from "./IOException.js";

/**
The standard input of the platform as a byte stream (internal to `System`),
over the reading function of `_PlatformConsole`.
*/
export class _ConsoleInputStream extends InputStream {
    /**
    @param source fills the array from the start, and gives the number of bytes, 0 at the end
    @param arrived the bytes of the same input that can be read without waiting
    */
    public constructor(
        private readonly source: (bytes: Uint8Array) => number,
        private readonly arrived: _ArrivedBytes,
    ) {
        super();
    }

    public override read(): number {
        const byte: Uint8Array = new Uint8Array(1);
        return this.readBytes(byte) < 0 ? -1 : byte[0]!;
    }

    /** Waits for some bytes, which may be fewer than the ones asked for. */
    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        if (length === 0) return 0;
        let count: number;
        try {
            const target = buffer.subarray(offset, offset + length);
            count = this.arrived.take(target);
            if (count < 0) count = this.source(target);
        } catch (error) {
            throw new IOException(error instanceof Error ? error.message : String(error));
        }
        return count === 0 ? -1 : count;
    }

    /** The bytes that have already arrived (see `_ArrivedBytes`). */
    public override available(): number {
        try {
            return this.arrived.count();
        } catch (error) {
            throw new IOException(error instanceof Error ? error.message : String(error));
        }
    }
}
