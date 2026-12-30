import { OutputStream } from "./OutputStream.js";
/** `java.io.DataOutputStream`: writes primitive values to a stream, big endian. */
export class DataOutputStream extends OutputStream {
    private closed = false;
    public constructor(private readonly output: OutputStream) {
        super();
    }
    public override write(value: number): void {
        this.output.write(value);
    }
    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        this.output.writeBytes(buffer, offset, length);
    }
    public writeByte(value: number): void {
        this.output.write(value);
    }
    public writeBoolean(value: boolean): void {
        this.writeByte(value ? 1 : 0);
    }
    public writeInt(value: number): void {
        for (let shift = 24; shift >= 0; shift -= 8) this.writeByte(value >>> shift);
    }
    public writeLong(value: bigint): void {
        const unsigned = BigInt.asUintN(64, value);
        for (let shift = 56n; shift >= 0n; shift -= 8n) this.writeByte(Number((unsigned >> shift) & 0xffn));
    }
    public override flush(): void {
        this.output.flush();
    }
    /** As in Java, closes the other stream also when the last bytes can not be written: then it gives that error. */
    public override close(): void {
        if (this.closed) return;
        this.closed = true;
        try {
            this.flush();
        } catch (error) {
            try {
                this.output.close();
            } catch {
                // The first error is the one that counts
            }
            throw error;
        }
        this.output.close();
    }
}
