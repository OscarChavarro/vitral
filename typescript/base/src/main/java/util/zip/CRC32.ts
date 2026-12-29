import { ArrayIndexOutOfBoundsException } from "../../lang/ArrayIndexOutOfBoundsException.js";
import type { Checksum } from "./Checksum.js";

/** `java.util.zip.CRC32`, the checksum of the GZIP and ZIP formats. */
export class CRC32 implements Checksum {
    /** The effect of each byte, for the polynomial 0xEDB88320 */
    private static readonly CRC_OF_BYTE = CRC32.createTable();

    private crc = 0;

    private static createTable(): Int32Array {
        const table = new Int32Array(256);
        for (let i = 0; i < 256; i++) {
            let value = i;
            for (let bit = 0; bit < 8; bit++) {
                value = (value & 1) !== 0 ? (value >>> 1) ^ 0xedb88320 : value >>> 1;
            }
            table[i] = value;
        }
        return table;
    }

    /**
    @param value a byte, of which only the lowest 8 bits are used, or an array
    @throws ArrayIndexOutOfBoundsException when the range is out of the array
    */
    /// BORROW: `value`: valid during the call
    public update(value: number | Uint8Array, offset = 0, length?: number): void {
        let crc = ~this.crc;
        if (typeof value === "number") {
            crc = CRC32.CRC_OF_BYTE[(crc ^ value) & 0xff]! ^ (crc >>> 8);
        } else {
            const count = length ?? value.length - offset;
            if (offset < 0 || count < 0 || offset > value.length - count) {
                throw new ArrayIndexOutOfBoundsException();
            }
            const end = offset + count;
            for (let i = offset; i < end; i++) {
                crc = CRC32.CRC_OF_BYTE[(crc ^ value[i]!) & 0xff]! ^ (crc >>> 8);
            }
        }
        this.crc = ~crc;
    }

    /** @returns from 0 to 0xFFFFFFFF */
    public getValue(): number {
        return this.crc >>> 0;
    }

    public reset(): void {
        this.crc = 0;
    }
}
