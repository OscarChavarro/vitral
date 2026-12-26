import { InputStream } from "@vitral/base/java/io/InputStream";

import type { _SocketHandle } from "./_SocketHandle.js";

/**
The input stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketInputStream` of the JDK).
*/
export class _SocketInputStream extends InputStream {
    /// BORROW: `handleRef`: handle of the socket that made this stream; must outlive it
    public constructor(private readonly handleRef: _SocketHandle) {
        super();
    }

    public override read(): number {
        const byte: Uint8Array = new Uint8Array(1);
        return this.handleRef.read(byte) < 0 ? -1 : byte[0]!;
    }

    /** Waits for some bytes, which may be fewer than the ones asked for. */
    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        return length === 0 ? 0 : this.handleRef.read(buffer.subarray(offset, offset + length));
    }

    public override available(): number {
        return this.handleRef.available();
    }

    /** As in Java, closes the socket. */
    public override close(): void {
        this.handleRef.close();
    }
}
