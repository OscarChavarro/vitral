import type { RandomAccessByteSource } from "./RandomAccessByteSource.js";

/** A `RandomAccessByteSource` over bytes already in memory. */
export class ByteArraySource implements RandomAccessByteSource {
    public constructor(private readonly bytes: Uint8Array) {}

    public get length(): number {
        return this.bytes.length;
    }

    public prepare(): Promise<void> {
        return Promise.resolve();
    }

    public isLoaded(start: number, end: number): boolean {
        return start >= 0 && end <= this.bytes.length;
    }

    public read(position: number, target: Uint8Array, offset: number, length: number): void {
        target.set(this.bytes.subarray(position, position + length), offset);
    }

    public load(): Promise<void> {
        return Promise.resolve();
    }
}
