import { EOFException } from "./EOFException.js";
import { InputStream } from "./InputStream.js";
/** `java.io.DataInputStream`: big endian primitive values of a stream. */
export class DataInputStream extends InputStream {
    public constructor(private readonly input: InputStream) {
        super();
    }
    public readUnsignedByte(): number {
        const value = this.input.read();
        if (value < 0) throw new EOFException();
        return value;
    }
    /** `FilterInputStream.read()`: the next unsigned byte, or -1 at the end of the stream. */
    public override read(): number {
        return this.input.read();
    }
    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        return this.input.readBytes(buffer, offset, length);
    }
    public readShort(): number {
        const high = this.readUnsignedByte();
        const low = this.readUnsignedByte();
        return ((high << 24) | (low << 16)) >> 16;
    }
    public readByte(): number {
        const value = this.readUnsignedByte();
        return value > 127 ? value - 256 : value;
    }
    public readBoolean(): boolean {
        return this.readUnsignedByte() !== 0;
    }
    public readInt(): number {
        return (
            (this.readUnsignedByte() << 24) |
            (this.readUnsignedByte() << 16) |
            (this.readUnsignedByte() << 8) |
            this.readUnsignedByte()
        );
    }
    public readFloat(): number {
        const view = new DataView(new ArrayBuffer(4));
        view.setInt32(0, this.readInt());
        return view.getFloat32(0);
    }
    public readLong(): bigint {
        let value = 0n;
        for (let i = 0; i < 8; i++) value = (value << 8n) | BigInt(this.readUnsignedByte());
        return BigInt.asIntN(64, value);
    }
    public readFully(target: Uint8Array): void {
        let offset = 0;
        while (offset < target.length) {
            const count = this.input.readBytes(target, offset);
            if (count < 0) throw new EOFException();
            offset += count;
        }
    }
    /** `FilterInputStream.available()`, which `DataInputStream` inherits. */
    public override available(): number {
        return this.input.available();
    }
    public override close(): void {
        this.input.close();
    }
}
