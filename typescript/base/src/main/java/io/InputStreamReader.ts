import { IndexOutOfBoundsException } from "../lang/IndexOutOfBoundsException.js";
import { InputStream } from "./InputStream.js";
import { Reader } from "./Reader.js";
/**
TypeScript port of `java.io.InputStreamReader`, for UTF-8 unless another
charset is given (Java's default charset is intentionally not inferred). As in
Java, the malformed bytes are read as U+FFFD, and a byte order mark is a
character of the text.
*/
export class InputStreamReader extends Reader {
    private readonly decoder: TextDecoder;
    /** The bytes read ahead, as Java's `StreamDecoder` does. */
    private readonly bytes = new Uint8Array(8192);
    /** Characters decoded and not read yet, from `position`. */
    private pending = "";
    private position = 0;
    public constructor(
        private readonly input: InputStream,
        charset = "utf-8",
    ) {
        super();
        this.decoder = new TextDecoder(charset, { ignoreBOM: true });
    }
    /** @return false at the end of the stream */
    private fill(): boolean {
        while (this.position >= this.pending.length) {
            const count = this.input.readBytes(this.bytes, 0, this.bytes.length);
            this.pending =
                count > 0
                    ? this.decoder.decode(this.bytes.subarray(0, count), { stream: true })
                    : this.decoder.decode(); // a character left incomplete
            this.position = 0;
            if (count <= 0 && this.pending.length === 0) return false;
        }
        return true;
    }
    public override read(): number {
        return this.fill() ? this.pending.charCodeAt(this.position++) : -1;
    }
    public override readChars(destination: string[], offset = 0, length = destination.length - offset): number {
        if (offset < 0 || length < 0 || offset > destination.length - length) throw new IndexOutOfBoundsException();
        if (length === 0) return 0;
        if (!this.fill()) return -1;
        const count = globalThis.Math.min(length, this.pending.length - this.position);
        for (let i = 0; i < count; i++) destination[offset + i] = this.pending.charAt(this.position++);
        return count;
    }
    public override close(): void {
        this.input.close();
    }
}
