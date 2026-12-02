import { OutputStream } from "./OutputStream.js";

/**
The standard output or error of the platform as a byte stream (internal to
`System`), over the text functions of `_PlatformConsole`.
*/
export class _ConsoleOutputStream extends OutputStream {
    private readonly decoder = new TextDecoder("utf-8", { ignoreBOM: true });

    public constructor(private readonly print: (text: string) => void) {
        super();
    }

    public override write(value: number): void {
        this.writeBytes(Uint8Array.of(value & 0xff));
    }

    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        OutputStream.requireRange(buffer, offset, length);
        const text = this.decoder.decode(buffer.subarray(offset, offset + length), { stream: true });
        if (text.length > 0) {
            this.print(text);
        }
    }
}
