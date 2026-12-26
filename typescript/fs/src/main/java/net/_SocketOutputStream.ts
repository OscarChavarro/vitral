import { OutputStream } from "@vitral/base/java/io/OutputStream";

import type { _SocketHandle } from "./_SocketHandle.js";

/**
The output stream of a `Socket` (internal to `Socket`, as the package-private
`java.net.SocketOutputStream` of the JDK).
*/
export class _SocketOutputStream extends OutputStream {
    /// BORROW: `handleRef`: handle of the socket that made this stream; must outlive it
    public constructor(private readonly handleRef: _SocketHandle) {
        super();
    }

    public override write(value: number): void {
        this.handleRef.write(Uint8Array.of(value));
    }

    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        OutputStream.requireRange(buffer, offset, length);
        this.handleRef.write(buffer.subarray(offset, offset + length));
    }

    /** As in Java, closes the socket. */
    public override close(): void {
        this.handleRef.close();
    }
}
